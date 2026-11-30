#include <math.h>
#include "transform.h"

void mat_identity(Mat3 m)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            m[i][j] = i == j ? 1.0 : 0.0;
}

/* r = a * b, r may be the same array as a or b */
void mat_mul(Mat3 r, Mat3 a, Mat3 b)
{
    Mat3 t;
    int i, j, k;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            t[i][j] = 0.0;
            for (k = 0; k < 3; k++)
                t[i][j] += a[i][k] * b[k][j];
        }
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = t[i][j];
}

/* x* = x + dx, y* = y + dy */
void mat_translate(Mat3 m, double dx, double dy)
{
    mat_identity(m);
    m[0][2] = dx;
    m[1][2] = dy;
}

/* x* = x cos(phi) - y sin(phi), y* = x sin(phi) + y cos(phi) */
void mat_rotate(Mat3 m, double phi)
{
    mat_identity(m);
    m[0][0] = cos(phi);
    m[0][1] = -sin(phi);
    m[1][0] = sin(phi);
    m[1][1] = cos(phi);
}

/* x* = Mx x, y* = My y */
void mat_scale(Mat3 m, double mx, double my)
{
    mat_identity(m);
    m[0][0] = mx;
    m[1][1] = my;
}

/* reflection in the x axis: x* = x, y* = -y */
void mat_reflect_x(Mat3 m)
{
    mat_identity(m);
    m[1][1] = -1.0;
}

/* reflection in the y axis: x* = -x, y* = y */
void mat_reflect_y(Mat3 m)
{
    mat_identity(m);
    m[0][0] = -1.0;
}

/* m done about point (x0, y0) instead of the origin:
   r = T(x0, y0) * m * T(-x0, -y0) */
void mat_about(Mat3 r, Mat3 m, double x0, double y0)
{
    Mat3 t;

    mat_translate(t, x0, y0);
    mat_mul(r, t, m);
    mat_translate(t, -x0, -y0);
    mat_mul(r, r, t);
}

void transform_points(Point *p, int count, Mat3 m)
{
    double x, y;
    int i;

    for (i = 0; i < count; i++) {
        x = p[i].x;
        y = p[i].y;
        p[i].x = m[0][0] * x + m[0][1] * y + m[0][2];
        p[i].y = m[1][0] * x + m[1][1] * y + m[1][2];
    }
}
