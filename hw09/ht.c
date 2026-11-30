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