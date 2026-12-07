# Project 23: Grain dryer — SPEC

Device type B, process sequencer. Key K1, second structure S2, report Q5.
ECE 361, Fall 2026. Estefani Reyes Moreno.

The dryer is loaded, blows hot air through the grain until the exhaust air is
dry, cools the grain, and is unloaded. `./dryer scenario.txt` replays a
scenario and prints one trace line per tick, then `dropped=N` (commands lost
to a full queue). `./dryer scenario.txt --report` prints only the report.

## 1. States

The states are given by the project sheet. Outputs depend only on the state,
except the burner (section 4).

| State   | Meaning                               | AUGER | BURNER               | FAN | RGB LED (R, G, B)      |
|---------|---------------------------------------|-------|----------------------|-----|------------------------|
| IDLE    | not running (see decision D1)         | off   | off                  | off | blue (0, 0, 255)       |
| LOADING | auger filling the bin                 | on    | off                  | off | cyan (0, 255, 255)     |
| DRYING  | burner and fan on                     | off   | rule 2 (section 4)   | on  | orange (255, 80, 0)    |
| COOLING | fan on, burner off                    | off   | off                  | on  | green (0, 255, 0)      |
| UNLOAD  | unload auger running                  | on    | off                  | off | yellow (255, 255, 0)   |

## 2. Events

| Event           | Source                  | When it is produced                                 |
|-----------------|-------------------------|-----------------------------------------------------|
| `EV_LOAD`       | switch 0, press         | a LOAD press (bit 0 goes 0 to 1), through the queue |
| `EV_UNLOAD_CMD` | switch 1, press         | an UNLOAD_CMD press (bit 1 goes 0 to 1), through the queue |
| `EV_BIN_FULL`   | switch 2, level         | in LOADING, while BIN_FULL is on                    |
| `EV_BIN_EMPTY`  | switch 3, level         | in UNLOAD, while BIN_EMPTY is on                    |
| `EV_DRY_DONE`   | humidity                | in DRYING, humidity < 30.0 %RH                      |
| `EV_COOL_DONE`  | temperature             | in COOLING, temperature < 30.0 °C                   |
| `EV_OVERHEAT`   | temperature             | in any state, temperature > 75.0 °C (rule 3)        |
| `EV_NONE`       | —                       | nothing applies this tick                           |

### Where events are made, and why

Press detection lives in `main.c`: it keeps the previous switch value and puts
each new press in the queue. `main.c` is the only part that knows about ticks,
and it already owns the other values kept between ticks (the state and the
burner).

Choosing the event lives in `fsm.c`, in `fsm_select_event`. Each tick it gets
the state, the reading, the two bin levels, and the oldest waiting command,
and returns exactly one event, in this priority:

1. `EV_OVERHEAT` (above 75.0 °C, any state): a safety rule comes first.
2. The event the current state is waiting for: DRY_DONE in DRYING, COOL_DONE
   in COOLING, BIN_FULL in LOADING, BIN_EMPTY in UNLOAD.
3. The oldest waiting command (not in DRYING or COOLING, which accept none).
4. `EV_NONE`.

It lives in `fsm.c` because it is a decision about the state machine: which
event matters depends on the state. Only asking about events a state reacts
to also avoids a trap: BIN_FULL stays on all through DRYING, and if it were
always checked first, DRY_DONE would never be seen.

The transition table decides *what happens*; `fsm_select_event` only decides
*which event to feed it*. `fsm_step` itself has no if-chain.

## 3. Transition table

`table[state][event]` in `fsm.c`. Only the cells that do something are
listed; **every other cell is "same state, ACT_NONE"**, which is how the table
ignores events that do not apply (for example LOAD during DRYING).

| State   | Event           | Next state | Action              |
|---------|-----------------|------------|---------------------|
| IDLE    | `EV_LOAD`       | LOADING    | `ACT_START_LOAD`    |
| IDLE    | `EV_UNLOAD_CMD` | UNLOAD     | `ACT_START_UNLOAD`  |
| IDLE    | `EV_OVERHEAT`   | IDLE       | `ACT_EMERGENCY_OFF` |
| LOADING | `EV_BIN_FULL`   | DRYING     | `ACT_START_DRY`     |
| LOADING | `EV_OVERHEAT`   | IDLE       | `ACT_EMERGENCY_OFF` |
| DRYING  | `EV_DRY_DONE`   | COOLING    | `ACT_START_COOL`    |
| DRYING  | `EV_OVERHEAT`   | IDLE       | `ACT_EMERGENCY_OFF` |
| COOLING | `EV_COOL_DONE`  | IDLE       | `ACT_STOP_ALL`      |
| COOLING | `EV_OVERHEAT`   | IDLE       | `ACT_EMERGENCY_OFF` |
| UNLOAD  | `EV_BIN_EMPTY`  | IDLE       | `ACT_STOP_ALL`      |
| UNLOAD  | `EV_OVERHEAT`   | IDLE       | `ACT_EMERGENCY_OFF` |

The action names the change. `main.c` sets the LEDs from the new state and
the burner every tick (section 1), so the outputs can never drift out of step
with the state.

### State machine

```
                 EV_LOAD                    EV_BIN_FULL
      +------+ ----------> +---------+ ------------------> +--------+
      |      |             | LOADING |                     | DRYING |  burner:
      |      |             +---------+                     +--------+  rule 2
      | IDLE |                                                 |
      |      |                                    EV_DRY_DONE  |
      |      |   EV_COOL_DONE                                  v
      |      | <-------------------------------------- +---------+
      |      |                                         | COOLING |
      |      |   EV_UNLOAD_CMD    +--------+           +---------+
      |      | -----------------> | UNLOAD |
      |      | <----------------- +--------+
      +------+   EV_BIN_EMPTY

  EV_OVERHEAT (above 75.0 C): from every state to IDLE, all outputs off.
  Every other event leaves the state unchanged.
```

## 4. The burner (rule 2)

The burner changes only an output, never the state, so it is not in the
table. `fsm_burner(state, temp, was_on)`:

- outside DRYING: off;
- below 58.0 °C: on;
- at or above 60.0 °C: off;
- from 58.0 up to 60.0: `was_on`, the value from the last tick.

The last case is hysteresis: without it the burner would switch on and off
on every tick around a single threshold. `main.c` keeps the value between
ticks and passes it back in. Scenario 3 shows every edge.

## 5. Decisions where a rule was silent

- **D1. IDLE after COOLING holds cooled grain.** The sheet calls IDLE
  "empty", but rule 2 ends COOLING without saying where to go, and the table
  has no "waiting full" state. COOLING ends in IDLE, meaning "not running";
  the grain stays in the bin until UNLOAD_CMD. The status word's bin-full bit
  shows it.
- **D2. Commands wait in DRYING and COOLING.** LOAD and UNLOAD_CMD pressed
  there wait in the queue (rule 1) and are served once the dryer is in a state
  that accepts them. Scenario 2.
- **D3. Strict FIFO.** Each tick only the oldest command is offered. It is
  removed only if the state machine used it (the state changed); otherwise it
  stays at the front and the commands behind it wait too. Simple, and it keeps
  the operator's order; the cost is that one command can hold up the others.
- **D4. A full queue drops the new command.** A fifth command while four wait
  is dropped and counted (`dropped=` at the end of the trace).
- **D5. BIN_FULL already on before LOAD.** LOAD goes to LOADING; on the next
  tick BIN_FULL is seen and the dryer goes to DRYING. One tick of LOADING.
  Scenario 4.
- **D6. Humidity rising again during COOLING** is ignored: there is no way
  back to DRYING. COOLING only waits for the temperature.
- **D7. Rule 3 applies in every state**, not only DRYING: above 75.0 °C, all
  outputs off and IDLE. The dryer stays in IDLE after the heat clears, until
  the next command. Scenario 4.
- **D8. Sides of the thresholds.** "Below" is strict (`<`), "at or above" is
  `>=`, "above" is strict (`>`): burner on at 57.9 but not 58.0; off at 60.0;
  75.0 is not overheat, 75.1 is; 30.0 %RH does not end drying, 29.9 does;
  30.0 °C does not end cooling, 29.9 does. Scenario 3.
- **D9. Levels count every tick; presses count once.** A held LOAD is one
  command. Level switches outside the state that uses them change nothing
  (BIN_EMPTY during DRYING, BIN_FULL in IDLE). Scenario 5.
- **D10. LOAD and UNLOAD_CMD in the same tick:** both are queued, LOAD first.
- **D11. UNLOAD_CMD from IDLE is accepted** whether or not grain is in the
  bin; with an empty bin, UNLOAD ends on the next tick when BIN_EMPTY is seen.
- **D12. A failed sensor read skips that tick**: nothing is decided on a
  reading that may be `0xDEADBEEF`.

## 6. record_t and the tree

```c
typedef struct {
    reading_t reading;   /* timestamp (time_t), temp_c, humidity_rh (floats) */
    state_t   state;     /* the state after this tick */
    uint32_t  status;    /* the status word, section 9 */
} record_t;
```

The store is a binary search tree ordered by timestamp (`record_compare`),
behind the opaque `store_t`. A duplicate timestamp replaces the record.

**What arriving in timestamp order does to the tree:** every new timestamp is
larger than all before it, so every insert goes right. The tree becomes a
linked list: height equals count (the unit test checks height 100 after 100
inserts). Insert and find become O(n) instead of O(log n), and the recursive
walk, height and destroy go n calls deep.

**What I did about it:** nothing, on purpose. A scenario holds at most 1000
lines, so a run is at most a few thousand records, and the recursion stays
well within the stack. If runs were long, the fix would be a self-balancing
tree (AVL or red-black), or, because keys always arrive in order, a sorted
array with binary search, which gives O(log n) find and O(1) append.

## 7. The queue: an array used as a ring

Capacity 4 (`AUX_CAPACITY`). The struct holds the array, `head` (the oldest
command), `count`, and `dropped`. The next free slot is
`(head + count) % AUX_CAPACITY`; dequeue moves `head` forward with `% 4`.

**Why an array, not a list:** the capacity is fixed and small, so an array
needs no `malloc` per command, cannot fail on enqueue except when full, and
is one block to create and free. Storing `count` instead of a tail index
tells "empty" from "full" (with only head and tail, both look like
`head == tail`).

**Compared with a linked list** (from the reading): a singly linked list
with head and tail pointers also does enqueue, dequeue and peek in O(1), and
can grow without a limit. But each enqueue costs a `malloc` (which can fail)
and each dequeue a `free`, every command carries a `next` pointer (more memory
than the command itself), and destroy must walk the list, O(n). The ring does
enqueue, dequeue, peek, count, is_empty and is_full in O(1) with no
allocation after create, and destroy is O(1). The list's only advantage,
unlimited size, is something this device does not want: the sheet limits the
queue to 4.

## 8. Report (Q5)

The moving average of the exhaust humidity over a window of the last W = 30
readings, in timestamp order (the store's in-order walk):

- after reading k, the window holds readings k − W + 1 to k;
- the average is the sum of their humidity divided by W;
- it is printed after every 10th reading (k = 10, 20, 30, ...) once the
  window is full (k ≥ W), as `reading=k avg_rh=A.AA`;
- before W readings there is no average, so nothing is printed.

With W = 30 the first line is at reading 30. W is a parameter of
`report_humidity_moving_avg`. The window is a ring of W values and a running
sum, so each reading costs O(1). Scenario 6 and the report unit tests cover
fewer than W, exactly W, and the window sliding.

## 9. Status word

One `uint32_t`, packed with `set_field` and unpacked with `get_field` (HW1):

| Bits  | Field                          |
|-------|--------------------------------|
| 2..0  | state (0 IDLE ... 4 UNLOAD)    |
| 3     | AUGER                          |
| 4     | BURNER                         |
| 5     | FAN                            |
| 6     | bin full                       |
| 31..7 | unused, always 0               |

Example: DRYING, burner and fan on, bin full = `0x00000072`.

## 10. Time, and 19 January 2038

The clock is a `time_t`: the scenario's start plus the tick, printed in UTC
with `gmtime` and `strftime` (`clock.c`).

**If `time_t` were 32 bits:** a signed 32-bit count of seconds ends at
2³¹ − 1, which is 2038-01-19 03:14:07 UTC. One second later it overflows to
−2³¹ and the clock jumps back to 1901-12-13 20:45:52. The trace would print
1901, and timestamps would stop increasing, so the store's order would break:
new records would go to the left of everything before them, the report would
average them in the wrong order, and `record_compare` would call the newest
record the oldest. On our machines `time_t` is 64 bits, so this does not
happen until far beyond any grain harvest.

## 11. The states we were given

The five states fit the batch process well: each is one phase with one set
of outputs, and the order IDLE, LOADING, DRYING, COOLING, UNLOAD is the order
of real work. Their weak point is IDLE, which means both "empty, waiting to
load" and (after cooling or after rule 3) "full, waiting to unload". A
separate state such as HOLDING (full, stopped) would make that visible in the
state itself instead of only in the bin-full bit, and would let LOAD be
refused when the bin is full. Rule 3 also sends the dryer to IDLE with hot,
half-dried grain in the bin, which a real dryer would want to cool first, so
a FAULT or COOLING target for rule 3 would be safer.

## 12. Tests

`make test` builds everything with `-fsanitize=address,undefined`, runs the
unit tests (`tests/test_units.c`) and every scenario in `scenarios/` against
its `.expected` file, and ends with one line: tests passed and failed.

| Scenario                | What it shows                                         |
|-------------------------|-------------------------------------------------------|
| `01_normal`             | the full cycle; a held press counts once              |
| `02_full_queue`         | 5 commands in DRYING: 4 wait, 1 dropped; served in order |
| `03_thresholds`         | every threshold at exactly its value (D8)             |
| `04_rule3`              | overheat in DRYING, the heat clears; BIN_FULL before LOAD (D5) |
| `05_unexpected`         | every switch changes in every state                   |
| `06_report`             | `--report`: fewer than W, exactly W, sliding          |
| `07_midnight`           | starts 23:59:40; the date changes                     |
