/*
 * clock.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * The device clock: a time_t (seconds since the Unix epoch, UTC), printed
 * as "YYYY-MM-DD HH:MM:SS". The clock is the scenario start plus the tick.
 */

#ifndef CLOCK_H
#define CLOCK_H

#include <stddef.h>
#include <time.h>

#define CLOCK_STR_LEN 20   /* "2026-10-06 08:00:46" is 19 characters + '\0' */

/*
 * Takes: t, a timestamp; buf and n, where to write the text.
 * Returns: 0, with buf holding t in UTC as "YYYY-MM-DD HH:MM:SS";
 *          -1 if buf is NULL, n < CLOCK_STR_LEN, or t cannot be converted
 *          (then buf is unchanged).
 * Assumes: nothing; uses gmtime, so the result is the same in every time zone.
 */
int clock_format(time_t t, char *buf, size_t n);

#endif /* CLOCK_H */
