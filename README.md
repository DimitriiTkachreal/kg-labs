# Computer Graphics Labs

Lab assignments for the Computer Graphics course, KPI, group KV-41.

| Lab | Topic |
|-----|-------|
| [lab1](lab1) | Rasterization of lines and circles: DDA, Bresenham, Wu |
| [lab2](lab2) | Bezier curve, rotation, scaling, reflection and translation |

Plain C and the Win32 API, no third-party libraries.

## Requirements

- Windows
- MinGW-w64 gcc, e.g. from [MSYS2](https://www.msys2.org/): `pacman -S mingw-w64-x86_64-gcc`

`windows.h` and `gdi32` ship with MinGW, they are the headers and import library of the Windows API.

## Build and run

```
cd lab1
gcc -O2 -Wall -mwindows -o lab1.exe *.c -lgdi32 -lm
lab1.exe
```

The same for `lab2`.

In VS Code with the C/C++ extension: open any `.c` file of a lab, then
`Ctrl+Shift+B` builds it, the `run` task builds and starts it, `F5` starts it under gdb.

## Lab 1

| File | Contents |
|------|----------|
| `algorithms.c` | `putpixel`, symmetric and non-symmetric DDA, Bresenham line, Wu line, Bresenham circle |
| `main.c` | window, pseudo-pixel output, name drawing, benchmark |

The picture is made only with `putpixel`. Each logical pixel is drawn as an N x N square
in a memory buffer, and the buffer is copied to the window once per frame.

Controls:

- **All algorithms** - the same four test segments drawn by each line algorithm
- **Line**, **Circle** - draw with the coordinates entered on the panel
- **First and last name** - drawn with the selected line algorithm
- **Benchmark** - 1000 random segments drawn K times into a raster in memory and to the screen
- mouse wheel - zoom, left button drag - move, **Reset view** - back to N = 8

## Lab 2

| File | Contents |
|------|----------|
| `bezier.c` | `putpixel`, Bresenham line, Bezier curve by Bernstein polynomials and by the geometric (de Casteljau) algorithm |
| `transform.c` | 3x3 matrices in homogeneous coordinates: rotation, scaling, reflection, translation |
| `main.c` | window, pseudo-pixel output, control points, transformations |

The origin is in the middle of the drawing area, y goes up. The curve is drawn through
points B(t) for t from 0 to 1, neighbouring points are joined by Bresenham lines.
A transformation is applied to the control points, then the curve is built again.

Controls:

- right button - add a control point (4 to 16), left button drag on a point - move it
- **Draw** - apply the pixel size, algorithm and number of steps (0 = chosen automatically)
- **Construction, t =** - intermediate polylines of the geometric algorithm for one t
- **Rotate**, **Scale** - about point (x0, y0), **Reflect** - in the x or y axis, **Translate** - by (dx, dy)
- **Before last transformation** - the previous position of the curve in pink
- mouse wheel - zoom, left button drag - move, **Reset view** - back to N = 4
