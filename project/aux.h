/*
 * aux.h: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * The aux module is the dryer's command queue (S2): pending LOAD and
 * UNLOAD_CMD commands, first in, first out, at most 4. A fifth command while
 * 4 are waiting is dropped and counted. Opaque type.
 *
 * Stub for HW2: no functions yet.
 */
/*
 * aux.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Opaque FIFO queue for pending operator commands (capacity 4). Commands
 * arriving when full are dropped and counted.
 */

#ifndef AUX_H
#define AUX_H

#include <stdbool.h>
#include <stddef.h>
#include "fsm.h"

typedef struct aux_queue aux_queue_t; /* opaque */

/*
 * Takes: nothing.
 * Returns: pointer to a new empty command queue (capacity 4), or NULL on failure.
 * Assumes: caller destroys returned queue with aux_destroy.
 */
aux_queue_t *aux_create(void);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: nothing.
 * Assumes: NULL is safe.
 */
void aux_destroy(aux_queue_t *q);

/*
 * Takes: q, pointer to command queue, and command event cmd.
 * Returns: 0 if enqueued, -1 if q is NULL or full (drops and counts cmd if full).
 * Assumes: cmd is a valid command event.
 */
int aux_enqueue(aux_queue_t *q, event_t cmd);

/*
 * Takes: q, pointer to command queue, and output pointer out.
 * Returns: 0 on success, -1 if q is NULL, empty, or out is NULL.
 * Assumes: out points to writable memory.
 */
int aux_dequeue(aux_queue_t *q, event_t *out);

/*
 * Takes: q, pointer to command queue, and output pointer out.
 * Returns: 0 on success, -1 if q is NULL, empty, or out is NULL.
 * Assumes: out points to writable memory.
 */
int aux_peek(const aux_queue_t *q, event_t *out);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: number of queued commands, or 0 if q is NULL.
 * Assumes: non-NULL q was created by aux_create.
 */
size_t aux_count(const aux_queue_t *q);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: number of dropped commands due to queue full, or 0 if q is NULL.
 * Assumes: non-NULL q was created by aux_create.
 */
size_t aux_dropped(const aux_queue_t *q);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: true if q is NULL or empty, false otherwise.
 * Assumes: non-NULL q was created by aux_create.
 */
bool aux_is_empty(const aux_queue_t *q);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: true if q is full (4 items), false otherwise.
 * Assumes: non-NULL q was created by aux_create.
 */
bool aux_is_full(const aux_queue_t *q);

#endif /* AUX_H */
