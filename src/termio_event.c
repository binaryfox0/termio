#include <termio/termio_event.h>

#include <stdbool.h>
#include <ctype.h>
#include <limits.h>
#include <signal.h>
#include <unistd.h>

#include <termio/termio_terminal.h>
#include "termio_init_priv.h"
#include "termio_event_priv.h"

#define TERMIO__MOUSE_SHIFT  0x04U
#define TERMIO__MOUSE_ALT    0x08U
#define TERMIO__MOUSE_CTRL   0x10U
#define TERMIO__MOUSE_MOTION 0x20U

static volatile sig_atomic_t termio__quit_requested = 0;
static volatile sig_atomic_t termio__resize_requested = 0;

static int termio__read_char(void)
{
    ssize_t bytes_read = 0;
    unsigned char ch = 0;

    bytes_read = read(STDIN_FILENO, &ch, 1);
    return bytes_read == 1 ? (int)ch : -1;
}

/* Read a decimal value terminated by a delimiter. A null delimiter accepts M or m. */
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

/* Parse an SGR mouse-motion sequence: ESC [ < Cb ; Cx ; Cy M */
static bool termio__read_motion(termio_event_t *out_event)
{
    unsigned int code = 0;
    unsigned int column = 0;
    unsigned int row = 0;
    char terminator = '\0';

    if(!termio__read_mouse_value(&code, ';', NULL) ||
       !termio__read_mouse_value(&column, ';', NULL) ||
       !termio__read_mouse_value(&row, '\0', &terminator))
        return false;

    /* Only report motion events, not button presses or releases. */
    if(!(code & TERMIO__MOUSE_MOTION) || terminator != 'M')
        return false;

    out_event->type = TERMIO_EVENT_MOUSE_MOTION;

    /* SGR mouse coordinates are 1-based; termio uses 0-based coordinates. */
    out_event->motion.x = (float)(column > 0U ? column - 1U : 0U);
    out_event->motion.y = (float)(row > 0U ? row - 1U : 0U);

    if(code & TERMIO__MOUSE_SHIFT)
        out_event->motion.modifiers |= TERMIO_MOD_SHIFT;

    if(code & TERMIO__MOUSE_ALT)
        out_event->motion.modifiers |= TERMIO_MOD_ALT;

    if(code & TERMIO__MOUSE_CTRL)
        out_event->motion.modifiers |= TERMIO_MOD_CTRL;

    return true;
}

termio_error_t termio_event_poll(termio_event_t *out_event)
{
    int ch0 = 0;
    int ch1 = 0;
    int ch2 = 0;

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
        termio_get_terminal_size(&out_event->resize.columns, &out_event->resize.rows);
        termio__resize_requested = false;
    }

    ch0 = termio__read_char();
    if(ch0 < 0)
        goto next_event;

    out_event->key.key = TERMIO_KEY_UNKNOWN;
    out_event->key.modifiers = TERMIO_MOD_NONE;

    /* ESC is also the byte produced by Ctrl+[. */
    if(ch0 == 0x1B)
    {
        ch1 = termio__read_char();

        if(ch1 == '[')
        {
            ch2 = termio__read_char();

            if(ch2 == '<')
            {
                if(termio__read_motion(out_event))
                    return TERMIO_ERR_OK;

                goto next_event;
            }

            switch(ch2)
            {
                case 'A': out_event->key.key = TERMIO_KEY_UP; break;
                case 'B': out_event->key.key = TERMIO_KEY_DOWN; break;
                case 'C': out_event->key.key = TERMIO_KEY_RIGHT; break;
                case 'D': out_event->key.key = TERMIO_KEY_LEFT; break;
                default: goto next_event;
            }
        }
        else
            out_event->key.key = TERMIO_KEY_ESCAPE;
    }
    else if(ch0 >= 0x01 && ch0 <= 0x1A)
    {
        /* Ctrl+A through Ctrl+Z. */
        out_event->key.key = (termio_key_t)(ch0 | 0x40);
        out_event->key.modifiers = TERMIO_MOD_CTRL;
    }
    else
        out_event->key.key = (termio_key_t)toupper((unsigned char)ch0);

    out_event->type = TERMIO_EVENT_KEY;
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