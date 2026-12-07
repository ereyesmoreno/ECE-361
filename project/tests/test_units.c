/*
 * tests/test_units.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Unit tests for every module (project sheet, section 6). Prints one line
 * per failed check, then "unit: P passed, F failed". Returns 1 if any check
 * failed, 0 otherwise.
 */

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "aux.h"
#include "bitfields.h"
#include "clock.h"
#include "fsm.h"
#include "iom361_r4.h"
#include "report.h"
#include "sensor.h"
#include "store.h"

static int passed = 0;
static int failed = 0;

#define CHECK(cond) do {                                              \
        if (cond) { passed++; }                                       \
        else { failed++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

/* a record with only a timestamp and a humidity (enough for store/report) */
static record_t make_record(time_t t, float rh) {
    record_t r;
    memset(&r, 0, sizeof r);
    r.reading.timestamp = t;
    r.reading.humidity_rh = rh;
    r.state = STATE_IDLE;
    return r;
}

/* ---------------------------------------------------------------- record_compare */
static void test_record_compare(void) {
    record_t a = make_record(100, 0.0f);
    record_t b = make_record(200, 0.0f);
    record_t c = make_record(100, 50.0f);    /* same time, other data */
    CHECK(record_compare(&a, &b) < 0);       /* earlier */
    CHECK(record_compare(&b, &a) > 0);       /* later */
    CHECK(record_compare(&a, &c) == 0);      /* equal timestamp */
}

/* ---------------------------------------------------------------- clock */
static void test_clock(void) {
    char buf[CLOCK_STR_LEN];
    time_t start = 1791244800;               /* 2026-10-06 00:00:00 UTC */

    CHECK(clock_format(start, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2026-10-06 00:00:00") == 0);       /* start as given */

    CHECK(clock_format(start + 59, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2026-10-06 00:00:59") == 0);       /* 59 s later */

    CHECK(clock_format(1791331199, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2026-10-06 23:59:59") == 0);
    CHECK(clock_format(1791331199 + 1, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2026-10-07 00:00:00") == 0);       /* next day */

    CHECK(clock_format(1803859199, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2027-02-28 23:59:59") == 0);
    CHECK(clock_format(1803859199 + 1, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, "2027-03-01 00:00:00") == 0);       /* Feb 28 -> Mar 1 */

    char small[5] = "keep";
    CHECK(clock_format(start, small, sizeof small) == -1);   /* too small */
    CHECK(strcmp(small, "keep") == 0);                       /* unchanged */
}

/* ---------------------------------------------------------------- store */
typedef struct { time_t last; int count; int in_order; } walk_ctx_t;

static void walk_visit(const record_t *rec, void *raw) {
    walk_ctx_t *ctx = raw;
    if (ctx->count > 0 && rec->reading.timestamp <= ctx->last) {
        ctx->in_order = 0;
    }
    ctx->last = rec->reading.timestamp;
    ctx->count++;
}

static void test_store(void) {
    /* destroy an empty tree, and NULL */
    store_t *s = store_create();
    CHECK(s != NULL);
    CHECK(store_count(s) == 0 && store_height(s) == 0);
    store_destroy(s);
    store_destroy(NULL);

    /* insert into an empty tree; find one that is there and one that is not */
    s = store_create();
    record_t r = make_record(1000, 42.0f);
    CHECK(store_insert(s, &r) == 0);
    const record_t *found = store_find(s, 1000);
    CHECK(found != NULL && found->reading.humidity_rh == 42.0f);
    CHECK(store_find(s, 999) == NULL);
    CHECK(store_count(s) == 1 && store_height(s) == 1);       /* 1 insert */

    r = make_record(1001, 43.0f);
    CHECK(store_insert(s, &r) == 0);
    CHECK(store_count(s) == 2 && store_height(s) == 2);       /* 2 inserts */

    for (time_t t = 1002; t < 1100; t++) {                    /* up to 100 */
        r = make_record(t, 0.0f);
        store_insert(s, &r);
    }
    CHECK(store_count(s) == 100);
    CHECK(store_height(s) == 100);   /* in timestamp order: every node goes
                                        right, so the tree is a list */

    /* the in-order walk visits records in key order, every one once */
    walk_ctx_t ctx = { 0, 0, 1 };
    store_inorder(s, walk_visit, &ctx);
    CHECK(ctx.count == 100 && ctx.in_order == 1);
    store_destroy(s);

    /* the walk is in key order even when inserted out of order */
    s = store_create();
    time_t mixed[] = { 50, 20, 80, 10, 30, 70, 90 };
    for (size_t i = 0; i < sizeof mixed / sizeof mixed[0]; i++) {
        r = make_record(mixed[i], 0.0f);
        store_insert(s, &r);
    }
    walk_ctx_t ctx2 = { 0, 0, 1 };
    store_inorder(s, walk_visit, &ctx2);
    CHECK(ctx2.count == 7 && ctx2.in_order == 1);
    CHECK(store_height(s) == 3);                              /* balanced */
    store_destroy(s);
}

/* ---------------------------------------------------------------- aux */
static void test_aux(void) {
    aux_queue_t *q = aux_create();
    event_t e = EV_NONE;
    CHECK(q != NULL && aux_is_empty(q) && aux_count(q) == 0);

    /* dequeue from an empty queue */
    CHECK(aux_dequeue(q, &e) == -1 && e == EV_NONE);
    CHECK(aux_peek(q, &e) == -1);

    /* only commands are accepted, and that is not a drop */
    CHECK(aux_enqueue(q, EV_BIN_FULL) == -1 && aux_dropped(q) == 0);

    /* fill it */
    event_t in[AUX_CAPACITY] = { EV_LOAD, EV_UNLOAD_CMD, EV_LOAD, EV_UNLOAD_CMD };
    for (int i = 0; i < AUX_CAPACITY; i++) {
        CHECK(aux_enqueue(q, in[i]) == 0);
    }
    CHECK(aux_is_full(q) && aux_count(q) == AUX_CAPACITY);

    /* one more is rejected and counted */
    CHECK(aux_enqueue(q, EV_LOAD) == -1);
    CHECK(aux_dropped(q) == 1 && aux_count(q) == AUX_CAPACITY);

    /* peek does not remove */
    CHECK(aux_peek(q, &e) == 0 && e == EV_LOAD && aux_count(q) == AUX_CAPACITY);

    /* first in, first out */
    for (int i = 0; i < AUX_CAPACITY; i++) {
        CHECK(aux_dequeue(q, &e) == 0 && e == in[i]);
    }
    CHECK(aux_is_empty(q));

    /* first in, first out after the ring wraps around */
    for (int i = 0; i < 3; i++) {             /* move head to index 3 */
        aux_enqueue(q, EV_LOAD);
        aux_dequeue(q, &e);
    }
    CHECK(aux_enqueue(q, EV_UNLOAD_CMD) == 0);   /* index 3 */
    CHECK(aux_enqueue(q, EV_LOAD) == 0);         /* index 0: wrapped */
    CHECK(aux_enqueue(q, EV_UNLOAD_CMD) == 0);   /* index 1 */
    CHECK(aux_dequeue(q, &e) == 0 && e == EV_UNLOAD_CMD);
    CHECK(aux_dequeue(q, &e) == 0 && e == EV_LOAD);
    CHECK(aux_dequeue(q, &e) == 0 && e == EV_UNLOAD_CMD);
    aux_destroy(q);

    /* NULL is safe */
    CHECK(aux_enqueue(NULL, EV_LOAD) == -1 && aux_count(NULL) == 0);
    CHECK(aux_is_empty(NULL) && !aux_is_full(NULL));
    aux_destroy(NULL);
}

/* ---------------------------------------------------------------- report */
/* runs the report on n readings with humidity 1, 2, ..., n into a string */
static void run_report(int n, size_t W, char *out, size_t out_size) {
    store_t *s = store_create();
    for (int i = 1; i <= n; i++) {
        record_t r = make_record(1000 + i, (float) i);
        store_insert(s, &r);
    }
    FILE *f = tmpfile();
    report_humidity_moving_avg(s, W, f);
    rewind(f);
    size_t len = fread(out, 1, out_size - 1, f);
    out[len] = '\0';
    fclose(f);
    store_destroy(s);
}

static void test_report(void) {
    char out[512];

    /* fewer than W readings: no average to print */
    run_report(29, 30, out, sizeof out);
    CHECK(strcmp(out, "") == 0);

    /* exactly W readings (W = 10, 10th reading): average of 1..10 */
    run_report(10, 10, out, sizeof out);
    CHECK(strcmp(out, "reading=10 avg_rh=5.50\n") == 0);

    /* the window sliding by one (W = 9, 10th reading): reading 1 has left
     * the window, so it is the average of 2..10 */
    run_report(10, 9, out, sizeof out);
    CHECK(strcmp(out, "reading=10 avg_rh=6.00\n") == 0);

    /* bad arguments */
    store_t *s = store_create();
    CHECK(report_humidity_moving_avg(s, 0, stdout) == -1);
    CHECK(report_humidity_moving_avg(NULL, 30, stdout) == -1);
    CHECK(report_humidity_moving_avg(s, 30, NULL) == -1);
    store_destroy(s);
}

/* ---------------------------------------------------------------- status word */
/* the layout in main.c and SPEC.md: state 2..0, AUGER 3, BURNER 4, FAN 5,
 * bin full 6, bits 31..7 unused (0) */
static void test_status_word(void) {
    for (unsigned st = 0; st < NUM_STATES; st++) {
        for (unsigned bits = 0; bits < 16; bits++) {     /* every combination */
            unsigned auger = bits & 1u, burner = (bits >> 1) & 1u;
            unsigned fan = (bits >> 2) & 1u, full = (bits >> 3) & 1u;
            uint32_t w = 0;
            w = set_field(w, 2, 0, st);
            w = set_field(w, 3, 3, auger);
            w = set_field(w, 4, 4, burner);
            w = set_field(w, 5, 5, fan);
            w = set_field(w, 6, 6, full);
            CHECK(get_field(w, 2, 0) == st);
            CHECK(get_field(w, 3, 3) == auger);
            CHECK(get_field(w, 4, 4) == burner);
            CHECK(get_field(w, 5, 5) == fan);
            CHECK(get_field(w, 6, 6) == full);
            CHECK(get_field(w, 31, 7) == 0);             /* unused bits are 0 */
        }
    }
    CHECK(set_field(0, 2, 0, 0xFF) == 7);                /* too wide: cut */
    CHECK(set_field(5, 1, 2, 1) == 5);                   /* msb < lsb */
    CHECK(get_field(0xFFFFFFFFu, 32, 0) == 0);           /* msb out of range */
}

/* ---------------------------------------------------------------- sensor */
static void test_sensor(void) {
    int rc;
    uint32_t *base = iom361_initialize(4, 3, &rc);
    CHECK(base != NULL && rc == 0);
    reading_t r;

    _iom361_set_sensor1(0.0f, 50.0f);
    CHECK(sensor_read(base, 1234, &r) == 0);
    CHECK(r.temp_c == 0.0f && r.humidity_rh == 50.0f && r.timestamp == 1234);

    _iom361_set_sensor1(100.0f, 0.0f);
    CHECK(sensor_read(base, 0, &r) == 0);
    CHECK(r.temp_c == 100.0f && r.humidity_rh == 0.0f);

    _iom361_set_sensor1(58.0f, 30.0f);                   /* rule 2 thresholds */
    CHECK(sensor_read(base, 0, &r) == 0);
    CHECK(r.temp_c == 58.0f && r.humidity_rh == 30.0f);

    _iom361_set_sensor1(75.0f, 29.9f);                   /* rule 3, and 29.9 */
    CHECK(sensor_read(base, 0, &r) == 0);
    CHECK(r.temp_c == 75.0f && r.humidity_rh == 29.9f);

    /* a failed read returns the iom361 code and leaves *r unchanged */
    reading_t before = r;
    CHECK(sensor_read(base + 1, 99, &r) == 1);           /* wrong base */
    CHECK(r.timestamp == before.timestamp && r.temp_c == before.temp_c);
}

/* ---------------------------------------------------------------- fsm */
static void test_fsm(void) {
    action_t a;
    CHECK(fsm_step(STATE_IDLE, EV_LOAD, &a) == STATE_LOADING && a == ACT_START_LOAD);
    CHECK(fsm_step(STATE_DRYING, EV_LOAD, &a) == STATE_DRYING && a == ACT_NONE);
    CHECK(fsm_step(STATE_DRYING, EV_OVERHEAT, &a) == STATE_IDLE);
    CHECK(fsm_burner(STATE_DRYING, 57.9f, false) == true);
    CHECK(fsm_burner(STATE_DRYING, 58.0f, true) == true);     /* holds */
    CHECK(fsm_burner(STATE_DRYING, 58.0f, false) == false);   /* holds */
    CHECK(fsm_burner(STATE_DRYING, 60.0f, true) == false);
    CHECK(fsm_burner(STATE_COOLING, 20.0f, true) == false);
    CHECK(fsm_select_event(STATE_DRYING, 75.0f, 50.0f, true, false, false, EV_NONE) == EV_NONE);
    CHECK(fsm_select_event(STATE_DRYING, 75.1f, 50.0f, true, false, false, EV_NONE) == EV_OVERHEAT);
    CHECK(fsm_select_event(STATE_DRYING, 59.0f, 30.0f, true, false, false, EV_NONE) == EV_NONE);
    CHECK(fsm_select_event(STATE_DRYING, 59.0f, 29.9f, true, false, false, EV_NONE) == EV_DRY_DONE);
    CHECK(fsm_select_event(STATE_DRYING, 59.0f, 50.0f, true, false, true, EV_UNLOAD_CMD) == EV_NONE);
    CHECK(strcmp(fsm_state_name(STATE_COOLING), "COOLING") == 0);
}

int main(void) {
    iom361_set_display(false);
    test_record_compare();
    test_clock();
    test_store();
    test_aux();
    test_report();
    test_status_word();
    test_sensor();
    test_fsm();
    printf("unit: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
