# Mapper Build and Usage: MCTS / ILP, Mesh / Router

This directory builds both the standalone MCTS mapper and the unified backend executable using [makefile](makefile). The default target builds the original MCTS mapper, while the `backend` target builds a unified binary supporting a runtime `--ilp 0|1` switch. All MCTS entrypoints, search heuristics, optimizations, clustering, and multithreading follow the existing implementation.

## 1. Build

### 1.1 Environment

MinGW-w64 (`g++`, `mingw32-make`) and POSIX shell tools (`mkdir`, `rm`) are required on `PATH`. For MSVC builds, use Visual Studio 2022 Desktop development with C++ and the Windows SDK. Both build flows require the **Gurobi SDK**, and running `--ilp 1` requires a valid Gurobi license. Running the regression checks also requires Python 3. This directory has no SAT/CaDiCaL dependencies; the standalone SAT project is located in `SATMapper` at the repository root.

Run all build commands below from `AriadneMapper/mapperfirst`. The `makefile` defaults to `GUROBI_HOME=D:/Gurobi/win64` and `GUROBI_VERSION=100`, which can be overridden via environment variables or `make` arguments. Ensure both MinGW's `bin` directory and Gurobi's `bin` directory (e.g., `C:/gurobi1001/win64` or `D:/Gurobi/win64`) plus POSIX tools (`mkdir`/`rm`) are on `PATH`, for example:

```powershell
$env:GUROBI_HOME = 'D:/Gurobi/win64'
$env:Path = "$env:GUROBI_HOME/bin;$env:Path"
```

### 1.2 Targets in `makefile`

| Command | Output / Behavior |
| --- | --- |
| `mingw32-make -j2` or `mingw32-make -j2 mcts` | Original MCTS binary: `x64/Release/mapRelease.exe` |
| `mingw32-make -j2 backend` | MCTS + ILP (`--ilp 0\|1`) binary: `x64/Backend/mapBackend.exe` |
| `mingw32-make -j2 ilp` | Alias for `backend` (still defaults to MCTS at runtime) |
| `mingw32-make -j2 all-backends` | Builds both executables above |
| `mingw32-make -j2 test` | Builds both executables and runs ILP and MCTS compatibility checks |
| `mingw32-make clean` | Removes object, dependency, and executable files built by this makefile |

Override the Gurobi SDK location and version explicitly if installed elsewhere:

```powershell
mingw32-make -j2 all-backends GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

`MCTS_OUTDIR` and `BACKEND_OUTDIR` override the output directories, and `PYTHON` selects the Python interpreter for tests. Default build flags are `-O2 -DNDEBUG` with C++17. Run `mingw32-make clean` after changing the compiler, SDK, or build flags.

MCTS and the unified backend compile into separate object directories. Only the unified backend's `CNF.cpp` translation unit defines `ILP` and `ARIADNE_LEGACY_ILP_RUNTIME`, so those macros never affect MCTS entrypoints or search behavior. The official Gurobi C++ wrapper is compiled directly from `$GUROBI_HOME/src/cpp` and shared across both targets; MinGW builds must use a Gurobi SDK containing those C++ wrapper sources rather than linking prebuilt MSVC C++ libraries.

### 1.3 Visual Studio / MSBuild

Run in an x64 Developer PowerShell (adjust `GurobiHome` and `GurobiVersion` to match your installation):

```powershell
# Standalone MCTS
msbuild mapperfirst.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100

# Unified backend with --ilp switch
msbuild mapperbackend.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100
```

Outputs are written to `x64/Release/mapRelease.exe` and `x64/BackendMSVC/mapBackend.exe`, respectively. `mapperfirst.vcxproj` keeps the standalone MCTS configuration, whereas `mapperbackend.vcxproj` enables the ILP compilation units. Because MSVC Release builds use `/MD`, target machines must have the x64 Visual C++ runtime and Gurobi DLLs available.

## 2. Backend Selection

| Binary / Flag | Active Mapper |
| --- | --- |
| `mapRelease.exe` | Original MCTS (does not accept `--ilp`) |
| `mapBackend.exe` (no `--ilp` or `--ilp 0`) | Original MCTS; all other flags are passed verbatim |
| `mapBackend.exe --ilp 1 --router 0` | Legacy `CNF.cpp` P2P mesh ILP |
| `mapBackend.exe --ilp 1 --router 1` | `ILPRouterMapper.cpp` dedicated router ILP |

The unified executable dispatches via `RunBackend.cpp`, while `MctsBackend.cpp` includes `RunMapper.cpp` with a renamed entrypoint. Runtime execution still defaults to MCTS.

```powershell
& .\x64\Release\mapRelease.exe --help
& .\x64\Backend\mapBackend.exe --help
& .\x64\Backend\mapBackend.exe --ilp 1 --help
```

Flags accept both `--option value` and `--option=value`. ILP supports aliases such as `--dot` / `--infile`, `--cgra` / `--cgra_len`, and `--max-fanout` / `--max`. Refer to `--help` on the MCTS binary for the complete MCTS CLI reference.

## 3. Preparing Inputs and Working Directory

Sample DFG DOT files are provided in [dot](dot). Copy the input DOT file into a separate working directory so intermediate files do not pollute the source tree:

```powershell
$mapperRoot = (Get-Location).Path
$mctsExe = Join-Path $mapperRoot 'x64\Release\mapRelease.exe'
$backendExe = Join-Path $mapperRoot 'x64\Backend\mapBackend.exe'
$exampleDir = Join-Path $mapperRoot 'build\usage_examples'
New-Item -ItemType Directory -Path $exampleDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $mapperRoot 'dot\ataxno.ll.dot') -Destination (Join-Path $exampleDir 'ataxno.ll.dot')
Set-Location -LiteralPath $exampleDir
```

For MSVC `mapperbackend` builds, change `$backendExe` to `x64\BackendMSVC\mapBackend.exe`. Concurrent mapper processes must use isolated working directories and input copies because fixed-name scratch files (`nodes.txt`, `edges.txt`, `CGRA_shape.txt`) are written to the current working directory.

## 4. MCTS Usage

The router example below uses `sim_num=300`, single-threaded execution, `max=0`, `longcut=0`, enables child lookahead, commit fallback, `autoB`, frontier guard, and `remainestimate`, keeps `backtrack=0`, and leaves `rollout-routing` disabled.

### 4.1 8-Neighbor Router, 6x6x16

```powershell
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 1 --router-like 1 --router-slots 16 --threads 1 --sim_num 300 --max 0 --longcut 0 --child-lookahead --commit-fallback --autoB --frontier-guard --remainestimate --backtrack 0
```

For a 4-neighbor router interconnect, change `--router-like 1` to `--router-like 2`. To run the exact same MCTS configuration through the unified binary, invoke `$backendExe --ilp 0` with identical remaining arguments.

### 4.2 P2P Mesh and Clustered Modes

```powershell
# Standard MCTS on P2P mesh
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 0 --threads 1 --sim_num 300

# 4-neighbor P2P mesh
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 0 --router-like 2 --threads 1 --sim_num 300

# Clustered fast MCTS mode (--cluster 1)
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 1 --cgra_len 36 --upper 16 --router 0 --threads 1 --sim_num 300
```

Omitting `--router` defaults to the P2P mesh (`0`), where forwarding operations occupy PE instruction slots. Router mode (`--router 1`) routes non-adjacent dependencies over dedicated per-PE routers. `--router-like 0/1/2` selects 12-, 8-, or 4-neighbor interconnects (including local loopback and torus wraparound).

Serial, parallel, node-granular, and clustered MCTS modes all share the same binary. `--threads 1` selects serial execution, `2..64` selects parallel workers, and `0` chooses automatically (checking `ARIADNE_MCTS_THREADS`, otherwise auto-selecting up to 4 workers). Router mode currently requires `--II 1` and `--cluster 0`.

### 4.3 Common MCTS Options

| Flag | Default | Description |
| --- | ---: | --- |
| `--infile` | `ataxno.ll.dot` | Input DOT file path |
| `--cgra_len` / `--upper` | 36 / 16 | Total PE count (must be a perfect square) / instructions per PE |
| `--router` / `--router-like` | 0 / 1 | Dedicated router toggle / 12-, 8-, or 4-neighbor interconnect |
| `--router-slots` | 16 | Source-tag slots per router (power of 2 greater than 1) |
| `--II` / `--cluster` | 1 / 0 | Initiation interval / clustered mode toggle |
| `--sim_num` | 300 | MCTS rollout simulations per placement decision (unrelated to RTL cycles) |
| `--rangesNum` | 1 | Maximum independent mapping retries per quality level |
| `--max` | 4 | Fan-out splitting bound (`0` disables splitting) |
| `--longcut` | 1 | Preprocessing long-edge cut (`0` skips preprocessing; routing still runs) |
| `--child-lookahead` | off | Prefer placements preserving child domains and remaining capacity |
| `--commit-fallback` | off | Retry alternative PEs after a real commit failure |
| `--autoB` | off | Compute conservative UCT reward range `B` dynamically |
| `--frontier-guard` | off | Reject commits leaving an empty frontier domain (requires `--commit-fallback`) |
| `--remainestimate` | off | Enforce remaining capacity bounds (auto-enables `--frontier-guard` and `--commit-fallback`) |
| `--route-cost-mode` | piecewise | Routing congestion cost model: `piecewise` or `smooth` |
| `--highq-only` | off | Skip `LOWQ` pass and run `HIGHQ` directly |
| `--backtrack` | 0 | Real-prefix checkpoint backtracking budget (keep `0` in router mode) |
| `--rollout-routing` | off | Run exact routing at every rollout step (kept off by convention) |

`--child-lookahead`, `--commit-fallback`, `--autoB`, `--frontier-guard`, and `--remainestimate` apply to non-clustered `II=1` mapping across both mesh/router and serial/parallel runs; clustered runs omit these flags.

Set `ARIADNE_MCTS_SEED` to fix the parallel search PRNG seed (serial search uses `std::random_device`, and legacy fallback paths do not guarantee full cross-run bit-identical determinism).

## 5. ILP Usage

### 5.1 8-Neighbor Router ILP (`--max-fanout 4 --max-route 3`)

```powershell
& $backendExe --ilp 1 --infile ataxno.ll.dot --router 1 --router-like 1 --cgra_len 36 --upper 16 --router-slots 16 --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 --output atax-router --json atax-router.json
```

Use `--router-like 2` for a 4-neighbor interconnect. The router ILP builds an integer linear model in Gurobi that separates PE instruction capacity from router source-tag capacity, shares a single directed multicast tree per source operation, and enforces at most one upstream driver per router. `--max-route 3` counts router-to-router hops only (excluding PE injection and ejection links); adjacent dependencies can still connect directly between PEs.

### 5.2 P2P Mesh ILP

```powershell
& $backendExe --ilp 1 --infile ataxno.ll.dot --router 0 --router-like 1 --cgra_len 36 --upper 16 --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 --output atax-mesh --json atax-mesh.json
```

The P2P mesh ILP uses the `CNF.cpp` Gurobi model and decoder, where forwarding operations share PE instruction capacity and `--max-route` counts PE-to-PE hops. Defaults are `max-route=2` (`time-limit=1800`) for mesh ILP and `max-route=3` (`time-limit=2000`) for router ILP.

ILP currently requires `II=1` and `cluster=0`. Default `max-fanout=4` (`0` disables fan-out splitting), and `--threads` defaults to `1` (must be positive). For standard grids, the last two PE rows support load/store operations when `upper > 1` (all PEs when `upper == 1`). Pass `--ls-count N` to designate the trailing `N` PEs as load/store PEs, or `--topology FILE` to load a custom directed adjacency matrix where `1` indicates a physical link (all PEs default to LS if `--ls-count` is omitted with a custom topology).

`--time-limit` bounds Gurobi solve time (router ILP subtracts model-construction time, whereas mesh ILP passes the budget directly to the solve phase; it is not an external wall-clock watchdog). `--sim_num` and MCTS search options are not accepted in ILP mode. Use `--verbose` to enable Gurobi solver logging and `--dump-model FILE.lp` to export the router LP formulation.

## 6. Outputs, Verification, and Hardware Interface

Standard MCTS outputs `<input>.map` (plus `<input>.router.txt` in router mode), and clustered MCTS outputs `<input>.cluster.map`. Verify success from the current run's stdout (`validation success!` and `[validator] 0 error(s)`) together with freshly written map files rather than stale artifacts on disk.

ILP outputs `<prefix>.ilp.map` and `<prefix>.ilp.txt` (defaulting to the input path unless `--output PREFIX` is given; mesh ILP also writes alongside the input path). When infeasible, status messages overwrite the output. ILP exit codes: `0` = feasible mapping written, `2` = infeasible, `3` = unknown / time limit reached, `1` = error. In JSON reports, `"PASS"` indicates full router tree/path/capacity validation, while `"LEGACY_EXPORT"` marks successful export by the mesh ILP decoder.

Router mappings follow the hardware ABI: PEs are indexed `0 .. P-1` and per-PE routers are indexed `P .. 2P-1`, with non-adjacent routes encoded as `PE -> P+srcPE -> ... -> P+dstPE -> PE`. Software source operation `s` maps to hardware source tag `s + 1`, and router forwarding does not consume PE instruction slots.

| Mapper Flag | Router RTL / AXI Emitter Equivalent |
| --- | --- |
| `--cgra_len 36` | `--router-width=6` |
| `--upper 16` | `--router-sub-instructions=16` |
| `--router-like 1` / `2` | `--router-router-like=1` / `2` |
| `--router-slots 16` | `--router-router-slots=16` |

Ensure load/store PE counts, tag widths, instruction capacities, and topology settings match your downstream RTL/assembler configuration. Mapping validation checks static topology and capacity constraints without invoking cycle-accurate RTL simulation.

## 7. Regression Checks

From `AriadneMapper/mapperfirst`:

```powershell
Set-Location -LiteralPath $mapperRoot
mingw32-make -j2 test GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

This runs `ilp_router_regression` (including 384 exhaustive directed graph/topology checks against a brute-force reference oracle, 12/8/4-neighbor checks, ABI checks, infeasible/timeout handling, and CLI validation) as well as `tests/ilp_backend_smoke.py` (comparing `mapBackend --ilp 0` and default output byte-for-byte against `mapRelease`). It verifies mapping and validation only without launching RTL simulation. Additional MCTS regression helpers can be inspected via `python scripts/check_mcts.py --help`.
