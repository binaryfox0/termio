#include <termio/termio_event.h>

#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>

#include "termio_init_priv.h"
#include "termio_event_priv.h"

static volatile bool termio__quit_requested = false;

static char termio__read_char(void)
{
    ssize_t bytes_read = 0;
    char ch = 0;
    bytes_read = read(STDIN_FILENO, &ch, 1);
    return bytes_read == 1 ? ch : (char)-1;
}

termio_error_t termio_event_poll(
        termio_event_t *out_event)
{
    char ch0 = 0;
    if(!out_event)
        return TERMIO_ERR_PARAM;

    *out_event = (termio_event_t){0};

    if(termio__quit_requested)
    {
        out_event->type = TERMIO_EVENT_QUIT;
        termio__quit_requested = false;
        return TERMIO_ERR_OK;
    }

    ch0 = termio__read_char();
    if(ch0 != (char)-1)
    {
        if(ch0 == 0x1B)
        {
            char ch1 = termio__read_char();
            if(ch1 == '[')
            {
                char ch2 = termio__read_char();
                switch(ch2)
                {
                    case 'A': out_event->key.key = TERMIO_KEY_UP; break;
                    case 'B': out_event->key.key = TERMIO_KEY_DOWN; break;
                    case 'C': out_event->key.key = TERMIO_KEY_RIGHT; break;
                    case 'D': out_event->key.key = TERMIO_KEY_LEFT; break;
                    default: goto next_event;
                }
            } else
                out_event->key.key = TERMIO_KEY_ESCAPE;
        } else 
            out_event->key.key = toupper(ch0);
        out_event->type = TERMIO_EVENT_KEY;
        return TERMIO_ERR_OK;
    }

next_event:
    return TERMIO_ERR_AGAIN;
}

void termio__quit_handle(int signum)
{
    (void)signum;
    termio__quit_requested = true;
}