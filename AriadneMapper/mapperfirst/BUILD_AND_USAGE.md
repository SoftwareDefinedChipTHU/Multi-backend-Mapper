# Mapper 编译与使用：MCTS / ILP，mesh / router

本目录统一使用 [makefile](makefile) 构建，编译与使用说明统一在本文。默认构建原 MCTS；`backend` 目标构建带运行时 `--ilp 0|1` 开关的程序。MCTS 的入口、搜索、优化、cluster 和多线程实现沿用原代码。

## 1. 编译

### 1.1 环境

需要 MinGW-w64 的 `g++`、`mingw32-make`，以及提供 `mkdir`、`rm` 的 shell 工具。MSVC 构建可使用 Visual Studio 2022 的 C++ 桌面开发工具和 Windows SDK。两种构建均需 Gurobi SDK；运行 ILP 还需有效 license。回归检查需要 Python 3。此 mapper 无 SAT/CaDiCaL 依赖，独立 SAT 工程在工具链根目录的 `SATMapper`。

以下命令均从当前 `mapperfirst` 根目录执行。默认 Gurobi 路径为 `D:/Gurobi/win64`，版本号为 `100`；可以通过环境变量或 make 参数覆盖。MinGW 的 `bin` 与 Gurobi 的 `bin` 需要在 PATH 中，例如：

```powershell
$env:GUROBI_HOME = 'D:/Gurobi/win64'
$env:Path = "$env:GUROBI_HOME/bin;$env:Path"
```

### 1.2 唯一 makefile

| 命令 | 产物 / 行为 |
| --- | --- |
| `mingw32-make -j2` 或 `mingw32-make -j2 mcts` | 原 MCTS：`x64/Release/mapRelease.exe` |
| `mingw32-make -j2 backend` | MCTS + ILP 开关：`x64/Backend/mapBackend.exe` |
| `mingw32-make -j2 ilp` | `backend` 的别名；运行时仍默认 MCTS |
| `mingw32-make -j2 all-backends` | 构建上述两个程序 |
| `mingw32-make -j2 test` | 构建两个程序并运行 ILP、MCTS 兼容性检查 |
| `mingw32-make clean` | 清理本 makefile 的对象、依赖和可执行文件 |

可显式指定 SDK，例如：

```powershell
mingw32-make -j2 all-backends GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

`MCTS_OUTDIR`、`BACKEND_OUTDIR` 可分别改变输出目录，`PYTHON` 可指定测试解释器。默认优化为 `-O2 -DNDEBUG`，语言标准 C++17。更换编译器、SDK 或编译参数后，应清理再构建。

MCTS 与组合程序使用独立对象目录。只有组合程序的 `CNF.cpp` 编译单元定义 `ILP` 和 `ARIADNE_LEGACY_ILP_RUNTIME`，这些宏不影响 MCTS 入口与搜索。Gurobi 官方 C++ wrapper 从 SDK 的 `src/cpp` 编译，并在两个目标之间共享。MinGW 应使用包含 wrapper 源码的 SDK，避免使用 MSVC 的预编译 C++ 库。

### 1.3 Visual Studio / MSBuild

在 x64 Developer PowerShell 中执行；SDK 参数按安装位置修改：

```powershell
# 原 MCTS
msbuild mapperfirst.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100

# 带 --ilp 开关的组合程序
msbuild mapperbackend.vcxproj /m:2 /p:Configuration=Release /p:Platform=x64 /p:GurobiHome=D:\Gurobi\win64 /p:GurobiVersion=100
```

分别输出 `x64/Release/mapRelease.exe` 和 `x64/BackendMSVC/mapBackend.exe`。原 `mapperfirst.vcxproj` 保留原配置；组合项目单独启用 mesh ILP 编译单元。MSVC Release 使用 `/MD`，运行机器需对应的 x64 Visual C++ 运行库和 Gurobi DLL。

## 2. 选择后端

| 程序 / 参数 | 使用的 mapper |
| --- | --- |
| `mapRelease.exe` | 原 MCTS；该程序不接受 `--ilp` |
| `mapBackend.exe` 不传 `--ilp`，或 `--ilp 0` | 原 MCTS，其他参数原样交给原入口 |
| `mapBackend.exe --ilp 1 --router 0` | 原 `CNF.cpp` mesh ILP |
| `mapBackend.exe --ilp 1 --router 1` | `ILPRouterMapper.cpp` router ILP |

组合程序通过 `RunBackend.cpp` 分派；`MctsBackend.cpp` 包含原 `RunMapper.cpp` 并重命名 `main`。默认模式仍为 MCTS。

```powershell
& .\x64\Release\mapRelease.exe --help
& .\x64\Backend\mapBackend.exe --help
& .\x64\Backend\mapBackend.exe --ilp 1 --help
```

参数支持 `--option value` 和 `--option=value`。ILP 接受 `--dot` / `--infile`、`--cgra` / `--cgra_len`、`--max-fanout` / `--max` 等别名。MCTS 参数以原入口的 `--help` 为准。

## 3. 准备输入和工作目录

工程自带的 DOT 在 [dot](dot) 中。下面复制 ATAX 输入到单独工作目录，避免在源代码目录产生映射输出：

```powershell
$mapperRoot = (Get-Location).Path
$mctsExe = Join-Path $mapperRoot 'x64\Release\mapRelease.exe'
$backendExe = Join-Path $mapperRoot 'x64\Backend\mapBackend.exe'
$exampleDir = Join-Path $mapperRoot 'build\usage_examples'
New-Item -ItemType Directory -Path $exampleDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $mapperRoot 'dot\ataxno.ll.dot') -Destination (Join-Path $exampleDir 'ataxno.ll.dot')
Set-Location -LiteralPath $exampleDir
```

MSVC 组合构建应将 `$backendExe` 改为 `x64\BackendMSVC\mapBackend.exe`。不同 mapper 进程使用独立工作目录和输入副本：程序会写 `nodes.txt`、`edges.txt`、`CGRA_shape.txt` 等固定名称的辅助文件。

## 4. MCTS 使用

以下 router 示例使用 `sim_num=300`、单线程、`max=0`、`longcut=0`，打开 child lookahead、commit fallback、autoB、frontier guard 和 remainestimate；保持 `backtrack=0`，不启用 rollout routing。

### 4.1 八互联 router，6×6×16

```powershell
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 1 --router-like 1 --router-slots 16 --threads 1 --sim_num 300 --max 0 --longcut 0 --child-lookahead --commit-fallback --autoB --frontier-guard --remainestimate --backtrack 0
```

四互联 router 将 `--router-like 1` 改为 `--router-like 2`。要通过组合程序运行完全相同的 MCTS，使用 `$backendExe --ilp 0` 并传入同一组其余参数。

### 4.2 原 PE mesh 与 cluster

```powershell
# 原 mesh 的普通 MCTS
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 0 --threads 1 --sim_num 300

# 四互联 PE mesh
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 0 --router-like 2 --threads 1 --sim_num 300

# 原 cluster 入口
& $mctsExe --infile ataxno.ll.dot --II 1 --cluster 1 --cgra_len 36 --upper 16 --router 0 --threads 1 --sim_num 300
```

不传 `--router` 时默认原 mesh。PE mesh 使用 PE forwarding；router 模式为非相邻依赖使用独立 router。`--router-like 0/1/2` 分别为十二/八/四互联，含本地连接及边界回绕。

MCTS 的串行、多线程、普通/cluster 使用同一程序。`--threads 1` 为串行，`2..64` 为并行 worker，`0` 为自动；不显式传入时读取 `ARIADNE_MCTS_THREADS`，否则自动选择，上限 4。router 当前要求 `II=1`、`cluster=0`。

### 4.3 常用 MCTS 参数

| 参数 | 默认值 | 含义 |
| --- | ---: | --- |
| `--infile` | `ataxno.ll.dot` | 输入 DOT 路径 |
| `--cgra_len` / `--upper` | 36 / 16 | PE 总数 / 每 PE 指令容量；PE 总数须为平方数 |
| `--router` / `--router-like` | 0 / 1 | 独立 router 开关 / 十二、八、四互联编号 |
| `--router-slots` | 16 | 每 router 的源 tag 容量，须为大于 1 的二次幂 |
| `--II` / `--cluster` | 1 / 0 | Initiation interval / cluster 开关 |
| `--sim_num` | 300 | 每次决策的 MCTS simulation 数，与 RTL 仿真 cycle 无关 |
| `--rangesNum` | 1 | 每个质量层级最多独立尝试次数 |
| `--max` | 4 | fanout splitting 上限；0 关闭 |
| `--longcut` | 1 | 长边预处理开关；0 关闭预处理，物理路由仍执行 |
| `--child-lookahead` | 关闭 | 保留子节点候选域与容量 |
| `--commit-fallback` | 关闭 | 真实提交失败后尝试其他 PE |
| `--autoB` | 关闭 | 为 UCT 计算保守 reward 宽度 |
| `--frontier-guard` | 关闭 | 拒绝留下空 frontier 候选域的提交；需 commit fallback |
| `--remainestimate` | 关闭 | 检查剩余资源，并自动启用 frontier guard 和 commit fallback |
| `--route-cost-mode` | piecewise | 路由成本：piecewise 或 smooth |
| `--highq-only` | 关闭 | 跳过 LOWQ |
| `--backtrack` | 0 | 真实前缀回退；router 使用时保持 0 |
| `--rollout-routing` | 关闭 | rollout 每步执行真实路由；按当前约定不启用 |

child lookahead、commit fallback、autoB、frontier guard 和 remainestimate 适用于 `II=1`、非 cluster 的普通映射，支持 mesh/router 及串行/并行；cluster 示例不附加这些开关。

评分参数参见 [MCTS_PARAMETERS.md](doc/MCTS_PARAMETERS.md)，优化机制参见 [MCTS_OPTIMIZATIONS.md](doc/MCTS_OPTIMIZATIONS.md)、[MCTS_FRONTIER_GUARD.md](doc/MCTS_FRONTIER_GUARD.md) 和 [MCTS_REMAINESTIMATE.md](doc/MCTS_REMAINESTIMATE.md)。可用 `ARIADNE_MCTS_SEED` 固定并行搜索 seed；原串行核心及兼容回退不保证由该 seed 完整复现。

## 5. ILP 使用

### 5.1 八互联 router：fanout=4，route=3

```powershell
& $backendExe --ilp 1 --infile ataxno.ll.dot --router 1 --router-like 1 --cgra_len 36 --upper 16 --router-slots 16 --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 --output atax-router --json atax-router.json
```

四互联改为 `--router-like 2`。router ILP 使用独立 Gurobi 整数模型：PE 指令容量与 router 源 tag 容量分别约束，同一 source 的多目标路径共享有向树，每个 router 最多一个上游。`--max-route 3` 只计 router-to-router 链路，不计 PE 注入和出站；直接相邻依赖可沿用 PE 直连。

### 5.2 原 mesh ILP

```powershell
& $backendExe --ilp 1 --infile ataxno.ll.dot --router 0 --router-like 1 --cgra_len 36 --upper 16 --max-fanout 4 --max-route 3 --threads 1 --time-limit 2000 --output atax-mesh --json atax-mesh.json
```

mesh 分支使用原 `CNF.cpp` 模型与解码器，转发占用 PE 指令容量，`max-route` 计 PE 链路数。默认 mesh `max-route=2`、`time-limit=1800`；默认 router `max-route=3`、`time-limit=2000`。

ILP 当前支持 `II=1`、`cluster=0`。默认 `max-fanout=4`，设为 0 关闭 splitting；`threads=1` 且须为正整数。常规拓扑的 LS PE 默认为末两行，`upper=1` 时全部 PE 支持 LS。`--ls-count N` 可指定最后 N 个 LS PE；`--topology FILE` 可导入有向矩阵，其中只有值 1 表示物理连接。自定义矩阵未指定 LS 数时按全部 PE 支持 LS 处理。

`--time-limit` 是求解预算，router 会扣除建模耗时，mesh 保留原求解阶段计时方式；它不等于整个进程的外部 wall-time 上限。`--sim_num` 和 MCTS 优化开关只用于 MCTS，ILP 不接受这些选项。`--verbose` 输出 router 求解日志；`--dump-model FILE.lp` 导出 router 模型。

## 6. 输出、验证与硬件接口

普通 MCTS 输出 `<输入DOT>.map`，router 另输出 `<输入DOT>.router.txt`；cluster 输出 `<输入DOT>.cluster.map`。成功应结合本次日志中的 `validation success!`、validator 的 0 error 和新输出判断，不能仅凭已有 `.map` 文件。

ILP 默认输出 `<输入DOT>.ilp.map`、`<输入DOT>.ilp.txt`；`--output PREFIX` 指定其他前缀。mesh 分支同时保留原输入旁的输出。无可行解时覆盖输出为状态信息。ILP 退出码：0 表示导出可行 map，2 为不可行，3 为未知/超时，1 为错误。JSON 的 router `PASS` 表示通过独立路径、容量和树结构检查；mesh `LEGACY_EXPORT` 表示原解码器成功导出。

router map 沿用硬件接口：PE 编号 `0..P-1`，router 编号 `P..2P-1`；非直连路径为 `PE -> P+源PE -> ... -> P+目标PE -> PE`。mapper 源操作 `s` 对应硬件 source tag `s+1`，router 转发不占用 PE forwarding 指令。

| Mapper 参数 | Router RTL / AXI emitter 参数 |
| --- | --- |
| `--cgra_len 36` | `--router-width=6` |
| `--upper 16` | `--router-sub-instructions=16` |
| `--router-like 1` / `2` | `--router-router-like=1` / `2` |
| `--router-slots 16` | `--router-router-slots=16` |

LS PE、tag 位宽、指令容量和拓扑需与 assembler/RTL 一致。map validation 与完整 array 仿真分别执行；carry、Cursor、波形和 cycle 上限属于仿真配置。详细接口说明见 [ROUTER_SUPPORT.md](doc/ROUTER_SUPPORT.md)。

## 7. 回归检查

返回 mapper 根目录执行：

```powershell
Set-Location -LiteralPath $mapperRoot
mingw32-make -j2 test GUROBI_HOME=D:/Gurobi/win64 GUROBI_VERSION=100
```

检查包含 router ILP 与独立穷举器的 384 组小图对照，mesh/router ILP 的十二/八/四互联、路由 ABI、不可行/超时状态、无效参数，以及组合程序默认模式和 `--ilp 0` 相对原 MCTS 的固定 seed 并行 map、帮助输出逐字节对照。本目标只做 mapping 和 validation，不启动 array 仿真。

已有完整 MCTS 回归仍可通过 `python scripts/check_mcts.py --help` 查看工具路径配置后运行；详细机制见 [multithread.md](multithread.md)。
