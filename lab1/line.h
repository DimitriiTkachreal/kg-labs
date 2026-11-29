#ifndef LINE_H
#define LINE_H

typedef void (*LineFn)(int x1, int y1, int x2, int y2, unsigned color);

void dda_sym(int x1, int y1, int x2, int y2, unsigned color);
void dda_asym(int x1, int y1, int x2, int y2, unsigned color);
void bresenham_line(int x1, int y1, int x2, int y2, unsigned color);
void wu_line(int x1, int y1, int x2, int y2, unsigned color);

#define NALG 4
extern const LineFn line_algs[NALG];
extern const char *const line_alg_names[NALG];

#endif
