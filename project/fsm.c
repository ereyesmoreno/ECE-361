/*
 * fsm.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * The transitions are a 2D table indexed by [state][event], so fsm_step has
 * no if-chain. fsm_select_event turns one tick's readings, switches and
 * queued command into the single event to feed it, by priority; fsm_burner
 * is the rule 2 burner hysteresis, which never changes the state.
 */

#include "fsm.h"
#include <stddef.h>

#define BURNER_ON_C     58.0f /* rule 2: burner turns on below this (C) */
#define BURNER_OFF_C    60.0f /* rule 2: burner turns off at or above this (C) */
#define OVERTEMP_C      75.0f /* rule 3: overheat emergency above this (C) */
#define DRY_DONE_RH     30.0f /* rule 2: drying ends when humidity is below this (%RH) */
#define COOL_DONE_C     30.0f /* rule 2: cooling ends when temperature is below this (C) */
typedef struct {
    state_t next;
    action_t act;
} transition_t;

static const transition_t table[NUM_STATES][NUM_EVENTS] = {
    [STATE_IDLE] = {
        [EV_NONE]       = { STATE_IDLE,    ACT_NONE },
        [EV_LOAD]       = { STATE_LOADING, ACT_START_LOAD },
        [EV_BIN_FULL]   = { STATE_IDLE,    ACT_NONE },
        [EV_DRY_DONE]   = { STATE_IDLE,    ACT_NONE },
        [EV_COOL_DONE]  = { STATE_IDLE,    ACT_NONE },
        [EV_UNLOAD_CMD] = { STATE_UNLOAD,  ACT_START_UNLOAD },
        [EV_BIN_EMPTY]  = { STATE_IDLE,    ACT_NONE },
        [EV_OVERHEAT]   = { STATE_IDLE,    ACT_EMERGENCY_OFF }
    },
    [STATE_LOADING] = {
        [EV_NONE]       = { STATE_LOADING, ACT_NONE },
        [EV_LOAD]       = { STATE_LOADING, ACT_NONE },
        [EV_BIN_FULL]   = { STATE_DRYING,  ACT_START_DRY },
        [EV_DRY_DONE]   = { STATE_LOADING, ACT_NONE },
        [EV_COOL_DONE]  = { STATE_LOADING, ACT_NONE },
        [EV_UNLOAD_CMD] = { STATE_LOADING, ACT_NONE },
        [EV_BIN_EMPTY]  = { STATE_LOADING, ACT_NONE },
        [EV_OVERHEAT]   = { STATE_IDLE,    ACT_EMERGENCY_OFF }
    },
    [STATE_DRYING] = {
        [EV_NONE]       = { STATE_DRYING,  ACT_NONE },
        [EV_LOAD]       = { STATE_DRYING,  ACT_NONE },
        [EV_BIN_FULL]   = { STATE_DRYING,  ACT_NONE },
        [EV_DRY_DONE]   = { STATE_COOLING, ACT_START_COOL },
        [EV_COOL_DONE]  = { STATE_DRYING,  ACT_NONE },
        [EV_UNLOAD_CMD] = { STATE_DRYING,  ACT_NONE },
        [EV_BIN_EMPTY]  = { STATE_DRYING,  ACT_NONE },
        [EV_OVERHEAT]   = { STATE_IDLE,    ACT_EMERGENCY_OFF }
    },
    [STATE_COOLING] = {
        [EV_NONE]       = { STATE_COOLING, ACT_NONE },
        [EV_LOAD]       = { STATE_COOLING, ACT_NONE },
        [EV_BIN_FULL]   = { STATE_COOLING, ACT_NONE },
        [EV_DRY_DONE]   = { STATE_COOLING, ACT_NONE },
        [EV_COOL_DONE]  = { STATE_IDLE,    ACT_STOP_ALL },
        [EV_UNLOAD_CMD] = { STATE_COOLING, ACT_NONE },
        [EV_BIN_EMPTY]  = { STATE_COOLING, ACT_NONE },
        [EV_OVERHEAT]   = { STATE_IDLE,    ACT_EMERGENCY_OFF }
    },
    [STATE_UNLOAD] = {
        [EV_NONE]       = { STATE_UNLOAD,  ACT_NONE },
        [EV_LOAD]       = { STATE_UNLOAD,  ACT_NONE },
        [EV_BIN_FULL]   = { STATE_UNLOAD,  ACT_NONE },
        [EV_DRY_DONE]   = { STATE_UNLOAD,  ACT_NONE },
        [EV_COOL_DONE]  = { STATE_UNLOAD,  ACT_NONE },
        [EV_UNLOAD_CMD] = { STATE_UNLOAD,  ACT_NONE },
        [EV_BIN_EMPTY]  = { STATE_IDLE,    ACT_STOP_ALL },
        [EV_OVERHEAT]   = { STATE_IDLE,    ACT_EMERGENCY_OFF }
    }
};

state_t fsm_step(state_t s, event_t ev, action_t *act) {
    if (s < 0 || s >= NUM_STATES || ev < 0 || ev >= NUM_EVENTS) {
        if (act != NULL) {
            *act = ACT_NONE;
        }
        return s;
    }

    transition_t tr = table[s][ev];
    if (act != NULL) {
        *act = tr.act;
    }
    return tr.next;
}

const char *fsm_state_name(state_t s) {
    static const char *names[NUM_STATES] = {
        "IDLE", "LOADING", "DRYING", "COOLING", "UNLOAD"
    };
    if (s < 0 || s >= NUM_STATES) {
        return "UNKNOWN";
    }
    return names[s];
}

bool fsm_burner(state_t s, float temp_c, bool was_on) {
    if (s != STATE_DRYING) {
        return false;
    }
    if (temp_c < BURNER_ON_C) {
        return true;
    }
    if (temp_c >= BURNER_OFF_C) {
        return false;
    }
    return was_on;
}

event_t fsm_select_event(state_t s, float temp_c, float rh_pct,
                         bool bin_full, bool bin_empty,
                         bool has_cmd, event_t cmd) {
    if (temp_c > OVERTEMP_C) {
        return EV_OVERHEAT;
    }

    if (s == STATE_DRYING) {
        if (rh_pct < DRY_DONE_RH) {
            return EV_DRY_DONE;
        }
        return EV_NONE;
    }

    if (s == STATE_COOLING) {
        if (temp_c < COOL_DONE_C) {
            return EV_COOL_DONE;
        }
        return EV_NONE;
    }

    if (s == STATE_LOADING && bin_full) {
        return EV_BIN_FULL;
    }

    if (s == STATE_UNLOAD && bin_empty) {
        return EV_BIN_EMPTY;
    }

    if (has_cmd) {
        return cmd;
    }

    return EV_NONE;
}