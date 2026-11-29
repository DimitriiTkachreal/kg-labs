/*
 * Lab 1. Rasterization of graphics primitives.
 *
 * The picture is built only by putpixel: each logical pixel is an N x N
 * square in a memory buffer, the buffer is copied to the window once per
 * frame. GDI drawing functions (LineTo, Ellipse, SetPixel, ...) are not used.
 */

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "algorithms.h"

#define NALG 4
static const LineFn alg_fn[NALG] = { dda_sym, dda_asym, bresenham_line, wu_line };
static const char *alg_name[NALG] = { "DDA (symmetric)", "DDA (non-symmetric)",
                                      "Bresenham", "Wu" };

static HWND wnd, out_box, status_box;

/* ======================================================= screen output */

#define PANEL_W 200      /* control panel width */
#define OUT_H   130      /* text output height */
#define MAX_N   64

static unsigned *frame;          /* pixels of the drawing area */
static int frame_w, frame_h;
static int N = 8;                /* pseudo-pixel size */
static double view_x = -1, view_y = -1;  /* logical coords of the top-left corner */

/* draws logical pixel (x, y) as an N x N square */
static void put_screen(int x, int y, unsigned color)
{
    int sx = (int)floor((x - view_x) * N), sy = (int)floor((y - view_y) * N);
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

static void clear_frame(void)
{
    int i;

    for (i = 0; i < frame_w * frame_h; i++)
        frame[i] = WHITE;
}

/* borders of pseudo-pixels */
static void draw_grid(void)
{
    unsigned c = RGBC(215, 215, 215);
    int i, j, off;

    if (N < 4)
        return;
    off = ((int)floor(-view_x * N) % N + N) % N;
    for (i = off; i < frame_w; i += N)
        for (j = 0; j < frame_h; j++)
            frame[j * frame_w + i] = c;
    off = ((int)floor(-view_y * N) % N + N) % N;
    for (j = off; j < frame_h; j += N)
        for (i = 0; i < frame_w; i++)
            frame[j * frame_w + i] = c;
}

static void copy_to_window(HDC hdc)
{
    BITMAPINFO bi;

    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = frame_w;
    bi.bmiHeader.biHeight = -frame_h;   /* rows go top to bottom */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(hdc, PANEL_W, 0, frame_w, frame_h, 0, 0, 0, frame_h,
                      frame, &bi, DIB_RGB_COLORS);
}

/* =================================================== first and last name */

/* Letters are line segments in an 8 x 12 cell: {count, {x1, y1, x2, y2}...} */
typedef struct { int n; signed char seg[7][4]; } Letter;

static const Letter letter_D  = { 6, { {1, 0, 7, 0}, {1, 0, 1, 10}, {7, 0, 7, 10},
                                       {0, 10, 8, 10}, {0, 10, 0, 13}, {8, 10, 8, 13} } };
static const Letter letter_I  = { 3, { {4, 0, 4, 12}, {2, 0, 6, 0}, {2, 12, 6, 12} } };
static const Letter letter_M  = { 4, { {0, 12, 0, 0}, {0, 0, 4, 7}, {4, 7, 8, 0},
                                       {8, 0, 8, 12} } };
static const Letter letter_T  = { 2, { {0, 0, 8, 0}, {4, 0, 4, 12} } };
static const Letter letter_R  = { 6, { {0, 0, 0, 12}, {0, 0, 6, 0}, {6, 0, 8, 2},
                                       {8, 2, 8, 4}, {8, 4, 6, 6}, {6, 6, 0, 6} } };
static const Letter letter_Y  = { 6, { {0, 0, 0, 12}, {8, 0, 8, 12}, {0, 12, 8, 0},
                                       {2, -3, 3, -1}, {3, -1, 5, -1}, {5, -1, 6, -3} } };
static const Letter letter_K  = { 3, { {0, 0, 0, 12}, {0, 6, 8, 0}, {2, 5, 8, 12} } };
static const Letter letter_A  = { 3, { {0, 12, 4, 0}, {4, 0, 8, 12}, {2, 7, 6, 7} } };
static const Letter letter_CH = { 3, { {0, 0, 0, 6}, {0, 6, 8, 6}, {8, 0, 8, 12} } };

/* Dimitrii Tkach, drawn in Ukrainian letters */
static const Letter *first_name[] = { &letter_D, &letter_I, &letter_M, &letter_I,
                                      &letter_T, &letter_R, &letter_I, &letter_Y };
static const Letter *last_name[] = { &letter_T, &letter_K, &letter_A, &letter_CH };

static void draw_word(LineFn line, const Letter **word, int len, int x, int y)
{
    int i, j;

    for (i = 0; i < len; i++, x += 11)
        for (j = 0; j < word[i]->n; j++) {
            const signed char *s = word[i]->seg[j];
            line(x + s[0], y + s[1], x + s[2], y + s[3], BLACK);
        }
}

static void draw_name(LineFn line)
{
    draw_word(line, first_name, 8, 2, 4);
    draw_word(line, last_name, 4, 24, 22);
}

/* ============================================================ benchmark */

#define B_SEGS  1000     /* segments in the test set */
#define B_SIZE  200      /* coordinates are 0..B_SIZE */
#define B_TRIES 3        /* best of 3 runs */

static int b_set[B_SEGS][4];
static unsigned b_raster[B_SIZE + 1][B_SIZE + 1];
static unsigned long b_count;

/* only counts pixels, used once before timing */
static void put_count(int x, int y, unsigned c)
{
    (void)x; (void)y; (void)c;
    b_count++;
}

/* no output at all: measures the algorithm itself */
static void put_none(int x, int y, unsigned c)
{
    (void)x; (void)y; (void)c;
}

static void put_raster(int x, int y, unsigned c)
{
    b_raster[y][x] = c;
}

static double now_sec(void)
{
    LARGE_INTEGER f, c;

    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}

/* same pseudo-random set every time */
static void make_set(void)
{
    unsigned s = 1;
    int i, j;

    for (i = 0; i < B_SEGS; i++)
        for (j = 0; j < 4; j++) {
            s = s * 1103515245u + 12345u;
            b_set[i][j] = (int)((s >> 16) % (B_SIZE + 1));
        }
}

static void draw_set(LineFn line)
{
    int i;

    for (i = 0; i < B_SEGS; i++)
        line(b_set[i][0], b_set[i][1], b_set[i][2], b_set[i][3], BLACK);
}

/* time of K passes over the set, best of B_TRIES */
static double time_set(LineFn line, int k)
{
    double best = 1e30, t0, t;
    int tr, i;

    for (tr = 0; tr < B_TRIES; tr++) {
        t0 = now_sec();
        for (i = 0; i < k; i++)
            draw_set(line);
        t = now_sec() - t0;
        if (t < best)
            best = t;
    }
    return best;
}

/* K passes drawn to the window with N = 1 */
static double time_screen(LineFn line, int k, HDC hdc)
{
    double t0 = now_sec();
    int i;

    for (i = 0; i < k; i++) {
        clear_frame();
        draw_set(line);
        copy_to_window(hdc);
    }
    return now_sec() - t0;
}

static void benchmark(int k, char *out, int size)
{
    double t_none[NALG], t_raster[NALG], t_screen[NALG];
    unsigned long pixels[NALG];
    int saved_n = N, a, len;
    double saved_x = view_x, saved_y = view_y;
    HDC hdc = GetDC(wnd);

    make_set();
    for (a = 0; a < NALG; a++) {
        putpixel = put_count;
        b_count = 0;
        draw_set(alg_fn[a]);
        pixels[a] = b_count;

        putpixel = put_none;
        t_none[a] = time_set(alg_fn[a], k);

        putpixel = put_raster;
        t_raster[a] = time_set(alg_fn[a], k);
    }

    N = 1;
    view_x = view_y = 0;
    putpixel = put_screen;
    for (a = 0; a < NALG; a++)
        t_screen[a] = time_screen(alg_fn[a], k, hdc);
    N = saved_n;
    view_x = saved_x;
    view_y = saved_y;
    ReleaseDC(wnd, hdc);

    len = snprintf(out, size,
                   "Benchmark: %d segments in %dx%d, K = %d passes. "
                   "None/Raster: best of %d runs. Ratio = Raster / Raster of Bresenham\r\n"
                   "%-21s%10s%11s%12s%12s%10s%7s\r\n",
                   B_SEGS, B_SIZE, B_SIZE, k, B_TRIES, "Algorithm", "Pixels", "None, ms",
                   "Raster, ms", "Screen, ms", "ns/pixel", "Ratio");
    for (a = 0; a < NALG; a++)
        len += snprintf(out + len, size - len,
                        "%-21s%10lu%11.2f%12.2f%12.2f%10.2f%7.2f\r\n",
                        alg_name[a], pixels[a] * (unsigned long)k,
                        t_none[a] * 1e3, t_raster[a] * 1e3, t_screen[a] * 1e3,
                        t_raster[a] * 1e9 / ((double)pixels[a] * k),
                        t_raster[a] / t_raster[2]);
}

/* ============================================================== window */

enum {
    ID_N = 100, ID_GRID, ID_ALG, ID_X1, ID_Y1, ID_X2, ID_Y2, ID_XC, ID_YC, ID_R, ID_K,
    ID_OUT, ID_STATUS,
    ID_ALL = 200, ID_LINE, ID_CIRCLE, ID_NAME, ID_BENCH, ID_RESET
};
enum { SCENE_ALL, SCENE_LINE, SCENE_CIRCLE, SCENE_NAME };

static int scene = SCENE_ALL, alg = 2, grid = 1, passes = 100;
static int lx1 = 3, ly1 = 3, lx2 = 61, ly2 = 32;   /* line */
static int cx = 40, cy = 30, cr = 25;              /* circle */
static int dragging, mouse_x, mouse_y;

static void draw_scene(void)
{
    /* segments in different directions; the first three have slope 1/2 or 2,
       where rounding in DDA and the choice in Bresenham give different pixels */
    static const int test[4][4] = {
        {1, 2, 21, 12}, {1, 14, 11, 34}, {22, 34, 2, 24}, {24, 14, 18, 30}
    };
    static const unsigned color[NALG] = {
        BLACK, RGBC(0, 0, 200), RGBC(200, 0, 0), BLACK
    };
    int a, i;

    putpixel = put_screen;
    clear_frame();
    switch (scene) {
    case SCENE_ALL:
        for (a = 0; a < NALG; a++)
            for (i = 0; i < 4; i++)
                alg_fn[a](a * 25 + test[i][0], test[i][1],
                          a * 25 + test[i][2], test[i][3], color[a]);
        break;
    case SCENE_LINE:
        alg_fn[alg](lx1, ly1, lx2, ly2, BLACK);
        break;
    case SCENE_CIRCLE:
        bresenham_circle(cx, cy, cr, BLACK);
        break;
    case SCENE_NAME:
        draw_name(alg_fn[alg]);
        break;
    }
    if (grid)
        draw_grid();
}

static void show_caption(void)
{
    char b[256];

    switch (scene) {
    case SCENE_ALL:
        snprintf(b, sizeof(b), "Left to right: symmetric DDA (black), non-symmetric DDA "
                 "(blue), Bresenham (red), Wu (gray shades).\r\n"
                 "The same four test segments for each algorithm, N = %d px", N);
        break;
    case SCENE_LINE:
        snprintf(b, sizeof(b), "Line (%d, %d) - (%d, %d), %s, N = %d px",
                 lx1, ly1, lx2, ly2, alg_name[alg], N);
        break;
    case SCENE_CIRCLE:
        snprintf(b, sizeof(b), "Bresenham circle: center (%d, %d), R = %d, N = %d px\r\n"
                 "(the circle always uses Bresenham, the line algorithm list "
                 "does not apply)", cx, cy, cr, N);
        break;
    default:
        snprintf(b, sizeof(b), "First and last name, %s, N = %d px", alg_name[alg], N);
        break;
    }
    SetWindowTextA(out_box, b);
}

static void show_status(void)
{
    char b[96];
    int x = (int)floor(view_x + (double)(mouse_x - PANEL_W) / N);
    int y = (int)floor(view_y + (double)mouse_y / N);

    snprintf(b, sizeof(b), "N = %d px\r\ncursor: x = %d, y = %d", N, x, y);
    SetWindowTextA(status_box, b);
}

#define MAX_COORD 10000
#define MAX_K     10000

/* reads a number from a field and keeps it in [lo, hi];
   a wrong or out of range value is corrected in the field too */
static int get_int(int id, int def, int lo, int hi)
{
    BOOL ok;
    int v = (int)GetDlgItemInt(wnd, id, &ok, TRUE);

    if (!ok)
        v = def;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    SetDlgItemInt(wnd, id, v, TRUE);
    return v;
}

static void read_inputs(void)
{
    N = get_int(ID_N, N, 1, MAX_N);
    grid = IsDlgButtonChecked(wnd, ID_GRID) == BST_CHECKED;
    alg = (int)SendDlgItemMessageA(wnd, ID_ALG, CB_GETCURSEL, 0, 0);
    if (alg < 0) alg = 2;
    lx1 = get_int(ID_X1, lx1, -MAX_COORD, MAX_COORD);
    ly1 = get_int(ID_Y1, ly1, -MAX_COORD, MAX_COORD);
    lx2 = get_int(ID_X2, lx2, -MAX_COORD, MAX_COORD);
    ly2 = get_int(ID_Y2, ly2, -MAX_COORD, MAX_COORD);
    cx = get_int(ID_XC, cx, -MAX_COORD, MAX_COORD);
    cy = get_int(ID_YC, cy, -MAX_COORD, MAX_COORD);
    cr = get_int(ID_R, cr, 0, MAX_COORD);
    passes = get_int(ID_K, passes, 1, MAX_K);
}

static HWND add_control(const char *cls, const char *text, DWORD style, DWORD ex,
                        int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             wnd, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

static void add_label(const char *text, int y)
{
    add_control("STATIC", text, 0, 0, 10, y, 180, 16, -1);
}

static void add_number(int id, int v, int x, int y)
{
    char b[16];

    snprintf(b, sizeof(b), "%d", v);
    add_control("EDIT", b, ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, x, y, 40, 21, id);
}

static void create_controls(void)
{
    static const char *buttons[] = {
        "All algorithms", "Line", "Circle", "First and last name", "Benchmark",
        "Reset view"
    };
    HWND combo;
    int i, y = 8;

    add_label("Pixel size N, px", y);
    add_number(ID_N, N, 10, y + 18);
    add_control("BUTTON", "Grid", BS_AUTOCHECKBOX, 0, 70, y + 18, 100, 21, ID_GRID);
    CheckDlgButton(wnd, ID_GRID, BST_CHECKED);
    y += 48;

    add_label("Line algorithm", y);
    combo = add_control("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                        10, y + 18, 180, 200, ID_ALG);
    for (i = 0; i < NALG; i++)
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)alg_name[i]);
    SendMessageA(combo, CB_SETCURSEL, alg, 0);
    y += 48;

    add_label("Line x1 y1 x2 y2", y);
    add_number(ID_X1, lx1, 10, y + 18);
    add_number(ID_Y1, ly1, 55, y + 18);
    add_number(ID_X2, lx2, 100, y + 18);
    add_number(ID_Y2, ly2, 145, y + 18);
    y += 48;

    add_label("Circle xc yc R", y);
    add_number(ID_XC, cx, 10, y + 18);
    add_number(ID_YC, cy, 55, y + 18);
    add_number(ID_R, cr, 100, y + 18);
    y += 48;

    add_label("Benchmark passes K", y);
    add_number(ID_K, passes, 10, y + 18);
    y += 52;

    for (i = 0; i < 6; i++)
        add_control("BUTTON", buttons[i], BS_PUSHBUTTON, 0, 10, y + i * 31, 180, 27,
                    ID_ALL + i);
    y += 6 * 31 + 6;

    status_box = add_control("STATIC", "", 0, 0, 10, y, 180, 34, ID_STATUS);
    add_control("STATIC", "Mouse wheel: zoom\r\nLeft button: move", 0, 0, 10, y + 40,
                180, 34, -1);

    out_box = add_control("EDIT", "", ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                          WS_EX_CLIENTEDGE, PANEL_W, 0, 100, OUT_H, ID_OUT);
    SendMessageA(out_box, WM_SETFONT,
                 (WPARAM)CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                     0, 0, 0, FIXED_PITCH, "Consolas"), TRUE);
}

static void on_resize(void)
{
    RECT rc;

    GetClientRect(wnd, &rc);
    frame_w = rc.right - PANEL_W;
    frame_h = rc.bottom - OUT_H;
    if (frame_w < 1) frame_w = 1;
    if (frame_h < 1) frame_h = 1;
    free(frame);
    frame = malloc(sizeof(unsigned) * frame_w * frame_h);
    MoveWindow(out_box, PANEL_W, frame_h, frame_w, OUT_H, TRUE);
}

static void on_button(int id)
{
    static char text[2048];

    read_inputs();
    if (id == ID_RESET) {
        N = 8;
        view_x = view_y = -1;
        SetDlgItemInt(wnd, ID_N, N, TRUE);
    } else if (id == ID_BENCH) {
        HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));
        benchmark(passes, text, sizeof(text));
        SetCursor(old);
        SetWindowTextA(out_box, text);
    } else if (id != ID_GRID) {
        scene = id - ID_ALL;
        show_caption();
    }
    show_status();
    InvalidateRect(wnd, NULL, FALSE);
}

/* zoom around the point under the cursor */
static void on_wheel(int px, int py, int up)
{
    double lx = view_x + (double)(px - PANEL_W) / N;
    double ly = view_y + (double)py / N;

    if (up)
        N += N < 8 ? 1 : N / 4;
    else
        N -= N <= 8 ? 1 : N / 5;
    if (N < 1) N = 1;
    if (N > MAX_N) N = MAX_N;

    view_x = lx - (double)(px - PANEL_W) / N;
    view_y = ly - (double)py / N;
    SetDlgItemInt(wnd, ID_N, N, TRUE);
    mouse_x = px;
    mouse_y = py;
    show_status();
    show_caption();
    InvalidateRect(wnd, NULL, FALSE);
}

static LRESULT CALLBACK wnd_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        wnd = hw;
        create_controls();
        show_caption();
        return 0;

    case WM_SIZE:
        on_resize();
        InvalidateRect(hw, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_GRID || (LOWORD(wp) >= ID_ALL && LOWORD(wp) <= ID_RESET))
            on_button(LOWORD(wp));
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
        if ((short)LOWORD(lp) >= PANEL_W) {
            dragging = 1;
            mouse_x = (short)LOWORD(lp);
            mouse_y = (short)HIWORD(lp);
            SetCapture(hw);
        }
        return 0;

    case WM_MOUSEMOVE: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);

        if (dragging) {
            view_x -= (double)(mx - mouse_x) / N;
            view_y -= (double)(my - mouse_y) / N;
            InvalidateRect(hw, NULL, FALSE);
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
        draw_scene();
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
    wc.lpszClassName = "Lab1";
    RegisterClassA(&wc);

    CreateWindowA("Lab1", "Lab 1 - Rasterization of graphics primitives",
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1220, 700, NULL, NULL, inst, NULL);

    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
