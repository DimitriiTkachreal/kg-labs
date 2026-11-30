#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "bezier.h"

/* Homogeneous coordinates, column vector:
   [x* y* 1]^T = [P] [x y 1]^T,  several steps: [P] = [Pn] ... [P2] [P1] */
typedef double Mat3[3][3];

void mat_identity(Mat3 m);
void mat_mul(Mat3 r, Mat3 a, Mat3 b);
void mat_translate(Mat3 m, double dx, double dy);
void mat_rotate(Mat3 m, double phi);
void mat_scale(Mat3 m, double mx, double my);
void mat_reflect_x(Mat3 m);
void mat_reflect_y(Mat3 m);
void mat_about(Mat3 r, Mat3 m, double x0, double y0);
void transform_points(Point *p, int count, Mat3 m);

#endif
