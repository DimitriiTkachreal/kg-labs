#include <math.h>
#include <stdlib.h>

#include "line.h"
#include "raster.h"

const LineFn line_algs[NALG] = { dda_sym, dda_asym, bresenham_line, wu_line };
const char *const line_alg_names[NALG] = { "DDA (symmetric)", "DDA (simple)",
                                           "Bresenham", "Wu" };

static int round_int(double v)
{
    return (int)floor(v + 0.5);
}

/* Symmetric DDA: N = max(|Px|, |Py|), both coordinates step by Px/N, Py/N */
void dda_sym(int x1, int y1, int x2, int y2, unsigned color)
{
    int px = x2 - x1, py = y2 - y1;
    int n = abs(px) > abs(py) ? abs(px) : abs(py);
    double x = x1, y = y1, dx, dy;
    int i;

    putpixel(x1, y1, color);
    if (n == 0)
        return;
    dx = (double)px / n;
    dy = (double)py / n;
    for (i = 0; i < n; i++) {
        x += dx;
        y += dy;
        putpixel(round_int(x), round_int(y), color);
    }
}

/* Simple (non-symmetric) DDA: step 1 along the major axis,
   Py/Px (or Px/Py) along the other one */
void dda_asym(int x1, int y1, int x2, int y2, unsigned color)
{
    int px = x2 - x1, py = y2 - y1;
    int x = x1, y = y1;
    double xf = x1, yf = y1, k;

    putpixel(x1, y1, color);
    if (abs(px) >= abs(py)) {
        if (px == 0)
            return;
        k = (double)py / abs(px);
        while (x != x2) {
            x += px > 0 ? 1 : -1;
            yf += k;
            putpixel(x, round_int(yf), color);
        }
    } else {
        k = (double)px / abs(py);
        while (y != y2) {
            y += py > 0 ? 1 : -1;
            xf += k;
            putpixel(round_int(xf), y, color);
        }
    }
}

/* Bresenham, integers only. First octant:
   d1 = 2Py, d2 = 2(Py - Px), E = d1 - Px;
   E > 0: E += d2, y++   else: E += d1.
   Other octants: swap the axes and use step signs sx, sy. */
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

static void wu_plot(int steep, int x, int y, unsigned color, double intensity)
{
    if (steep)
        putpixel(y, x, shade(color, intensity));
    else
        putpixel(x, y, shade(color, intensity));
}

/* Wu: two pixels per step along the major axis,
   (x, [y]) with intensity 1 - {y} and (x, [y] + 1) with intensity {y} */
void wu_line(int x1, int y1, int x2, int y2, unsigned color)
{
    int steep = abs(y2 - y1) > abs(x2 - x1);
    int t, x, yi;
    double k, y, f;

    if (steep) {
        t = x1; x1 = y1; y1 = t;
        t = x2; x2 = y2; y2 = t;
    }
    if (x1 > x2) {
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }
    k = (x2 != x1) ? (double)(y2 - y1) / (x2 - x1) : 0.0;

    /* endpoints have integer coordinates */
    wu_plot(steep, x1, y1, color, 1.0);
    wu_plot(steep, x2, y2, color, 1.0);

    y = y1 + k;
    for (x = x1 + 1; x < x2; x++) {
        yi = (int)floor(y);
        f = y - yi;
        wu_plot(steep, x, yi, color, 1.0 - f);
        wu_plot(steep, x, yi + 1, color, f);
        y += k;
    }
}
