# Brick Breaker

Minimal 2D Brick Breaker in C++ with OpenGL.

![Gameplay](gameplay.jpg)

## Build

macOS:

```bash
clang++ main.cpp -std=c++17 -framework GLUT -framework OpenGL -o brick_breaker
```

Windows (MSYS2 UCRT64):

```bash
g++ main.cpp -std=c++17 -lfreeglut -lopengl32 -lglu32 -o brick_breaker.exe
```

## Run

macOS:

```bash
./brick_breaker
```

Windows (MSYS2):

```bash
./brick_breaker.exe
```
