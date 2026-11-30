#ifndef BEZIER_H
#define BEZIER_H

/* 0x00RRGGBB, same layout as a 32-bit Windows bitmap */
#define RGBC(r, g, b) (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))
#define BLACK RGBC(0, 0, 0)
#define WHITE RGBC(255, 255, 255)

#define MAX_POINTS 16

typedef struct {
    double x, y;
} Point;

/* All drawing goes through this function pointer, main.c sets it
   to draw an N x N square on the screen. */
extern void (*putpixel)(int x, int y, unsigned color);

/* point B(t) of the curve on p[0..count-1], degree n = count - 1 */
typedef void (*BezierFn)(const Point *p, int count, double t, Point *r);

int round_int(double v);
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color);

void bezier_bernstein(const Point *p, int count, double t, Point *r);
void bezier_casteljau(const Point *p, int count, double t, Point *r);
int bezier_steps(const Point *p, int count);
void bezier_draw(BezierFn f, const Point *p, int count, int steps, unsigned color);
void casteljau_lines(const Point *p, int count, double t, const unsigned *colors);

#endif
