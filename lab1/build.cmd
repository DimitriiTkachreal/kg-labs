@echo off
rem Build lab1.exe with MinGW-w64 gcc (must be in PATH or in C:\msys64\mingw64\bin)
cd /d "%~dp0"
where gcc >nul 2>nul || set "PATH=C:\msys64\mingw64\bin;%PATH%"
gcc -O2 -Wall -g -mwindows -o lab1.exe main.c canvas.c raster.c line.c circle.c font.c bench.c -lgdi32 -lm
