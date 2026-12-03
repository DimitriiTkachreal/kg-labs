#ifndef FRACTAL_H
#define FRACTAL_H

/* 0x00RRGGBB, same layout as a 32-bit Windows bitmap */
#define RGBC(r, g, b) (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))
#define BLACK RGBC(0, 0, 0)
#define WHITE RGBC(255, 255, 255)

typedef struct {
    long segments;    /* drawn line segments */
    long pixels;      /* putpixel calls */
    long calls;       /* calls of a recursive function */
    long points;      /* points of an iterated function system */
    long inside;      /* Julia / Mandelbrot: pixels that did not leave the circle */
} FracStats;

/* raster of logical pixels, (0, 0) is the lower left pixel, y goes up */
extern unsigned *raster;
extern int raster_w, raster_h;
extern FracStats stats;

void putpixel(int x, int y, unsigned color);
int round_int(double v);
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color);
void reset_stats(void);

/* every fractal is drawn in the box x0 <= x < x0 + w, y0 <= y < y0 + h */
typedef struct { int x0, y0, w, h; } Box;

/* area of the complex plane: (cx, cy) is the centre, d is the size of one pixel */
typedef struct { double cx, cy, d; } Plane;

void cantor(Box b, int p);
void koch_curve(Box b, int p);
void koch_snowflake(Box b, int p);
void minkowski_island(Box b, int p);
void ice_square(Box b, int p);
void tree(Box b, int num, double alpha_deg, double beta_deg);
void sierpinski_carpet(Box b, int p);
void sierpinski_napkin(Box b, int p);
void julia(Box b, Plane pl, int kmax, double a, double bb);
void mandelbrot(Box b, Plane pl, int kmax);
void height_map(int n, double hurst, unsigned seed);
void height_map_2d(Box b);
void height_map_3d(Box b, double zscale);
void fern(Box b, long n);

/* tree constants (Matsenko, procedure branch) */
#define TREE_K    0.3
#define TREE_K1   0.4
#define TREE_LMIN 9.0

#endif
