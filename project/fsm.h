/*
 * fsm.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Defines the five dryer states, events, actions, and the transition-table
 * step function for the batch grain dryer process sequencer.
 */

#ifndef FSM_H
#define FSM_H

#include <stdbool.h>

typedef enum {
    STATE_IDLE = 0,
    STATE_LOADING,
    STATE_DRYING,
    STATE_COOLING,
    STATE_UNLOAD,
    NUM_STATES
} state_t;

typedef enum {
    EV_NONE = 0,
    EV_LOAD,
    EV_BIN_FULL,
    EV_DRY_DONE,
    EV_COOL_DONE,
    EV_UNLOAD_CMD,
    EV_BIN_EMPTY,
    EV_OVERHEAT,
    NUM_EVENTS
} event_t;

typedef enum {
    ACT_NONE = 0,
    ACT_START_LOAD,
    ACT_START_DRY,
    ACT_START_COOL,
    ACT_START_UNLOAD,
    ACT_STOP_ALL,
    ACT_EMERGENCY_OFF
} action_t;
/*
 * Takes: current state s, event ev, and optional output pointer act.
 * Returns: the next state from the transition table (leaves state unchanged
 *          if s or ev is out of range).
 * Assumes: s and ev are valid enum values.
 */
state_t fsm_step(state_t s, event_t ev, action_t *act);

/*
 * Takes: state s.
 * Returns: human-readable uppercase state name (e.g. "IDLE").
 * Assumes: s is a valid state_t value.
 */
const char *fsm_state_name(state_t s);

/*
 * Takes: current dryer state s, temperature temp_c in Celsius, and previous
 *        burner state was_on.
 * Returns: true if the burner should be on after this tick, false otherwise.
 * Assumes: outside STATE_DRYING the burner is off; inside STATE_DRYING it
 *          turns on below 58.0 C, turns off at or above 60.0 C, and keeps
 *          was_on between 58.0 C and 60.0 C.
 */
bool fsm_burner(state_t s, float temp_c, bool was_on);

/*
 * Takes: current state s, temperature temp_c in Celsius, relative humidity
 *        rh_pct in percent, bin level flags bin_full and bin_empty, and
 *        queued command flag has_cmd with command event cmd.
 * Returns: at most one event_t for the current tick in priority order.
 * Assumes: s and cmd are valid enum values; rh_pct matches reading_t.
 */
event_t fsm_select_event(state_t s, float temp_c, float rh_pct,
                         bool bin_full, bool bin_empty,
                         bool has_cmd, event_t cmd);

#endif /* FSM_H */