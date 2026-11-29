#include "font.h"

#define LETTER_STEP 11

typedef struct {
    int n;
    signed char seg[7][4];   /* x1 y1 x2 y2 */
} Letter;

enum { L_D, L_I, L_M, L_T, L_R, L_IY, L_K, L_A, L_CH };

/* Cyrillic letters as line segments */
static const Letter font[] = {
    /* Д */ { 6, { {2, 0, 7, 0}, {2, 0, 1, 10}, {7, 0, 7, 10}, {0, 10, 8, 10},
                   {0, 10, 0, 13}, {8, 10, 8, 13} } },
    /* І */ { 3, { {4, 0, 4, 12}, {2, 0, 6, 0}, {2, 12, 6, 12} } },
    /* М */ { 4, { {0, 12, 0, 0}, {0, 0, 4, 7}, {4, 7, 8, 0}, {8, 0, 8, 12} } },
    /* Т */ { 2, { {0, 0, 8, 0}, {4, 0, 4, 12} } },
    /* Р */ { 6, { {0, 0, 0, 12}, {0, 0, 6, 0}, {6, 0, 8, 2}, {8, 2, 8, 4},
                   {8, 4, 6, 6}, {6, 6, 0, 6} } },
    /* Й */ { 6, { {0, 0, 0, 12}, {8, 0, 8, 12}, {0, 12, 8, 0},
                   {2, -3, 3, -1}, {3, -1, 5, -1}, {5, -1, 6, -3} } },
    /* К */ { 3, { {0, 0, 0, 12}, {0, 6, 8, 0}, {2, 5, 8, 12} } },
    /* А */ { 3, { {0, 12, 4, 0}, {4, 0, 8, 12}, {2, 7, 6, 7} } },
    /* Ч */ { 3, { {0, 0, 0, 6}, {0, 6, 8, 6}, {8, 0, 8, 12} } },
};

static const int first_name[] = { L_D, L_I, L_M, L_I, L_T, L_R, L_I, L_IY };
static const int last_name[] = { L_T, L_K, L_A, L_CH };

static void draw_word(LineFn line, const int *word, int len, int ox, int oy,
                      unsigned color)
{
    int i, j;

    for (i = 0; i < len; i++) {
        const Letter *l = &font[word[i]];
        int x = ox + i * LETTER_STEP;

        for (j = 0; j < l->n; j++)
            line(x + l->seg[j][0], oy + l->seg[j][1],
                 x + l->seg[j][2], oy + l->seg[j][3], color);
    }
}

void draw_name(LineFn line, int ox, int oy, unsigned color)
{
    draw_word(line, first_name, 8, ox, oy, color);
    draw_word(line, last_name, 4, ox + 2 * LETTER_STEP, oy + 18, color);
}
