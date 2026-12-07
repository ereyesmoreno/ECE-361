/*
 * aux.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Opaque FIFO queue for pending operator commands (capacity AUX_CAPACITY).
 * Commands arriving when full are dropped and counted.
 */

#ifndef AUX_H
#define AUX_H

#include <stdbool.h>
#include <stddef.h>
#include "fsm.h"

#define AUX_CAPACITY 4 /* max number of commands that can wait at once */

typedef struct aux_queue aux_queue_t; /* opaque */

/*
 * Takes: nothing.
 * Returns: pointer to a new empty command queue (capacity AUX_CAPACITY), or
 *          NULL on failure.
 * Assumes: caller destroys returned queue with aux_destroy.
 */
aux_queue_t *aux_create(void);

/*
 * Takes: q, pointer to command queue (may be NULL).
 * Returns: nothing.
 * Assumes: if non-NULL, q was created by aux_create and is not used after.
 */
void aux_destroy(aux_queue_t *q);

/*
 * Takes: q, pointer to command queue, and command event cmd.
 * Returns: 0 if enqueued; -1 if q is NULL, cmd is not EV_LOAD or
 *          EV_UNLOAD_CMD, or cmd is already waiting in q (none counted as
 *          dropped); -1 if the queue is full, and then cmd is dropped and
 *          counted.
 * Assumes: non-NULL q was created by aux_create.
 */
int aux_enqueue(aux_queue_t *q, event_t cmd);

/*
 * Takes: q, pointer to command queue, and output pointer out.
 * Returns: 0 on success; -1 if q is NULL, empty, or out is NULL; on failure,
 *          *out is unchanged.
 * Assumes: out points to writable memory; non-NULL q was created by
 *          aux_create.
 */
int aux_dequeue(aux_queue_t *q, event_t *out);

/*
 * Takes: q, pointer to command queue, and output pointer out.
 * Returns: 0 on success; -1 if q is NULL, empty, or out is NULL; does not
 *          remove the command from the queue, and on failure *out is
 *          unchanged.
 * Assumes: out points to writable memory; non-NULL q was created by
 *          aux_create.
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
 * Returns: true if q is full (AUX_CAPACITY items), false if q is NULL or not
 *          full.
 * Assumes: non-NULL q was created by aux_create.
 */
bool aux_is_full(const aux_queue_t *q);

#endif /* AUX_H */