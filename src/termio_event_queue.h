#ifndef TERMIO_EVENT_QUEUE_H
#define TERMIO_EVENT_QUEUE_H

#include <stdbool.h>
#include <stddef.h>

#include <termio/termio_event.h>

typedef struct termio__event_queue_t
{
    termio_event_t *events;
    size_t capacity;
    size_t head;
    size_t count;
} termio__event_queue_t;

bool termio__event_queue_init(termio__event_queue_t *queue);
void termio__event_queue_destroy(termio__event_queue_t *queue);
bool termio__event_queue_push(
        termio__event_queue_t *queue,
        const termio_event_t *event);
bool termio__event_queue_pop(
        termio__event_queue_t *queue,
        termio_event_t *event);
void termio__event_queue_clear(termio__event_queue_t *queue);
size_t termio__event_queue_size(const termio__event_queue_t *queue);
bool termio__event_queue_empty(const termio__event_queue_t *queue);

#endif