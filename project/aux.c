/*
 * aux.c: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * Ring-buffer FIFO queue implementation of aux_queue_t for pending
 * operator commands (capacity AUX_CAPACITY).
 * Commands arriving when full are dropped and counted.
 */

#include "aux.h"
#include <stdlib.h>

struct aux_queue
{
    event_t buf[AUX_CAPACITY];
    size_t head;
    size_t count;
    size_t dropped;
};

aux_queue_t *aux_create(void)
{
    aux_queue_t *q = calloc(1, sizeof *q);
    if (q == NULL)
    {
        return NULL;
    }
    return q;
}

void aux_destroy(aux_queue_t *q)
{
    free(q);
}

int aux_enqueue(aux_queue_t *q, event_t cmd)
{
    if (q == NULL)
    {
        return -1;
    }
    if (cmd != EV_LOAD && cmd != EV_UNLOAD_CMD)
    {
        return -1;
    }
    for (size_t i = 0; i < q->count; i++)
    {
        size_t idx = (q->head + i) % AUX_CAPACITY;
        if (q->buf[idx] == cmd)
        {
            return -1;
        }
    }
    if (q->count == AUX_CAPACITY)
    {
        q->dropped++;
        return -1;
    }
    size_t tail = (q->head + q->count) % AUX_CAPACITY;
    q->buf[tail] = cmd;
    q->count++;
    return 0;
}

int aux_dequeue(aux_queue_t *q, event_t *out)
{
    if (q == NULL || out == NULL || q->count == 0)
    {
        return -1;
    }
    *out = q->buf[q->head];
    q->head = (q->head + 1) % AUX_CAPACITY;
    q->count--;
    return 0;
}

int aux_peek(const aux_queue_t *q, event_t *out)
{
    if (q == NULL || out == NULL || q->count == 0)
    {
        return -1;
    }
    *out = q->buf[q->head];
    return 0;
}

size_t aux_count(const aux_queue_t *q)
{
    return (q == NULL) ? 0 : q->count;
}

size_t aux_dropped(const aux_queue_t *q)
{
    return (q == NULL) ? 0 : q->dropped;
}

bool aux_is_empty(const aux_queue_t *q)
{
    return (q == NULL) || (q->count == 0);
}

bool aux_is_full(const aux_queue_t *q)
{
    return (q != NULL) && (q->count == AUX_CAPACITY);
}
