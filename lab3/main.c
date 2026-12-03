/*
 * Lab 3. Filling of regions.
 *
 * Two regions are given on a raster: a polygon and an arbitrary contour.
 * They are filled by four algorithms: recursive seed fill, line by line
 * seed fill, the parity algorithm and the YX algorithm for polygons.
 * As in labs 1 and 2, everything is drawn only with putpixel. The raster is
 * RAS_W x RAS_H logical pixels, (0, 0) is the lower left pixel, y goes up.
 */

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fill.h"

#define NALG 4
static const FillFn alg_fn[NALG] = { pixel_fill, line_fill, parity_fill, yx_fill };
static const char *alg_name[NALG] = {
    "Recursive seed fill", "Line by line seed fill", "Parity (Link)", "YX algorithm"
};
static const char *alg_short[NALG] = { "Recursive", "Line by line", "Parity", "YX" };
static const unsigned alg_color[NALG] = {
    RGBC(255, 160, 0), RGBC(0, 170, 90), RGBC(60, 120, 255), RGBC(220, 60, 160)
};
static const char *reg_name[2] = { "Polygon", "Arbitrary contour" };

static HWND wnd, out_box, status_box;

/* ======================================================= screen output */

#define PANEL_W 210      /* control panel width */
#define OUT_H   150      /* text output height */
#define MAX_N   64
#define RAS_W   240
#define RAS_H   150
#define NAME_COLOR RGBC(0, 0, 170)
#define SEED_COLOR RGBC(230, 0, 0)

static unsigned *frame;          /* pixels of the drawing area */
static int frame_w, frame_h;
static int N = 4;                /* pseudo-pixel size */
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

/* white inside the raster, gray outside */
static void clear_frame(void)
{
    unsigned out = RGBC(200, 200, 200);
    int rx0 = (int)floor(-view_x * N), rx1 = (int)floor((RAS_W - view_x) * N);
    int ry0 = (int)floor((view_y - RAS_H) * N), ry1 = (int)floor(view_y * N);
    int i, j;

    for (j = 0; j < frame_h; j++)
        for (i = 0; i < frame_w; i++)
            frame[j * frame_w + i] = (i >= rx0 && i < rx1 && j >= ry0 && j < ry1) ? WHITE : out;
}

/* borders of pseudo-pixels */
static void draw_grid(void)
{
    unsigned c = RGBC(222, 222, 222);
    int i, j, off;

    if (N < 4)
        return;
    off = ((int)floor(-view_x * N) % N + N) % N;
    for (i = off; i < frame_w; i += N)
        for (j = 0; j < frame_h; j++)
            frame[j * frame_w + i] = c;
    off = ((int)floor(view_y * N) % N + N) % N;
    for (j = off; j < frame_h; j += N)
        for (i = 0; i < frame_w; i++)
            frame[j * frame_w + i] = c;
}

/* visible pixels of the raster go to the frame, white ones are already there */
static void raster_to_frame(void)
{
    int x0 = (int)floor(view_x), x1 = x0 + frame_w / N + 2;
    int y1 = (int)ceil(view_y), y0 = y1 - frame_h / N - 2;
    int x, y;
    unsigned c;

    clear_frame();
    if (grid)
        draw_grid();
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > RAS_W) x1 = RAS_W;
    if (y1 > RAS_H) y1 = RAS_H;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            c = raster[y * RAS_W + x];
            if (c != WHITE)
                put_screen(x, y, c);
        }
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
    draw_word(name1, 8, 48, RAS_H - 5, NAME_COLOR);
    draw_word(name2, 4, 48 + 9 * 11, RAS_H - 5, NAME_COLOR);
}

/* =========================================================== regions */

static Region regs[2];           /* 0 - polygon, 1 - arbitrary contour */
static int reg, alg, K = 200;
static unsigned *base;           /* raster with contours only, for the benchmark */
static char fill_info[512];

static void new_loop(Region *r)
{
    r->start[r->nloops + 1] = r->start[r->nloops];
    r->nloops++;
}

static void add_vertex(Region *r, int x, int y)
{
    int n = r->start[r->nloops];

    if (n >= MAX_VERTS)
        return;
    /* a copy of the last vertex of the loop is not added */
    if (n > r->start[r->nloops - 1] && r->x[n - 1] == x && r->y[n - 1] == y)
        return;
    r->x[n] = x;
    r->y[n] = y;
    r->start[r->nloops]++;
}

static void clear_region(Region *r)
{
    r->nloops = 0;
    r->start[0] = 0;
}

static const int poly_default[][2] = {
    {10, 15}, {60, 15}, {110, 40}, {85, 62}, {108, 105},
    {62, 82}, {40, 108}, {28, 72}, {8, 82}, {22, 45}
};

/* polygon with 10 vertices; arbitrary contour: closed curve
   r(f) = 40 + 9 sin 3f + 5 cos 5f with an elliptic hole inside */
static void set_default_regions(void)
{
    Region *p = &regs[0], *c = &regs[1];
    double f, rr;
    int i;

    clear_region(p);
    new_loop(p);
    for (i = 0; i < 10; i++)
        add_vertex(p, poly_default[i][0], poly_default[i][1]);
    p->seed_x = 40;
    p->seed_y = 40;

    clear_region(c);
    new_loop(c);
    for (i = 0; i < 120; i++) {
        f = 2.0 * 3.14159265358979323846 * i / 120;
        rr = 40 + 9 * sin(3 * f) + 5 * cos(5 * f);
        add_vertex(c, round_int(178 + rr * cos(f)), round_int(62 + rr * sin(f)));
    }
    new_loop(c);
    for (i = 0; i < 48; i++) {
        f = 2.0 * 3.14159265358979323846 * i / 48;
        add_vertex(c, round_int(184 + 13 * cos(f)), round_int(66 + 8 * sin(f)));
    }
    c->seed_x = 152;
    c->seed_y = 60;
}

/* contours and name without any fill */
static void rebuild_raster(void)
{
    int i;

    for (i = 0; i < RAS_W * RAS_H; i++)
        raster[i] = WHITE;
    draw_name();
    draw_region(&regs[0], BOUND);
    draw_region(&regs[1], BOUND);
    fill_info[0] = 0;
}

/* seed fills go as deep as the number of pixels of the region,
   so they run in a thread with a large stack */
#define BIG_STACK (256 << 20)

static void (*stack_job)(void);

static DWORD WINAPI stack_thread(LPVOID p)
{
    (void)p;
    stack_job();
    return 0;
}

static void run_big_stack(void (*job)(void))
{
    HANDLE h;

    stack_job = job;
    h = CreateThread(NULL, BIG_STACK, stack_thread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (!h) {
        job();
        return;
    }
    WaitForSingleObject(h, INFINITE);
    CloseHandle(h);
}

static double now_sec(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;

    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / f.QuadPart;
}

static long count_color(unsigned color)
{
    long n = 0;
    int i;

    for (i = 0; i < RAS_W * RAS_H; i++)
        n += raster[i] == color;
    return n;
}

static void fill_job(void)
{
    double t = now_sec();
    int len;

    alg_fn[alg](&regs[reg], alg_color[alg]);
    t = now_sec() - t;
    len = snprintf(fill_info, sizeof(fill_info),
                   "%s, %s: area S = %ld pixels, time %.3f ms\r\n"
                   "putpixel %ld, getpixel %ld",
                   alg_name[alg], reg_name[reg], count_color(alg_color[alg]), t * 1e3,
                   stats.pixels, stats.reads);
    if (alg <= 1)
        snprintf(fill_info + len, sizeof(fill_info) - len,
                 ", calls %ld, max recursion depth %ld", stats.calls, stats.max_depth);
    else if (alg == 2)
        snprintf(fill_info + len, sizeof(fill_info) - len,
                 ", contour points with up + down != 2: %ld", stats.errors);
}

/* =========================================================== benchmark */

typedef struct {
    double t_raster, t_screen;
    long area;
    FillStats st;
} BenchRes;

static BenchRes bench[NALG];
static int show_table;           /* benchmark table stays until the scene changes */

static void bench_job(void)
{
    HDC hdc = GetDC(wnd);
    double t;
    int a, k;

    for (a = 0; a < NALG; a++) {
        bench[a].t_raster = bench[a].t_screen = 0;
        for (k = 0; k < K; k++) {
            memcpy(raster, base, sizeof(unsigned) * RAS_W * RAS_H);
            t = now_sec();
            alg_fn[a](&regs[reg], alg_color[a]);
            bench[a].t_raster += now_sec() - t;
        }
        bench[a].st = stats;
        bench[a].area = count_color(alg_color[a]);
        for (k = 0; k < K; k++) {
            memcpy(raster, base, sizeof(unsigned) * RAS_W * RAS_H);
            t = now_sec();
            alg_fn[a](&regs[reg], alg_color[a]);
            raster_to_frame();
            copy_to_window(hdc);
            bench[a].t_screen += now_sec() - t;
        }
    }
    ReleaseDC(wnd, hdc);
}

static void show_bench(void)
{
    char b[2048];
    double best;
    int a, len;

    best = bench[0].t_raster;
    for (a = 1; a < NALG; a++)
        if (bench[a].t_raster < best)
            best = bench[a].t_raster;
    len = snprintf(b, sizeof(b), "Speed: %s, every algorithm %d times. Raster - fill only, "
                   "Screen - fill and output to the window\r\n", reg_name[reg], K);
    len += snprintf(b + len, sizeof(b) - len, "%-13s%8s%10s%9s%8s%12s%12s%12s%9s\r\n",
                    "Algorithm", "Area S", "getpixel", "Calls", "Depth", "Raster, ms",
                    "Screen, ms", "ns/pixel", "Ratio");
    for (a = 0; a < NALG; a++)
        len += snprintf(b + len, sizeof(b) - len,
                        "%-13s%8ld%10ld%9ld%8ld%12.2f%12.2f%12.2f%9.2f\r\n",
                        alg_short[a], bench[a].area, bench[a].st.reads, bench[a].st.calls,
                        bench[a].st.max_depth, bench[a].t_raster * 1e3,
                        bench[a].t_screen * 1e3,
                        bench[a].t_raster * 1e9 / ((double)bench[a].area * K),
                        bench[a].t_raster / best);
    SetWindowTextA(out_box, b);
}

static void run_bench(void)
{
    HCURSOR old;

    if (regs[reg].nloops == 0)
        return;
    old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    rebuild_raster();
    memcpy(base, raster, sizeof(unsigned) * RAS_W * RAS_H);
    run_big_stack(bench_job);
    SetCursor(old);
    /* the region is left filled by the selected algorithm */
    rebuild_raster();
    run_big_stack(fill_job);
    show_table = 1;
}

/* ============================================================== window */

enum {
    ID_N = 100, ID_GRID, ID_REG, ID_ALG, ID_K, ID_OUT, ID_STATUS,
    ID_FILL = 200, ID_CLEAR, ID_ERASE, ID_DEFAULT, ID_BENCH, ID_RESET
};

static int dragging, moved, drawing, mouse_x, mouse_y, down_x, down_y;

static void show_info(void)
{
    char b[2048];
    const Region *r = &regs[reg];
    int len, k;

    if (show_table) {
        show_bench();
        return;
    }
    len = snprintf(b, sizeof(b), "%s: %d loop(s), %d vertices, seed point (%d, %d), "
                   "raster %d x %d, N = %d px\r\n", reg_name[reg], r->nloops,
                   r->start[r->nloops], r->seed_x, r->seed_y, RAS_W, RAS_H, N);
    if (reg == 0 && r->nloops > 0)
        for (k = 0; k < r->start[1] && len < 1200; k++)
            len += snprintf(b + len, sizeof(b) - len, "P%d(%d, %d)  ", k, r->x[k], r->y[k]);
    if (fill_info[0])
        len += snprintf(b + len, sizeof(b) - len, "\r\n%s", fill_info);
    snprintf(b + len, sizeof(b) - len, "\r\nBlack - contours, red - seed points, fill colour: "
             "orange - recursive, green - line by line, blue - parity, pink - YX");
    SetWindowTextA(out_box, b);
}

static void logical_xy(int mx, int my, int *x, int *y)
{
    *x = (int)floor(view_x + (double)(mx - PANEL_W) / N);
    *y = (int)floor(view_y - (double)my / N);
}

static void show_status(void)
{
    char b[96];
    int x, y;

    logical_xy(mouse_x, mouse_y, &x, &y);
    snprintf(b, sizeof(b), "N = %d px\r\ncursor: x = %d, y = %d", N, x, y);
    SetWindowTextA(status_box, b);
}

static double get_num(int id, double def, double lo, double hi)
{
    char b[64], *end;
    double v;

    GetDlgItemTextA(wnd, id, b, sizeof(b));
    v = strtod(b, &end);
    if (end == b)
        v = def;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    snprintf(b, sizeof(b), "%g", v);
    SetDlgItemTextA(wnd, id, b);
    return v;
}

static void set_num(int id, double v)
{
    char b[32];

    snprintf(b, sizeof(b), "%g", v);
    SetDlgItemTextA(wnd, id, b);
}

static void read_inputs(void)
{
    N = (int)get_num(ID_N, N, 1, MAX_N);
    K = (int)get_num(ID_K, K, 1, 100000);
    reg = (int)SendDlgItemMessageA(wnd, ID_REG, CB_GETCURSEL, 0, 0);
    alg = (int)SendDlgItemMessageA(wnd, ID_ALG, CB_GETCURSEL, 0, 0);
    if (reg < 0) reg = 0;
    if (alg < 0) alg = 0;
    grid = IsDlgButtonChecked(wnd, ID_GRID) == BST_CHECKED;
}

static HWND add_control(const char *cls, const char *text, DWORD style, DWORD ex,
                        int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             wnd, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

static void add_label(const char *text, int x, int y, int w)
{
    add_control("STATIC", text, 0, 0, x, y + 3, w, 16, -1);
}

static void add_number(int id, const char *v, int x, int y, int w)
{
    add_control("EDIT", v, ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, x, y, w, 21, id);
}

static void add_button(const char *text, int id, int y)
{
    add_control("BUTTON", text, BS_PUSHBUTTON, 0, 10, y, 190, 25, id);
}

static HWND add_combo(int id, const char **items, int n, int y)
{
    HWND c = add_control("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                         10, y, 190, 120, id);
    int i;

    for (i = 0; i < n; i++)
        SendMessageA(c, CB_ADDSTRING, 0, (LPARAM)items[i]);
    SendMessageA(c, CB_SETCURSEL, 0, 0);
    return c;
}

static void create_controls(void)
{
    int y = 8;

    add_label("Pixel size N, px", 10, y, 85);
    add_number(ID_N, "4", 100, y, 40);
    add_control("BUTTON", "Grid", BS_AUTOCHECKBOX, 0, 150, y, 55, 20, ID_GRID);
    CheckDlgButton(wnd, ID_GRID, BST_CHECKED);
    y += 30;
    add_label("Region", 10, y - 4, 190);
    y += 14;
    add_combo(ID_REG, reg_name, 2, y);
    y += 30;
    add_label("Algorithm", 10, y - 4, 190);
    y += 14;
    add_combo(ID_ALG, alg_name, NALG, y);
    y += 32;
    add_button("Fill region", ID_FILL, y);
    y += 28;
    add_button("Clear fill", ID_CLEAR, y);
    y += 28;
    add_button("Erase region contour", ID_ERASE, y);
    y += 28;
    add_button("Default regions", ID_DEFAULT, y);
    y += 36;
    add_label("Repeats K", 10, y, 85);
    add_number(ID_K, "200", 100, y, 60);
    y += 26;
    add_button("Compare speed", ID_BENCH, y);
    y += 36;
    add_button("Reset view", ID_RESET, y);
    y += 32;

    status_box = add_control("STATIC", "", 0, 0, 10, y, 190, 32, ID_STATUS);
    add_control("STATIC", "Mouse wheel: zoom\r\nLeft button: click - seed point,\r\n"
                "drag - move view\r\nRight button: polygon - add vertex,\r\n"
                "contour - hold and draw a loop", 0, 0, 10, y + 34, 195, 80, -1);

    out_box = add_control("EDIT", "", ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                          WS_EX_CLIENTEDGE, PANEL_W, 0, 100, OUT_H, ID_OUT);
    SendMessageA(out_box, WM_SETFONT,
                 (WPARAM)CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                     0, 0, 0, FIXED_PITCH, "Consolas"),
                 TRUE);
}

static void reset_view(void)
{
    N = 4;
    view_x = RAS_W / 2.0 - frame_w / (2.0 * N);
    view_y = RAS_H / 2.0 + frame_h / (2.0 * N);
    set_num(ID_N, N);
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

static void on_button(int id)
{
    read_inputs();
    if (id != ID_RESET && id != ID_GRID)
        show_table = 0;
    if (id == ID_FILL) {
        if (regs[reg].nloops > 0)
            run_big_stack(fill_job);
        else
            snprintf(fill_info, sizeof(fill_info), "%s is empty", reg_name[reg]);
    } else if (id == ID_CLEAR) {
        rebuild_raster();
    } else if (id == ID_ERASE) {
        clear_region(&regs[reg]);
        rebuild_raster();
    } else if (id == ID_DEFAULT) {
        set_default_regions();
        rebuild_raster();
    } else if (id == ID_BENCH) {
        run_bench();
    } else if (id == ID_RESET) {
        reset_view();
    }
    redraw();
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
    set_num(ID_N, N);
    mouse_x = px;
    mouse_y = py;
    redraw();
}

/* vertices are kept one pixel away from the raster border */
static void clamp_xy(int *x, int *y)
{
    if (*x < 1) *x = 1;
    if (*y < 1) *y = 1;
    if (*x > RAS_W - 2) *x = RAS_W - 2;
    if (*y > RAS_H - 2) *y = RAS_H - 2;
}

#define DRAW_STEP 4     /* a new point of a drawn loop is at least this far */

static void on_right_down(int mx, int my)
{
    Region *r = &regs[reg];
    int x, y;

    logical_xy(mx, my, &x, &y);
    clamp_xy(&x, &y);
    if (reg == 0) {
        if (r->nloops == 0)
            new_loop(r);
        add_vertex(r, x, y);
    } else {
        if (r->nloops >= MAX_LOOPS || r->start[r->nloops] >= MAX_VERTS - 1)
            return;
        new_loop(r);
        add_vertex(r, x, y);
        drawing = 1;
        SetCapture(wnd);
    }
    rebuild_raster();
    redraw();
}

static void on_draw_move(int mx, int my)
{
    Region *r = &regs[1];
    int x, y, n = r->start[r->nloops] - 1;

    logical_xy(mx, my, &x, &y);
    clamp_xy(&x, &y);
    if (abs(x - r->x[n]) < DRAW_STEP && abs(y - r->y[n]) < DRAW_STEP)
        return;
    add_vertex(r, x, y);
    rebuild_raster();
    redraw();
}

/* a loop with less than 3 vertices is removed */
static void on_right_up(void)
{
    Region *r = &regs[1];

    drawing = 0;
    ReleaseCapture();
    if (r->nloops > 0 && r->start[r->nloops] - r->start[r->nloops - 1] < 3)
        r->nloops--;
    rebuild_raster();
    redraw();
}

static void draw_seeds(void)
{
    int i, x, y;

    for (i = 0; i < 2; i++) {
        x = regs[i].seed_x;
        y = regs[i].seed_y;
        put_screen(x, y, SEED_COLOR);
        if (N < 6) {
            put_screen(x - 1, y, SEED_COLOR);
            put_screen(x + 1, y, SEED_COLOR);
            put_screen(x, y - 1, SEED_COLOR);
            put_screen(x, y + 1, SEED_COLOR);
        }
    }
}

static LRESULT CALLBACK wnd_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        wnd = hw;
        raster_w = RAS_W;
        raster_h = RAS_H;
        raster = malloc(sizeof(unsigned) * RAS_W * RAS_H);
        base = malloc(sizeof(unsigned) * RAS_W * RAS_H);
        create_controls();
        set_default_regions();
        rebuild_raster();
        show_info();
        return 0;

    case WM_SIZE:
        on_resize();
        InvalidateRect(hw, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        if ((LOWORD(wp) >= ID_FILL && LOWORD(wp) <= ID_RESET) ||
            (LOWORD(wp) == ID_GRID && HIWORD(wp) == BN_CLICKED))
            on_button(LOWORD(wp));
        else if ((LOWORD(wp) == ID_REG || LOWORD(wp) == ID_ALG) && HIWORD(wp) == CBN_SELCHANGE) {
            read_inputs();
            show_table = 0;
            redraw();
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
        if (mouse_x >= PANEL_W && mouse_y < frame_h && !drawing) {
            dragging = 1;
            moved = 0;
            SetCapture(hw);
        }
        return 0;

    case WM_RBUTTONDOWN: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (mx >= PANEL_W && my < frame_h && !dragging) {
            read_inputs();
            show_table = 0;
            on_right_down(mx, my);
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (drawing) {
            on_draw_move(mx, my);
        } else if (dragging) {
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
        if (dragging && !moved) {
            Region *r = &regs[reg];
            logical_xy(down_x, down_y, &r->seed_x, &r->seed_y);
            show_table = 0;
            redraw();
        }
        dragging = 0;
        ReleaseCapture();
        return 0;

    case WM_RBUTTONUP:
        if (drawing)
            on_right_up();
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
        draw_seeds();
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
    wc.lpszClassName = "Lab3";
    RegisterClassA(&wc);

    CreateWindowA("Lab3", "Lab 3 - Filling of regions",
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1220, 820, NULL, NULL, inst, NULL);

    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
