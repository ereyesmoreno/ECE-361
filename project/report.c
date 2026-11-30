/*
 * report.c: ECE 361, Fall 2026, Project 23: Grain dryer
 *
 * Implementation of the report module. See report.h. Stub for HW2: no functions yet.
 */
/*
 * report.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Walks records via store_inorder and prints the moving average of exhaust
 * humidity over window W on every 10th reading once W readings are seen.
 */

#include "report.h"
#include <stdlib.h>

typedef struct {
    double *win;
    size_t W;
    size_t seen;
    double sum;
    FILE *out;
} report_ctx_t;

static void visit_record(const record_t *rec, void *raw_ctx) {
    report_ctx_t *ctx = raw_ctx;
    size_t slot = ctx->seen % ctx->W;

    if (ctx->seen >= ctx->W) {
        ctx->sum -= ctx->win[slot];
    }
    ctx->win[slot] = (double)rec->reading.humidity_rh;
    ctx->sum += ctx->win[slot];
    ctx->seen++;

    if (ctx->seen >= ctx->W && (ctx->seen % 10) == 0) {
        fprintf(ctx->out, "reading=%zu avg_rh=%.2f\n",
                ctx->seen, ctx->sum / (double)ctx->W);
    }
}

int report_humidity_moving_avg(const store_t *s, size_t W, FILE *out) {
    if (s == NULL || out == NULL || W == 0) {
        return -1;
    }

    double *win = calloc(W, sizeof *win);
    if (win == NULL) {
        return -1;
    }

    report_ctx_t ctx = {
        .win = win,
        .W = W,
        .seen = 0,
        .sum = 0.0,
        .out = out
    };

    store_inorder(s, visit_record, &ctx);
    free(win);
    return 0;
}
