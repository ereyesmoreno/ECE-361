/* 
* HW 9 - ht.c
* Hash Table Implementation File
*/

#include "ht.h"
#include <stdlib.h>

struct node {
    int key;
    size_t count;
    struct node *next;
};

struct ht {
    size_t nbuckets;
    size_t size;
    struct node **buckets;
};

/* ht_create: allocates the hash table struct on the heap,
 * then allocates an array of nbuckets buckets pointers */ 
ht_t *ht_create(size_t nbuckets) {
    if (nbuckets == 0) {
        return NULL;
    }
    /* allocate the table struct */
    ht_t *t = malloc(sizeof *t);
    if (t == NULL) {
        return NULL;
    }
    /* allocate array of nbuckets buckets */
    t->buckets = calloc(nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    /* initialize the hash table */
    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

/* ht_destroy: frees all memory allocated for the hash table */
void ht_destroy(ht_t *t) {
    if (t == NULL) {
        return;
    }
    /* free every node in each bucket chain */
    for (size_t i = 0; i < t->nbuckets; i++) {
        struct node *current = t->buckets[i];
        while (current != NULL) {
            struct node *next = current->next;
            free(current);
            current = next;
        }
    }
    /* free the bucket array and the table */
    free(t->buckets);
    free(t);
}

/* ht_add: increments count for an existing key, or inserts a new node
 * with count 1 at the front of its bucket chain */
int ht_add(ht_t *t, int key) {
    if (t == NULL) {
        return -1;
    }

    /* walk the chain for key's bucket */
    size_t idx = (size_t)key % t->nbuckets;
    for (struct node *cur = t->buckets[idx]; cur != NULL; cur = cur->next) {
        if (cur->key == key) {
            cur->count++;
            return 0;
        }
    }

    /* allocate a new node for a new key */
    struct node *n = malloc(sizeof *n);
    if (n == NULL) {
        return -1;
    }

    /* prepend the new node and update distinct-key count */
    n->key = key;
    n->count = 1;
    n->next = t->buckets[idx];
    t->buckets[idx] = n;
    t->size++;
    return 0;
}

/* ht_count: returns how many times key was added, or 0 if absent
 * or if t is NULL */
size_t ht_count(const ht_t *t, int key) {
    if (t == NULL) {
        return 0;
    }

    /* search only the bucket chain for key */
    size_t idx = (size_t)key % t->nbuckets;
    for (const struct node *cur = t->buckets[idx]; cur != NULL; cur = cur->next) {
        if (cur->key == key) {
            return cur->count;
        }
    }

    return 0;
}

/* ht_size: returns the number of distinct keys in the table,
 * or 0 if t is NULL */
size_t ht_size(const ht_t *t) {
    if (t == NULL) {
        return 0;
    }

    return t->size;
}

/* ht_longest_chain: returns the maximum chain length across all buckets,
 * or 0 if empty or if t is NULL */
size_t ht_longest_chain(const ht_t *t) {
    if (t == NULL) {
        return 0;
    }

    /* find the largest node count among all buckets */
    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t len = 0;
        for (const struct node *cur = t->buckets[i]; cur != NULL; cur = cur->next) {
            len++;
        }
        if (len > longest) {
            longest = len;
        }
    }

    return longest;
}