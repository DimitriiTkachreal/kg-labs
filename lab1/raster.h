#ifndef RASTER_H
#define RASTER_H

/* 0x00RRGGBB, same layout as a 32-bit DIB */
#define RGBC(r, g, b) (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))
#define BLACK RGBC(0, 0, 0)
#define WHITE RGBC(255, 255, 255)

typedef void (*PutPixelFn)(int x, int y, unsigned color);

/* All algorithms draw through this pointer. The window sets it to the
   pseudo-pixel output, the benchmark swaps in its own functions. */
extern PutPixelFn putpixel;

/* color blended with the white background, intensity 0..1 */
unsigned shade(unsigned color, double intensity);

#endif
