/*
 * clock.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Formats a timestamp in UTC with gmtime and strftime. See clock.h.
 */

#include "clock.h"

int clock_format(time_t t, char *buf, size_t n) {
    if (buf == NULL || n < CLOCK_STR_LEN) {
        return -1;
    }
    struct tm *utc = gmtime(&t);            /* UTC: same on every computer */
    if (utc == NULL) {
        return -1;
    }
    char tmp[CLOCK_STR_LEN];
    if (strftime(tmp, sizeof tmp, "%Y-%m-%d %H:%M:%S", utc) == 0) {
        return -1;
    }
    for (size_t i = 0; i < CLOCK_STR_LEN; i++) {   /* copy only on success */
        buf[i] = tmp[i];
    }
    return 0;
}
