#include "termio_event_queue.h"

#include <stdint.h>
#include <string.h>

#include "termio_alloc_priv.h"

#define TERMIO__EVENT_QUEUE_INITIAL_CAPACITY 16

/* ========================================================================= */
/* MARK: Queue management                                                    */
/* ========================================================================= */

static bool termio__event_queue_reserve(
        termio__event_queue_t *queue,
        const size_t capacity)
{
    size_t new_capacity = 0;
    size_t index = 0;
    termio_event_t *events = NULL;

    if(capacity <= queue->capacity)
        return true;

    new_capacity = queue->capacity ?
            queue->capacity : TERMIO__EVENT_QUEUE_INITIAL_CAPACITY;

    while(new_capacity < capacity)
    {
        if(new_capacity > SIZE_MAX / 2)
        {
            new_capacity = capacity;
            break;
        }

        new_capacity *= 2;
    }

    if(new_capacity > SIZE_MAX / sizeof(*events))
        return false;

    events = termio__malloc(new_capacity * sizeof(*events));
    if(!events)
        return false;

    /* Preserve FIFO ordering when growing the circular buffer. */
    index = queue->head;
    for(size_t i = 0; i < queue->count; i++)
    {
        events[i] = queue->events[index];
        if(++index == queue->capacity)
            index = 0;
    }

    termio__free(queue->events);
    queue->events = events;
    queue->capacity = new_capacity;
    queue->head = 0;

    return true;
}

bool termio__event_queue_init(termio__event_queue_t *queue)
{
    if(!queue)
        return false;

    memset(queue, 0, sizeof(*queue));
    return true;
}

void termio__event_queue_destroy(termio__event_queue_t *queue)
{
    if(!queue)
        return;

    termio__free(queue->events);
    memset(queue, 0, sizeof(*queue));
}

/* ========================================================================= */
/* MARK: Queue operations                                                    */
/* ========================================================================= */

bool termio__event_queue_push(
        termio__event_queue_t *queue,
        const termio_event_t *event)
{
    size_t tail = 0;

    if(!queue || !event || queue->count == SIZE_MAX)
        return false;
    if(!termio__event_queue_reserve(queue, queue->count + 1))
        return false;

    tail = queue->count >= queue->capacity - queue->head ?
            queue->count - (queue->capacity - queue->head) :
            queue->head + queue->count;

    queue->events[tail] = *event;
    queue->count++;

    return true;
}

bool termio__event_queue_pop(
        termio__event_queue_t *queue,
        termio_event_t *event)
{
    if(!queue || !event || !queue->count)
        return false;

    *event = queue->events[queue->head];

    if(++queue->head == queue->capacity)
        queue->head = 0;

    if(--queue->count == 0)
        queue->head = 0;

    return true;
}

void termio__event_queue_clear(termio__event_queue_t *queue)
{
    if(!queue)
        return;

    queue->head = 0;
    queue->count = 0;
}

/* ========================================================================= */
/* MARK: Queue information                                                   */
/* ========================================================================= */

size_t termio__event_queue_size(const termio__event_queue_t *queue)
{
    return queue ? queue->count : 0;
}

bool termio__event_queue_empty(const termio__event_queue_t *queue)
{
    return !queue || queue->count == 0;
}