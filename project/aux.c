/*
 * aux.c: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * Implementation of the aux module. See aux.h. Stub for HW2: no functions yet.
 */
/*
 * aux.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Ring-buffer implementation of the 4-slot FIFO command queue.
 */

#include "aux.h"
#include <stdlib.h>

#define AUX_CAP 4

struct aux_queue {
    event_t buf[AUX_CAP];
    size_t head;
    size_t count;
    size_t dropped;
};

aux_queue_t *aux_create(void) {
    aux_queue_t *q = calloc(1, sizeof *q);
    return q;
}

void aux_destroy(aux_queue_t *q) {
    free(q);
}

int aux_enqueue(aux_queue_t *q, event_t cmd) {
    if (q == NULL) {
        return -1;
    }
    if (q->count == AUX_CAP) {
        q->dropped++;
        return -1;
    }
    size_t tail = (q->head + q->count) % AUX_CAP;
    q->buf[tail] = cmd;
    q->count++;
    return 0;
}

int aux_dequeue(aux_queue_t *q, event_t *out) {
    if (q == NULL || out == NULL || q->count == 0) {
        return -1;
    }
    *out = q->buf[q->head];
    q->head = (q->head + 1) % AUX_CAP;
    q->count--;
    return 0;
}

int aux_peek(const aux_queue_t *q, event_t *out) {
    if (q == NULL || out == NULL || q->count == 0) {
        return -1;
    }
    *out = q->buf[q->head];
    return 0;
}

size_t aux_count(const aux_queue_t *q) {
    return (q == NULL) ? 0 : q->count;
}

size_t aux_dropped(const aux_queue_t *q) {
    return (q == NULL) ? 0 : q->dropped;
}

bool aux_is_empty(const aux_queue_t *q) {
    return (q == NULL) || (q->count == 0);
}

bool aux_is_full(const aux_queue_t *q) {
    return (q != NULL) && (q->count == AUX_CAP);
}
