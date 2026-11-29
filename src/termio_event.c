#include <termio/termio_event.h>

#include <stdbool.h>
#include <limits.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <unistd.h>

#include <termio/termio_terminal.h>
#include "termio_init_priv.h"
#include "termio_event_priv.h"

#define TERMIO__MOUSE_SHIFT   0x04U
#define TERMIO__MOUSE_ALT     0x08U
#define TERMIO__MOUSE_CTRL    0x10U
#define TERMIO__MOUSE_MOTION  0x20U
#define TERMIO__MOUSE_EXTRA   0xC0U

#define TERMIO__SEQUENCE_TIMEOUT_MS 50
#define TERMIO__CSI_MAX_PARAMS      8U
#define TERMIO__CSI_MAX_LENGTH      64U

typedef struct termio__csi
{
    unsigned int params[TERMIO__CSI_MAX_PARAMS];
    unsigned int count;
    char final;
} termio__csi_t;

static volatile sig_atomic_t termio__quit_requested = 0;
static volatile sig_atomic_t termio__resize_requested = 0;

/* Read one byte, optionally waiting for input. */
static int termio__read_char(int timeout_ms)
{
    struct pollfd descriptor = {STDIN_FILENO, POLLIN, 0};
    int poll_result = 0;
    ssize_t bytes_read = 0;
    unsigned char ch = 0;

    do
    {
        poll_result = poll(&descriptor, (nfds_t)1, timeout_ms);
    }
    while(poll_result < 0 && errno == EINTR);

    if(poll_result <= 0 || !(descriptor.revents & POLLIN))
        return -1;

    do
    {
        bytes_read = read(STDIN_FILENO, &ch, 1);
    }
    while(bytes_read < 0 && errno == EINTR);

    return bytes_read == 1 ? (int)ch : -1;
}

/* Read a decimal value terminated by a delimiter. */
static bool termio__read_mouse_value(
        unsigned int *out_value,
        char delimiter,
        char *out_terminator)
{
    int ch = 0;
    unsigned int value = 0;
    unsigned int digit = 0;
    bool has_digit = false;

    for(;;)
    {
        ch = termio__read_char(TERMIO__SEQUENCE_TIMEOUT_MS);
        if(ch < 0)
            return false;

        if(ch >= '0' && ch <= '9')
        {
            digit = (unsigned int)(ch - '0');

            if(value > (UINT_MAX - digit) / 10U)
                return false;

            value = value * 10U + digit;
            has_digit = true;
        }
        else if(has_digit &&
                ((delimiter != '\0' && ch == delimiter) ||
                 (delimiter == '\0' && (ch == 'M' || ch == 'm'))))
        {
            *out_value = value;

            if(out_terminator)
                *out_terminator = (char)ch;

            return true;
        }
        else
            return false;
    }
}

static termio_mouse_button_t termio__mouse_button(unsigned int code)
{
    switch(code & 0x03U)
    {
        case 0: return TERMIO_MOUSE_BUTTON_LEFT;
        case 1: return TERMIO_MOUSE_BUTTON_MIDDLE;
        case 2: return TERMIO_MOUSE_BUTTON_RIGHT;
        default: return TERMIO_MOUSE_BUTTON_UNKNOWN;
    }
}

static termio_mod_t termio__mouse_modifiers(unsigned int code)
{
    termio_mod_t modifiers = TERMIO_MOD_NONE;

    if(code & TERMIO__MOUSE_SHIFT)
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_SHIFT);

    if(code & TERMIO__MOUSE_ALT)
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_ALT);

    if(code & TERMIO__MOUSE_CTRL)
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_CTRL);

    return modifiers;
}

/* Parse an SGR mouse sequence: ESC [ < Cb ; Cx ; Cy M/m */
static bool termio__read_mouse(termio_event_t *out_event)
{
    unsigned int code = 0;
    unsigned int column = 0;
    unsigned int row = 0;
    termio_mouse_button_t button = TERMIO_MOUSE_BUTTON_UNKNOWN;
    termio_mod_t modifiers = TERMIO_MOD_NONE;
    char terminator = '\0';

    if(!termio__read_mouse_value(&code, ';', NULL) ||
       !termio__read_mouse_value(&column, ';', NULL) ||
       !termio__read_mouse_value(&row, '\0', &terminator))
        return false;

    /* Ignore wheel events and extended mouse buttons. */
    if(code & TERMIO__MOUSE_EXTRA)
        return false;

    button = termio__mouse_button(code);
    modifiers = termio__mouse_modifiers(code);

    if(code & TERMIO__MOUSE_MOTION)
    {
        if(terminator != 'M')
            return false;

        out_event->type = TERMIO_EVENT_MOUSE_MOTION;
        out_event->motion.x = (float)(column > 0U ? column - 1U : 0U);
        out_event->motion.y = (float)(row > 0U ? row - 1U : 0U);
        out_event->motion.button = button;
        out_event->motion.modifiers = modifiers;

        return true;
    }

    if(button == TERMIO_MOUSE_BUTTON_UNKNOWN)
        return false;

    if(terminator == 'M')
        out_event->button.action = TERMIO_ACTION_PRESS;
    else if(terminator == 'm')
        out_event->button.action = TERMIO_ACTION_RELEASE;
    else
        return false;

    out_event->type = TERMIO_EVENT_MOUSE_BUTTON;
    out_event->button.button = button;
    out_event->button.modifiers = modifiers;
    out_event->button.x = (float)(column > 0U ? column - 1U : 0U);
    out_event->button.y = (float)(row > 0U ? row - 1U : 0U);

    return true;
}

/* Read CSI parameters, including optional colon-separated subparameters. */
static bool termio__read_csi(int first, termio__csi_t *out)
{
    int ch = first;
    unsigned int index = 0;
    unsigned int length = 0;
    unsigned int digit = 0;
    bool subparameter = false;
    bool valid = true;

    *out = (termio__csi_t){0};

    for(;;)
    {
        /* CSI final bytes are in the range 0x40–0x7E. */
        if(ch >= 0x40 && ch <= 0x7E)
        {
            out->final = (char)ch;
            return valid;
        }

        if(ch >= '0' && ch <= '9')
        {
            if(index < TERMIO__CSI_MAX_PARAMS)
            {
                out->count = index + 1U;

                if(!subparameter)
                {
                    digit = (unsigned int)(ch - '0');

                    if(out->params[index] > (UINT_MAX - digit) / 10U)
                        valid = false;
                    else if(valid)
                        out->params[index] =
                                out->params[index] * 10U + digit;
                }
            }
            else
                valid = false;
        }
        else if(ch == ':')
        {
            subparameter = true;

            if(index < TERMIO__CSI_MAX_PARAMS)
                out->count = index + 1U;
        }
        else if(ch == ';')
        {
            ++index;
            subparameter = false;

            if(index < TERMIO__CSI_MAX_PARAMS)
                out->count = index + 1U;
            else
                valid = false;
        }
        else
            valid = false;

        if(++length >= TERMIO__CSI_MAX_LENGTH)
            return false;

        ch = termio__read_char(TERMIO__SEQUENCE_TIMEOUT_MS);
        if(ch < 0)
            return false;
    }
}

/* Decode the terminal's 1 + modifier-bitmask representation. */
static bool termio__decode_modifiers(
        unsigned int value,
        termio_mod_t *out_modifiers)
{
    unsigned int mask = 0;

    if(value == 0U)
        return false;

    mask = value - 1U;
    *out_modifiers = TERMIO_MOD_NONE;

    if(mask & 0x01U)
        *out_modifiers = (termio_mod_t)(*out_modifiers | TERMIO_MOD_SHIFT);

    if(mask & 0x02U)
        *out_modifiers = (termio_mod_t)(*out_modifiers | TERMIO_MOD_ALT);

    if(mask & 0x04U)
        *out_modifiers = (termio_mod_t)(*out_modifiers | TERMIO_MOD_CTRL);

    if(mask & 0x08U)
        *out_modifiers = (termio_mod_t)(*out_modifiers | TERMIO_MOD_SUPER);

    return true;
}

/* Convert an ASCII or Kitty functional key code into termio_key_t. */
static bool termio__key_from_code(
        unsigned int code,
        termio_key_t *out_key)
{
    *out_key = TERMIO_KEY_UNKNOWN;

    switch(code)
    {
        case 27: return (*out_key = TERMIO_KEY_ESCAPE), true;
        case 13: return (*out_key = TERMIO_KEY_ENTER), true;
        case 9:  return (*out_key = TERMIO_KEY_TAB), true;
        case 127: return (*out_key = TERMIO_KEY_BACKSPACE), true;

        /* Kitty functional key codes. */
        case 57348: return (*out_key = TERMIO_KEY_INSERT), true;
        case 57349: return (*out_key = TERMIO_KEY_DELETE), true;
        case 57350: return (*out_key = TERMIO_KEY_LEFT), true;
        case 57351: return (*out_key = TERMIO_KEY_RIGHT), true;
        case 57352: return (*out_key = TERMIO_KEY_UP), true;
        case 57353: return (*out_key = TERMIO_KEY_DOWN), true;
        case 57354: return (*out_key = TERMIO_KEY_PAGE_UP), true;
        case 57355: return (*out_key = TERMIO_KEY_PAGE_DOWN), true;
        case 57356: return (*out_key = TERMIO_KEY_HOME), true;
        case 57357: return (*out_key = TERMIO_KEY_END), true;

        default:
            break;
    }

    /* Kitty F1–F12 use consecutive private-use key codes. */
    if(code >= 57364U && code <= 57375U)
    {
        *out_key = (termio_key_t)(
                (unsigned int)TERMIO_KEY_F1 + code - 57364U);
        return true;
    }

    /* Normalize ASCII letters to the library's uppercase key values. */
    if(code >= 'a' && code <= 'z')
        code -= (unsigned int)('a' - 'A');

    /* Printable ASCII keys use their ASCII values. */
    if(code >= 0x20U && code <= 0x7EU)
    {
        *out_key = (termio_key_t)code;
        return true;
    }

    return false;
}

static bool termio__emit_key(
        termio_event_t *out_event,
        unsigned int code,
        termio_mod_t modifiers)
{
    termio_key_t key = TERMIO_KEY_UNKNOWN;

    if(!termio__key_from_code(code, &key))
        return false;

    out_event->type = TERMIO_EVENT_KEY;
    out_event->key.key = key;
    out_event->key.modifiers = modifiers;

    return true;
}

/* Decode a normal byte or an Alt-prefixed byte. */
static bool termio__decode_byte(
        int ch,
        termio_mod_t modifiers,
        termio_event_t *out_event)
{
    unsigned int code = 0;

    if(ch == 0)
    {
        /* Ctrl+Space and Ctrl+@ share the NUL byte. */
        code = ' ';
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_CTRL);
    }
    else if(ch == 9)
        code = 9;
    else if(ch == 13)
        code = 13;
    else if(ch == 27)
        code = 27;
    else if(ch == 127)
        code = 127;
    else if((ch >= 1 && ch <= 26) || (ch >= 28 && ch <= 31))
    {
        /* Ctrl+A through Ctrl+Z, Ctrl+\, Ctrl+], Ctrl+^ and Ctrl+_. */
        code = (unsigned int)ch | 0x40U;
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_CTRL);
    }
    else if(ch >= 0x20 && ch <= 0x7E)
        code = (unsigned int)ch;
    else
        return false;

    return termio__emit_key(out_event, code, modifiers);
}

static termio_key_t termio__tilde_key(unsigned int code)
{
    switch(code)
    {
        case 1:
        case 7: return TERMIO_KEY_HOME;

        case 2: return TERMIO_KEY_INSERT;
        case 3: return TERMIO_KEY_DELETE;

        case 4:
        case 8: return TERMIO_KEY_END;

        case 5: return TERMIO_KEY_PAGE_UP;
        case 6: return TERMIO_KEY_PAGE_DOWN;

        case 11: return TERMIO_KEY_F1;
        case 12: return TERMIO_KEY_F2;
        case 13: return TERMIO_KEY_F3;
        case 14: return TERMIO_KEY_F4;
        case 15: return TERMIO_KEY_F5;
        case 17: return TERMIO_KEY_F6;
        case 18: return TERMIO_KEY_F7;
        case 19: return TERMIO_KEY_F8;
        case 20: return TERMIO_KEY_F9;
        case 21: return TERMIO_KEY_F10;
        case 23: return TERMIO_KEY_F11;
        case 24: return TERMIO_KEY_F12;

        default: return TERMIO_KEY_UNKNOWN;
    }
}

/* Decode modified CSI, SS3, xterm modifyOtherKeys and Kitty CSI-u keys. */
static bool termio__decode_csi(
        const termio__csi_t *sequence,
        bool ss3,
        termio_event_t *out_event)
{
    unsigned int first = 1U;
    unsigned int key_code = 0;
    termio_key_t key = TERMIO_KEY_UNKNOWN;
    termio_mod_t modifiers = TERMIO_MOD_NONE;

    if(sequence->count > 0U)
        first = sequence->params[0];

    if(sequence->count > 1U &&
       !termio__decode_modifiers(sequence->params[1], &modifiers))
        return false;

    switch(sequence->final)
    {
        case 'A':
            if(first != 1U) return false;
            key = TERMIO_KEY_UP;
            break;

        case 'B':
            if(first != 1U) return false;
            key = TERMIO_KEY_DOWN;
            break;

        case 'C':
            if(first != 1U) return false;
            key = TERMIO_KEY_RIGHT;
            break;

        case 'D':
            if(first != 1U) return false;
            key = TERMIO_KEY_LEFT;
            break;

        case 'H':
            if(first != 1U) return false;
            key = TERMIO_KEY_HOME;
            break;

        case 'F':
            if(first != 1U) return false;
            key = TERMIO_KEY_END;
            break;

        case 'P':
            if(first != 1U || (!ss3 && sequence->count < 2U))
                return false;
            key = TERMIO_KEY_F1;
            break;

        case 'Q':
            if(first != 1U || (!ss3 && sequence->count < 2U))
                return false;
            key = TERMIO_KEY_F2;
            break;

        case 'R':
            /* CSI R can also be a cursor-position response. */
            if(!ss3 || first != 1U)
                return false;
            key = TERMIO_KEY_F3;
            break;

        case 'S':
            if(first != 1U || (!ss3 && sequence->count < 2U))
                return false;
            key = TERMIO_KEY_F4;
            break;

        case 'Z':
            /* Legacy Shift+Tab. */
            if(first != 1U)
                return false;
            modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_SHIFT);
            key = TERMIO_KEY_TAB;
            break;

        case '~':
            /* xterm modifyOtherKeys: CSI 27 ; modifier ; codepoint ~ */
            if(first == 27U && sequence->count >= 3U)
                return termio__emit_key(
                        out_event, sequence->params[2], modifiers);

            key = termio__tilde_key(first);
            if(key == TERMIO_KEY_UNKNOWN)
                return false;
            break;

        case 'u':
            /* Kitty keyboard protocol: CSI keycode ; modifiers u */
            if(sequence->count == 0U)
                return false;

            key_code = first;
            return termio__emit_key(out_event, key_code, modifiers);

        default:
            return false;
    }

    out_event->type = TERMIO_EVENT_KEY;
    out_event->key.key = key;
    out_event->key.modifiers = modifiers;

    return true;
}

termio_error_t termio_event_poll(termio_event_t *out_event)
{
    int ch0 = 0;
    int ch1 = 0;
    int ch2 = 0;
    termio__csi_t sequence = {0};

    if(!out_event)
        return TERMIO_ERR_PARAM;

    *out_event = (termio_event_t){0};

    if(termio__quit_requested)
    {
        termio__quit_requested = 0;
        out_event->type = TERMIO_EVENT_QUIT;
        return TERMIO_ERR_OK;
    }

    if(termio__resize_requested)
    {
        termio__resize_requested = 0;

        termio_get_terminal_size(
                &out_event->resize.columns,
                &out_event->resize.rows);

        out_event->type = TERMIO_EVENT_RESIZE;
        return TERMIO_ERR_OK;
    }

    /* Do not wait when there is no initial input. */
    ch0 = termio__read_char(0);
    if(ch0 < 0)
        goto next_event;

    if(ch0 == 0x1B)
    {
        /* ESC also prefixes Alt keys and terminal escape sequences. */
        ch1 = termio__read_char(TERMIO__SEQUENCE_TIMEOUT_MS);

        if(ch1 < 0)
        {
            termio__emit_key(out_event, 27U, TERMIO_MOD_NONE);
            return TERMIO_ERR_OK;
        }

        if(ch1 == '[')
        {
            ch2 = termio__read_char(TERMIO__SEQUENCE_TIMEOUT_MS);

            if(ch2 < 0)
            {
                /* ESC followed by '[' without a sequence: Alt+ '['. */
                termio__decode_byte('[', TERMIO_MOD_ALT, out_event);
                return out_event->type == TERMIO_EVENT_KEY ?
                        TERMIO_ERR_OK : TERMIO_ERR_AGAIN;
            }

            if(ch2 == '<')
            {
                if(termio__read_mouse(out_event))
                    return TERMIO_ERR_OK;

                goto next_event;
            }

            if(termio__read_csi(ch2, &sequence) &&
               termio__decode_csi(&sequence, false, out_event))
                return TERMIO_ERR_OK;

            goto next_event;
        }

        if(ch1 == 'O')
        {
            ch2 = termio__read_char(TERMIO__SEQUENCE_TIMEOUT_MS);

            if(ch2 < 0)
            {
                /* ESC O without an SS3 sequence can be Alt+O. */
                termio__decode_byte('O', TERMIO_MOD_ALT, out_event);
                return TERMIO_ERR_OK;
            }

            if(termio__read_csi(ch2, &sequence) &&
               termio__decode_csi(&sequence, true, out_event))
                return TERMIO_ERR_OK;

            goto next_event;
        }

        /* Legacy Alt+key encoding: ESC followed by the key byte. */
        if(termio__decode_byte(ch1, TERMIO_MOD_ALT, out_event))
            return TERMIO_ERR_OK;

        goto next_event;
    }

    if(termio__decode_byte(ch0, TERMIO_MOD_NONE, out_event))
        return TERMIO_ERR_OK;

next_event:
    return TERMIO_ERR_AGAIN;
}

void termio__quit_handle(int signum)
{
    (void)signum;
    termio__quit_requested = 1;
}

void termio__resize_handle(int signum)
{
    (void)signum;
    termio__resize_requested = 1;
}