# Computer Graphics Labs

Lab assignments for the Computer Graphics course, KPI, group KV-41.

| Lab | Topic |
|-----|-------|
| [lab1](lab1) | Rasterization of lines and circles: DDA, Bresenham, Wu |
| [lab2](lab2) | Bezier curve, rotation, scaling, reflection and translation |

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
```

In the MSYS2 or w64devkit terminal the same commands work with `/` in paths, the
program is started as `./lab1.exe` (MSYS2 writes `C:\kg-labs` as `/c/kg-labs`).
After the build `lab1.exe` / `lab2.exe` can also be started by double click.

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
