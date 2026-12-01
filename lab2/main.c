/*
 * Lab 2. Bezier curve and geometric transformations.
 *
 * The curve is built on any number of control points (4..16) by two
 * algorithms: Bernstein polynomials and the geometric one (de Casteljau).
 * Rotation, scaling, reflection and translation are 3x3 matrices in
 * homogeneous coordinates applied to the control points.
 * As in lab 1, everything is drawn only with putpixel. The origin is in the
 * middle of the drawing area, y goes up.
 */

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "bezier.h"
#include "transform.h"

#define PI 3.14159265358979323846

static const BezierFn alg_fn[2] = { bezier_bernstein, bezier_casteljau };
static const char *alg_name[2] = { "Bernstein polynomials", "Geometric (de Casteljau)" };

static HWND wnd, out_box, status_box;

/* ======================================================= screen output */

#define PANEL_W 210      /* control panel width */
#define OUT_H   120      /* text output height */
#define MAX_N   64

static unsigned *frame;          /* pixels of the drawing area */
static int frame_w, frame_h;
static int N = 4;                /* pseudo-pixel size */
static double view_x, view_y;    /* logical x of the left edge, y of the top edge */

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

static void clear_frame(void)
{
    int i;

    for (i = 0; i < frame_w * frame_h; i++)
        frame[i] = WHITE;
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

/* =================================================== points and curve */

static const Point default_points[] = {
    {5, 5}, {15, 45}, {45, 55}, {60, 10}, {85, 5}, {95, 40}
};

static Point pts[MAX_POINTS];       /* control points P0..Pn */
static Point prev_pts[MAX_POINTS];  /* points before the last transformation */
static int npts, has_prev;
static int alg, steps_in, grid = 1, show_poly = 1, show_prev = 1, show_constr;
static double t_constr = 0.5;
static double cx, cy;               /* point (x0, y0) for rotation and scaling */
static char last_op[512];           /* last transformation and its matrix */

static int curve_steps(const Point *p)
{
    return steps_in > 0 ? steps_in : bezier_steps(p, npts);
}

static void draw_axes(void)
{
    unsigned c = RGBC(150, 170, 200);
    int x0 = (int)floor(view_x), x1 = x0 + frame_w / N + 1;
    int y1 = (int)ceil(view_y), y0 = y1 - frame_h / N - 1;

    bresenham_line(x0, 0, x1, 0, c);
    bresenham_line(0, y0, 0, y1, c);
}

/* 3 x 3 square around a point */
static void draw_mark(double px, double py, unsigned color)
{
    int x = round_int(px), y = round_int(py), i, j;

    for (j = -1; j <= 1; j++)
        for (i = -1; i <= 1; i++)
            putpixel(x + i, y + j, color);
}

static void draw_polyline(const Point *p, int n, unsigned color)
{
    int i;

    for (i = 0; i + 1 < n; i++)
        bresenham_line(round_int(p[i].x), round_int(p[i].y),
                       round_int(p[i + 1].x), round_int(p[i + 1].y), color);
}

static void draw_scene(void)
{
    static const unsigned level_color[4] = {
        RGBC(230, 140, 0), RGBC(0, 170, 170), RGBC(170, 0, 170), RGBC(120, 120, 0)
    };
    Point r;
    int i;

    putpixel = put_screen;
    clear_frame();
    if (grid)
        draw_grid();
    draw_axes();
    if (show_prev && has_prev)
        bezier_draw(alg_fn[alg], prev_pts, npts, curve_steps(prev_pts), RGBC(255, 170, 170));
    if (show_poly)
        draw_polyline(pts, npts, RGBC(170, 170, 170));
    if (show_constr)
        casteljau_lines(pts, npts, t_constr, level_color);
    bezier_draw(alg_fn[alg], pts, npts, curve_steps(pts), BLACK);
    for (i = 0; i < npts; i++)
        draw_mark(pts[i].x, pts[i].y, RGBC(0, 90, 220));
    if (show_constr) {
        bezier_casteljau(pts, npts, t_constr, &r);
        draw_mark(r.x, r.y, RGBC(220, 0, 0));
    }
    draw_mark(cx, cy, RGBC(0, 160, 0));
}

static void set_default_points(void)
{
    int i;

    npts = sizeof(default_points) / sizeof(default_points[0]);
    for (i = 0; i < npts; i++)
        pts[i] = default_points[i];
    has_prev = 0;
    last_op[0] = 0;
}

/* centre of the control points, rounded */
static void center_of_points(void)
{
    double sx = 0, sy = 0;
    int i;

    for (i = 0; i < npts; i++) {
        sx += pts[i].x;
        sy += pts[i].y;
    }
    cx = round_int(sx / npts);
    cy = round_int(sy / npts);
}

#define MAX_COORD 10000

/* the transformation is not done if a point would go further than MAX_COORD,
   otherwise repeated scaling makes the numbers too large for int */
static int apply(Mat3 m)
{
    Point q[MAX_POINTS];
    int i;

    for (i = 0; i < npts; i++)
        q[i] = pts[i];
    transform_points(q, npts, m);
    for (i = 0; i < npts; i++)
        if (fabs(q[i].x) > MAX_COORD || fabs(q[i].y) > MAX_COORD)
            return 0;
    for (i = 0; i < npts; i++) {
        prev_pts[i] = pts[i];
        pts[i] = q[i];
    }
    has_prev = 1;
    return 1;
}

/* ============================================================== window */

enum {
    ID_N = 100, ID_GRID, ID_ALG, ID_STEPS, ID_POLY, ID_PREV, ID_CONSTR, ID_T,
    ID_CX, ID_CY, ID_PHI, ID_MX, ID_MY, ID_DX, ID_DY, ID_OUT, ID_STATUS,
    ID_DRAW = 200, ID_DELETE, ID_DEFAULT, ID_CENTER,
    ID_ROTATE, ID_SCALE, ID_REFX, ID_REFY, ID_MOVE, ID_RESET
};

static int dragging, drag_point = -1, mouse_x, mouse_y;

static void show_info(void)
{
    char b[2048];
    int i, len;

    len = snprintf(b, sizeof(b), "%s, %d points, degree n = %d, steps = %d, N = %d px\r\n",
                   alg_name[alg], npts, npts - 1, curve_steps(pts), N);
    for (i = 0; i < npts; i++)
        len += snprintf(b + len, sizeof(b) - len, "P%d(%.1f, %.1f)  ", i, pts[i].x, pts[i].y);
    if (last_op[0])
        len += snprintf(b + len, sizeof(b) - len, "\r\n%s", last_op);
    snprintf(b + len, sizeof(b) - len, "\r\nBlack - curve, gray - control polygon, "
             "blue - control points, green - (x0, y0), pink - before last transformation");
    SetWindowTextA(out_box, b);
}

static void show_status(void)
{
    char b[96];
    int x = (int)floor(view_x + (double)(mouse_x - PANEL_W) / N);
    int y = (int)floor(view_y - (double)mouse_y / N);

    snprintf(b, sizeof(b), "N = %d px\r\ncursor: x = %d, y = %d", N, x, y);
    SetWindowTextA(status_box, b);
}

/* reads a number from a field and keeps it in [lo, hi];
   a wrong or out of range value is corrected in the field too */
static double get_num(int id, double def, double lo, double hi)
{
    char b[64], *end;
    double v;
    int i;

    GetDlgItemTextA(wnd, id, b, sizeof(b));
    for (i = 0; b[i]; i++)
        if (b[i] == ',')
            b[i] = '.';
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
    steps_in = (int)get_num(ID_STEPS, steps_in, 0, 100000);
    t_constr = get_num(ID_T, t_constr, 0, 1);
    cx = get_num(ID_CX, cx, -MAX_COORD, MAX_COORD);
    cy = get_num(ID_CY, cy, -MAX_COORD, MAX_COORD);
    alg = (int)SendDlgItemMessageA(wnd, ID_ALG, CB_GETCURSEL, 0, 0);
    if (alg < 0) alg = 0;
    grid = IsDlgButtonChecked(wnd, ID_GRID) == BST_CHECKED;
    show_poly = IsDlgButtonChecked(wnd, ID_POLY) == BST_CHECKED;
    show_prev = IsDlgButtonChecked(wnd, ID_PREV) == BST_CHECKED;
    show_constr = IsDlgButtonChecked(wnd, ID_CONSTR) == BST_CHECKED;
}

static void transform(int id)
{
    double phi, mx, my, dx, dy;
    Mat3 m, r;
    int len;

    switch (id) {
    case ID_ROTATE:
        phi = get_num(ID_PHI, 0, -360, 360);
        mat_rotate(m, phi * PI / 180.0);
        mat_about(r, m, cx, cy);
        len = snprintf(last_op, sizeof(last_op),
                       "Rotation by %g deg about (%g, %g): P = T(x0, y0) R T(-x0, -y0)",
                       phi, cx, cy);
        break;
    case ID_SCALE:
        mx = get_num(ID_MX, 1, 0.01, 100);
        my = get_num(ID_MY, 1, 0.01, 100);
        mat_scale(m, mx, my);
        mat_about(r, m, cx, cy);
        len = snprintf(last_op, sizeof(last_op),
                       "Scaling Mx = %g, My = %g about (%g, %g): P = T(x0, y0) S T(-x0, -y0)",
                       mx, my, cx, cy);
        break;
    case ID_REFX:
        mat_reflect_x(r);
        len = snprintf(last_op, sizeof(last_op), "Reflection in the x axis: x* = x, y* = -y");
        break;
    case ID_REFY:
        mat_reflect_y(r);
        len = snprintf(last_op, sizeof(last_op), "Reflection in the y axis: x* = -x, y* = y");
        break;
    default:
        dx = get_num(ID_DX, 0, -MAX_COORD, MAX_COORD);
        dy = get_num(ID_DY, 0, -MAX_COORD, MAX_COORD);
        mat_translate(r, dx, dy);
        len = snprintf(last_op, sizeof(last_op), "Translation: x* = x + %g, y* = y + %g", dx, dy);
        break;
    }
    snprintf(last_op + len, sizeof(last_op) - len,
             "\r\n[x* y* 1] = [P] [x y 1],  P = [%.3f %.3f %.3f; %.3f %.3f %.3f; %g %g %g]",
             r[0][0], r[0][1], r[0][2], r[1][0], r[1][1], r[1][2], r[2][0], r[2][1], r[2][2]);
    if (!apply(r))
        snprintf(last_op, sizeof(last_op),
                 "Not done: a point would be further than %d from the origin", MAX_COORD);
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

static void add_check(const char *text, int id, int on, int x, int y, int w)
{
    add_control("BUTTON", text, BS_AUTOCHECKBOX, 0, x, y, w, 20, id);
    CheckDlgButton(wnd, id, on ? BST_CHECKED : BST_UNCHECKED);
}

static void add_button(const char *text, int id, int y)
{
    add_control("BUTTON", text, BS_PUSHBUTTON, 0, 10, y, 190, 25, id);
}

static void create_controls(void)
{
    HWND combo;
    int y = 8;

    add_label("Pixel size N, px", 10, y, 85);
    add_number(ID_N, "4", 100, y, 40);
    add_check("Grid", ID_GRID, 1, 150, y, 55);
    y += 28;
    combo = add_control("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                        10, y, 190, 100, ID_ALG);
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)alg_name[0]);
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)alg_name[1]);
    SendMessageA(combo, CB_SETCURSEL, 0, 0);
    y += 28;
    add_label("Steps (0 = auto)", 10, y, 85);
    add_number(ID_STEPS, "0", 100, y, 40);
    y += 26;
    add_check("Control polygon", ID_POLY, 1, 10, y, 190);
    y += 20;
    add_check("Before last transformation", ID_PREV, 1, 10, y, 190);
    y += 20;
    add_check("Construction, t =", ID_CONSTR, 0, 10, y, 110);
    add_number(ID_T, "0.5", 125, y - 1, 45);
    y += 26;
    add_button("Draw", ID_DRAW, y);
    y += 28;
    add_button("Delete last point", ID_DELETE, y);
    y += 28;
    add_button("Default points", ID_DEFAULT, y);
    y += 36;

    add_label("Point x0", 10, y, 45);
    add_number(ID_CX, "0", 57, y, 45);
    add_label("y0", 112, y, 15);
    add_number(ID_CY, "0", 130, y, 45);
    y += 26;
    add_button("x0, y0 = centre of points", ID_CENTER, y);
    y += 34;

    add_label("Angle, deg", 10, y, 60);
    add_number(ID_PHI, "45", 72, y, 50);
    y += 24;
    add_button("Rotate about (x0, y0)", ID_ROTATE, y);
    y += 32;
    add_label("Mx", 10, y, 15);
    add_number(ID_MX, "1.5", 30, y, 45);
    add_label("My", 90, y, 15);
    add_number(ID_MY, "1.5", 110, y, 45);
    y += 24;
    add_button("Scale about (x0, y0)", ID_SCALE, y);
    y += 32;
    add_button("Reflect in x axis", ID_REFX, y);
    y += 28;
    add_button("Reflect in y axis", ID_REFY, y);
    y += 32;
    add_label("dx", 10, y, 15);
    add_number(ID_DX, "-40", 30, y, 45);
    add_label("dy", 90, y, 15);
    add_number(ID_DY, "-30", 110, y, 45);
    y += 24;
    add_button("Translate by (dx, dy)", ID_MOVE, y);
    y += 32;
    add_button("Reset view", ID_RESET, y);
    y += 30;

    status_box = add_control("STATIC", "", 0, 0, 10, y, 190, 32, ID_STATUS);
    add_control("STATIC", "Mouse wheel: zoom\r\nLeft button: move point or view\r\n"
                "Right button: add point", 0, 0, 10, y + 34, 195, 48, -1);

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
    view_x = -frame_w / (2.0 * N);
    view_y = frame_h / (2.0 * N);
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
    if (id >= ID_ROTATE && id <= ID_MOVE) {
        transform(id);
    } else if (id == ID_CENTER) {
        center_of_points();
        set_num(ID_CX, cx);
        set_num(ID_CY, cy);
    } else if (id == ID_DELETE) {
        if (npts > 4)
            npts--;
        has_prev = 0;
    } else if (id == ID_DEFAULT) {
        set_default_points();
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

/* control point under the cursor, -1 if there is none */
static int point_at(int mx, int my)
{
    double x = view_x + (double)(mx - PANEL_W) / N, y = view_y - (double)my / N;
    double r = 8.0 / N, dx, dy;
    int i;

    if (r < 1.5)
        r = 1.5;
    for (i = npts - 1; i >= 0; i--) {
        dx = x - (round_int(pts[i].x) + 0.5);
        dy = y - (round_int(pts[i].y) + 0.5);
        if (dx * dx + dy * dy <= r * r)
            return i;
    }
    return -1;
}

static void set_point(int i, int mx, int my)
{
    pts[i].x = floor(view_x + (double)(mx - PANEL_W) / N);
    pts[i].y = floor(view_y - (double)my / N);
    has_prev = 0;
}

static LRESULT CALLBACK wnd_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        wnd = hw;
        create_controls();
        set_default_points();
        show_info();
        return 0;

    case WM_SIZE:
        on_resize();
        InvalidateRect(hw, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        if ((LOWORD(wp) >= ID_DRAW && LOWORD(wp) <= ID_RESET) ||
            ((LOWORD(wp) == ID_GRID || LOWORD(wp) == ID_POLY || LOWORD(wp) == ID_PREV ||
              LOWORD(wp) == ID_CONSTR) && HIWORD(wp) == BN_CLICKED) ||
            (LOWORD(wp) == ID_ALG && HIWORD(wp) == CBN_SELCHANGE))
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
        mouse_x = (short)LOWORD(lp);
        mouse_y = (short)HIWORD(lp);
        if (mouse_x >= PANEL_W && mouse_y < frame_h) {
            dragging = 1;
            drag_point = point_at(mouse_x, mouse_y);
            SetCapture(hw);
        }
        return 0;

    case WM_RBUTTONDOWN: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (mx >= PANEL_W && my < frame_h && npts < MAX_POINTS) {
            set_point(npts, mx, my);
            /* a second click on the same pixel does not add a copy */
            if (pts[npts].x != pts[npts - 1].x || pts[npts].y != pts[npts - 1].y)
                npts++;
            redraw();
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
        if (dragging && drag_point >= 0) {
            set_point(drag_point, mx, my);
            show_info();
            InvalidateRect(hw, NULL, FALSE);
        } else if (dragging) {
            view_x -= (double)(mx - mouse_x) / N;
            view_y += (double)(my - mouse_y) / N;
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
        drag_point = -1;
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
    wc.lpszClassName = "Lab2";
    RegisterClassA(&wc);

    CreateWindowA("Lab2", "Lab 2 - Bezier curve",
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1220, 780, NULL, NULL, inst, NULL);

    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
