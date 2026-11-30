# HW 9: A Hash Table That Counts

A hash table ADT (`ht.h`, `ht.c`) that counts how many times each key was added. It uses separate chaining: each key goes into bucket `key % nbuckets`, keys that share a bucket are kept in a linked list, and a new key is added at the front of its chain.

## Files

| File | Contents |
|---|---|
| `ht.h` | The interface: six functions on an opaque `ht_t` |
| `ht.c` | The implementation: `struct node`, `struct ht`, chaining |
| `tests/test_ht.c` | Tests that print PASS or FAIL for each check and exit nonzero on any failure |
| `Makefile` | Build, test, memcheck, clean |

## Build and test

```sh
make            # build tests/test_ht
make test       # build and run the tests
make memcheck   # rebuild with AddressSanitizer + UBSan and run the tests
make clean      # remove the built programs
```

Expected result: `28 tests passed, 0 tests failed`, for both `make test` and `make memcheck`, with no sanitizer errors or leaks reported.

The tests cover:
- 0 buckets returns NULL
- An empty table
- One key added three times
- 5 and 15 in the same bucket, with 25 counting 0
- Keys 1 to 1000
- The four rows of Table 2
- NULL arguments
- Destroying full tables (checked by `make memcheck`)

## Table 2: why row 3 gives 10, and why 1009 fixes it

Row 3 adds 1,000 multiples of 10 into 1,000 buckets, and since a multiple of 10 taken % 1000 is still a multiple of 10, the keys land in only 100 of the buckets, giving chains of 10. Because 1009 is prime and shares no factor with 10, the multiples of 10 spread across all 1009 buckets and every chain has length 1.
