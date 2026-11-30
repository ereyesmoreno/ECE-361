/*
 * store.h: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * The store module keeps every record (reading, state, status word) of a
 * drying run in a binary search tree ordered by timestamp (key K1), behind
 * an opaque type store_t: create, insert, find, in-order walk, count,
 * height, destroy.
 *
 * Stub for HW2: no functions yet.
 */
/*
 * store.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Opaque binary search tree storing tick records (reading, state, status word)
 * ordered by timestamp.
 */

#ifndef STORE_H
#define STORE_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "sensor.h"
#include "fsm.h"

typedef struct {
    reading_t reading;
    state_t state;
    uint32_t status;
} record_t;

typedef struct store store_t; /* opaque */

typedef void (*store_visit_fn)(const record_t *rec, void *ctx);

/*
 * Takes: two records a and b.
 * Returns: < 0 if a's timestamp < b's, > 0 if a's > b's, 0 if equal.
 * Assumes: a and b are non-NULL.
 */
int record_compare(const record_t *a, const record_t *b);

/*
 * Takes: nothing.
 * Returns: pointer to a new empty store, or NULL on allocation failure.
 * Assumes: caller destroys returned store with store_destroy.
 */
store_t *store_create(void);

/*
 * Takes: s, pointer to store (may be NULL).
 * Returns: nothing.
 * Assumes: NULL is safe.
 */
void store_destroy(store_t *s);

/*
 * Takes: s, pointer to store, and record rec to insert.
 * Returns: 0 on success, -1 if s is NULL, rec is NULL, or malloc fails.
 * Assumes: timestamps are unique keys.
 */
int store_insert(store_t *s, const record_t *rec);

/*
 * Takes: s, pointer to store (may be NULL), and timestamp key ts.
 * Returns: pointer to matching record in s, or NULL if not found or s is NULL.
 * Assumes: returned pointer remains valid until store_destroy.
 */
const record_t *store_find(const store_t *s, time_t ts);

/*
 * Takes: s, pointer to store (may be NULL), callback fn, and user context ctx.
 * Returns: nothing.
 * Assumes: fn is non-NULL when s is non-empty.
 */
void store_inorder(const store_t *s, store_visit_fn fn, void *ctx);

/*
 * Takes: s, pointer to store (may be NULL).
 * Returns: number of stored records, or 0 if s is NULL.
 * Assumes: non-NULL s was created by store_create.
 */
size_t store_count(const store_t *s);

/*
 * Takes: s, pointer to store (may be NULL).
 * Returns: height of the tree (0 for empty or NULL).
 * Assumes: non-NULL s was created by store_create.
 */
size_t store_height(const store_t *s);

#endif /* STORE_H */