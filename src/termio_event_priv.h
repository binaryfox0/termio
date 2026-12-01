#ifndef TERMIO_EVENT_PRIV_H
#define TERMIO_EVENT_PRIV_H

#include <stddef.h>
#include <termio/termio_event.h>

struct termio__instance;

void termio__quit_handle(int signum);
void termio__resize_handle(int signum);
void termio__event_cleanup(struct termio__instance *instance);

#endif /* TERMIO_EVENT_PRIV_H */
