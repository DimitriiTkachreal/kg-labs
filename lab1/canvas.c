#include <math.h>
#include <stdlib.h>

#include "canvas.h"
#include "raster.h"

Canvas canvas = { NULL, 1, 1, 8, -1, -1 };

void canvas_resize(int w, int h)
{
    canvas.w = w < 1 ? 1 : w;
    canvas.h = h < 1 ? 1 : h;
    free(canvas.pixels);
    canvas.pixels = malloc(sizeof(unsigned) * canvas.w * canvas.h);
}

void canvas_clear(unsigned color)
{
    int i;

    for (i = 0; i < canvas.w * canvas.h; i++)
        canvas.pixels[i] = color;
}

/* fill the N x N square of logical pixel (x, y) */
void canvas_put(int x, int y, unsigned color)
{
    int sx = (int)floor((x - canvas.pan_x) * canvas.n);
    int sy = (int)floor((y - canvas.pan_y) * canvas.n);
    int x0 = sx, y0 = sy, x1 = sx + canvas.n, y1 = sy + canvas.n;
    int i, j;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > canvas.w) x1 = canvas.w;
    if (y1 > canvas.h) y1 = canvas.h;
    for (j = y0; j < y1; j++)
        for (i = x0; i < x1; i++)
            canvas.pixels[j * canvas.w + i] = color;
}

static int grid_offset(double pan)
{
    int off = (int)floor(-pan * canvas.n) % canvas.n;
    return off < 0 ? off + canvas.n : off;
}

/* pseudo-pixel borders, skipped when the squares are too small */
void canvas_grid(void)
{
    unsigned c = RGBC(215, 215, 215);
    int i, j;

    if (canvas.n < 4)
        return;
    for (i = grid_offset(canvas.pan_x); i < canvas.w; i += canvas.n)
        for (j = 0; j < canvas.h; j++)
            canvas.pixels[j * canvas.w + i] = c;
    for (j = grid_offset(canvas.pan_y); j < canvas.h; j += canvas.n)
        for (i = 0; i < canvas.w; i++)
            canvas.pixels[j * canvas.w + i] = c;
}
