#include "ht.h"
#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

/* check: prints PASS or FAIL and records any failure */
static void check(int cond, const char *name) {
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

/* test_zero_buckets: 0 buckets returns NULL without crashing */
static void test_zero_buckets(void) {
    ht_t *t = ht_create(0);
    check(t == NULL, "0 buckets gives NULL");
}

/* test_empty_table: empty table has size 0, longest chain 0, count 0 */
static void test_empty_table(void) {
    ht_t *t = ht_create(10);
    check(t != NULL, "empty table created");
    check(ht_size(t) == 0, "empty table size is 0");
    check(ht_longest_chain(t) == 0, "empty table longest chain is 0");
    check(ht_count(t, 42) == 0, "empty table count for key is 0");
    ht_destroy(t);
}

/* test_one_key_three_times: adding one key 3 times gives count 3 and size 1 */
static void test_one_key_three_times(void) {
    ht_t *t = ht_create(10);
    check(t != NULL, "table created for repeated key");

    int rc1 = ht_add(t, 7);
    int rc2 = ht_add(t, 7);
    int rc3 = ht_add(t, 7);

    check(rc1 == 0 && rc2 == 0 && rc3 == 0, "ht_add succeeds three times");
    check(ht_count(t, 7) == 3, "key added 3 times has count 3");
    check(ht_size(t) == 1, "one key added 3 times has size 1");
    check(ht_longest_chain(t) == 1, "single key chain has length 1");
    ht_destroy(t);
}

int main(void) {
    test_zero_buckets();
    test_empty_table();
    test_one_key_three_times();

    if (failures > 0) {
        return 1;
    }
    return 0;
}