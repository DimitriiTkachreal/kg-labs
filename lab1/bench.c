#include <windows.h>

#include "bench.h"
#include "raster.h"

int bench_set[BENCH_SEGS][4];

static unsigned raster[BENCH_SIZE + 1][BENCH_SIZE + 1];
static volatile unsigned long pixel_count;

static void put_none(int x, int y, unsigned c)
{
    (void)x; (void)y; (void)c;
    pixel_count++;
}

static void put_memory(int x, int y, unsigned c)
{
    raster[y][x] = c;
}

double now_sec(void)
{
    LARGE_INTEGER f, c;

    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}

/* fixed seed, so every run uses the same segments */
void bench_make_set(void)
{
    unsigned s = 1;
    int i, j;

    for (i = 0; i < BENCH_SEGS; i++)
        for (j = 0; j < 4; j++) {
            s = s * 1103515245u + 12345u;
            bench_set[i][j] = (int)((s >> 16) % (BENCH_SIZE + 1));
        }
}

void bench_draw_set(LineFn f)
{
    int i;

    for (i = 0; i < BENCH_SEGS; i++)
        f(bench_set[i][0], bench_set[i][1], bench_set[i][2], bench_set[i][3], BLACK);
}

static double best_time(LineFn f, int k)
{
    double best = 1e30, t0, t;
    int tr, i;

    for (tr = 0; tr < BENCH_TRIES; tr++) {
        t0 = now_sec();
        for (i = 0; i < k; i++)
            bench_draw_set(f);
        t = now_sec() - t0;
        if (t < best)
            best = t;
    }
    return best;
}

void bench_memory(BenchResult res[NALG], int k)
{
    PutPixelFn saved = putpixel;
    int a;

    bench_make_set();
    for (a = 0; a < NALG; a++) {
        putpixel = put_none;
        pixel_count = 0;
        bench_draw_set(line_algs[a]);
        res[a].pixels = pixel_count;
        res[a].t_none = best_time(line_algs[a], k);

        putpixel = put_memory;
        res[a].t_memory = best_time(line_algs[a], k);
    }
    putpixel = saved;
}
