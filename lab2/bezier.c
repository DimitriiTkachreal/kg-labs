#include <math.h>
#include <stdlib.h>
#include "bezier.h"

void (*putpixel)(int x, int y, unsigned color);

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

/* B(t) = sum of b(i,n)(t) * P(i),  b(i,n)(t) = C(n,i) t^i (1-t)^(n-i),
   C(n,i) = n! / (i! (n-i)!) */
void bezier_bernstein(const Point *p, int count, double t, Point *r)
{
    double tp[MAX_POINTS], up[MAX_POINTS], c = 1.0, b;
    int n = count - 1, i;

    tp[0] = up[0] = 1.0;
    for (i = 1; i <= n; i++) {
        tp[i] = tp[i - 1] * t;
        up[i] = up[i - 1] * (1.0 - t);
    }
    r->x = r->y = 0.0;
    for (i = 0; i <= n; i++) {
        b = c * tp[i] * up[n - i];
        r->x += b * p[i].x;
        r->y += b * p[i].y;
        c = c * (n - i) / (i + 1);     /* C(n, i+1) */
    }
}

/* Geometric algorithm: P(i)[k] = (1-t) P(i)[k-1] + t P(i+1)[k-1].
   Every side of the polyline is divided in ratio t : (1-t), the new points
   form a polyline with one point less, until one point P(0)[n] is left */
void bezier_casteljau(const Point *p, int count, double t, Point *r)
{
    Point q[MAX_POINTS];
    int k, i;

    for (i = 0; i < count; i++)
        q[i] = p[i];
    for (k = count - 1; k > 0; k--)
        for (i = 0; i < k; i++) {
            q[i].x = (1.0 - t) * q[i].x + t * q[i + 1].x;
            q[i].y = (1.0 - t) * q[i].y + t * q[i + 1].y;
        }
    *r = q[0];
}

/* |B'(t)| <= n * max|P(i+1) - P(i)|, with this number of steps
   two neighbouring points of the curve are at most 1 pixel apart */
int bezier_steps(const Point *p, int count)
{
    double len, max_len = 0.0;
    int i, steps;

    for (i = 0; i + 1 < count; i++) {
        len = hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y);
        if (len > max_len)
            max_len = len;
    }
    steps = (int)ceil((count - 1) * max_len);
    return steps < 1 ? 1 : steps;
}

static int is_near(int x1, int y1, int x2, int y2)
{
    return abs(x2 - x1) <= 1 && abs(y2 - y1) <= 1;
}

/* t goes from 0 to 1 in equal steps, neighbouring points are joined by
   Bresenham lines. A new pixel is kept back until the next one is known:
   if both touch the last drawn pixel, the kept one is a corner of a step
   and is skipped, so the curve is one pixel thick. */
void bezier_draw(BezierFn f, const Point *p, int count, int steps, unsigned color)
{
    Point r;
    int i, x, y, ax, ay, bx = 0, by = 0, kept = 0;

    ax = round_int(p[0].x);
    ay = round_int(p[0].y);
    putpixel(ax, ay, color);
    for (i = 1; i <= steps; i++) {
        f(p, count, (double)i / steps, &r);
        x = round_int(r.x);
        y = round_int(r.y);
        if (kept && x == bx && y == by)
            continue;
        if (kept && !(is_near(ax, ay, bx, by) && is_near(ax, ay, x, y))) {
            bresenham_line(ax, ay, bx, by, color);
            ax = bx;
            ay = by;
        }
        kept = x != ax || y != ay;
        bx = x;
        by = y;
    }
    if (kept)
        bresenham_line(ax, ay, bx, by, color);
}

/* intermediate polylines of the geometric algorithm for one t */
void casteljau_lines(const Point *p, int count, double t, const unsigned *colors)
{
    Point q[MAX_POINTS];
    int k, i, level = 0;

    for (i = 0; i < count; i++)
        q[i] = p[i];
    for (k = count - 1; k > 0; k--, level++) {
        for (i = 0; i < k; i++) {
            q[i].x = (1.0 - t) * q[i].x + t * q[i + 1].x;
            q[i].y = (1.0 - t) * q[i].y + t * q[i + 1].y;
        }
        for (i = 0; i + 1 < k; i++)
            bresenham_line(round_int(q[i].x), round_int(q[i].y),
                           round_int(q[i + 1].x), round_int(q[i + 1].y),
                           colors[level % 4]);
    }
}
