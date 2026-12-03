# Multi-Backend CGRA Mapper (MCTS, ILP, and SAT)

This repository provides a unified multi-backend CGRA placement-and-routing compiler suite supporting both **point-to-point (P2P) PE meshes** (`--router 0`) and **dedicated router-based interconnects** (`--router 1`) across three mapping backends:

1. **MCTS** (`AriadneMapper/mapperfirst`): Fast, training-free routing- and temporal-aware Monte Carlo Tree Search mapper supporting both node-granular (`--cluster 0`) and clustered (`--cluster 1`) modes.
2. **ILP** (`AriadneMapper/mapperfirst`, `--ilp 1`): Exact Integer Linear Programming mapper backed by **Gurobi** (supporting both legacy mesh ILP via `CNF.cpp` and router-tree ILP via `ILPRouterMapper.cpp`).
3. **SAT** (`SATMapper`): Exact Boolean Satisfiability mapper backed by the bundled **CaDiCaL 3.0.1** solver (supporting P2P mesh, router-tree, and minimum-routing mesh modes with zero Gurobi dependency).

---

## Repository Structure

```text
.
├── README.md                              # This build and usage guide
├── benchmark/                             # 15 C benchmark sources (7 control-intensive + 8 regular kernels)
├── benchmark_dot/                         # 15 whole-program DFG DOT inputs matching benchmark/*.c
├── AriadneMapper/
│   └── mapperfirst/                       # MCTS + Gurobi ILP unified C++17 mapper
│       ├── makefile                       # MinGW-w64 build & regression suite (mcts / backend / all-backends / test)
│       ├── mapperfirst.sln                # Visual Studio 2022 solution
│       ├── mapperfirst.vcxproj            # MSVC project for MCTS-focused build
│       ├── mapperbackend.vcxproj          # MSVC project for unified --ilp 0|1 backend build
│       ├── RunMapper.cpp                  # Standalone MCTS CLI entry point
│       ├── RunBackend.cpp / MctsBackend.cpp
│       ├── ILPBackend.cpp / ILPRouterMapper.* / ILPMapping*
│       ├── Env.cpp / montecarlo.* / multithreading.* / clustering.h / CNF.cpp
│       ├── dynamic_mapping_validator.* / cluster_mapping_validator.*
│       ├── router_routing.h / router_validation.h
│       ├── dot/                           # Benchmark DFG inputs (*.ll.dot, balanced-*.dot)
│       ├── CsourceTest/                   # C benchmark sources & LLVM/DFG lowering scripts
│       ├── scripts/                       # Python auditors (audit_mcts.py, audit_router.py) & check scripts
│       ├── tests/                         # C++ unit & ILP/router regression tests
│       └── BUILD_AND_USAGE.md             # Detailed MCTS/ILP build & CLI reference
└── SATMapper/                             # Standalone CaDiCaL SAT mapper
    ├── makefile                           # Cygwin / Linux GNU make build & test suite
    ├── rely.md                            # Toolchain dependencies
    ├── README.md                          # Detailed SAT mapper reference
    ├── RunSATMapper.cpp / SATMapper.* / SATModel.h
    ├── RunSATMapperMinRouting.cpp / SATMapperMinRouting.*
    ├── CaDiCaL/                           # Bundled CaDiCaL 3.0.1 source & MIT license
    ├── examples/                          # Small DFG & custom topology examples
    ├── tests/                             # Exhaustive C++ & CLI regression tests
    └── bin/                               # Prebuilt Windows Cygwin binaries (satmapper.exe, satmapper_minrouting.exe)
```

---

## Benchmark Suite

The repository provides all **15 whole-program benchmarks** (7 control-intensive and 8 regular MachSuite/PolyBench kernels) as both C sources (`benchmark/`) and ready-to-map DFG DOT inputs (`benchmark_dot/`). Pass any `benchmark_dot/*.ll.dot` file directly to MCTS (`--infile`), ILP (`--ilp 1 --infile`), or SAT (`--dot`).

| Benchmark | Category | C Source (`benchmark/`) | DFG DOT (`benchmark_dot/`) |
| --- | --- | --- | --- |
| DAG | Control-Intensive | [`benchmark/agent_schedule_core_small.c`](benchmark/agent_schedule_core_small.c) | [`benchmark_dot/schedule.ll.dot`](benchmark_dot/schedule.ll.dot) |
| Robot | Control-Intensive | [`benchmark/robot_collision_core_small.c`](benchmark/robot_collision_core_small.c) | [`benchmark_dot/robot.ll.dot`](benchmark_dot/robot.ll.dot) |
| BFS | Control-Intensive | [`benchmark/bfs.c`](benchmark/bfs.c) | [`benchmark_dot/bfs_bulk.ll.dot`](benchmark_dot/bfs_bulk.ll.dot) |
| NW | Control-Intensive | [`benchmark/nwno.c`](benchmark/nwno.c) | [`benchmark_dot/nwno.ll.dot`](benchmark_dot/nwno.ll.dot) |
| BM25 | Control-Intensive | [`benchmark/bm25_score_core.c`](benchmark/bm25_score_core.c) | [`benchmark_dot/bm25.ll.dot`](benchmark_dot/bm25.ll.dot) |
| TopK | Control-Intensive | [`benchmark/hybrid_merge_score_topk_core.c`](benchmark/hybrid_merge_score_topk_core.c) | [`benchmark_dot/hybrid_topk.ll.dot`](benchmark_dot/hybrid_topk.ll.dot) |
| LexRank | Control-Intensive | [`benchmark/lexrank_rank_core.c`](benchmark/lexrank_rank_core.c) | [`benchmark_dot/lexrank.ll.dot`](benchmark_dot/lexrank.ll.dot) |
| ATAX | Regular | [`benchmark/atax.c`](benchmark/atax.c) | [`benchmark_dot/atax.ll.dot`](benchmark_dot/atax.ll.dot) |
| GEMM | Regular | [`benchmark/gemm.c`](benchmark/gemm.c) | [`benchmark_dot/gemm.ll.dot`](benchmark_dot/gemm.ll.dot) |
| 2MM | Regular | [`benchmark/kernel_2mm.c`](benchmark/kernel_2mm.c) | [`benchmark_dot/kernel_2mm.ll.dot`](benchmark_dot/kernel_2mm.ll.dot) |
| 3MM | Regular | [`benchmark/kernel_3mm.c`](benchmark/kernel_3mm.c) | [`benchmark_dot/kernel_3mm.ll.dot`](benchmark_dot/kernel_3mm.ll.dot) |
| SpMV | Regular | [`benchmark/spmv.c`](benchmark/spmv.c) | [`benchmark_dot/spmv.ll.dot`](benchmark_dot/spmv.ll.dot) |
| KMP | Regular | [`benchmark/kmp.c`](benchmark/kmp.c) | [`benchmark_dot/kmp.ll.dot`](benchmark_dot/kmp.ll.dot) |
| Viterbi | Regular | [`benchmark/viterbi.c`](benchmark/viterbi.c) | [`benchmark_dot/viterbi.ll.dot`](benchmark_dot/viterbi.ll.dot) |
| MSort | Regular | [`benchmark/mergesort.c`](benchmark/mergesort.c) | [`benchmark_dot/mergesort.ll.dot`](benchmark_dot/mergesort.ll.dot) |

---

## Prerequisites

### 1. MCTS & ILP (`AriadneMapper/mapperfirst`)
- **Compiler & Make**:
  - **Windows MinGW-w64**: `g++` (C++17), `mingw32-make`, and POSIX shell tools (`mkdir`, `rm` in `PATH`), **or**
  - **Windows MSVC**: Visual Studio 2022 C++ desktop workload (`msbuild`) + Windows SDK.
- **Gurobi SDK**: Required by `AriadneMapper/mapperfirst/makefile` when building `mcts`, `backend`, or `all-backends` (and an active Gurobi license is required when executing `--ilp 1`).
  - Default in `makefile`: `GUROBI_HOME=D:/Gurobi/win64`, `GUROBI_VERSION=100` (override on the `make` command line if installed elsewhere).
  - Ensure `%GUROBI_HOME%\bin` is in `PATH`.
- **Python 3.8+**: Standard library only (for auditors and smoke tests).

### 2. SAT (`SATMapper`)
- **Linux**: GCC/G++ (C++17), GNU `make`, standard POSIX shell tools (`sh`, `sed`, `grep`, `awk`), and `python3`.
- **Windows (Cygwin)**: Install Cygwin packages `gcc-g++`, `gcc-core`, `make`, `binutils`, coreutils/`sed`/`grep`/`awk`, and `python3`. Build from a Cygwin terminal with Cygwin `/usr/bin` on `PATH`.
  - Prebuilt Windows executables in `SATMapper/bin/` (`satmapper.exe`, `satmapper_minrouting.exe`) only require Cygwin's `cygwin1.dll` in `PATH` (no Gurobi or MCTS build required).

---

## 1. Building and Running MCTS (`AriadneMapper/mapperfirst`)

### Build

From `AriadneMapper/mapperfirst`:

```powershell
# PowerShell: set GUROBI_HOME (e.g., C:/gurobi1001/win64 or D:/Gurobi/win64)
# and ensure Gurobi bin + POSIX tools (mkdir/rm, e.g. Git\usr\bin) are in PATH
$env:GUROBI_HOME = "C:/gurobi1001/win64"
$env:Path = "$env:GUROBI_HOME/bin;C:\Program Files\Git\usr\bin;$env:Path"

# Build standalone MCTS (x64/Release/mapRelease.exe)
mingw32-make -j4 mcts GUROBI_HOME=$env:GUROBI_HOME GUROBI_VERSION=100

# Or build both MCTS and unified --ilp 0|1 backend (x64/Backend/mapBackend.exe)
mingw32-make -j4 all-backends GUROBI_HOME=$env:GUROBI_HOME GUROBI_VERSION=100
```

*(Optional MSVC 2022 build in an x64 Developer PowerShell)*:

```powershell
msbuild mapperfirst.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100
```

### Run MCTS

> **Important (Isolated Working Directory):** `mapRelease.exe` and `mapBackend.exe` write temporary scratch files (`nodes.txt`, `edges.txt`, `CGRA_shape.txt`) in the current working directory and outputs next to the input DOT. Always copy the DOT file into a clean per-run directory first:

```powershell
$mapperRoot = (Get-Location).Path
$mctsExe = Join-Path $mapperRoot "x64\Release\mapRelease.exe"
$runDir  = Join-Path $mapperRoot "build\run_mcts_atax"
New-Item -ItemType Directory -Path $runDir -Force | Out-Null
Copy-Item (Join-Path $mapperRoot "dot\ataxno.ll.dot") (Join-Path $runDir "ataxno.ll.dot")
Set-Location $runDir
```

- **6x6x16 Point-to-Point PE Mesh (node-granular, 8-neighbor)**:
  ```powershell
  & $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 `
    --router 0 --router-like 1 --threads 2 --sim_num 300 --highq-only --route-cost-mode smooth
  ```
- **6x6x16 Point-to-Point PE Mesh (clustered fast mode, `--cluster 1`)**:
  ```powershell
  & $mctsExe --infile ataxno.ll.dot --II 1 --cluster 1 --cgra_len 36 --upper 16 `
    --router 0 --router-like 1 --threads 2 --sim_num 300 --averageInst 8
  ```
- **6x6x16 Dedicated Router Array (`--router 1`, 8-neighbor, 16 tag slots)**:
  ```powershell
  & $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 `
    --router 1 --router-like 1 --router-slots 16 --threads 1 --sim_num 300 `
    --max 0 --longcut 0 --child-lookahead --commit-fallback --autoB `
    --frontier-guard --remainestimate --backtrack 0
  ```
- Using the unified binary `x64\Backend\mapBackend.exe --ilp 0` with identical flags invokes the exact same MCTS engine.

**Key MCTS Options**:
- `--router-like <0|1|2>`: `0`=12-neighbor, `1`=8-neighbor (default), `2`=4-neighbor wrapping interconnect.
- `--cgra_len <N>` / `--upper <K>`: total PE count (`W^2`, e.g., `36`, `64`, `100`, `400`) and instructions per PE (`16`).
- `--threads <n>`: `1`=serial, `2..64`=parallel workers (`0`=auto, capped at 4); set `$env:ARIADNE_MCTS_SEED = "20261022"` for deterministic parallel MCTS.
- `--GAMA <x>`, `--THETA <x>`, `--LAMBDA <x>`: HIGHQ reward weights (`sqrt(2)/2`, `sqrt(2)`, `sqrt(2)/2`; set to `0` for non-temporal ablation).

---

## 2. Building and Running ILP (`AriadneMapper/mapperfirst`, Gurobi)

### Build

From `AriadneMapper/mapperfirst`:

```powershell
mingw32-make -j4 backend GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

*(Optional MSVC 2022 build)*:

```powershell
msbuild mapperbackend.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100
```

Outputs `x64\Backend\mapBackend.exe` (or `x64\BackendMSVC\mapBackend.exe`).

### Run ILP (`--ilp 1`)

Inside a clean per-run directory containing a copy of `ataxno.ll.dot`:

- **6x6x16 Router ILP (`ILPRouterMapper.cpp`, 8-neighbor, max 3 router hops)**:
  ```powershell
  & $mapperRoot\x64\Backend\mapBackend.exe --ilp 1 --infile ataxno.ll.dot `
    --router 1 --router-like 1 --cgra_len 36 --upper 16 --router-slots 16 `
    --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 `
    --output atax-router --json atax-router.json
  ```
- **6x6x16 P2P Mesh ILP (`CNF.cpp`, 8-neighbor)**:
  ```powershell
  & $mapperRoot\x64\Backend\mapBackend.exe --ilp 1 --infile ataxno.ll.dot `
    --router 0 --router-like 1 --cgra_len 36 --upper 16 `
    --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 `
    --output atax-mesh --json atax-mesh.json
  ```

**Key ILP Options & Status**:
- Switch to 4-neighbor interconnect with `--router-like 2`.
- `--ls-count <N>` sets the last `N` PEs as load/store PEs (defaults to the bottom two rows when `--upper > 1`, or all PEs when `--upper 1`); `--topology <FILE>` loads a custom directed adjacency matrix; `--dump-model model.lp` exports the LP model; `--verbose` prints solver logs.
- Exit codes: `0` = feasible mapping written, `2` = infeasible, `3` = unknown / time limit reached, `1` = invalid input/error.

### Run MCTS & ILP Regression Tests

From `AriadneMapper/mapperfirst`:

```powershell
mingw32-make -j2 test GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

---

## 3. Building and Running SAT (`SATMapper`, CaDiCaL 3.0.1)

`SATMapper` bundles CaDiCaL 3.0.1 inside `SATMapper/CaDiCaL/` and has zero Gurobi or MCTS dependencies.

### Build

From `SATMapper/` in a Linux shell or **Cygwin** terminal:

```bash
# On Cygwin, make sure Cygwin tools come first in PATH:
export PATH=/usr/bin:/bin:$PATH

make -j4 all minrouting
make install-bin
```

The first build configures and compiles `CaDiCaL/build/libcadical.a`, then builds `build/sat/satmapper.exe` and `build/sat/satmapper_minrouting.exe` (copied into `SATMapper/bin/` by `install-bin`).

### Run SAT

From `SATMapper/` (in Cygwin/Linux, or in Windows PowerShell with Cygwin's `bin` added to `PATH` so `cygwin1.dll` can be loaded, e.g. `$env:Path = "D:\cygwin64\bin;$env:Path"`):

- **6x6x16 Dedicated Router SAT (`--router 1`, 8-neighbor)**:
  ```bash
  ./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 \
    --router 1 --router-like 1 --router-slots 16 --max-fanout 4 --max-route 3 \
    --time-limit 2000 --output result-router --json result-router.json
  ```
- **6x6x16 P2P Mesh SAT (`--router 0`, 8-neighbor)**:
  ```bash
  ./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 \
    --router 0 --router-like 1 --max-fanout 4 --max-route 3 \
    --time-limit 2000 --output result-mesh --json result-mesh.json
  ```
- **Minimum-Routing P2P Mesh SAT** (P2P mesh-only binary; do not pass `--router`):
  ```bash
  ./bin/satmapper_minrouting.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 \
    --max-fanout 4 --max-route 3 --output result-min --json result-min.json
  ```
- You can pass any benchmark DOT via `--dot`, e.g. `--dot ../AriadneMapper/mapperfirst/dot/ataxno.ll.dot`, or import a custom topology via `--topology FILE`.
- Exit codes: `0` = SAT (feasible), `2` = UNSAT, `3` = UNKNOWN / timeout, `1` = I/O or CLI error.

### Run SAT Regression Suite

From `SATMapper/`:

```bash
make -j2 test-all
```

Runs `test` (mesh exhaustive check), `test-router` (384 directed topologies), `test-minrouting`, and `test-cli` (`tests/sat_cli_smoke.py`).

---

## 4. Outputs, Verification, and Hardware Mapping Interface

- **Outputs**:
  - **MCTS**: `<dot>.map` (plus `<dot>.router.txt` when `--router 1`; `<dot>.cluster.map` when `--cluster 1`). Look for `validation success!` and `[validator] 0 error(s)` in stdout.
  - **ILP**: `<prefix>.ilp.map` and `<prefix>.ilp.txt` (plus optional `--json` summary reporting `PASS` or `LEGACY_EXPORT`).
  - **SAT**: `<prefix>.sat.map` and `<prefix>.sat.txt` (plus optional `--json` summary with `validation: "PASS"`).
- **Independent Python Auditors** (`AriadneMapper/mapperfirst/scripts/`):
  - `audit_mcts.py`: independently verifies MCTS P2P reachability, capacity, and load/store placement.
  - `audit_router.py`: independently reconstructs router multicast trees, validates unique upstream per router, source-tag slot limits, and hardware ABI compatibility.
- **Router Hardware ABI**:
  - PEs are indexed `0 .. P-1` and per-PE routers are indexed `P .. 2P-1`.
  - Multi-hop non-adjacent routes use the format `PE_src -> P+PE_src -> ... -> P+PE_dst -> PE_dst`, where software source operation ID `s` corresponds to hardware source tag `s + 1`.

---

## 5. Additional Documentation and Licenses

- Detailed MCTS & ILP build/CLI guide: [AriadneMapper/mapperfirst/BUILD_AND_USAGE.md](AriadneMapper/mapperfirst/BUILD_AND_USAGE.md)
- Detailed SAT mapper guide: [SATMapper/README.md](SATMapper/README.md) & [SATMapper/rely.md](SATMapper/rely.md)
- Bundled CaDiCaL 3.0.1 license (MIT): [SATMapper/CaDiCaL/LICENSE](SATMapper/CaDiCaL/LICENSE)
