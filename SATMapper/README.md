# Standalone SAT Mapper

`satmapper` supports both P2P PE meshes and dedicated router arrays without depending on MCTS or Gurobi. Its SAT formulation matches the paper's exact SAT back-end, and the complete CaDiCaL 3.0.1 solver source and MIT license are bundled under `CaDiCaL/`. All build rules use relative paths inside this directory, so `SATMapper/` can be built standalone.

| File / Directory | Purpose |
| --- | --- |
| `SATMapper.cpp/.h`, `SATModel.h` | DOT parser, shared SAT encoder, solution decoder, and independent validator |
| `RunSATMapper.cpp` | CLI entrypoint for P2P mesh and dedicated router modes |
| `SATMapperMinRouting.cpp/.h`, `RunSATMapperMinRouting.cpp` | Minimum-forwarding P2P mesh SAT mapper |
| `CaDiCaL/` | Bundled CaDiCaL 3.0.1 source, configure/build scripts, test suite, and MIT license |
| `makefile` | Standalone build rules and regression suite |
| `tests/`, `examples/` | Model/oracle tests, CLI smoke checks, and small DFG/topology examples |
| `bin/` | Prebuilt Windows Cygwin binaries (`satmapper.exe`, `satmapper_minrouting.exe`) |

## Build

On Linux or in a Windows **Cygwin** terminal (`gcc`, `g++`, and `make` installed):

```bash
# In Cygwin, ensure Cygwin tools come first in PATH:
export PATH=/usr/bin:/bin:$PATH

make -j2 all minrouting
make install-bin
```

The first build configures and compiles CaDiCaL (`CaDiCaL/build/libcadical.a`), then builds `build/sat/satmapper.exe` and `build/sat/satmapper_minrouting.exe`; `make install-bin` strips and copies them into `bin/`. See [rely.md](rely.md) for toolchain prerequisites. No build caches, historical logs, or old map outputs are included in source tracking.

## Mesh and Router Modes

6x6x16 8-neighbor dedicated router mapping:

```bash
./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 --router 1 --router-like 1 --router-slots 16 --max-fanout 4 --max-route 3 --time-limit 2000 --output result-router --json result-router.json
```

Use `--router-like 2` for a 4-neighbor interconnect, and `--router 0` for a P2P PE mesh:

```bash
./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 --router 0 --router-like 1 --max-fanout 4 --max-route 3 --time-limit 2000 --output result-mesh --json result-mesh.json
```

For minimum-forwarding P2P mesh mapping (`satmapper_minrouting.exe`, which is mesh-only and does not take `--router`):

```bash
./bin/satmapper_minrouting.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 --max-fanout 4 --max-route 3 --output result-min --json result-min.json
```

`--dot` accepts any input DOT file, and `--topology FILE` imports a custom directed adjacency matrix where `1` indicates a physical link (compatible with `CGRA_shape.txt`).

| Option | Default and Meaning |
| --- | --- |
| `--router` | Default `0`; `0` = P2P PE mesh, `1` = dedicated router tree |
| `--router-like` | Default `1`; `1` = 8-neighbor, `2` = 4-neighbor (both with local link and wraparound) |
| `--cgra` / `--upper` | `36` PEs / `16` instructions per PE |
| `--router-slots` | `16` (power of 2 `> 1`); max distinct source-tag entries per router |
| `--max-fanout` | Default `4` (mesh) / `0` (router); `0` disables fan-out splitting |
| `--max-route` | Default `2`; hop limit (`PE` links in mesh, router-to-router links in router mode) |
| `--ls-count` | Last 2 PE rows if `upper > 1`, else all PEs; explicit `N` sets last `N` PEs as LS |
| `--time-limit` | Default `1000` s (`0` = unlimited); bounds CaDiCaL solving phase |
| `--output` | Output prefix (defaults to the input DOT path) |
| `--json` / `--dump-cnf` | Write JSON statistics / DIMACS `.cnf` and `.vars` variable map |

In mesh mode, both original instructions and forwarding operations for distinct sources consume PE instruction slots. In router mode, PEs only hold compute/memory instructions while routers track distinct source-tag entries; multicast from the same source shares a tree, injection/ejection routers also account for their tag entries, and the validator verifies unique upstream drivers and valid tree routing. Router paths are encoded as `PE -> PE+P -> ... -> PE+P -> PE`, where `P` is total PE count; directly adjacent dependencies keep 2-endpoint PE paths without counting injection/ejection toward `--max-route`.

Outputs are written as `<prefix>.sat.map` and `<prefix>.sat.txt`. Valid solutions automatically pass independent path, load/store, and PE/router capacity checks (with `"validation": "PASS"` in JSON output). Exit codes: `0` = SAT, `2` = UNSAT, `3` = UNKNOWN / solver timeout, `1` = input or output error. All flags use `--option value` syntax.

This is a static placement/routing mapper; cycle-accurate numerical execution is verified separately by hardware testbenches. `--time-limit` applies to the CaDiCaL solve phase (excluding parsing/encoding), so external watchdogs should be used if a strict wall-clock cap is needed.

## Running Tests

```bash
make -j2 test-all
```

Runs `test` (exhaustive mesh oracle checks), `test-router` (384 directed router topologies), `test-minrouting` (minimum forwarding optimization), and `test-cli` (`tests/sat_cli_smoke.py` covering 4/8-neighbor interconnects, 3-hop ABI, DIMACS/assignment dumps, UNSAT, and invalid flags). All test artifacts stay inside `build/`.

Individual targets `test`, `test-router`, `test-minrouting`, and `test-cli` can also be invoked separately without running RTL array simulation.

## Windows PowerShell Usage

Add Cygwin's `bin` directory (e.g., `D:\cygwin64\bin` or `C:\cygwin64\bin`) to `PATH` so `cygwin1.dll` can be loaded, then run directly:

```powershell
$env:Path = "D:\cygwin64\bin;$env:Path"
./bin/satmapper.exe --dot examples/tiny.ll.dot --router 1 --router-like 1 --max-fanout 4 --max-route 3 --output result --json result.json
```

The prebuilt binaries in `bin/` statically link `libstdc++`/`libgcc` so only `cygwin1.dll` is needed at runtime; no Gurobi or MCTS build is required.
