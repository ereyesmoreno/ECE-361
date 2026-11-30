/*
 * fsm.h: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * The fsm module is the dryer's state machine: an enum for the five states
 * (IDLE, LOADING, DRYING, COOLING, UNLOAD), an enum for the events (LOAD,
 * UNLOAD_CMD, BIN_FULL, BIN_EMPTY, the temperature and humidity
 * thresholds), and a transition table indexed by state and event that gives
 * the next state and the action (auger, burner, fan).
 *
 * Stub for HW2: no functions yet.
 */
/*
 * fsm.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Defines the five dryer states, events, actions, and the transition-table
 * step function for the batch grain dryer process sequencer.
 */

#ifndef FSM_H
#define FSM_H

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

#endif /* FSM_H */