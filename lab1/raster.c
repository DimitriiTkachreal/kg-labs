#include "raster.h"

PutPixelFn putpixel;

unsigned shade(unsigned color, double intensity)
{
    int r = (color >> 16) & 255, g = (color >> 8) & 255, b = color & 255;

    r = (int)(255 - (255 - r) * intensity + 0.5);
    g = (int)(255 - (255 - g) * intensity + 0.5);
    b = (int)(255 - (255 - b) * intensity + 0.5);
    return RGBC(r, g, b);
}
