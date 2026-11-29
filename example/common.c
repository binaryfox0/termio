#include "common.h"

bool common_handle_key(
        const termio_keyboard_event_t *event,
        bool *running)
{
    if(!event || !running)
        return false;

    if(event->key == TERMIO_KEY_ESCAPE ||
       (event->key == TERMIO_KEY_C &&
        (event->modifiers & TERMIO_MOD_CTRL)))
    {
        *running = false;
        return true;
    }

    return false;
}
