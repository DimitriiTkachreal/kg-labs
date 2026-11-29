# Computer Graphics Labs

Lab assignments for the Computer Graphics course, KPI, group KV-41.

| Lab | Topic |
|-----|-------|
| [lab1](lab1) | Rasterization of lines and circles: DDA, Bresenham, Wu |

Everything is plain C with the Win32 API, no third-party libraries.

## Requirements

- Windows
- MinGW-w64 gcc (I use the one from [MSYS2](https://www.msys2.org/), `pacman -S mingw-w64-x86_64-gcc`)

`windows.h` and `gdi32` come with MinGW, they are just the import headers/libs for the Windows API.

## Build and run

```
cd lab1
build.cmd
lab1.exe
```

or by hand:

```
gcc -O2 -Wall -mwindows -o lab1.exe main.c canvas.c raster.c line.c circle.c font.c bench.c -lgdi32 -lm
```

In VS Code (with the C/C++ extension): open any `.c` file of a lab, `Ctrl+Shift+B` builds it,
the `run` task builds and starts it, `F5` starts it under gdb.

## Lab 1

All drawing goes through one `putpixel` function that writes into a memory buffer;
the buffer is copied to the window once per frame. GDI drawing calls are not used for the picture.
One logical pixel is shown as an N x N square, so the steps of each algorithm are visible.

| File | What's inside |
|------|---------------|
| `raster.c` | `putpixel` pointer, color shading for Wu |
| `line.c` | symmetric DDA, simple DDA, Bresenham, Wu |
| `circle.c` | Bresenham circle |
| `font.c` | first and last name drawn with line segments |
| `canvas.c` | pixel buffer, pseudo-pixels, grid |
| `bench.c` | speed test of the line algorithms |
| `main.c` | window, controls, mouse handling |

Controls:

- **All algorithms** - the same test lines drawn by each algorithm, plus a circle
- **Line / Circle** - draw with the coordinates from the panel
- **Name** - name drawn with the selected line algorithm
- **Benchmark** - draws 1000 random segments K times: without output, into a memory raster, and to the screen
- mouse wheel - zoom, left button drag - pan, **Reset view** - back to N = 8
