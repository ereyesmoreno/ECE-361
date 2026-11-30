/*
 * report.h: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * The report module computes the moving average of the exhaust humidity
 * over a window of W = 30 readings, printed every 10th reading once the
 * window is full (report Q5). It reads the store through store.h only.
 *
 * Stub for HW2: no functions yet.
 */
/*
 * report.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Computes and prints the moving average of exhaust humidity over a window
 * of W readings every 10th reading once the window is full, reading through
 * store.h only.
 */

#ifndef REPORT_H
#define REPORT_H

#include <stddef.h>
#include <stdio.h>
#include "store.h"

/*
 * Takes: s, pointer to store, window size W, and output stream out.
 * Returns: 0 on success, -1 if s is NULL, out is NULL, or W == 0.
 * Assumes: s holds records ordered by timestamp; reads s via store.h only.
 */
int report_humidity_moving_avg(const store_t *s, size_t W, FILE *out);

#endif /* REPORT_H */