# Function Graph Plotter

An interactive C++ mathematical expression compiler and 2D function plotter built with WinBGIm (`graphics.h`).

## Features

- **Shunting-Yard Compiler & RPN Evaluator:** Compiles infix expressions into Reverse Polish Notation (`compileToRPN`) and evaluates them on a stack (`evalRPN`), supporting `+`, `-`, `*`, `/`, `^`, `sin`, `cos`, `tan`, `ctg`, `ln`, `sqrt`, `abs`, and `exp` with domain validation.
- **Interactive Double-Buffered 2D Renderer:** Plots up to 6 simultaneous color-coded functions with smooth double-buffered updates (`setvisualpage`), custom math-to-pixel coordinate mapping, and real-time pan (`W`/`A`/`S`/`D`) and zoom (`+`/`-`, scale `1e-3` to `1e10`).
- **Numerical Integration & Point Analysis:** Approximates definite integrals using a 2,000-interval midpoint Riemann sum (`calcIntegral`) with live shaded area visualization, interactive `f(x)` evaluation, and cursor coordinate inspection.
- **Session Persistence:** Saves and reloads active function sets from `data.txt`.

## Tech Stack

- **Language:** C++ (STL `vector`, `stack`, `cmath`, `fstream`)
- **Graphics / UI:** WinBGIm (`graphics.h`, `winbgim.h`) on Windows
- **Project:** Code::Blocks (`ProiectIP.cbp`)

## Build & Run

```bash
git clone https://github.com/DenisZ39/Function-Graph-Plotter.git
```

Open `ProiectIP.cbp` in Code::Blocks (with MinGW and the WinBGIm library configured) and build/run `main.cpp`.
