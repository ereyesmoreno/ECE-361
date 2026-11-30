#include "ht.h"
#include <stdio.h>
#include <stdlib.h>

static int passes = 0;
static int failures = 0;

/* check: prints PASS or FAIL and records any failure */
static void check(int cond, const char *name) {
    if (cond) {
        printf("PASS: %s\n", name);
        passes++;
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

/* table_of: creates a table of nbuckets and adds first..last by step */
static ht_t *table_of(size_t nbuckets, int first, int step, int last) {
    ht_t *t = ht_create(nbuckets);
    if (t == NULL) {
        return NULL;
    }

    for (int k = first; k <= last; k += step) {
        if (ht_add(t, k) != 0) {
            ht_destroy(t);
            return NULL;
        }
    }
    return t;
}

/* TEST 1: test_zero_buckets: 0 buckets returns NULL without crashing */
static void test_zero_buckets(void) {
    ht_t *t = ht_create(0);
    check(t == NULL, "0 buckets gives NULL");
}

/* TEST 2: test_empty_table: empty table has size 0, longest chain 0, count 0 */
static void test_empty_table(void) {
    ht_t *t = ht_create(10);
    check(t != NULL, "empty table created");
    check(ht_size(t) == 0, "empty table size is 0");
    check(ht_longest_chain(t) == 0, "empty table longest chain is 0");
    check(ht_count(t, 42) == 0, "empty table count for key is 0");
    ht_destroy(t);
}

/* TEST 3: test_one_key_three_times: adding one key 3 times gives count 3 and size 1 */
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

/* TEST 4: Same bucket (10 buckets): 5 and 15 added, 25 never added */
static void test_same_bucket(void) {
    ht_t *t = ht_create(10);
    check(t != NULL, "table created for bucket 5 test");

    int ok = (ht_add(t, 5) == 0) && (ht_add(t, 15) == 0);
    check(ok, "added 5 and 15 into bucket 5");
    check(ht_count(t, 5) == 1, "key 5 counts 1");
    check(ht_count(t, 15) == 1, "key 15 counts 1");
    check(ht_size(t) == 2, "size is 2 for keys 5 and 15");
    check(ht_count(t, 25) == 0, "unadded key 25 in bucket 5 counts 0");
    ht_destroy(t);
}

/* TEST 5: Keys 1 to 1000 each counted once */
static void test_keys_1_to_1000(void) {
    ht_t *t = table_of(10, 1, 1, 1000);
    check(t != NULL, "table_of(10, 1, 1, 1000) created");

    int ok = (t != NULL);
    for (int k = 1; k <= 1000 && ok; k++) {
        if (ht_count(t, k) != 1) {
            ok = 0;
        }
    }
    check(ok, "keys 1..1000 each have count 1");
    check(ht_size(t) == 1000, "size is 1000 for keys 1..1000");
    ht_destroy(t);
}

/* TEST 6 & 8: Four rows of Table 2 (also exercises destroying full tables) */
static void test_table2(void) {
    ht_t *r1 = table_of(10, 1, 1, 1000);
    check(r1 != NULL && ht_longest_chain(r1) == 100,
          "Table 2 row 1: (10, 1, 1, 1000) longest chain is 100");
    ht_destroy(r1);

    ht_t *r2 = table_of(1000, 1, 1, 1000);
    check(r2 != NULL && ht_longest_chain(r2) == 1,
          "Table 2 row 2: (1000, 1, 1, 1000) longest chain is 1");
    ht_destroy(r2);

    ht_t *r3 = table_of(1000, 10, 10, 10000);
    check(r3 != NULL && ht_longest_chain(r3) == 10,
          "Table 2 row 3: (1000, 10, 10, 10000) longest chain is 10");
    ht_destroy(r3);

    ht_t *r4 = table_of(1009, 10, 10, 10000);
    check(r4 != NULL && ht_longest_chain(r4) == 1,
          "Table 2 row 4: (1009, 10, 10, 10000) longest chain is 1");
    ht_destroy(r4);
}

/* TEST 7: NULL arguments */
static void test_null_arguments(void) {
    check(ht_add(NULL, 1) == -1, "ht_add(NULL, 1) returns -1");
    check(ht_count(NULL, 1) == 0, "ht_count(NULL, 1) returns 0");
    check(ht_size(NULL) == 0, "ht_size(NULL) returns 0");
    check(ht_longest_chain(NULL) == 0, "ht_longest_chain(NULL) returns 0");

    ht_destroy(NULL);
    check(1, "ht_destroy(NULL) does not crash");
}

int main(void) {
    test_zero_buckets();
    test_empty_table();
    test_one_key_three_times();
    test_same_bucket();
    test_keys_1_to_1000();
    test_table2();
    test_null_arguments();

    printf("\n%d tests passed, %d tests failed\n", passes, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}