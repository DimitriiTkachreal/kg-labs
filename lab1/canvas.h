#ifndef CANVAS_H
#define CANVAS_H

/* Pixel buffer of the drawing area. One logical pixel is shown as an
   N x N square (pseudo-pixel); the view can be panned and zoomed. */
typedef struct {
    unsigned *pixels;
    int w, h;            /* buffer size in screen pixels */
    int n;               /* pseudo-pixel size */
    double pan_x, pan_y; /* logical coordinate of the top-left corner */
} Canvas;

extern Canvas canvas;

void canvas_resize(int w, int h);
void canvas_clear(unsigned color);
void canvas_put(int x, int y, unsigned color);
void canvas_grid(void);

#endif
