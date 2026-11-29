#include "circle.h"
#include "raster.h"

static void plot8(int xc, int yc, int x, int y, unsigned color)
{
    putpixel(xc + x, yc + y, color);
    putpixel(xc + y, yc + x, color);
    putpixel(xc + y, yc - x, color);
    putpixel(xc + x, yc - y, color);
    putpixel(xc - x, yc - y, color);
    putpixel(xc - y, yc - x, color);
    putpixel(xc - y, yc + x, color);
    putpixel(xc - x, yc + y, color);
}

/* Second octant from (0, R) until x = y, the rest by symmetry.
   D = 3 - 2R;  D <= 0: next is S(x+1, y),   D += 4x + 6
                D >  0: next is T(x+1, y-1), D += 4(x - y) + 10 */
void bresenham_circle(int xc, int yc, int r, unsigned color)
{
    int x = 0, y = r, d = 3 - 2 * r;

    while (x <= y) {
        plot8(xc, yc, x, y, color);
        if (d <= 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}
