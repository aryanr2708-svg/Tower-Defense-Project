@echo off
rem Compiles main.c with raylib and runs the game.
rem Assumes the raylib Windows installer put things in C:\raylib.
rem If you installed it somewhere else, change RAYLIB below.

set RAYLIB=C:\msys64\ucrt64\include
set RAYLIBLIB=C:\msys64\ucrt64\lib
set COMPILER=C:\msys64\ucrt64\bin

set PATH=%COMPILER%;%PATH%

where gcc >nul 2>nul
if errorlevel 1 (
    echo gcc not found. Check the COMPILER path at the top of run.bat.
    pause
    exit /b 1
)

if not exist "%RAYLIB%\raylib.h" (
    echo raylib.h not found in %RAYLIB%
    echo Check the RAYLIB path at the top of run.bat.
    pause
    exit /b 1
)

echo Compiling...
gcc main.c map.c -o game.exe -O2 -I"%RAYLIB%" -L"%RAYLIBLIB%" -lraylib -lopengl32 -lgdi32 -lwinmm

if errorlevel 1 (
    echo.
    echo Compile failed. Read the errors above.
    pause
    exit /b 1
)

echo Running...
game.exe
pause