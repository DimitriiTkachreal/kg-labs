# Computer Graphics Labs

Lab assignments for the Computer Graphics course, KPI, group KV-41.

| Lab | Topic |
|-----|-------|
| [lab1](lab1) | Rasterization of lines and circles: DDA, Bresenham, Wu |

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

- **All algorithms** - the same test segments drawn by each algorithm, and a circle
- **Line**, **Circle** - draw with the coordinates entered on the panel
- **First and last name** - drawn with the selected line algorithm
- **Benchmark** - 1000 random segments drawn K times: without output, into a memory raster, and to the screen
- mouse wheel - zoom, left button drag - move, **Reset view** - back to N = 8
