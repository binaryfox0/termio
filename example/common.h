#ifndef EXAMPLE_COMMON_H
#define EXAMPLE_COMMON_H

#include <stdbool.h>
#include <termio/termio_event.h>

bool common_handle_key(
        const termio_keyboard_event_t *event,
        bool *running);

#endif /* EXAMPLE_COMMON_H */
