#ifndef FILL_H
#define FILL_H

/* 0x00RRGGBB, same layout as a 32-bit Windows bitmap */
#define RGBC(r, g, b) (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))
#define BLACK RGBC(0, 0, 0)
#define WHITE RGBC(255, 255, 255)
#define BOUND BLACK               /* colour of a contour */

#define MAX_LOOPS 8
#define MAX_VERTS 4096

/* A region is one or more closed loops of vertices, vertex i of a loop is
   joined to vertex i + 1, the last one to the first. */
typedef struct {
    int nloops;
    int start[MAX_LOOPS + 1];     /* loop k is vertices start[k] .. start[k+1]-1 */
    int x[MAX_VERTS], y[MAX_VERTS];
    int seed_x, seed_y;           /* seed point for the seed fill algorithms */
} Region;

typedef struct {
    long pixels;      /* putpixel calls with the fill colour */
    long reads;       /* getpixel calls */
    long calls;       /* calls of the recursive function */
    long max_depth;   /* deepest recursion */
    long errors;      /* parity algorithm: contour points with up + down != 2 */
} FillStats;

typedef void (*FillFn)(const Region *r, unsigned color);

/* raster of logical pixels, (0, 0) is the lower left pixel, y goes up */
extern unsigned *raster;
extern int raster_w, raster_h;
extern FillStats stats;

void putpixel(int x, int y, unsigned color);
unsigned getpixel(int x, int y);
int round_int(double v);
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color);
void draw_region(const Region *r, unsigned color);
void region_box(const Region *r, int *xmin, int *ymin, int *xmax, int *ymax);

void pixel_fill(const Region *r, unsigned color);
void line_fill(const Region *r, unsigned color);
void parity_fill(const Region *r, unsigned color);
void yx_fill(const Region *r, unsigned color);

#endif
