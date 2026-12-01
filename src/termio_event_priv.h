#ifndef TERMIO_EVENT_PRIV_H
#define TERMIO_EVENT_PRIV_H

#include <stddef.h>
#include <termio/termio_event.h>

void termio__quit_handle(int signum);
void termio__resize_handle(int signum);
void termio__event_reset(void);
void termio__event_cleanup(void);

#endif /* TERMIO_EVENT_PRIV_H */
