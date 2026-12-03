# Toolchain Dependencies

`SATMapper` depends on CaDiCaL 3.0.1, whose full source code and MIT license are bundled under `CaDiCaL/` (no downloads required). It has no dependencies on `AriadneMapper`/MCTS sources, Gurobi, LLVM, or external RTL directories.

To compile from source on Windows, install **Cygwin** with the following packages:

| Package | Purpose |
| --- | --- |
| `gcc-g++`, `gcc-core` | Compiles C++17 SAT mapper and CaDiCaL |
| `make`, `binutils` | GNU `make`, static archiving (`ar`), and linking |
| Cygwin base shell / `coreutils`, `sed`, `grep`, `awk` | Runs CaDiCaL `configure` and build-header scripts |
| `python3` | Runs `test-cli` / `test-all` Python CLI checks (stdlib only) |

Verified on Cygwin GCC 12.4.0 / GNU Make 4.4.1 and Linux Ubuntu 24.04 (`g++` 13.3.0 / GNU Make). Run Windows source builds from a Cygwin terminal with Cygwin's `g++`, `gcc`, and `make` first in `PATH`.

To run only the prebuilt executables in `SATMapper/bin/`, install the minimal Cygwin runtime and add its `bin` directory (e.g., `D:\cygwin64\bin` or `C:\cygwin64\bin`) to `PATH` so `cygwin1.dll` is visible; neither Gurobi nor an MCTS build is required.

On Linux, build directly with `make -j4 all minrouting test-all` using a C++17 `g++` compiler, GNU `make`, standard POSIX shell tools, and `python3` (the compiled binaries retain the `.exe` names specified in `makefile`).
