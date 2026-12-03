# Computer Graphics Labs

Lab assignments for the Computer Graphics course, KPI, group KV-41.

| Lab | Topic |
|-----|-------|
| [lab1](lab1) | Rasterization of lines and circles: DDA, Bresenham, Wu |
| [lab2](lab2) | Bezier curve, rotation, scaling, reflection and translation |
| [lab3](lab3) | Filling of regions: recursive seed fill, line by line seed fill, parity, YX |
| [lab4](lab4) | Fractals: Cantor, Koch, Minkowski, tree, Sierpinski, Julia, Mandelbrot, height map, fern |

Plain C and the Win32 API, no third-party libraries.

## Requirements

- Windows
- gcc for Windows (MinGW-w64), see below

`windows.h` and `gdi32` ship with MinGW, they are the headers and import library of the Windows API.
Nothing else is needed: no IDE, no git, no third-party libraries.

## Build and run

### 1. Get the code

Either `git clone https://github.com/DimitriiTkachreal/kg-labs.git`, or on the GitHub page
press **Code - Download ZIP** and unpack the archive, e.g. to `C:\kg-labs`.

### 2. Get gcc

Any one of these:

- **MSYS2** - install it from [msys2.org](https://www.msys2.org/), open the
  **MSYS2 MINGW64** terminal and run `pacman -S mingw-w64-x86_64-gcc`.
  To use gcc from the usual `cmd` as well, add `C:\msys64\mingw64\bin` to `PATH`.
- **w64devkit** - a portable gcc, nothing to install: download `w64devkit-x64-*.exe` from
  [github.com/skeeto/w64devkit/releases](https://github.com/skeeto/w64devkit/releases),
  run it to unpack the folder and start `w64devkit.exe` there, it opens a terminal with gcc.

`gcc --version` should print the version.

### 3. Build and run

In `cmd`:

```
cd C:\kg-labs\lab1
gcc -O2 -Wall -mwindows -o lab1.exe *.c -lgdi32 -lm
lab1.exe

cd C:\kg-labs\lab2
gcc -O2 -Wall -mwindows -o lab2.exe *.c -lgdi32 -lm
lab2.exe

cd C:\kg-labs\lab3
gcc -O2 -Wall -mwindows -o lab3.exe *.c -lgdi32 -lm
lab3.exe

cd C:\kg-labs\lab4
gcc -O2 -Wall -mwindows -o lab4.exe *.c -lgdi32 -lm
lab4.exe
```

In the MSYS2 or w64devkit terminal the same commands work with `/` in paths, the
program is started as `./lab1.exe` (MSYS2 writes `C:\kg-labs` as `/c/kg-labs`).
After the build `lab1.exe` ... `lab4.exe` can also be started by double click.

`-mwindows` makes a window program without a console, `-lgdi32` links the GDI functions
used to copy the picture to the window, `-lm` is the math library.

### VS Code

With the C/C++ extension: open any `.c` file of a lab, then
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

## Lab 3

| File | Contents |
|------|----------|
| `fill.c` | `putpixel`, `getpixel`, Bresenham line, recursive seed fill, line by line seed fill, parity fill with `Link`, YX fill |
| `main.c` | window, pseudo-pixel output, regions, name, speed comparison |

The raster is 240 x 150 logical pixels, (0, 0) is the lower left pixel, y goes up.
A region is given by its contour of black pixels: a polygon with 10 vertices and an
arbitrary contour (closed curve with an elliptic hole). Each algorithm fills with its own colour.
The seed fills are recursive and run in a thread with a 256 MB stack.

Controls:

- **Region**, **Algorithm** - what to fill and how, **Fill region** - fill it
- **Clear fill** - contours only, **Erase region contour** - delete the selected region,
  **Default regions** - back to the initial regions
- left button click - seed point of the selected region
- right button - polygon: add a vertex; arbitrary contour: hold and draw a closed loop
- **Compare speed** - every algorithm fills the selected region K times, in the raster
  and with output to the window
- mouse wheel - zoom, left button drag - move, **Reset view** - back to N = 4

## Lab 4

| File | Contents |
|------|----------|
| `fractal.c` | `putpixel`, Bresenham line, Cantor set, Koch curve and snowflake, Minkowski island, ice square, fractal tree, Sierpinski carpet and napkin, Julia and Mandelbrot sets, height map (diamond-square, 2D and 3D with the floating horizon), Barnsley fern |
| `main.c` | window, pseudo-pixel output, name, parameters of the fractals |

The raster is 500 x 340 logical pixels, (0, 0) is the lower left pixel, y goes up.
The fractals are in the lower 500 x 320 part, the name is above them.

Controls:

- **Fractal** - the fractal is built at once when it is selected
- parameter fields (order p, levels, angles, Kmax, c = a + ib, roughness H, seed, number of points),
  **Draw** - build with them, **Default parameters** - back to the initial values
- **Default area** - initial area of the plane for Julia and Mandelbrot
- right button (Julia, Mandelbrot) - the point becomes the centre, the plane is zoomed in x2,
  Ctrl + right button - zoomed out x2
- mouse wheel - zoom N, left button drag - move, **Reset view** - back to N = 2
