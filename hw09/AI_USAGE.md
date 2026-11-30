# AI Usage: HW 9

**Tool:** Claude

## What I used it for

- **Studying:** it summarized the week 9 hashing slides and the HW9 handout before I started.
- **Guidance, not code:** I asked it to guide me rather than write the ADT. It suggested an order of work (header → create/destroy → add/count → size/longest chain → tests) and gave hints and questions for each step. For example: why `calloc` for the buckets, why `ht_create` must free the struct if the bucket `calloc` fails, and why `ht_destroy` must save `next` before calling `free`.
- **Code review:** it reviewed what I wrote and pointed out problems, which I then fixed myself:
  - a missing `#endif` in `ht.h`
  - comment typos, and a `Returns` comment that had lost the "table unchanged" detail
  - a `passes` counter in the tests that was never incremented, and an unreachable `return`
- **Running my code:** it compiled and ran my `ht.c` and tests with `make test` and `make memcheck` to confirm that everything passes with no leaks.

## What it wrote

- **`Makefile`:** written by Claude at my request.
- **`README.md`:** drafted by Claude at my request, then checked by me.

## What I wrote

- `ht.h`, including the function comments
- `ht.c`: both structs and all six functions
- `tests/test_ht.c`: `check`, `table_of`, and the tests
