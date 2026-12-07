# AI usage: Project 23, grain dryer

## Tools

- **Claude (Anthropic):** used throughout the term, to review my code, find
  bugs, and in the final week to write the Makefile, the tests, the scenario
  files, the clock module, and a first draft of SPEC.md (details below).
- **VS Code AI assistant:** helped write parts of `store.c/.h`,
  `report.c/.h`, and `main.c`.

## What I wrote, and what Claude did

| Part | Who wrote it | What Claude did |
|------|--------------|-----------------|
| `sensor.c/.h` | me (from my HW6 version) | reviewed it; pointed out the missing `-lm` and a name mismatch in an older version |
| `panel.c/.h`, `scenario.c/.h` | me (HW6) | none in the project |
| `fsm.c/.h` | me | reviewed `fsm_select_event`; ran it at key temperatures and found wrong thresholds (65.0 instead of 60.0 and 75.0), DRY_DONE depending on the burner instead of the humidity, a missing COOL_DONE, and the burner hidden in a `static` variable; I rewrote the function and wrote `fsm_burner` |
| `aux.h`, `aux.c` | me | reviewed the header comments; found four bugs in `aux.c` (a `const` violation in `aux_peek`, `dropped` starting at 1, drops not counted, a missing brace); rewrote `aux_enqueue` and the matching comment in `aux.h` once I asked, after the duplicate check had to go |
| `store.c/.h`, `report.c/.h` | me, with help from the VS Code AI assistant | reviewed; noted the tree becomes a list when timestamps arrive in order |
| `bitfields.c/.h` | me (HW1 `set_field`/`get_field`) | tested pack and unpack |
| `main.c` | me / Claude | reviewed several drafts; found the wrong LED bits, `localtime` instead of `gmtime`, the burner computed from the old state, commands dequeued when the FSM ignored them, and scenario calls that did not match my `scenario.h`; wrote the replacement scenario-loading lines (`scenario_load`, `scenario_at`, `scen.timestamp`); added the `dropped=` line and moved the time formatting into `clock.c` |
| `clock.c/.h` | Claude | wrote it so the clock could be unit tested |
| `Makefile` | Claude | wrote it, including `make test` and `make memcheck` (I asked for this) |
| `tests/test_units.c`, `tests/run_tests.sh` | Claude | wrote them from the list in the project sheet |
| `scenarios/` | Claude, from my first scenario | converted my scenario 1 to the sheet's format and wrote scenarios 2 to 7 and their expected output; I checked the traces against my rules |
| `SPEC.md` | Claude drafted, I edited | drafted it from my code and decisions; I wrote section 7's comparison, section 11, and the reason for each decision D1 to D12 |

## One thing a tool got wrong

Before I had shown Claude the project sheet, I decided that the queue should
reject a LOAD when a LOAD was already waiting, and Claude agreed. But the
sheet says a fifth command while four are waiting must be dropped and
counted, and both the full-queue scenario and the aux unit test need a full
queue. With duplicates rejected and only two kinds of command, the queue
could never hold more than two, so it could never fill. Once I pasted the
sheet, Claude caught it, and I removed the duplicate check. Lesson: check a
design decision against the specification before building on it.

## How I checked the AI's work

- `make test` from a fresh clone: 576 tests passed, 0 failed, with
  `-fsanitize=address,undefined`.
- I read the scenario traces line by line against the rules and SPEC.md.
- I can explain every file: what each function does and why.