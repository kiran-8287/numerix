# NUMERIX practical demo pack

This folder contains one small C program for each core numerical module, plus expression-engine and piecewise-function demos. The examples use the public declarations in `include/numerix.h` from the supplied NUMERIX source archive.

## Included demos

| File | Module | Demonstration |
|---|---|---|
| `01_root_finding_recommendation.c` | Root finding + intelligence | Recommends a solver and solves x^2-5 on [2,3] without user-selected algorithm |
| `02_linear_algebra.c` | Linear algebra | Solves a 2x2 system with Gaussian elimination |
| `03_differentiation.c` | Differentiation | Central-difference derivative of x^2+3x+2 at x=2 |
| `04_interpolation.c` | Interpolation | Lagrange interpolation from sample points |
| `05_integration.c` | Integration | Simpson integration of x^2 from 0 to 1 |
| `06_optimization.c` | Optimization | Golden-section minimization on a bounded interval |
| `07_ode_rk4.c` | ODE | RK4 solution of dy/dx=y, y(0)=1 |
| `08_expression_engine.c` | Expression engine | Compiles and evaluates a string expression |
| `09_piecewise_functions.c` | Piecewise functions | Builds two expression segments and integrates them |

## Build on your Windows setup

Run these commands from the NUMERIX project root (the folder containing `include`, `examples`, and `build`). Replace `NUMERIX_Demo_Pack` with the folder location if you place this pack elsewhere.

```powershell
$demoDir = "NUMERIX_Demo_Pack"
$lib = "build/windows-release/libnumerix.a"
$names = @(
  "01_root_finding_recommendation",
  "02_linear_algebra",
  "03_differentiation",
  "04_interpolation",
  "05_integration",
  "06_optimization",
  "07_ode_rk4",
  "08_expression_engine",
  "09_piecewise_functions"
)
foreach ($name in $names) {
  gcc -std=c11 -Wall -Wextra -I include "$demoDir/$name.c" $lib -lm -o "build/windows-release/$name.exe"
  if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $name" }
}
```

Run any demo, for example:

```powershell
.\build\windows-release\01_root_finding_recommendation.exe
```

## Notes

- The root recommendation example intentionally leaves algorithm selection automatic (`selection_options` is `NULL`).
- Root finding uses a valid sign-changing bracket: f(2)=-1 and f(3)=4.
- The numerical methods produce approximations; compare with the exact values printed in each example.
- These are standalone demonstration files; they do not replace or overwrite the project's existing examples.
