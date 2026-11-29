#ifndef FONT_H
#define FONT_H

#include "line.h"

/* Draws the author's name (first name, last name below) with the given
   line algorithm. Each letter fits in 8x12 pixels. */
void draw_name(LineFn line, int ox, int oy, unsigned color);

#endif
