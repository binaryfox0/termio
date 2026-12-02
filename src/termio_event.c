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
#include "termio_terminal_priv.h"

#define TERMIO__MOUSE_SHIFT   0x04U
#define TERMIO__MOUSE_ALT     0x08U
#define TERMIO__MOUSE_CTRL    0x10U
#define TERMIO__MOUSE_MOTION  0x20U
#define TERMIO__MOUSE_EXTRA   0xC0U

#define TERMIO__CSI_MAX_PARAMS  8U
#define TERMIO__CSI_MAX_LENGTH  64U

typedef struct termio__csi
{
    unsigned int params[TERMIO__CSI_MAX_PARAMS];
    unsigned int count;
    unsigned int event_type;
    char final;
} termio__csi_t;

static volatile sig_atomic_t termio__quit_requested = 0;
static volatile sig_atomic_t termio__resize_requested = 0;
static unsigned int termio__mouse_buttons = 0;

/* Non-blocking input. */
static int termio__read_char(void)
{
    struct pollfd descriptor = {
        .fd = STDIN_FILENO,
        .events = POLLIN
    };
    int result = 0;
    ssize_t bytes_read = 0;
    unsigned char ch = 0;

    do
    {
        result = poll(&descriptor, (nfds_t)1, 0);
    }
    while(result < 0 && errno == EINTR);

    if(result <= 0 || !(descriptor.revents & POLLIN))
        return -1;

    do
    {
        bytes_read = read(STDIN_FILENO, &ch, 1);
    }
    while(bytes_read < 0 && errno == EINTR);

    return bytes_read == 1 ? (int)ch : -1;
}

/* Read a bounded decimal value terminated by a delimiter. */
static bool termio__read_value(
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
        ch = termio__read_char();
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

/* Parse CSI parameters and the Kitty event-type subparameter. */
static bool termio__read_csi(int first, termio__csi_t *out)
{
    int ch = first;
    unsigned int index = 0;
    unsigned int length = 0;
    unsigned int digit = 0;
    bool subparameter = false;
    bool parse_event = false;
    bool event_seen = false;
    bool valid = true;

    *out = (termio__csi_t){.event_type = 1U};

    for(;;)
    {
        if(ch >= 0x40 && ch <= 0x7E)
        {
            out->final = (char)ch;
            return valid;
        }

        if(ch >= '0' && ch <= '9')
        {
            if(index >= TERMIO__CSI_MAX_PARAMS)
                valid = false;
            else
            {
                out->count = index + 1U;
                digit = (unsigned int)(ch - '0');

                if(!subparameter)
                {
                    if(out->params[index] > (UINT_MAX - digit) / 10U)
                        valid = false;
                    else
                        out->params[index] =
                                out->params[index] * 10U + digit;
                }
                else if(parse_event)
                {
                    if(out->event_type > (UINT_MAX - digit) / 10U)
                        valid = false;
                    else
                        out->event_type =
                                out->event_type * 10U + digit;
                }
            }
        }
        else if(ch == ';')
        {
            ++index;
            subparameter = false;
            parse_event = false;

            if(index < TERMIO__CSI_MAX_PARAMS)
                out->count = index + 1U;
            else
                valid = false;
        }
        else if(ch == ':')
        {
            subparameter = true;
            parse_event = index == 1U && !event_seen;

            if(parse_event)
            {
                event_seen = true;
                out->event_type = 0U;
            }
        }
        else
            valid = false;

        if(++length >= TERMIO__CSI_MAX_LENGTH)
            return false;

        ch = termio__read_char();
        if(ch < 0)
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
        default: return TERMIO_MOUSE_BUTTON_NONE;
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

/* Parse SGR mouse: CSI < Cb ; Cx ; Cy M/m */
static bool termio__read_mouse(termio_event_t *out_event)
{
    unsigned int code = 0;
    unsigned int column = 0;
    unsigned int row = 0;
    unsigned int button_index = 0;
    unsigned int button_mask = 0;
    uint32_t logical_x = 0;
    uint32_t logical_y = 0;
    termio_mouse_button_t button = TERMIO_MOUSE_BUTTON_NONE;
    termio_mod_t modifiers = TERMIO_MOD_NONE;
    char terminator = '\0';

    if(!termio__read_value(&code, ';', NULL) ||
       !termio__read_value(&column, ';', NULL) ||
       !termio__read_value(&row, '\0', &terminator) ||
       (code & TERMIO__MOUSE_EXTRA))
        return false;

    button = termio__mouse_button(code);
    modifiers = termio__mouse_modifiers(code);

    if(termio__terminal_to_logical_pixel(
               column ? column - 1U : 0U,
               row ? row - 1U : 0U,
               &logical_x,
               &logical_y) != TERMIO_ERR_OK)
        return false;

    if(code & TERMIO__MOUSE_MOTION)
    {
        if(terminator != 'M')
            return false;

        out_event->type = TERMIO_EVENT_MOUSE_MOTION;
        out_event->motion.x = (float)logical_x;
        out_event->motion.y = (float)logical_y;
        out_event->motion.button = button;
        out_event->motion.modifiers = modifiers;
        return true;
    }

    if(terminator == 'm')
    {
        /* SGR release reports may use button code 3 instead of the released button. */
        if(button == TERMIO_MOUSE_BUTTON_NONE)
        {
            for(button_index = TERMIO_MOUSE_BUTTON_LEFT;
                    button_index < TERMIO_MOUSE_BUTTON_COUNT;
                    button_index++)
            {
                button_mask = 1U << button_index;
                if(termio__mouse_buttons & button_mask)
                {
                    button = (termio_mouse_button_t)button_index;
                    break;
                }
            }
        }

          if(button >= TERMIO_MOUSE_BUTTON_LEFT &&
              button < TERMIO_MOUSE_BUTTON_COUNT)
            termio__mouse_buttons &= ~(1U << (unsigned int)button);

        out_event->button.action = TERMIO_ACTION_RELEASE;
    }
        else if(terminator == 'M' &&
            button >= TERMIO_MOUSE_BUTTON_LEFT &&
            button < TERMIO_MOUSE_BUTTON_COUNT)
    {
        termio__mouse_buttons |= 1U << (unsigned int)button;
        out_event->button.action = TERMIO_ACTION_PRESS;
    }
    else
        return false;

    out_event->type = TERMIO_EVENT_MOUSE_BUTTON;
    out_event->button.button = button;
    out_event->button.modifiers = modifiers;
    out_event->button.x = (float)logical_x;
    out_event->button.y = (float)logical_y;
    return true;
}

static bool termio__decode_modifiers(
        unsigned int value,
        termio_mod_t *out)
{
    unsigned int mask = 0;

    if(!value)
        return false;

    mask = value - 1U;
    *out = TERMIO_MOD_NONE;

    if(mask & 0x01U)
        *out = (termio_mod_t)(*out | TERMIO_MOD_SHIFT);
    if(mask & 0x02U)
        *out = (termio_mod_t)(*out | TERMIO_MOD_ALT);
    if(mask & 0x04U)
        *out = (termio_mod_t)(*out | TERMIO_MOD_CTRL);
    if(mask & 0x08U)
        *out = (termio_mod_t)(*out | TERMIO_MOD_SUPER);

    return true;
}

/* Convert Kitty Unicode key codes and legacy ASCII into termio keys. */
static bool termio__key_from_code(
        unsigned int code,
        termio_mod_t *modifiers,
        termio_key_t *out_key)
{
    bool shifted = false;

    switch(code)
    {
        case 27:  *out_key = TERMIO_KEY_ESCAPE; return true;
        case 13:  *out_key = TERMIO_KEY_ENTER; return true;
        case 9:   *out_key = TERMIO_KEY_TAB; return true;
        case 127: *out_key = TERMIO_KEY_BACKSPACE; return true;
        default: break;
    }

    switch(code)
    {
        case '!': code = '1'; shifted = true; break;
        case '@': code = '2'; shifted = true; break;
        case '#': code = '3'; shifted = true; break;
        case '$': code = '4'; shifted = true; break;
        case '%': code = '5'; shifted = true; break;
        case '^': code = '6'; shifted = true; break;
        case '&': code = '7'; shifted = true; break;
        case '*': code = '8'; shifted = true; break;
        case '(': code = '9'; shifted = true; break;
        case ')': code = '0'; shifted = true; break;
        case '_': code = '-'; shifted = true; break;
        case '+': code = '='; shifted = true; break;
        case '{': code = '['; shifted = true; break;
        case '}': code = ']'; shifted = true; break;
        case '|': code = '\\'; shifted = true; break;
        case ':': code = ';'; shifted = true; break;
        case '"': code = '\''; shifted = true; break;
        case '<': code = ','; shifted = true; break;
        case '>': code = '.'; shifted = true; break;
        case '?': code = '/'; shifted = true; break;
        case '~': code = '`'; shifted = true; break;

        default:
            if(code >= 'A' && code <= 'Z')
                shifted = true;
            else if(code >= 'a' && code <= 'z')
                code -= (unsigned int)('a' - 'A');
            break;
    }

    if(shifted)
        *modifiers = (termio_mod_t)(*modifiers | TERMIO_MOD_SHIFT);

    if(code < 0x20U || code > 0x7EU)
    {
        *out_key = TERMIO_KEY_UNKNOWN;
        return false;
    }

    *out_key = (termio_key_t)code;
    return true;
}

static bool termio__emit_key(
        termio_event_t *out_event,
        unsigned int code,
        termio_mod_t modifiers)
{
    termio_key_t key = TERMIO_KEY_UNKNOWN;

    if(!termio__key_from_code(code, &modifiers, &key))
        return false;

    out_event->type = TERMIO_EVENT_KEY;
    out_event->key.key = key;
    out_event->key.modifiers = modifiers;
    return true;
}

/* Decode raw bytes, including legacy Ctrl combinations. */
static bool termio__decode_byte(
        int ch,
        termio_mod_t modifiers,
        termio_event_t *out_event)
{
    unsigned int code = 0;

    /* These must precede the generic Ctrl+A..Z mapping. */
    if(ch == 9)
        code = 9;
    else if(ch == 13)
        code = 13;
    else if(ch == 8 || ch == 127)
        code = 127;
    else if(ch == 27)
        code = 27;
    else if(ch == 0)
    {
        code = ' ';
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_CTRL);
    }
    else if(ch >= 1 && ch <= 26)
    {
        code = (unsigned int)ch + (unsigned int)'a' - 1U;
        modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_CTRL);
    }
    else if(ch >= 28 && ch <= 31)
    {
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
        case 7:  return TERMIO_KEY_HOME;
        case 2:  return TERMIO_KEY_INSERT;
        case 3:  return TERMIO_KEY_DELETE;
        case 4:
        case 8:  return TERMIO_KEY_END;
        case 5:  return TERMIO_KEY_PAGE_UP;
        case 6:  return TERMIO_KEY_PAGE_DOWN;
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

static bool termio__decode_csi(
        const termio__csi_t *sequence,
        bool ss3,
        termio_event_t *out_event)
{
    unsigned int first = sequence->count ? sequence->params[0] : 1U;
    termio_key_t key = TERMIO_KEY_UNKNOWN;
    termio_mod_t modifiers = TERMIO_MOD_NONE;

    /* The current event API represents presses, not releases. */
    if(sequence->event_type != 1U && sequence->event_type != 2U)
        return false;

    if(sequence->count > 1U &&
       !termio__decode_modifiers(sequence->params[1], &modifiers))
        return false;

    switch(sequence->final)
    {
        case 'A': key = TERMIO_KEY_UP; break;
        case 'B': key = TERMIO_KEY_DOWN; break;
        case 'C': key = TERMIO_KEY_RIGHT; break;
        case 'D': key = TERMIO_KEY_LEFT; break;
        case 'H': key = TERMIO_KEY_HOME; break;
        case 'F': key = TERMIO_KEY_END; break;

        case 'P':
            if(!ss3 && sequence->count < 2U)
                return false;
            key = TERMIO_KEY_F1;
            break;

        case 'Q':
            if(!ss3 && sequence->count < 2U)
                return false;
            key = TERMIO_KEY_F2;
            break;

        case 'R':
            /* CSI R is also a cursor-position report. */
            if(!ss3)
                return false;
            key = TERMIO_KEY_F3;
            break;

        case 'S':
            if(!ss3 && sequence->count < 2U)
                return false;
            key = TERMIO_KEY_F4;
            break;

        case 'Z':
            key = TERMIO_KEY_TAB;
            modifiers = (termio_mod_t)(modifiers | TERMIO_MOD_SHIFT);
            break;

        case '~':
            /* xterm modifyOtherKeys compatibility. */
            if(first == 27U && sequence->count >= 3U)
                return termio__emit_key(
                        out_event, sequence->params[2], modifiers);

            key = termio__tilde_key(first);
            if(key == TERMIO_KEY_UNKNOWN)
                return false;
            break;

        case 'u':
            if(!sequence->count || !first)
                return false;

            return termio__emit_key(out_event, first, modifiers);

        default:
            return false;
    }

    if(first != 1U && sequence->final != 'Z' && sequence->final != '~')
        return false;

    out_event->type = TERMIO_EVENT_KEY;
    out_event->key.key = key;
    out_event->key.modifiers = modifiers;
    return true;
}

termio_error_t termio_event_poll(termio_event_t *out_event)
{
    termio__instance_t *instance = NULL;
    int ch0 = 0;
    int ch1 = 0;
    int ch2 = 0;
    termio__csi_t sequence = {0};

    if(!out_event)
        return TERMIO_ERR_PARAM;

    instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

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

    if(termio__event_queue_pop(&instance->event_queue, out_event) == TERMIO_ERR_OK)
        return TERMIO_ERR_OK;

    ch0 = termio__read_char();
    if(ch0 < 0)
        return TERMIO_ERR_AGAIN;

    if(ch0 == 0x1B)
    {
        ch1 = termio__read_char();

        if(ch1 < 0)
        {
            termio__emit_key(out_event, 27U, TERMIO_MOD_NONE);
            return TERMIO_ERR_OK;
        }

        if(ch1 == '[')
        {
            ch2 = termio__read_char();
            if(ch2 < 0)
                return TERMIO_ERR_AGAIN;

            if(ch2 == '<')
            {
                if(termio__read_mouse(out_event))
                    return TERMIO_ERR_OK;

                return TERMIO_ERR_AGAIN;
            }

            if(termio__read_csi(ch2, &sequence) &&
               termio__decode_csi(&sequence, false, out_event))
                return TERMIO_ERR_OK;

            return TERMIO_ERR_AGAIN;
        }

        if(ch1 == 'O')
        {
            ch2 = termio__read_char();
            if(ch2 < 0)
                return TERMIO_ERR_AGAIN;

            if(termio__read_csi(ch2, &sequence) &&
               termio__decode_csi(&sequence, true, out_event))
                return TERMIO_ERR_OK;

            return TERMIO_ERR_AGAIN;
        }

        if(termio__decode_byte(ch1, TERMIO_MOD_ALT, out_event))
            return TERMIO_ERR_OK;

        return TERMIO_ERR_AGAIN;
    }

    if(termio__decode_byte(ch0, TERMIO_MOD_NONE, out_event))
        return TERMIO_ERR_OK;

    return TERMIO_ERR_AGAIN;
}

termio_error_t termio_push_event(
        const termio_event_t *event)
{
    termio__instance_t *instance = NULL;
    if(!event)
        return TERMIO_ERR_PARAM;

    instance = termio__get_instance();
    if(!instance)
        return TERMIO_ERR_UNINITIALIZED;

    return termio__event_queue_push(&instance->event_queue, event);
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

void termio__event_cleanup(termio__instance_t *instance)
{
    termio__quit_requested = 0;
    termio__resize_requested = 0;
    termio__mouse_buttons = 0;

    if(instance)
        termio__event_queue_destroy(&instance->event_queue);
}
