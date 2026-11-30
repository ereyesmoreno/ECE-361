/*
 * store.c: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * Implementation of the store module. See store.h. Stub for HW2: no functions yet.
 */
/*
 * store.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Binary search tree implementation of store_t keyed by record timestamp.
 */

#include "store.h"
#include <stdlib.h>

struct tree_node {
    record_t rec;
    struct tree_node *left;
    struct tree_node *right;
};

struct store {
    struct tree_node *root;
    size_t count;
};

int record_compare(const record_t *a, const record_t *b) {
    if (a->reading.timestamp < b->reading.timestamp) {
        return -1;
    }
    if (a->reading.timestamp > b->reading.timestamp) {
        return 1;
    }
    return 0;
}

store_t *store_create(void) {
    return calloc(1, sizeof(store_t));
}

static void destroy_nodes(struct tree_node *n) {
    if (n == NULL) {
        return;
    }
    destroy_nodes(n->left);
    destroy_nodes(n->right);
    free(n);
}

void store_destroy(store_t *s) {
    if (s == NULL) {
        return;
    }
    destroy_nodes(s->root);
    free(s);
}

int store_insert(store_t *s, const record_t *rec) {
    if (s == NULL || rec == NULL) {
        return -1;
    }

    struct tree_node **cur = &s->root;
    while (*cur != NULL) {
        int cmp = record_compare(rec, &(*cur)->rec);
        if (cmp < 0) {
            cur = &(*cur)->left;
        } else if (cmp > 0) {
            cur = &(*cur)->right;
        } else {
            (*cur)->rec = *rec;
            return 0;
        }
    }

    struct tree_node *n = malloc(sizeof *n);
    if (n == NULL) {
        return -1;
    }
    n->rec = *rec;
    n->left = NULL;
    n->right = NULL;
    *cur = n;
    s->count++;
    return 0;
}

const record_t *store_find(const store_t *s, time_t ts) {
    if (s == NULL) {
        return NULL;
    }
    record_t target = { .reading = { .timestamp = ts } };
    const struct tree_node *cur = s->root;
    while (cur != NULL) {
        int cmp = record_compare(&target, &cur->rec);
        if (cmp == 0) {
            return &cur->rec;
        }
        cur = (cmp < 0) ? cur->left : cur->right;
    }
    return NULL;
}

static void inorder_nodes(const struct tree_node *n, store_visit_fn fn, void *ctx) {
    if (n == NULL) {
        return;
    }
    inorder_nodes(n->left, fn, ctx);
    fn(&n->rec, ctx);
    inorder_nodes(n->right, fn, ctx);
}

void store_inorder(const store_t *s, store_visit_fn fn, void *ctx) {
    if (s == NULL || fn == NULL) {
        return;
    }
    inorder_nodes(s->root, fn, ctx);
}

size_t store_count(const store_t *s) {
    return (s == NULL) ? 0 : s->count;
}

static size_t node_height(const struct tree_node *n) {
    if (n == NULL) {
        return 0;
    }
    size_t lh = node_height(n->left);
    size_t rh = node_height(n->right);
    return 1 + (lh > rh ? lh : rh);
}

size_t store_height(const store_t *s) {
    return (s == NULL) ? 0 : node_height(s->root);
}
