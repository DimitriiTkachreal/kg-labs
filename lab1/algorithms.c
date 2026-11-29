#include <math.h>
#include <stdlib.h>

#include "algorithms.h"

void (*putpixel)(int x, int y, unsigned color);

static int round_int(double v)
{
    return (int)floor(v + 0.5);
}

/* Symmetric DDA: N = max(|Px|, |Py|),
   x(i+1) = x(i) + Px/N,  y(i+1) = y(i) + Py/N */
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

/* Non-symmetric DDA: step 1 along the major axis,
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

/* Bresenham line, integers only. First octant:
   d1 = 2Py, d2 = 2(Py - Px), E = d1 - Px;
   E > 0: E += d2, y++   otherwise: E += d1.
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

/* color with intensity 0..1 on a white background */
static unsigned shade(unsigned color, double intensity)
{
    int r = (color >> 16) & 255, g = (color >> 8) & 255, b = color & 255;

    r = (int)(255 - (255 - r) * intensity + 0.5);
    g = (int)(255 - (255 - g) * intensity + 0.5);
    b = (int)(255 - (255 - b) * intensity + 0.5);
    return RGBC(r, g, b);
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

/* Bresenham circle. The second octant from (0, R) until x = y,
   the other seven by symmetry.
   D = 3 - 2R;  D <= 0: next is S(x+1, y),   D += 4x + 6
                D >  0: next is T(x+1, y-1), D += 4(x - y) + 10 */
void bresenham_circle(int xc, int yc, int r, unsigned color)
{
    int x = 0, y = r, d = 3 - 2 * r;

    while (x <= y) {
        putpixel(xc + x, yc + y, color);
        putpixel(xc + y, yc + x, color);
        putpixel(xc + y, yc - x, color);
        putpixel(xc + x, yc - y, color);
        putpixel(xc - x, yc - y, color);
        putpixel(xc - y, yc - x, color);
        putpixel(xc - y, yc + x, color);
        putpixel(xc - x, yc + y, color);
        if (d <= 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}
