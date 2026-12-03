/*
 * Lab 4. Fractal graphics.
 *
 * Fractals of the lecture are built on a raster: Cantor set, Koch curve and
 * snowflake, Minkowski island, ice square, fractal tree, Sierpinski carpet
 * and napkin, Julia and Mandelbrot sets, stochastic height map (2D and 3D
 * with the floating horizon) and Barnsley fern.
 * As in labs 1 - 3, everything is drawn only with putpixel. The raster is
 * RAS_W x RAS_H logical pixels, (0, 0) is the lower left pixel, y goes up.
 */

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fractal.h"

enum {
    F_CANTOR, F_KOCH, F_SNOW, F_MINK, F_ICE, F_TREE, F_CARPET, F_NAPKIN,
    F_JULIA, F_MANDEL, F_MAP2, F_MAP3, F_FERN, NFRAC
};

/* name, labels of the three parameters (NULL - not used), defaults, limits */
typedef struct {
    const char *name;
    const char *label[3];
    double def[3], lo[3], hi[3];
} FracDef;

static const FracDef fd[NFRAC] = {
    { "Cantor set",        { "Order p", NULL, NULL },             { 5 },             { 0 },           { 6 } },
    { "Koch curve",        { "Order p", NULL, NULL },             { 4 },             { 0 },           { 7 } },
    { "Koch snowflake",    { "Order p", NULL, NULL },             { 4 },             { 0 },           { 7 } },
    { "Minkowski island",  { "Order p", NULL, NULL },             { 2 },             { 0 },           { 4 } },
    { "Ice square",        { "Order p", NULL, NULL },             { 4 },             { 0 },           { 5 } },
    { "Fractal tree",      { "Levels num", "Angle alpha", "Angle beta" }, { 7, 3, 40 }, { 1, -30, 0 }, { 12, 30, 90 } },
    { "Sierpinski carpet", { "Order p", NULL, NULL },             { 4 },             { 0 },           { 5 } },
    { "Sierpinski napkin", { "Order p", NULL, NULL },             { 6 },             { 0 },           { 8 } },
    { "Julia set",         { "Kmax", "a", "b" },                  { 200, -0.22, -0.74 }, { 1, -2, -2 }, { 5000, 2, 2 } },
    { "Mandelbrot set",    { "Kmax", NULL, NULL },                { 200 },           { 1 },           { 5000 } },
    { "Height map 2D",     { "Roughness H", "Seed", NULL },       { 0.8, 4026 },     { 0, 0 },        { 2, 1e9 } },
    { "Height map 3D",     { "Roughness H", "Seed", "Height, px" }, { 0.8, 4026, 150 }, { 0, 0, 0 },  { 2, 1e9, 300 } },
    { "Barnsley fern",     { "Points n", NULL, NULL },            { 200000 },        { 1 },           { 5e6 } },
};

static double val[NFRAC][3];      /* current parameters of every fractal */
static Plane plane[NFRAC];        /* area of the complex plane, Julia and Mandelbrot */
static int frac = F_KOCH;
static double build_ms;

static HWND wnd, out_box, status_box, lab_box[3], num_box[3];

/* ======================================================= screen output */

#define PANEL_W 210      /* control panel width */
#define OUT_H   150      /* text output height */
#define MAX_N   64
#define RAS_W   500
#define RAS_H   340
#define FRAC_H  320      /* fractals are in the lower RAS_W x FRAC_H part */
#define NAME_COLOR RGBC(255, 230, 0)
#define BACK  BLACK

static const Box fbox = { 0, 0, RAS_W, FRAC_H };

static unsigned *frame;          /* pixels of the drawing area */
static int frame_w, frame_h;
static int N = 2;                /* pseudo-pixel size */
static double view_x, view_y;    /* logical x of the left edge, y of the top edge */
static int grid = 1;

/* draws logical pixel (x, y) as an N x N square, y goes up */
static void put_screen(int x, int y, unsigned color)
{
    int sx = (int)floor((x - view_x) * N), sy = (int)floor((view_y - y - 1) * N);
    int x0 = sx, y0 = sy, x1 = sx + N, y1 = sy + N;
    int i, j;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > frame_w) x1 = frame_w;
    if (y1 > frame_h) y1 = frame_h;
    for (j = y0; j < y1; j++)
        for (i = x0; i < x1; i++)
            frame[j * frame_w + i] = color;
}

/* black inside the raster, gray outside */
static void clear_frame(void)
{
    unsigned out = RGBC(160, 160, 160);
    int rx0 = (int)floor(-view_x * N), rx1 = (int)floor((RAS_W - view_x) * N);
    int ry0 = (int)floor((view_y - RAS_H) * N), ry1 = (int)floor(view_y * N);
    int i, j;

    for (j = 0; j < frame_h; j++)
        for (i = 0; i < frame_w; i++)
            frame[j * frame_w + i] = (i >= rx0 && i < rx1 && j >= ry0 && j < ry1) ? BACK : out;
}

/* borders of pseudo-pixels, only inside the raster */
static void draw_grid(void)
{
    unsigned c = RGBC(45, 45, 45);
    int rx0 = (int)floor(-view_x * N), rx1 = (int)floor((RAS_W - view_x) * N);
    int ry0 = (int)floor((view_y - RAS_H) * N), ry1 = (int)floor(view_y * N);
    int i, j;

    if (rx0 < 0) rx0 = 0;
    if (ry0 < 0) ry0 = 0;
    if (rx1 > frame_w) rx1 = frame_w;
    if (ry1 > frame_h) ry1 = frame_h;
    for (i = ((int)floor(-view_x * N) % N + N) % N; i < frame_w; i += N)
        if (i >= rx0 && i < rx1)
            for (j = ry0; j < ry1; j++)
                frame[j * frame_w + i] = c;
    for (j = ((int)floor(view_y * N) % N + N) % N; j < frame_h; j += N)
        if (j >= ry0 && j < ry1)
            for (i = rx0; i < rx1; i++)
                frame[j * frame_w + i] = c;
}

/* visible pixels of the raster go to the frame, black ones are already there */
static void raster_to_frame(void)
{
    int x0 = (int)floor(view_x), x1 = x0 + frame_w / N + 2;
    int y1 = (int)ceil(view_y), y0 = y1 - frame_h / N - 2;
    int x, y;
    unsigned c;

    clear_frame();
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RAS_W) x1 = RAS_W;
    if (y1 > RAS_H) y1 = RAS_H;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            c = raster[y * RAS_W + x];
            if (c != BACK)
                put_screen(x, y, c);
        }
    if (grid && N >= 4)
        draw_grid();
}

static void copy_to_window(HDC hdc)
{
    BITMAPINFO bi;

    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = frame_w;
    bi.bmiHeader.biHeight = -frame_h;    /* rows go top to bottom */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(hdc, PANEL_W, 0, frame_w, frame_h, 0, 0, 0, frame_h,
                      frame, &bi, DIB_RGB_COLORS);
}

/* ============================================= first and last name */
/* Letters from lab 1, segments in an 8 x 12 cell, y of the cell goes down */

typedef struct { int n; signed char s[7][4]; } Letter;

enum { L_D, L_I, L_M, L_T, L_R, L_IY, L_K, L_A, L_CH };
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
static const int name1[] = { L_D, L_I, L_M, L_I, L_T, L_R, L_I, L_IY };  /* ДІМІТРІЙ */
static const int name2[] = { L_T, L_K, L_A, L_CH };                      /* ТКАЧ */

/* (ox, oy) is the upper left corner of the first letter */
static void draw_word(const int *w, int n, int ox, int oy, unsigned color)
{
    const signed char *c;
    int i, j;

    for (i = 0; i < n; i++)
        for (j = 0; j < font[w[i]].n; j++) {
            c = font[w[i]].s[j];
            bresenham_line(ox + i * 11 + c[0], oy - c[1], ox + i * 11 + c[2], oy - c[3], color);
        }
}

static void draw_name(void)
{
    draw_word(name1, 8, 6, RAS_H - 5, NAME_COLOR);
    draw_word(name2, 4, 6 + 9 * 11, RAS_H - 5, NAME_COLOR);
}

/* ========================================================== fractals */

static double now_sec(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;

    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / f.QuadPart;
}

/* Julia: x0 in [-1.875; 1.875], y0 in [-1.2; 1.2];
   Mandelbrot: a in [-2.5; 1.5], b in [-1.28; 1.28] */
static void default_plane(int f)
{
    if (f == F_JULIA) {
        plane[f].cx = 0;
        plane[f].cy = 0;
        plane[f].d = 2.4 / FRAC_H;
    } else {
        plane[f].cx = -0.5;
        plane[f].cy = 0;
        plane[f].d = 4.0 / RAS_W;
    }
}

static void build(void)
{
    const double *v = val[frac];
    double t;
    int i;

    for (i = 0; i < RAS_W * RAS_H; i++)
        raster[i] = BACK;
    reset_stats();
    t = now_sec();
    switch (frac) {
    case F_CANTOR: cantor(fbox, (int)v[0]); break;
    case F_KOCH:   koch_curve(fbox, (int)v[0]); break;
    case F_SNOW:   koch_snowflake(fbox, (int)v[0]); break;
    case F_MINK:   minkowski_island(fbox, (int)v[0]); break;
    case F_ICE:    ice_square(fbox, (int)v[0]); break;
    case F_TREE:   tree(fbox, (int)v[0], v[1], v[2]); break;
    case F_CARPET: sierpinski_carpet(fbox, (int)v[0]); break;
    case F_NAPKIN: sierpinski_napkin(fbox, (int)v[0]); break;
    case F_JULIA:  julia(fbox, plane[F_JULIA], (int)v[0], v[1], v[2]); break;
    case F_MANDEL: mandelbrot(fbox, plane[F_MANDEL], (int)v[0]); break;
    case F_MAP2:
        height_map(8, v[0], (unsigned)v[1]);
        height_map_2d(fbox);
        break;
    case F_MAP3:
        height_map(8, v[0], (unsigned)v[1]);
        height_map_3d(fbox, v[2]);
        break;
    case F_FERN:   fern(fbox, (long)v[0]); break;
    }
    build_ms = (now_sec() - t) * 1e3;
    draw_name();
}

/* ============================================================== window */

enum {
    ID_N = 100, ID_GRID, ID_FRAC, ID_OUT, ID_STATUS, ID_LAB, ID_NUM = 110,
    ID_DRAW = 200, ID_DEFAULT, ID_AREA, ID_RESET
};

static int dragging, moved, mouse_x, mouse_y, down_x, down_y;

static int is_plane(void)
{
    return frac == F_JULIA || frac == F_MANDEL;
}

static long ipow(long a, int p)
{
    long r = 1;

    while (p-- > 0)
        r *= a;
    return r;
}

static void show_info(void)
{
    char b[2048];
    const double *v = val[frac];
    const Plane *pl = &plane[frac];
    int p = (int)v[0], len;

    len = snprintf(b, sizeof(b), "%s. Built in %.2f ms, putpixel %ld, raster %d x %d, N = %d px\r\n",
                   fd[frac].name, build_ms, stats.pixels, RAS_W, RAS_H, N);
    switch (frac) {
    case F_CANTOR:
        len += snprintf(b + len, sizeof(b) - len,
                        "Levels 0..%d from top to bottom. Initial segment 486 px. Level p has 2^p = %ld "
                        "segments of length 486 / 3^p = %.2f px, total length (2/3)^p = %.4f of initial.",
                        p, ipow(2, p), 486.0 / ipow(3, p), pow(2.0 / 3, p));
        break;
    case F_KOCH:
        len += snprintf(b + len, sizeof(b) - len,
                        "Base: segment L = 480 px. Fragment: 4 segments, (0;0) (1/3;0) (1/2;sqrt3/6) (2/3;0) (1;0).\r\n"
                        "Segments 4^p = %ld (drawn %ld), segment length L / 3^p = %.2f px, curve length "
                        "(4/3)^p L = %.1f px.", ipow(4, p), stats.segments, 480.0 / ipow(3, p),
                        pow(4.0 / 3, p) * 480);
        break;
    case F_SNOW:
        len += snprintf(b + len, sizeof(b) - len,
                        "Base: equilateral triangle, 3 segments. Fragment of the Koch curve outward.\r\n"
                        "Segments 3 * 4^p = %ld (drawn %ld), recursive calls %ld.",
                        3 * ipow(4, p), stats.segments, stats.calls);
        break;
    case F_MINK:
        len += snprintf(b + len, sizeof(b) - len,
                        "Base: square, 4 segments. Fragment: 8 segments of length 1/4, points (1/4;0) (1/4;1/4) "
                        "(1/2;1/4) (1/2;0) (1/2;-1/4) (3/4;-1/4) (3/4;0).\r\n"
                        "Segments 4 * 8^p = %ld (drawn %ld), segment length a / 4^p = %.2f px.",
                        4 * ipow(8, p), stats.segments, FRAC_H * 0.62 / ipow(4, p));
        break;
    case F_ICE:
        len += snprintf(b + len, sizeof(b) - len,
                        "Base: square, 4 segments. Fragment: 4 segments, points (0.47;0) (0.5;0.47) (0.53;0), "
                        "spike into the square.\r\nSegments 4 * 4^p = %ld (drawn %ld).",
                        4 * ipow(4, p), stats.segments);
        break;
    case F_TREE:
        len += snprintf(b + len, sizeof(b) - len,
                        "Procedure branch(x1, y1, x2, y2, num): alpha = %g, beta = %g degrees, k = %g, k1 = %g, "
                        "lmin = %g px^2.\r\nCalls %ld, segments %ld.",
                        v[1], v[2], TREE_K, TREE_K1, TREE_LMIN, stats.calls, stats.segments);
        break;
    case F_CARPET:
        len += snprintf(b + len, sizeof(b) - len,
                        "Square 243 x 243 px is cut into 9, the middle one is dropped. "
                        "Squares 8^p = %ld of side 243 / 3^p = %ld px, area (8/9)^p = %.4f.",
                        ipow(8, p), 243 / ipow(3, p), pow(8.0 / 9, p));
        break;
    case F_NAPKIN:
        len += snprintf(b + len, sizeof(b) - len,
                        "Triangle is cut by midlines into 4, the middle one is dropped. "
                        "Triangles 3^p = %ld, area (3/4)^p = %.4f.", ipow(3, p), pow(0.75, p));
        break;
    case F_JULIA:
    case F_MANDEL:
        if (frac == F_JULIA)
            len += snprintf(b + len, sizeof(b) - len,
                            "z(k+1) = z(k)^2 + c, c = a + ib = %g %+g i, z0 = pixel. ", v[1], v[2]);
        else
            len += snprintf(b + len, sizeof(b) - len, "z(k+1) = z(k)^2 + c, c = pixel, z0 = 0. ");
        len += snprintf(b + len, sizeof(b) - len,
                        "Kmax = %d, colour k mod 16, black if x^2 + y^2 <= 4 after Kmax.\r\n"
                        "Area x: [%.6f; %.6f], y: [%.6f; %.6f], pixel %.3g.\r\n"
                        "Points iterated %ld, inside the set %ld pixels.", p,
                        pl->cx - pl->d * RAS_W / 2, pl->cx + pl->d * RAS_W / 2,
                        pl->cy - pl->d * FRAC_H / 2, pl->cy + pl->d * FRAC_H / 2, pl->d,
                        stats.points, stats.inside);
        break;
    case F_MAP2:
    case F_MAP3:
        len += snprintf(b + len, sizeof(b) - len,
                        "Diamond-square, grid 257 x 257 = 2^8 + 1, random shift multiplied by 2^-H = %.3f "
                        "on every step, seed %u.", pow(2, -v[0]), (unsigned)v[1]);
        if (frac == F_MAP3)
            len += snprintf(b + len, sizeof(b) - len,
                            "\r\nFloating horizon: 65 sections Z = const of 65 points, from the nearest one.");
        break;
    case F_FERN:
        len += snprintf(b + len, sizeof(b) - len,
                        "4 affine maps, probabilities 0.01 / 0.85 / 0.07 / 0.07. Points %ld.", stats.points);
        break;
    }
    if (is_plane())
        snprintf(b + len, sizeof(b) - len, "\r\nRight button: zoom in x2 at the point, "
                 "Ctrl + right button: zoom out.");
    SetWindowTextA(out_box, b);
}

static void logical_xy(int mx, int my, int *x, int *y)
{
    *x = (int)floor(view_x + (double)(mx - PANEL_W) / N);
    *y = (int)floor(view_y - (double)my / N);
}

static double plane_cx(int x) { return plane[frac].cx + (x - (RAS_W - 1) / 2.0) * plane[frac].d; }
static double plane_cy(int y) { return plane[frac].cy + (y - (FRAC_H - 1) / 2.0) * plane[frac].d; }

static void show_status(void)
{
    char b[128];
    int x, y;

    logical_xy(mouse_x, mouse_y, &x, &y);
    if (is_plane())
        snprintf(b, sizeof(b), "N = %d px\r\nx = %d, y = %d\r\n(%.5f; %.5f)", N, x, y,
                 plane_cx(x), plane_cy(y));
    else
        snprintf(b, sizeof(b), "N = %d px\r\ncursor: x = %d, y = %d", N, x, y);
    SetWindowTextA(status_box, b);
}

static double get_num(HWND h, double def, double lo, double hi)
{
    char b[64], *end;
    double v;

    GetWindowTextA(h, b, sizeof(b));
    v = strtod(b, &end);
    if (end == b)
        v = def;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    snprintf(b, sizeof(b), "%.10g", v);
    SetWindowTextA(h, b);
    return v;
}

static void set_num(HWND h, double v)
{
    char b[32];

    snprintf(b, sizeof(b), "%.10g", v);
    SetWindowTextA(h, b);
}

/* whole numbers: order, levels, Kmax, seed, number of points */
static int is_whole(int f, int i)
{
    if (f == F_MAP2 || f == F_MAP3)
        return i == 1;
    return i == 0;
}

static void read_inputs(void)
{
    int i;

    N = (int)get_num(GetDlgItem(wnd, ID_N), N, 1, MAX_N);
    for (i = 0; i < 3; i++)
        if (fd[frac].label[i]) {
            val[frac][i] = get_num(num_box[i], val[frac][i], fd[frac].lo[i], fd[frac].hi[i]);
            if (is_whole(frac, i)) {
                val[frac][i] = floor(val[frac][i]);
                set_num(num_box[i], val[frac][i]);
            }
        }
    grid = IsDlgButtonChecked(wnd, ID_GRID) == BST_CHECKED;
}

/* labels and fields of the selected fractal */
static void show_params(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        int on = fd[frac].label[i] != NULL;
        ShowWindow(lab_box[i], on ? SW_SHOW : SW_HIDE);
        ShowWindow(num_box[i], on ? SW_SHOW : SW_HIDE);
        if (on) {
            SetWindowTextA(lab_box[i], fd[frac].label[i]);
            set_num(num_box[i], val[frac][i]);
        }
    }
    EnableWindow(GetDlgItem(wnd, ID_AREA), is_plane());
}

static HWND add_control(const char *cls, const char *text, DWORD style, DWORD ex,
                        int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             wnd, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

static HWND add_label(const char *text, int x, int y, int w, int id)
{
    return add_control("STATIC", text, 0, 0, x, y + 3, w, 16, id);
}

static HWND add_number(int id, const char *v, int x, int y, int w)
{
    return add_control("EDIT", v, ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, x, y, w, 21, id);
}

static void add_button(const char *text, int id, int y)
{
    add_control("BUTTON", text, BS_PUSHBUTTON, 0, 10, y, 190, 25, id);
}

static void create_controls(void)
{
    HWND c;
    int y = 8, i;

    add_label("Pixel size N, px", 10, y, 85, -1);
    add_number(ID_N, "2", 100, y, 40);
    add_control("BUTTON", "Grid", BS_AUTOCHECKBOX, 0, 150, y, 55, 20, ID_GRID);
    CheckDlgButton(wnd, ID_GRID, BST_CHECKED);
    y += 30;
    add_label("Fractal", 10, y - 4, 190, -1);
    y += 14;
    c = add_control("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0, 10, y, 190, 300, ID_FRAC);
    for (i = 0; i < NFRAC; i++)
        SendMessageA(c, CB_ADDSTRING, 0, (LPARAM)fd[i].name);
    SendMessageA(c, CB_SETCURSEL, frac, 0);
    y += 32;
    for (i = 0; i < 3; i++) {
        lab_box[i] = add_label("", 10, y, 90, ID_LAB + i);
        num_box[i] = add_number(ID_NUM + i, "", 100, y, 100);
        y += 26;
    }
    y += 6;
    add_button("Draw", ID_DRAW, y);
    y += 28;
    add_button("Default parameters", ID_DEFAULT, y);
    y += 28;
    add_button("Default area (Julia, Mandelbrot)", ID_AREA, y);
    y += 28;
    add_button("Reset view", ID_RESET, y);
    y += 34;

    status_box = add_control("STATIC", "", 0, 0, 10, y, 190, 48, ID_STATUS);
    add_control("STATIC", "Mouse wheel: zoom\r\nLeft button: drag - move view\r\n"
                "Right button (Julia, Mandelbrot):\r\nzoom the plane x2, Ctrl - back",
                0, 0, 10, y + 52, 195, 70, -1);

    out_box = add_control("EDIT", "", ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                          WS_EX_CLIENTEDGE, PANEL_W, 0, 100, OUT_H, ID_OUT);
    SendMessageA(out_box, WM_SETFONT,
                 (WPARAM)CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                     0, 0, 0, FIXED_PITCH, "Consolas"),
                 TRUE);
}

static void reset_view(void)
{
    N = 2;
    view_x = RAS_W / 2.0 - frame_w / (2.0 * N);
    view_y = RAS_H / 2.0 + frame_h / (2.0 * N);
    set_num(GetDlgItem(wnd, ID_N), N);
}

static void on_resize(void)
{
    RECT rc;
    static int first = 1;

    GetClientRect(wnd, &rc);
    frame_w = rc.right - PANEL_W;
    frame_h = rc.bottom - OUT_H;
    if (frame_w < 1) frame_w = 1;
    if (frame_h < 1) frame_h = 1;
    free(frame);
    frame = malloc(sizeof(unsigned) * frame_w * frame_h);
    MoveWindow(out_box, PANEL_W, frame_h, frame_w, OUT_H, TRUE);
    if (first) {
        reset_view();
        first = 0;
    }
}

static void redraw(void)
{
    show_info();
    show_status();
    InvalidateRect(wnd, NULL, FALSE);
}

static void rebuild(void)
{
    HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));

    build();
    SetCursor(old);
    redraw();
}

static void on_button(int id)
{
    int i;

    read_inputs();
    if (id == ID_DRAW) {
        rebuild();
    } else if (id == ID_DEFAULT) {
        for (i = 0; i < 3; i++)
            val[frac][i] = fd[frac].def[i];
        show_params();
        rebuild();
    } else if (id == ID_AREA) {
        default_plane(frac);
        rebuild();
    } else if (id == ID_RESET) {
        reset_view();
        redraw();
    } else {
        redraw();
    }
}

/* zoom around the point under the cursor */
static void on_wheel(int px, int py, int up)
{
    double lx = view_x + (double)(px - PANEL_W) / N;
    double ly = view_y - (double)py / N;

    if (up)
        N += N < 8 ? 1 : N / 4;
    else
        N -= N <= 8 ? 1 : N / 5;
    if (N < 1) N = 1;
    if (N > MAX_N) N = MAX_N;
    view_x = lx - (double)(px - PANEL_W) / N;
    view_y = ly + (double)py / N;
    set_num(GetDlgItem(wnd, ID_N), N);
    mouse_x = px;
    mouse_y = py;
    redraw();
}

/* Julia, Mandelbrot: the clicked point becomes the centre, pixel size / 2 or * 2 */
static void on_right_down(int mx, int my, int out)
{
    int x, y;

    if (!is_plane())
        return;
    read_inputs();
    logical_xy(mx, my, &x, &y);
    plane[frac].cx = plane_cx(x);
    plane[frac].cy = plane_cy(y);
    plane[frac].d *= out ? 2 : 0.5;
    rebuild();
}

static LRESULT CALLBACK wnd_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        int f, i;
        wnd = hw;
        raster_w = RAS_W;
        raster_h = RAS_H;
        raster = malloc(sizeof(unsigned) * RAS_W * RAS_H);
        for (f = 0; f < NFRAC; f++)
            for (i = 0; i < 3; i++)
                val[f][i] = fd[f].def[i];
        default_plane(F_JULIA);
        default_plane(F_MANDEL);
        create_controls();
        show_params();
        build();
        return 0;
    }

    case WM_SIZE:
        on_resize();
        redraw();
        return 0;

    case WM_COMMAND:
        if ((LOWORD(wp) >= ID_DRAW && LOWORD(wp) <= ID_RESET) ||
            (LOWORD(wp) == ID_GRID && HIWORD(wp) == BN_CLICKED))
            on_button(LOWORD(wp));
        else if (LOWORD(wp) == ID_FRAC && HIWORD(wp) == CBN_SELCHANGE) {
            read_inputs();       /* parameters of the old fractal are kept */
            frac = (int)SendDlgItemMessageA(hw, ID_FRAC, CB_GETCURSEL, 0, 0);
            if (frac < 0) frac = 0;
            show_params();
            rebuild();
        } else if (LOWORD(wp) == ID_N && HIWORD(wp) == EN_KILLFOCUS) {
            read_inputs();
            redraw();
        }
        return 0;

    case WM_MOUSEWHEEL: {
        POINT pt;
        pt.x = (short)LOWORD(lp);
        pt.y = (short)HIWORD(lp);
        ScreenToClient(hw, &pt);
        if (pt.x >= PANEL_W && pt.y < frame_h)
            on_wheel(pt.x, pt.y, (short)HIWORD(wp) > 0);
        return 0;
    }

    case WM_LBUTTONDOWN:
        mouse_x = down_x = (short)LOWORD(lp);
        mouse_y = down_y = (short)HIWORD(lp);
        if (mouse_x >= PANEL_W && mouse_y < frame_h) {
            dragging = 1;
            moved = 0;
            SetCapture(hw);
        }
        return 0;

    case WM_RBUTTONDOWN: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (mx >= PANEL_W && my < frame_h && !dragging)
            on_right_down(mx, my, (wp & MK_CONTROL) != 0);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (dragging) {
            if (abs(mx - down_x) > 3 || abs(my - down_y) > 3)
                moved = 1;
            if (moved) {
                view_x -= (double)(mx - mouse_x) / N;
                view_y += (double)(my - mouse_y) / N;
                InvalidateRect(hw, NULL, FALSE);
            }
        }
        mouse_x = mx;
        mouse_y = my;
        if (mx >= PANEL_W)
            show_status();
        return 0;
    }

    case WM_LBUTTONUP:
        dragging = 0;
        ReleaseCapture();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        RECT panel;
        HDC hdc = BeginPaint(hw, &ps);

        GetClientRect(hw, &panel);
        panel.right = PANEL_W;
        FillRect(hdc, &panel, GetSysColorBrush(COLOR_BTNFACE));
        raster_to_frame();
        copy_to_window(hdc);
        EndPaint(hw, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hw, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASSA wc;
    MSG m;

    (void)prev; (void)cmd; (void)show;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "Lab4";
    RegisterClassA(&wc);

    CreateWindowA("Lab4", "Lab 4 - Fractal graphics",
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1240, 900, NULL, NULL, inst, NULL);

    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
