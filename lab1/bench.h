#ifndef BENCH_H
#define BENCH_H

#include "line.h"

#define BENCH_SEGS  1000   /* segments in the test set */
#define BENCH_SIZE  200    /* segments fit in BENCH_SIZE x BENCH_SIZE */
#define BENCH_TRIES 3      /* best of N runs */

typedef struct {
    unsigned long pixels;  /* pixels per one pass over the set */
    double t_none;         /* seconds for K passes, putpixel does nothing */
    double t_memory;       /* seconds for K passes, writing to a memory raster */
    double t_screen;       /* seconds for K passes, drawn to the window */
} BenchResult;

extern int bench_set[BENCH_SEGS][4];

double now_sec(void);
void bench_make_set(void);
void bench_draw_set(LineFn f);
void bench_memory(BenchResult res[NALG], int k);

#endif
