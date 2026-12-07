/*
 * main.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Drives the simulation loop from a scenario file: updates emulated sensor
 * and switches, polls rising-edge panel commands, steps the FSM with strict
 * FIFO dequeueing, updates LEDs, RGB LED, and status word via set_field,
 * records ticks in store, and prints either the UTC trace or --report output.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aux.h"
#include "bitfields.h"
#include "fsm.h"
#include "iom361_r4.h"
#include "report.h"
#include "scenario.h"
#include "sensor.h"
#include "store.h"

/* Switch bit assignments (4 switches: bits 3..0) */
#define SW_LOAD_BIT       0u
#define SW_UNLOAD_BIT     1u
#define SW_BIN_FULL_BIT   2u
#define SW_BIN_EMPTY_BIT  3u

/* LED bit assignments (3 LEDs: Table 6) */
#define LED_AUGER_BIT     0u
#define LED_BURNER_BIT    1u
#define LED_FAN_BIT       2u

/* 32-bit status word layout (unused bits remain 0) */
#define ST_STATE_MSB      2u
#define ST_STATE_LSB      0u
#define ST_AUGER_BIT      3u
#define ST_BURNER_BIT     4u
#define ST_FAN_BIT        5u
#define ST_BIN_FULL_BIT   6u

#define REPORT_WINDOW_W   30u

static uint32_t pack_status(state_t st, bool auger, bool burner,
                            bool fan, bool bin_full) {
    uint32_t status = 0;
    status = set_field(status, ST_STATE_MSB, ST_STATE_LSB, (uint32_t)st);
    status = set_field(status, ST_AUGER_BIT, ST_AUGER_BIT, auger ? 1u : 0u);
    status = set_field(status, ST_BURNER_BIT, ST_BURNER_BIT, burner ? 1u : 0u);
    status = set_field(status, ST_FAN_BIT, ST_FAN_BIT, fan ? 1u : 0u);
    status = set_field(status, ST_BIN_FULL_BIT, ST_BIN_FULL_BIT, bin_full ? 1u : 0u);
    return status;
}

static uint32_t state_rgb_value(state_t st) {
    switch (st) {
        case STATE_IDLE:    return build_rgb_reg(1,   0,   0, 255); /* blue */
        case STATE_LOADING: return build_rgb_reg(1,   0, 255, 255); /* cyan */
        case STATE_DRYING:  return build_rgb_reg(1, 255,  80,   0); /* amber/orange */
        case STATE_COOLING: return build_rgb_reg(1,   0, 255,   0); /* green */
        case STATE_UNLOAD:  return build_rgb_reg(1, 255, 255,   0); /* yellow */
        default:            return build_rgb_reg(0,   0,   0,   0);
    }
}

static void print_tick_trace(time_t ts, state_t st, float temp_c,
                             float rh_pct, uint32_t leds, uint32_t status) {
    struct tm tm_buf;
    struct tm *tm_ptr = gmtime(&ts);
    char time_str[20] = "1970-01-01 00:00:00";

    if (tm_ptr != NULL) {
        tm_buf = *tm_ptr;
        strftime(time_str, sizeof time_str, "%Y-%m-%d %H:%M:%S", &tm_buf);
    }

    printf("%s state=%s temp=%.1f rh=%.1f leds=0x%x status=0x%08x\n",
           time_str, fsm_state_name(st), temp_c, rh_pct, leds, status);
}

int main(int argc, char *argv[]) {
    bool want_report = false;
    const char *scenario_path = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--report") == 0) {
            want_report = true;
        } else if (scenario_path == NULL) {
            scenario_path = argv[i];
        } else {
            fprintf(stderr, "Usage: %s [--report] <scenario_file>\n", argv[0]);
            return 1;
        }
    }

    if (scenario_path == NULL) {
        fprintf(stderr, "Usage: %s [--report] <scenario_file>\n", argv[0]);
        return 1;
    }

    scenario_t scen;
    int bad = scenario_load(scenario_path, &scen);
    if (bad != 0) {
        fprintf(stderr, "%s: bad scenario at line %d\n", scenario_path, bad);
        return 1;
    }

    int rc = 0;
    uint32_t *base = iom361_initialize(4, 3, &rc);
    if (base == NULL || rc != 0) {
        fprintf(stderr, "iom361_initialize failed (rc=%d)\n", rc);
        return 1;
    }
    iom361_set_display(false);

    store_t *st = store_create();
    aux_queue_t *aux = aux_create();
    if (st == NULL || aux == NULL) {
        aux_destroy(aux);
        store_destroy(st);
        return 1;
    }

    state_t state = STATE_IDLE;
    bool burner = false;
    uint32_t prev_sw = 0;
    int last_tick = scenario_last_tick(&scen);

    for (int tick = 0; tick <= last_tick; tick++) {
        const scenario_reading_t *line = scenario_at(&scen, tick);
        if (line == NULL) {
            continue;
        }

        _iom361_set_sensor1(line->temp, line->rh);
        _iom361_set_switches(line->switches);

        time_t now = scen.timestamp + tick;   /* clock: start + tick */
        reading_t r;
        if (sensor_read(base, now, &r) != 0) {
            continue;
        }

        int sw_rc = 0;
        uint32_t sw = iom361_readReg(base, SWITCHES_REG, &sw_rc);
        if (sw_rc == 0 && sw != 0xDEADBEEF) {
            bool load_now = ((sw >> SW_LOAD_BIT) & 1u) != 0;
            bool load_prev = ((prev_sw >> SW_LOAD_BIT) & 1u) != 0;
            bool unload_now = ((sw >> SW_UNLOAD_BIT) & 1u) != 0;
            bool unload_prev = ((prev_sw >> SW_UNLOAD_BIT) & 1u) != 0;

            if (load_now && !load_prev) {
                aux_enqueue(aux, EV_LOAD);
            }
            if (unload_now && !unload_prev) {
                aux_enqueue(aux, EV_UNLOAD_CMD);
            }
            prev_sw = sw;
        }

        bool bin_full = (((prev_sw >> SW_BIN_FULL_BIT) & 1u) != 0);
        bool bin_empty = (((prev_sw >> SW_BIN_EMPTY_BIT) & 1u) != 0);

        event_t cmd = EV_NONE;
        bool has_cmd = (aux_peek(aux, &cmd) == 0);

        event_t ev = fsm_select_event(state, r.temp_c, r.humidity_rh,
                                      bin_full, bin_empty, has_cmd, cmd);

        action_t act = ACT_NONE;
        state_t next = fsm_step(state, ev, &act);

        /* Strict FIFO: dequeue only when the queued command changed state */
        if (has_cmd && ev == cmd && next != state) {
            event_t popped = EV_NONE;
            aux_dequeue(aux, &popped);
        }

        state = next;
        burner = fsm_burner(state, r.temp_c, burner);

        bool auger = (state == STATE_LOADING || state == STATE_UNLOAD);
        bool fan = (state == STATE_DRYING || state == STATE_COOLING);

        uint32_t leds = 0;
        leds = set_field(leds, LED_AUGER_BIT, LED_AUGER_BIT, auger ? 1u : 0u);
        leds = set_field(leds, LED_BURNER_BIT, LED_BURNER_BIT, burner ? 1u : 0u);
        leds = set_field(leds, LED_FAN_BIT, LED_FAN_BIT, fan ? 1u : 0u);
        iom361_writeReg(base, LEDS_REG, leds, &rc);

        iom361_writeReg(base, RGB_LED_REG, state_rgb_value(state), &rc);

        uint32_t status = pack_status(state, auger, burner, fan, bin_full);

        record_t rec = {
            .reading = r,
            .state = state,
            .status = status
        };
        store_insert(st, &rec);

        if (!want_report) {
            print_tick_trace(r.timestamp, state, r.temp_c, r.humidity_rh,
                             leds, status);
        }
    }

    if (want_report) {
        report_humidity_moving_avg(st, REPORT_WINDOW_W, stdout);
    } else {
        printf("dropped=%zu\n", aux_dropped(aux)); /* commands lost to a full queue */
    }

    aux_destroy(aux);
    store_destroy(st);
    return 0;
}