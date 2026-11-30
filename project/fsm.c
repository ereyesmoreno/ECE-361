/*
 * fsm.c: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * Implementation of the fsm module. See fsm.h. Stub for HW2: no functions yet.
 */
/*
 * fsm.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Implements the grain dryer state machine via a 2D transition table
 * indexed by [state][event], with no chains of if statements.
 */

#include "fsm.h"
#include <stddef.h>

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