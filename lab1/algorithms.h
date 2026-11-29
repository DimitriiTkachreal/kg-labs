#ifndef ALGORITHMS_H
#define ALGORITHMS_H

/* 0x00RRGGBB, same layout as a 32-bit Windows bitmap */
#define RGBC(r, g, b) (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))
#define BLACK RGBC(0, 0, 0)
#define WHITE RGBC(255, 255, 255)

/* All algorithms draw only through this function pointer.
   main.c sets it to draw an N x N square on the screen,
   the benchmark sets it to its own functions. */
extern void (*putpixel)(int x, int y, unsigned color);

typedef void (*LineFn)(int x1, int y1, int x2, int y2, unsigned color);

void dda_sym(int x1, int y1, int x2, int y2, unsigned color);
void dda_asym(int x1, int y1, int x2, int y2, unsigned color);
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color);
void wu_line(int x1, int y1, int x2, int y2, unsigned color);
void bresenham_circle(int xc, int yc, int r, unsigned color);

#endif
