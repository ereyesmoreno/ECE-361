/* 
* HW 9 - ht.h 
* Hash Table Header File
*/

#ifndef HT_H
#define HT_H

#include <stddef.h> 

typedef struct ht ht_t;     /* opaque */

/* 
* Takes: nbuckets, the # of has buckets to allocate.
* Returns: pointer to a new hash table, or NULL is nbuckets is 0 or if mem allocation 
* fails (nothing leaks).
* Assumes: caller destroys any returned table with ht_destroy().
*/
ht_t *ht_create(size_t nbuckets);

/*
 * Takes: t, pointer to a hash table (may be NULL).
 * Returns: nothing.
 * Assumes: if non-NULL, t was created by ht_create and is not used afterward.
 *          NULL is safe and does nothing.
 */
void ht_destroy(ht_t *t);

/* 
 * Takes: t, pointer to a hash table, and key to add/count.
 * Returns: -1 if it is NULL or node allocation fails (table unchanged)
 * Assumes: keys are never negative; non-NULL t hash nbuckets > 0.
 */
int ht_add(ht_t *t, int key);

/* 
 * Takes: t, pointer to a hash table (may be NULL), and key to look up.
 * Returns: the number of times the key appears in the table, or 0 if never added or NULL.
 * Assumes: keys are never negative; non-NULL t has nbuckets > 0.
 */
size_t ht_count(const ht_t *t, int key);

/* 
 * Takes: t, pointer to a hash table (may be NULL).
 * Returns: the number of different keys currently in t, or 0 if t is NULL.
 * Assumes: non-NULL was created by ht_create and has nbuckets > 0.
 */
size_t ht_size(const ht_t *t);

/* 
 * Takes: t, pointer to a hash table (may be NULL).
 * Returns: number of nodes in the longest bucket chain, or 0 if empty or NULL.
 * Assumes: non-NULL t was created by ht_create and has nbuckets > 0.
 */
size_t ht_longest_chain(const ht_t *t);

#endif /* HT_H */