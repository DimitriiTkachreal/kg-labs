/*
 * Lab 1. Rasterization of graphics primitives.
 *
 * Every pixel is set by our own putpixel into a memory buffer; the buffer
 * is copied to the window once per frame. GDI drawing functions (LineTo,
 * Ellipse, SetPixel, ...) are not used for the picture.
 */

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "bench.h"
#include "canvas.h"
#include "circle.h"
#include "font.h"
#include "line.h"
#include "raster.h"

#define PANEL_W 200
#define OUT_H   130
#define MAX_N   64

enum {
    ID_N = 100, ID_GRID, ID_ALG, ID_X1, ID_Y1, ID_X2, ID_Y2, ID_XC, ID_YC, ID_R, ID_K,
    ID_OUT, ID_STATUS,
    ID_ALL = 200, ID_LINE, ID_CIRCLE, ID_NAME, ID_BENCH, ID_RESET
};

enum { MODE_ALL, MODE_LINE, MODE_CIRCLE, MODE_NAME };

static HWND wnd, out_box, status_box;
static int show_grid = 1, alg = 2, mode = MODE_ALL, passes = 100;
static int lx1 = 3, ly1 = 3, lx2 = 60, ly2 = 25;
static int cx = 40, cy = 30, cr = 25;
static int dragging, mouse_x, mouse_y;

/* ---- drawing ---- */

static void draw_scene(void)
{
    static const int tests[4][4] = {
        {1, 2, 22, 10}, {1, 13, 8, 34}, {22, 34, 2, 24}, {24, 14, 18, 30}
    };
    static const unsigned colors[NALG] = {
        RGBC(0, 0, 0), RGBC(0, 0, 200), RGBC(200, 0, 0), RGBC(0, 0, 0)
    };
    int a, i;

    putpixel = canvas_put;
    canvas_clear(WHITE);

    switch (mode) {
    case MODE_ALL:
        for (a = 0; a < NALG; a++)
            for (i = 0; i < 4; i++)
                line_algs[a](a * 25 + tests[i][0], tests[i][1],
                             a * 25 + tests[i][2], tests[i][3], colors[a]);
        bresenham_circle(112, 18, 10, BLACK);
        break;
    case MODE_LINE:
        line_algs[alg](lx1, ly1, lx2, ly2, BLACK);
        break;
    case MODE_CIRCLE:
        bresenham_circle(cx, cy, cr, BLACK);
        break;
    case MODE_NAME:
        draw_name(line_algs[alg], 2, 4, BLACK);
        break;
    }
    if (show_grid)
        canvas_grid();
}

static void blit(HDC hdc)
{
    BITMAPINFO bi;

    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = canvas.w;
    bi.bmiHeader.biHeight = -canvas.h;   /* top-down rows */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(hdc, PANEL_W, 0, canvas.w, canvas.h, 0, 0, 0, canvas.h,
                      canvas.pixels, &bi, DIB_RGB_COLORS);
}

/* ---- benchmark ---- */

/* K times: clear, draw the set with N = 1, copy to the window */
static void bench_screen(BenchResult res[NALG], int k)
{
    Canvas saved = canvas;
    HDC hdc = GetDC(wnd);
    double t0;
    int a, i;

    canvas.n = 1;
    canvas.pan_x = canvas.pan_y = 0;
    putpixel = canvas_put;
    for (a = 0; a < NALG; a++) {
        t0 = now_sec();
        for (i = 0; i < k; i++) {
            canvas_clear(WHITE);
            bench_draw_set(line_algs[a]);
            blit(hdc);
        }
        res[a].t_screen = now_sec() - t0;
    }
    ReleaseDC(wnd, hdc);
    canvas = saved;
}

static void run_benchmark(void)
{
    BenchResult r[NALG];
    char buf[2048];
    int a, len;
    HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));

    bench_memory(r, passes);
    bench_screen(r, passes);
    SetCursor(old);

    len = snprintf(buf, sizeof(buf),
                   "Benchmark: %d segments in %dx%d, K = %d passes "
                   "(none/memory: best of %d)\r\n"
                   "%-17s%11s%11s%12s%12s%10s%8s\r\n",
                   BENCH_SEGS, BENCH_SIZE, BENCH_SIZE, passes, BENCH_TRIES,
                   "Algorithm", "Pixels", "None, ms", "Memory, ms", "Screen, ms",
                   "ns/pixel", "Ratio");
    for (a = 0; a < NALG; a++)
        len += snprintf(buf + len, sizeof(buf) - len,
                        "%-17s%11lu%11.2f%12.2f%12.2f%10.2f%8.2f\r\n",
                        line_alg_names[a], r[a].pixels * (unsigned long)passes,
                        r[a].t_none * 1e3, r[a].t_memory * 1e3, r[a].t_screen * 1e3,
                        r[a].t_memory * 1e9 / ((double)r[a].pixels * passes),
                        r[a].t_memory / r[2].t_memory);
    SetWindowTextA(out_box, buf);
}

/* ---- controls ---- */

static void show_caption(void)
{
    char b[256];

    switch (mode) {
    case MODE_ALL:
        snprintf(b, sizeof(b), "Left to right: symmetric DDA (black), simple DDA (blue), "
                 "Bresenham (red), Wu (gray shades).\r\n"
                 "Top right: Bresenham circle, R = 10.");
        break;
    case MODE_LINE:
        snprintf(b, sizeof(b), "Line (%d, %d) - (%d, %d), %s, N = %d px",
                 lx1, ly1, lx2, ly2, line_alg_names[alg], canvas.n);
        break;
    case MODE_CIRCLE:
        snprintf(b, sizeof(b), "Bresenham circle: center (%d, %d), R = %d, N = %d px",
                 cx, cy, cr, canvas.n);
        break;
    default:
        snprintf(b, sizeof(b), "Name, %s, N = %d px", line_alg_names[alg], canvas.n);
        break;
    }
    SetWindowTextA(out_box, b);
}

static void update_status(void)
{
    char b[96];
    double x = canvas.pan_x + (double)(mouse_x - PANEL_W) / canvas.n;
    double y = canvas.pan_y + (double)mouse_y / canvas.n;

    snprintf(b, sizeof(b), "N = %d px\r\ncursor: x = %d, y = %d",
             canvas.n, (int)floor(x), (int)floor(y));
    SetWindowTextA(status_box, b);
}

static int get_int(int id, int def)
{
    BOOL ok;
    int v = (int)GetDlgItemInt(wnd, id, &ok, TRUE);
    return ok ? v : def;
}

static void read_inputs(void)
{
    canvas.n = get_int(ID_N, canvas.n);
    if (canvas.n < 1) canvas.n = 1;
    if (canvas.n > MAX_N) canvas.n = MAX_N;
    show_grid = IsDlgButtonChecked(wnd, ID_GRID) == BST_CHECKED;
    alg = (int)SendDlgItemMessageA(wnd, ID_ALG, CB_GETCURSEL, 0, 0);
    if (alg < 0) alg = 2;
    lx1 = get_int(ID_X1, lx1);
    ly1 = get_int(ID_Y1, ly1);
    lx2 = get_int(ID_X2, lx2);
    ly2 = get_int(ID_Y2, ly2);
    cx = get_int(ID_XC, cx);
    cy = get_int(ID_YC, cy);
    cr = abs(get_int(ID_R, cr));
    passes = get_int(ID_K, passes);
    if (passes < 1) passes = 1;
}

static HWND control(const char *cls, const char *text, DWORD style, DWORD ex,
                    int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             wnd, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

static void label(const char *text, int y)
{
    control("STATIC", text, 0, 0, 10, y, 180, 16, -1);
}

static void int_box(int id, int v, int x, int y)
{
    char b[16];

    snprintf(b, sizeof(b), "%d", v);
    control("EDIT", b, ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, x, y, 40, 21, id);
}

static void create_controls(void)
{
    static const char *buttons[] = {
        "All algorithms", "Line", "Circle", "Name", "Benchmark", "Reset view"
    };
    HWND combo;
    int i, y = 8;

    label("Pixel size N, px", y);
    int_box(ID_N, canvas.n, 10, y + 18);
    control("BUTTON", "Grid", BS_AUTOCHECKBOX, 0, 70, y + 18, 100, 21, ID_GRID);
    CheckDlgButton(wnd, ID_GRID, BST_CHECKED);
    y += 48;

    label("Line algorithm", y);
    combo = control("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                    10, y + 18, 180, 200, ID_ALG);
    for (i = 0; i < NALG; i++)
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)line_alg_names[i]);
    SendMessageA(combo, CB_SETCURSEL, alg, 0);
    y += 48;

    label("Line x1 y1 x2 y2", y);
    int_box(ID_X1, lx1, 10, y + 18);
    int_box(ID_Y1, ly1, 55, y + 18);
    int_box(ID_X2, lx2, 100, y + 18);
    int_box(ID_Y2, ly2, 145, y + 18);
    y += 48;

    label("Circle xc yc R", y);
    int_box(ID_XC, cx, 10, y + 18);
    int_box(ID_YC, cy, 55, y + 18);
    int_box(ID_R, cr, 100, y + 18);
    y += 48;

    label("Benchmark passes K", y);
    int_box(ID_K, passes, 10, y + 18);
    y += 52;

    for (i = 0; i < 6; i++)
        control("BUTTON", buttons[i], BS_PUSHBUTTON, 0, 10, y + i * 31, 180, 27,
                ID_ALL + i);
    y += 6 * 31 + 6;

    status_box = control("STATIC", "", 0, 0, 10, y, 180, 34, ID_STATUS);
    control("STATIC", "Mouse wheel: zoom\r\nLeft button: pan", 0, 0, 10, y + 40,
            180, 34, -1);

    out_box = control("EDIT", "", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                      WS_EX_CLIENTEDGE, PANEL_W, 0, 100, OUT_H, ID_OUT);
    SendMessageA(out_box, WM_SETFONT,
                 (WPARAM)CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                     0, 0, 0, FIXED_PITCH, "Consolas"), TRUE);
}

static void layout(void)
{
    RECT rc;

    GetClientRect(wnd, &rc);
    canvas_resize(rc.right - PANEL_W, rc.bottom - OUT_H);
    MoveWindow(out_box, PANEL_W, canvas.h, canvas.w, OUT_H, TRUE);
}

/* zoom around the point under the cursor */
static void zoom(int px, int py, int up)
{
    double x = canvas.pan_x + (double)(px - PANEL_W) / canvas.n;
    double y = canvas.pan_y + (double)py / canvas.n;
    int n = canvas.n;

    if (up)
        n += n < 8 ? 1 : n / 4;
    else
        n -= n <= 8 ? 1 : n / 5;
    if (n < 1) n = 1;
    if (n > MAX_N) n = MAX_N;

    canvas.n = n;
    canvas.pan_x = x - (double)(px - PANEL_W) / n;
    canvas.pan_y = y - (double)py / n;
    SetDlgItemInt(wnd, ID_N, n, TRUE);
}

static void on_command(int id)
{
    if (id == ID_GRID) {
        read_inputs();
    } else if (id >= ID_ALL && id <= ID_RESET) {
        read_inputs();
        if (id == ID_RESET) {
            canvas.n = 8;
            canvas.pan_x = canvas.pan_y = -1;
            SetDlgItemInt(wnd, ID_N, canvas.n, TRUE);
        } else if (id == ID_BENCH) {
            run_benchmark();
        } else {
            mode = id - ID_ALL;
            show_caption();
        }
        update_status();
    } else {
        return;
    }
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
        layout();
        InvalidateRect(hw, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        on_command(LOWORD(wp));
        return 0;

    case WM_MOUSEWHEEL: {
        POINT pt;

        pt.x = (short)LOWORD(lp);
        pt.y = (short)HIWORD(lp);
        ScreenToClient(hw, &pt);
        if (pt.x < PANEL_W || pt.y >= canvas.h)
            return 0;
        zoom(pt.x, pt.y, (short)HIWORD(wp) > 0);
        mouse_x = pt.x;
        mouse_y = pt.y;
        update_status();
        show_caption();
        InvalidateRect(hw, NULL, FALSE);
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
            canvas.pan_x -= (double)(mx - mouse_x) / canvas.n;
            canvas.pan_y -= (double)(my - mouse_y) / canvas.n;
            InvalidateRect(hw, NULL, FALSE);
        }
        mouse_x = mx;
        mouse_y = my;
        if (mx >= PANEL_W)
            update_status();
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
        blit(hdc);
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
    wc.lpszClassName = "Lab1Raster";
    RegisterClassA(&wc);

    CreateWindowA("Lab1Raster", "Lab 1 - Rasterization of graphics primitives",
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1220, 700, NULL, NULL, inst, NULL);

    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
