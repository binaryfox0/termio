#include "termio_event_queue.h"

#include <stdint.h>
#include <string.h>

#include "termio_alloc_priv.h"

#define TERMIO__EVENT_QUEUE_INITIAL_CAPACITY 16

static termio_error_t termio__event_queue_reserve(
        termio__event_queue_t *queue,
        const size_t capacity)
{
    size_t new_capacity = 0;
    size_t index = 0;
    termio_event_t *events = NULL;

    if(capacity <= queue->capacity)
        return TERMIO_ERR_OK;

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
        return TERMIO_ERR_AGAIN;

    events = termio__malloc(new_capacity * sizeof(*events));
    if(!events)
        return TERMIO_ERR_NO_MEM;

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
    return TERMIO_ERR_OK;
}

termio_error_t termio__event_queue_create(
        termio__event_queue_t *out_queue)
{
    if(!out_queue)
        return TERMIO_ERR_PARAM;

    *out_queue = (termio__event_queue_t){0};
    return TERMIO_ERR_OK;
}

termio_error_t termio__event_queue_push(
        termio__event_queue_t *queue,
        const termio_event_t *event)
{
    termio_error_t err = TERMIO_ERR_OK;
    size_t tail = 0;
    if(!queue || !event || queue->count == SIZE_MAX)
        return TERMIO_ERR_PARAM;

    err = termio__event_queue_reserve(queue, queue->count + 1);
    if(err != TERMIO_ERR_OK)
        return err;

    tail = queue->count >= queue->capacity - queue->head ?
            queue->count - (queue->capacity - queue->head) :
            queue->head + queue->count;

    queue->events[tail] = *event;
    queue->count++;
    return TERMIO_ERR_OK;
}

termio_error_t termio__event_queue_pop(
        termio__event_queue_t *queue,
        termio_event_t *out_event)
{
    if(!queue || !out_event || !queue->count)
        return TERMIO_ERR_PARAM;

    if(queue->count == 0)
        return TERMIO_ERR_AGAIN;

    *out_event = queue->events[queue->head];
    if(++queue->head == queue->capacity)
        queue->head = 0;

    if(--queue->count == 0)
        queue->head = 0;

    return TERMIO_ERR_OK;
}

void termio__event_queue_destroy(
        termio__event_queue_t *queue)
{
    if(!queue)
        return;

    termio__free(queue->events);
    *queue = (termio__event_queue_t){0};
}
