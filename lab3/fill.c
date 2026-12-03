#include <math.h>
#include <stdlib.h>
#include "fill.h"

unsigned *raster;
int raster_w, raster_h;
FillStats stats;

static unsigned fill_color;
static long depth;

/* ============================================================ raster */

void putpixel(int x, int y, unsigned color)
{
    if (x >= 0 && y >= 0 && x < raster_w && y < raster_h)
        raster[y * raster_w + x] = color;
}

/* a pixel outside the raster is taken as contour, so no fill goes out */
unsigned getpixel(int x, int y)
{
    stats.reads++;
    if (x < 0 || y < 0 || x >= raster_w || y >= raster_h)
        return BOUND;
    return raster[y * raster_w + x];
}

static void fill_pixel(int x, int y)
{
    stats.pixels++;
    putpixel(x, y, fill_color);
}

static int is_bound(int x, int y)
{
    return getpixel(x, y) == BOUND;
}

/* not on the contour and not filled yet */
static int is_free(int x, int y)
{
    unsigned c = getpixel(x, y);

    return c != BOUND && c != fill_color;
}

int round_int(double v)
{
    return (int)floor(v + 0.5);
}

/* Bresenham line from lab 1 */
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color)
{
    int px = abs(x2 - x1), py = abs(y2 - y1);
    int sx = x2 >= x1 ? 1 : -1, sy = y2 >= y1 ? 1 : -1;
    int x = x1, y = y1, d1, d2, e, i;

    putpixel(x1, y1, color);
    if (px >= py) {
        d1 = py << 1;
        d2 = (py - px) << 1;
        e = d1 - px;
        for (i = 0; i < px; i++) {
            x += sx;
            if (e > 0) {
                e += d2;
                y += sy;
            } else {
                e += d1;
            }
            putpixel(x, y, color);
        }
    } else {
        d1 = px << 1;
        d2 = (px - py) << 1;
        e = d1 - py;
        for (i = 0; i < py; i++) {
            y += sy;
            if (e > 0) {
                e += d2;
                x += sx;
            } else {
                e += d1;
            }
            putpixel(x, y, color);
        }
    }
}

/* every loop as a closed polyline */
void draw_region(const Region *r, unsigned color)
{
    int k, i, j;

    for (k = 0; k < r->nloops; k++)
        for (i = r->start[k]; i < r->start[k + 1]; i++) {
            j = i + 1 < r->start[k + 1] ? i + 1 : r->start[k];
            bresenham_line(r->x[i], r->y[i], r->x[j], r->y[j], color);
        }
}

void region_box(const Region *r, int *xmin, int *ymin, int *xmax, int *ymax)
{
    int i, n = r->start[r->nloops];

    *xmin = *xmax = r->x[0];
    *ymin = *ymax = r->y[0];
    for (i = 1; i < n; i++) {
        if (r->x[i] < *xmin) *xmin = r->x[i];
        if (r->x[i] > *xmax) *xmax = r->x[i];
        if (r->y[i] < *ymin) *ymin = r->y[i];
        if (r->y[i] > *ymax) *ymax = r->y[i];
    }
}

static void start_fill(unsigned color)
{
    stats.pixels = stats.reads = stats.calls = stats.max_depth = stats.errors = 0;
    fill_color = color;
    depth = 0;
}

/* =========================================== 1. recursive seed fill */

/* Pixel_Fill(x, y, bound, new): 4-connected region given by its border */
static void pixel_fill_rec(int x, int y)
{
    stats.calls++;
    if (!is_free(x, y))
        return;
    if (++depth > stats.max_depth)
        stats.max_depth = depth;
    fill_pixel(x, y);
    pixel_fill_rec(x + 1, y);
    pixel_fill_rec(x, y + 1);
    pixel_fill_rec(x, y - 1);
    pixel_fill_rec(x - 1, y);
    depth--;
}

void pixel_fill(const Region *r, unsigned color)
{
    start_fill(color);
    pixel_fill_rec(r->seed_x, r->seed_y);
}

/* ======================================== 2. line by line seed fill */

/* Line_Fill(x, y): the largest interval [xl, xr] of row y that contains
   (x, y) is filled, then every free pixel above and below the interval
   is a seed for the same function */
static void line_fill_rec(int x, int y)
{
    int xl = x, xr = x, i;

    stats.calls++;
    if (++depth > stats.max_depth)
        stats.max_depth = depth;
    while (is_free(xl - 1, y))
        xl--;
    while (is_free(xr + 1, y))
        xr++;
    for (i = xl; i <= xr; i++)
        fill_pixel(i, y);
    for (i = xl; i <= xr; i++)
        if (is_free(i, y + 1))
            line_fill_rec(i, y + 1);
    for (i = xl; i <= xr; i++)
        if (is_free(i, y - 1))
            line_fill_rec(i, y - 1);
    depth--;
}

void line_fill(const Region *r, unsigned color)
{
    start_fill(color);
    if (is_free(r->seed_x, r->seed_y))
        line_fill_rec(r->seed_x, r->seed_y);
}

/* ===================================================== 3. parity */

/* Link(x, y, up, down): x is the first pixel of a run of contour pixels
   on row y. up and down are the numbers of contour pieces that leave the
   run upwards and downwards. On return x is the first pixel after the run. */
static void link(int *x, int y, int *up, int *down)
{
    int cx = *x;

    *up = *down = 0;
    if (is_bound(cx - 1, y + 1))
        (*up)++;
    if (is_bound(cx - 1, y - 1))
        (*down)++;
    while (is_bound(cx, y)) {
        if (is_bound(cx, y + 1) && !is_bound(cx - 1, y + 1))
            (*up)++;
        if (is_bound(cx, y - 1) && !is_bound(cx - 1, y - 1))
            (*down)++;
        cx++;
    }
    if (!is_bound(cx - 1, y + 1) && is_bound(cx, y + 1))
        (*up)++;
    if (!is_bound(cx - 1, y - 1) && is_bound(cx, y - 1))
        (*down)++;
    *x = cx;
}

/* Every row of the box (xmin, ymin) - (xmax, ymax) is scanned from left to
   right. The counter l is the number of contour crossings to the left of
   the pixel, a pixel is inside when l is odd. A run with up = down = 1 is a
   crossing, (2, 0) and (0, 2) are local extrema and are not counted. */
void parity_fill(const Region *r, unsigned color)
{
    int xmin, ymin, xmax, ymax, x, y, l, up, down;

    start_fill(color);
    region_box(r, &xmin, &ymin, &xmax, &ymax);
    for (y = ymin; y <= ymax; y++) {
        l = 0;
        x = xmin;
        while (x <= xmax) {
            if (!is_bound(x, y)) {
                if (l & 1)
                    fill_pixel(x, y);
                x++;
            } else {
                link(&x, y, &up, &down);
                if (up == 1 && down == 1)
                    l++;
                if (up + down != 2)
                    stats.errors++;
            }
        }
    }
}

/* ============================================================ 4. YX */

/* For every row y from ymin to ymax the crossings of all edges with the
   line y are found and sorted, then intervals (x0, x1), (x2, x3), ... are
   filled. An edge takes the rows ymin <= y < ymax: a vertex with
   (y[i-1] - y[i]) * (y[i+1] - y[i]) < 0 is counted once, a local minimum
   twice, a local maximum not at all, horizontal edges are skipped.
   The intervals cover the contour pixels, so the contour is drawn again. */
void yx_fill(const Region *r, unsigned color)
{
    static double xs[MAX_VERTS];
    int xmin, ymin, xmax, ymax, y, k, i, j, n, x, xa, xb;
    int y1, y2;
    double t;

    start_fill(color);
    region_box(r, &xmin, &ymin, &xmax, &ymax);
    for (y = ymin; y <= ymax; y++) {
        n = 0;
        for (k = 0; k < r->nloops; k++)
            for (i = r->start[k]; i < r->start[k + 1]; i++) {
                j = i + 1 < r->start[k + 1] ? i + 1 : r->start[k];
                y1 = r->y[i];
                y2 = r->y[j];
                if (y1 == y2)
                    continue;
                if ((y1 <= y && y < y2) || (y2 <= y && y < y1))
                    xs[n++] = r->x[i] + (double)(y - y1) * (r->x[j] - r->x[i]) / (y2 - y1);
            }
        for (i = 1; i < n; i++) {        /* insertion sort, n is small */
            t = xs[i];
            for (j = i - 1; j >= 0 && xs[j] > t; j--)
                xs[j + 1] = xs[j];
            xs[j + 1] = t;
        }
        for (i = 0; i + 1 < n; i += 2) {
            xa = (int)ceil(xs[i]);
            xb = (int)floor(xs[i + 1]);
            for (x = xa; x <= xb; x++)
                fill_pixel(x, y);
        }
    }
    draw_region(r, BOUND);
}
