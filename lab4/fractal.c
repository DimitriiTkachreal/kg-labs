#include <math.h>
#include <stdlib.h>
#include "fractal.h"

#define PI 3.14159265358979323846

unsigned *raster;
int raster_w, raster_h;
FracStats stats;

/* ============================================================ raster */

void putpixel(int x, int y, unsigned color)
{
    stats.pixels++;
    if (x >= 0 && y >= 0 && x < raster_w && y < raster_h)
        raster[y * raster_w + x] = color;
}

int round_int(double v)
{
    return (int)floor(v + 0.5);
}

void reset_stats(void)
{
    stats.segments = stats.pixels = stats.calls = stats.points = stats.inside = 0;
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

static void segment(double x1, double y1, double x2, double y2, unsigned color)
{
    stats.segments++;
    bresenham_line(round_int(x1), round_int(y1), round_int(x2), round_int(y2), color);
}

/* own fill of a rectangle and of a triangle, row by row */
static void fill_rect(int x0, int y0, int w, int h, unsigned color)
{
    int x, y;

    for (y = y0; y < y0 + h; y++)
        for (x = x0; x < x0 + w; x++)
            putpixel(x, y, color);
}

/* triangle with a horizontal base (xl, yb) - (xr, yb) and apex (xa, ya), ya > yb */
static void fill_triangle(double xl, double xr, double yb, double xa, double ya, unsigned color)
{
    int y, x, y0 = round_int(yb), y1 = round_int(ya) - 1, xa0, xa1;
    double t;

    for (y = y0; y <= y1; y++) {
        t = (y + 0.5 - yb) / (ya - yb);
        xa0 = round_int(xl + (xa - xl) * t);
        xa1 = round_int(xr + (xa - xr) * t) - 1;
        for (x = xa0; x <= xa1; x++)
            putpixel(x, y, color);
    }
}

/* ======================================================= Cantor set */
/* level 0 is the whole segment, each next level drops the middle third
   of every segment of the previous level */

#define CANTOR_COLOR RGBC(255, 210, 80)

static void cantor_seg(double x, double len, int level, int p, double ytop)
{
    int y, th = 8, gap = 30;

    stats.calls++;
    stats.segments++;
    y = round_int(ytop) - level * gap;
    fill_rect(round_int(x), y - th, round_int(x + len) - round_int(x), th, CANTOR_COLOR);
    if (level == p)
        return;
    cantor_seg(x, len / 3, level + 1, p, ytop);
    cantor_seg(x + 2 * len / 3, len / 3, level + 1, p, ytop);
}

void cantor(Box b, int p)
{
    double len = 486;     /* 2 * 3^5, ends of segments are whole pixels up to p = 5 */

    cantor_seg(b.x0 + (b.w - len) / 2, len, 0, p, b.y0 + b.h - 20);
}

/* ===================================================== Koch family */
/* Every segment AB of the base is replaced by a fragment: a polyline
   through points P = A + t (B - A) + h n, n = (B - A) turned by 90 degrees
   to the left. The same is done with every segment of the fragment, p times. */

typedef struct { double t, h; } FragPt;

static void koch_seg(double ax, double ay, double bx, double by,
                     const FragPt *f, int nf, int p, unsigned color)
{
    double dx = bx - ax, dy = by - ay, px = ax, py = ay, qx, qy;
    int i;

    stats.calls++;
    if (p == 0) {
        segment(ax, ay, bx, by, color);
        return;
    }
    for (i = 0; i < nf; i++) {
        qx = ax + f[i].t * dx - f[i].h * dy;
        qy = ay + f[i].t * dy + f[i].h * dx;
        koch_seg(px, py, qx, qy, f, nf, p - 1, color);
        px = qx;
        py = qy;
    }
    koch_seg(px, py, bx, by, f, nf, p - 1, color);
}

/* closed base polygon, vertices go clockwise, so the left side is outside */
static void koch_polygon(const double *x, const double *y, int n,
                         const FragPt *f, int nf, int p, unsigned color)
{
    int i;

    for (i = 0; i < n; i++)
        koch_seg(x[i], y[i], x[(i + 1) % n], y[(i + 1) % n], f, nf, p, color);
}

#define S3 1.7320508075688772
static const FragPt koch_frag[3] = { {1.0 / 3, 0}, {0.5, S3 / 6}, {2.0 / 3, 0} };

void koch_curve(Box b, int p)
{
    double len = b.w - 20, x = b.x0 + 10, y = b.y0 + b.h / 2 - len * S3 / 12;

    koch_seg(x, y, x + len, y, koch_frag, 3, p, RGBC(120, 220, 255));
}

void koch_snowflake(Box b, int p)
{
    double cx = b.x0 + b.w / 2.0, cy = b.y0 + b.h / 2.0;
    double r = b.h * 0.48;        /* radius of the base triangle, the flake fits in [-r, r] */
    double x[3], y[3];
    int i;

    for (i = 0; i < 3; i++) {             /* top, lower right, lower left: clockwise */
        x[i] = cx + r * cos(PI / 2 - i * 2 * PI / 3);
        y[i] = cy + r * sin(PI / 2 - i * 2 * PI / 3);
    }
    koch_polygon(x, y, 3, koch_frag, 3, p, RGBC(200, 230, 255));
}

static void square_base(Box b, double s, double *x, double *y)
{
    double x0 = b.x0 + (b.w - s) / 2, y0 = b.y0 + (b.h - s) / 2;

    x[0] = x0;     y[0] = y0 + s;       /* clockwise from the upper left corner */
    x[1] = x0 + s; y[1] = y0 + s;
    x[2] = x0 + s; y[2] = y0;
    x[3] = x0;     y[3] = y0;
}

/* Minkowski island: base - square, fragment - 8 segments of length 1/4 */
void minkowski_island(Box b, int p)
{
    static const FragPt f[7] = {
        {0.25, 0}, {0.25, 0.25}, {0.5, 0.25}, {0.5, 0}, {0.5, -0.25}, {0.75, -0.25}, {0.75, 0}
    };
    double x[4], y[4];

    square_base(b, b.h * 0.62, x, y);
    koch_polygon(x, y, 4, f, 7, p, RGBC(255, 200, 120));
}

/* Matsenko: base - unit square, fragment points (0.47; 0), (0.5; 0.47), (0.53; 0),
   the spike goes into the square */
void ice_square(Box b, int p)
{
    static const FragPt f[3] = { {0.47, 0}, {0.5, -0.47}, {0.53, 0} };
    double x[4], y[4];

    square_base(b, b.h - 10, x, y);
    koch_polygon(x, y, 4, f, 3, p, RGBC(170, 230, 255));
}

/* ===================================================== fractal tree */
/* procedure branch from Matsenko, 10.3 */

static double sa, ca, sb, cb;

static unsigned tree_color(double len2)
{
    double l = sqrt(len2);

    if (l > 40) return RGBC(150, 100, 50);       /* trunk */
    if (l > 15) return RGBC(120, 160, 60);
    return RGBC(80, 220, 80);                     /* leaves */
}

static void branch(double x1, double y1, double x2, double y2, int num)
{
    double x3, y3, x4, y4, x5, y5, x6, y6, x7, y7;
    double len2 = (x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2);

    stats.calls++;
    if (num == 0 || len2 <= TREE_LMIN)
        return;
    x3 = (x2 - x1) * ca - (y2 - y1) * sa + x1;
    y3 = (x2 - x1) * sa + (y2 - y1) * ca + y1;
    x4 = (1 - TREE_K) * x1 + TREE_K * x3;            /* branch point */
    y4 = (1 - TREE_K) * y1 + TREE_K * y3;
    x5 = (1 - TREE_K1) * x3 + TREE_K1 * x4;
    y5 = (1 - TREE_K1) * y3 + TREE_K1 * y4;
    x6 = (x5 - x4) * cb - (y5 - y4) * sb + x4;       /* ends of branches */
    y6 = (x5 - x4) * sb + (y5 - y4) * cb + y4;
    x7 = (x5 - x4) * cb + (y5 - y4) * sb + x4;
    y7 = -(x5 - x4) * sb + (y5 - y4) * cb + y4;
    segment(x1, y1, x4, y4, tree_color(len2));       /* trunk */
    branch(x4, y4, x3, y3, num);                     /* trunk goes on */
    branch(x4, y4, x6, y6, num - 1);                 /* right branch */
    branch(x4, y4, x7, y7, num - 1);                 /* left branch */
}

void tree(Box b, int num, double alpha_deg, double beta_deg)
{
    double x1 = b.x0 + b.w / 2.0, y1 = b.y0 + 2;

    sa = sin(alpha_deg * PI / 180);
    ca = cos(alpha_deg * PI / 180);
    sb = sin(beta_deg * PI / 180);
    cb = cos(beta_deg * PI / 180);
    branch(x1, y1, x1, y1 + b.h - 8, num);
}

/* ======================================================= Sierpinski */

#define CARPET_COLOR RGBC(240, 240, 240)

/* square of side s is cut into 9, the middle one is dropped */
static void carpet(int x, int y, int s, int p)
{
    int i, j, t = s / 3;

    stats.calls++;
    if (p == 0) {
        fill_rect(x, y, s, s, CARPET_COLOR);
        return;
    }
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++)
            if (i != 1 || j != 1)
                carpet(x + i * t, y + j * t, t, p - 1);
}

void sierpinski_carpet(Box b, int p)
{
    int s = 243;          /* 3^5, every square has whole sides up to p = 5 */

    carpet(b.x0 + (b.w - s) / 2, b.y0 + (b.h - s) / 2, s, p);
}

#define NAPKIN_COLOR RGBC(255, 140, 90)

/* triangle is cut by its midlines into 4, the middle one is dropped */
static void napkin(double xl, double xr, double yb, int p)
{
    double s = xr - xl, h = s * S3 / 2, xm = (xl + xr) / 2;

    stats.calls++;
    if (p == 0) {
        fill_triangle(xl, xr, yb, xm, yb + h, NAPKIN_COLOR);
        return;
    }
    napkin(xl, xm, yb, p - 1);
    napkin(xm, xr, yb, p - 1);
    napkin((xl + xm) / 2, (xm + xr) / 2, yb + h / 2, p - 1);
}

void sierpinski_napkin(Box b, int p)
{
    double s = 2 * (b.h - 10) / S3;

    napkin(b.x0 + (b.w - s) / 2, b.x0 + (b.w + s) / 2, b.y0 + 5, p);
}

/* ================================================ Julia, Mandelbrot */
/* x(k+1) = x(k)^2 - y(k)^2 + a, y(k+1) = 2 x(k) y(k) + b,
   k is the number of iterations until x^2 + y^2 > 4, at most Kmax */

static int escape(double x, double y, double a, double b, int kmax)
{
    double x2, y2;
    int k = 0;

    while (k < kmax) {
        x2 = x * x;
        y2 = y * y;
        if (x2 + y2 > 4)
            break;
        y = 2 * x * y + b;
        x = x2 - y2 + a;
        k++;
    }
    return k;
}

static unsigned julia_color(int k, int kmax)
{
    int g;

    if (k == kmax) {
        stats.inside++;
        return BLACK;
    }
    g = 20 + (k % 16) * 15;              /* 16 grey levels, k mod 16 */
    return RGBC(g, g, g);
}

static unsigned mandel_color(int k, int kmax)
{
    static const unsigned pal[16] = {
        RGBC(10, 30, 10), RGBC(14, 45, 14), RGBC(18, 60, 18), RGBC(22, 78, 22),
        RGBC(28, 98, 26), RGBC(36, 120, 30), RGBC(46, 145, 36), RGBC(60, 170, 44),
        RGBC(80, 195, 56), RGBC(110, 215, 70), RGBC(150, 230, 90), RGBC(200, 240, 120),
        RGBC(230, 160, 220), RGBC(190, 110, 200), RGBC(120, 80, 170), RGBC(60, 120, 60)
    };

    if (k == kmax) {
        stats.inside++;
        return BLACK;
    }
    return pal[k % 16];
}

/* coordinates of pixel (i, j) of the box on the plane */
static double plane_x(Box b, Plane pl, int i) { return pl.cx + (i - (b.w - 1) / 2.0) * pl.d; }
static double plane_y(Box b, Plane pl, int j) { return pl.cy + (j - (b.h - 1) / 2.0) * pl.d; }

/* point z0 = x0 + i y0 is the pixel, c = a + i b is fixed;
   with the centre at 0 the set is symmetric about the origin,
   so the upper half is computed and copied to the lower half */
void julia(Box b, Plane pl, int kmax, double a, double bb)
{
    int i, j, k, half = pl.cx == 0 && pl.cy == 0;
    int jmax = half ? (b.h + 1) / 2 : b.h;
    unsigned c;

    for (j = 0; j < jmax; j++)
        for (i = 0; i < b.w; i++) {
            k = escape(plane_x(b, pl, i), plane_y(b, pl, b.h - 1 - j), a, bb, kmax);
            stats.points++;
            c = julia_color(k, kmax);
            putpixel(b.x0 + i, b.y0 + b.h - 1 - j, c);
            if (half && j != b.h - 1 - j) {
                if (k == kmax)
                    stats.inside++;
                putpixel(b.x0 + b.w - 1 - i, b.y0 + j, c);
            }
        }
}

/* c = a + i b is the pixel, z0 = 0, so z1 = c: x0 = a, y0 = b */
void mandelbrot(Box b, Plane pl, int kmax)
{
    double a, bb;
    int i, j, k;

    for (j = 0; j < b.h; j++)
        for (i = 0; i < b.w; i++) {
            a = plane_x(b, pl, i);
            bb = plane_y(b, pl, j);
            k = escape(a, bb, a, bb, kmax);
            stats.points++;
            putpixel(b.x0 + i, b.y0 + j, mandel_color(k, kmax));
        }
}

/* ======================================================= height map */
/* diamond-square: the grid (2^n + 1) x (2^n + 1), every new point is the
   mean of its neighbours plus a random shift, the shift is multiplied
   by 2^-H after every step */

#define MAP_MAX 257

static float map[MAP_MAX * MAP_MAX];
static int map_n;                 /* side of the grid, 2^n + 1 */
static unsigned rnd_state;

/* linear congruential generator, the same map for the same seed */
static double rnd(void)
{
    rnd_state = rnd_state * 1103515245u + 12345u;
    return ((rnd_state >> 8) & 0xFFFF) / 32767.5 - 1.0;      /* -1 .. 1 */
}

#define M(x, y) map[(y) * map_n + (x)]

void height_map(int n, double hurst, unsigned seed)
{
    int size = 1 << n, step, half, x, y, cnt;
    double amp = 1, s, lo, hi;

    map_n = size + 1;
    rnd_state = seed;
    M(0, 0) = (float)(rnd() * amp);
    M(size, 0) = (float)(rnd() * amp);
    M(0, size) = (float)(rnd() * amp);
    M(size, size) = (float)(rnd() * amp);
    for (step = size; step > 1; step = half) {
        half = step / 2;
        amp *= pow(2, -hurst);
        /* diamond: centre of a square */
        for (y = half; y < size; y += step)
            for (x = half; x < size; x += step)
                M(x, y) = (float)((M(x - half, y - half) + M(x + half, y - half) +
                                   M(x - half, y + half) + M(x + half, y + half)) / 4 + rnd() * amp);
        /* square: middle of an edge */
        for (y = 0; y <= size; y += half)
            for (x = (y + half) % step; x <= size; x += step) {
                s = 0;
                cnt = 0;
                if (x >= half)        { s += M(x - half, y); cnt++; }
                if (x + half <= size) { s += M(x + half, y); cnt++; }
                if (y >= half)        { s += M(x, y - half); cnt++; }
                if (y + half <= size) { s += M(x, y + half); cnt++; }
                M(x, y) = (float)(s / cnt + rnd() * amp);
            }
    }
    /* heights to 0 .. 1 */
    lo = hi = M(0, 0);
    for (x = 0; x < map_n * map_n; x++) {
        if (map[x] < lo) lo = map[x];
        if (map[x] > hi) hi = map[x];
    }
    for (x = 0; x < map_n * map_n; x++)
        map[x] = (float)((map[x] - lo) / (hi - lo));
}

#define SEA 0.36

static unsigned mix(unsigned c1, unsigned c2, double t)
{
    int r = (int)(((c1 >> 16) & 255) * (1 - t) + ((c2 >> 16) & 255) * t);
    int g = (int)(((c1 >> 8) & 255) * (1 - t) + ((c2 >> 8) & 255) * t);
    int b = (int)((c1 & 255) * (1 - t) + (c2 & 255) * t);

    return RGBC(r, g, b);
}

/* colour of a height: water, sand, grass, forest, rock, snow */
static unsigned height_color(double z)
{
    if (z < SEA)  return mix(RGBC(10, 30, 110), RGBC(40, 110, 200), z / SEA);
    if (z < 0.40) return RGBC(220, 200, 130);
    if (z < 0.62) return mix(RGBC(90, 170, 60), RGBC(40, 120, 40), (z - 0.40) / 0.22);
    if (z < 0.76) return mix(RGBC(40, 110, 40), RGBC(120, 100, 70), (z - 0.62) / 0.14);
    if (z < 0.88) return mix(RGBC(120, 100, 70), RGBC(150, 150, 150), (z - 0.76) / 0.12);
    return RGBC(250, 250, 250);
}

void height_map_2d(Box b)
{
    int x, y, ox = b.x0 + (b.w - map_n) / 2, oy = b.y0 + (b.h - map_n) / 2;

    for (y = 0; y < map_n; y++)
        for (x = 0; x < map_n; x++)
            putpixel(ox + x, oy + y, height_color(M(x, y)));
    stats.points = (long)map_n * map_n;
}

/* Floating horizon: sections Z = const go from the nearest to the farthest.
   A point of a section is visible if it is above the upper horizon or
   below the lower horizon of all sections drawn before it. */

#define MAX_W 4096
static int hor_up[MAX_W], hor_lo[MAX_W];

void height_map_3d(Box b, double zscale)
{
    int step = 4, cols = (map_n - 1) / step + 1, rows = cols;
    double ox = 1.2, oy = 2.0;                 /* shift of the next section: oblique projection */
    double dx = (b.w - 20 - (rows - 1) * ox) / (cols - 1);
    double x0 = b.x0 + 10, y0 = b.y0 + 4, z1, z2, sy1, sy2, t;
    int i, j, X, Y, px = 0, py = 0, pvis, vis, xa, xb;

    for (X = 0; X < MAX_W; X++) {
        hor_up[X] = -1000000;
        hor_lo[X] = 1000000;
    }
    for (j = 0; j < rows; j++) {                /* j = 0 is the nearest section */
        pvis = 0;
        for (i = 0; i + 1 < cols; i++) {
            z1 = M(i * step, j * step);
            z2 = M((i + 1) * step, j * step);
            sy1 = y0 + j * oy + (z1 < SEA ? SEA : z1) * zscale;     /* water is flat */
            sy2 = y0 + j * oy + (z2 < SEA ? SEA : z2) * zscale;
            xa = round_int(x0 + i * dx + j * ox);
            xb = round_int(x0 + (i + 1) * dx + j * ox);
            for (X = (i == 0 ? xa : xa + 1); X <= xb; X++) {
                t = xb > xa ? (double)(X - xa) / (xb - xa) : 0;
                Y = round_int(sy1 + (sy2 - sy1) * t);
                vis = X >= 0 && X < MAX_W && (Y > hor_up[X] || Y < hor_lo[X]);
                if (vis) {
                    if (pvis)
                        bresenham_line(px, py, X, Y, height_color(z1 + (z2 - z1) * t));
                    else
                        putpixel(X, Y, height_color(z1 + (z2 - z1) * t));
                    if (Y > hor_up[X]) hor_up[X] = Y;
                    if (Y < hor_lo[X]) hor_lo[X] = Y;
                }
                pvis = vis;
                px = X;
                py = Y;
            }
        }
        stats.segments += cols - 1;
    }
}

/* ===================================================== Barnsley fern */
/* system of 4 affine maps x' = a x + b y + e, y' = c x + d y + f,
   map number m is taken at random with probability p[m] */

static const double ifs[4][7] = {
    /*  a      b      c     d     e     f      p  */
    {  0.00,  0.00,  0.00, 0.16, 0.0, 0.00, 0.01 },   /* stem */
    {  0.85,  0.04, -0.04, 0.85, 0.0, 1.60, 0.85 },   /* smaller copy of the whole leaf */
    {  0.20, -0.26,  0.23, 0.22, 0.0, 1.60, 0.07 },   /* lowest left leaflet */
    { -0.15,  0.28,  0.26, 0.24, 0.0, 0.44, 0.07 },   /* lowest right leaflet */
};

void fern(Box b, long n)
{
    double x = 0, y = 0, nx, r, scale = (b.h - 6) / 10.0;
    double cx = b.x0 + b.w / 2.0;
    long i;
    int m;

    rnd_state = 12345u;
    for (i = 0; i < n; i++) {
        r = (rnd() + 1) / 2;                 /* 0 .. 1 */
        m = r < ifs[0][6] ? 0 : r < ifs[0][6] + ifs[1][6] ? 1 :
            r < ifs[0][6] + ifs[1][6] + ifs[2][6] ? 2 : 3;
        nx = ifs[m][0] * x + ifs[m][1] * y + ifs[m][4];
        y = ifs[m][2] * x + ifs[m][3] * y + ifs[m][5];
        x = nx;
        stats.points++;
        if (i >= 20)                         /* first points are not on the fern yet */
            putpixel(round_int(cx + x * scale), round_int(b.y0 + 3 + y * scale),
                     mix(RGBC(30, 120, 30), RGBC(140, 230, 90), y / 10));
    }
}
