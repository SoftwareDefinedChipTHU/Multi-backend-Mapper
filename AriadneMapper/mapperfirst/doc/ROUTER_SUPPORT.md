# Router array 支持

2026-10-09：mapper 增加独立 router 网络。默认 `--router 0`；拓扑默认仍为八邻居、本地连接、边界回绕。router 模式支持 `--II 1 --cluster 0` 下原有运行时选项，包括串行/并行、HIGHQ、两种 route-cost-mode、max fanout、longcut、child-lookahead、rollout-routing、commit-fallback、backtrack/stride、autoB、frontier-guard、remainestimate 和四个评分权重。

## 用法与硬件参数

```powershell
x64/Release/mapRelease.exe --infile input.dot --II 1 --cluster 0 --cgra_len 36 --upper 16 --router 1 --router-slots 16 --router-like 2 --threads 2 --sim_num 1200 --max 0 --longcut 0 --remainestimate
```

`--remainestimate` 沿用原来的行为，自动启用 `--frontier-guard` 和 `--commit-fallback`。单独启用 frontier 时仍需 `--commit-fallback`。

| mapper | Ariadne RTL / AXI emitter | 含义 |
|---|---|---|
| `--cgra_len N²` | `--router-width=N` | PE 数量 / 阵列边长 |
| `--upper K` | `--router-sub-instructions=K` | PE 指令容量 |
| `--router-like 0/1/2` | `--router-router-like=0/1/2` | 十二 / 八 / 四邻居，均含回绕 |
| `--router-slots S` | `--router-router-slots=S` | 每个 router 的全局源-tag 表项数 |

slot 数必须是大于 1 的二次幂，默认 16。`--router-like 2` 为四互联，`1` 为八互联，`0` 为十二互联；PE 固定网络与 router 网络使用同一拓扑。正常动态配置的 LS PE 是末两行，对应硬件默认 `lsNum=2N`。上表列出常用等值配置；mapper 的 PE 指令预算不得大于硬件容量，assembler 的 PE 指令数、LS PE、tag 位宽、输入解析器等参数必须与 RTL 一致。`upper=1` 沿用旧版全部 PE 可访存的规则，硬件应相应配置 LS PE 数，并保持硬件 sub-instructions 参数为合法的大于 1 的值。

`.map` 继续使用原格式，PE 编号 `0..P-1`、router 编号 `P..2P-1`。另外输出 `<input.dot>.router.txt`，列出每个 router 的源操作、源 tag、表项数量和每条有向链路经过的源树数。mapper 操作编号 `s` 对应 assembler tag `s+1`。

```powershell
sbt "runMain RouterV1.AXIEmitterRouterObj input.dot input.dot.map AXIWriter 0xA0000000 --router-router-like=2 --router-router-slots=16"
```

## 路由与资源

Direct 模式仍然只接受源与目的 PE 相邻的边。Routed 模式中，相邻和本地边继续走固定网络；非相邻边在 router 图上做容量、拥塞感知的多源最短路，不添加 PE forwarding 指令。router 满时失败，不退回 PE forwarding。

每个不同源 tag 在经过的 router 上占一个表项，根 router 和目的 router 也计数。同源扇出共享一棵树；已覆盖的 router 只作为搜索起点，扩展路径不能重新进入该树。完整路径形如 `[srcPE, srcPE+P, ..., dstPE+P, dstPE]`，分支形如 `[branchRouter, ..., dstPE+P, dstPE]`，本地复用允许 `[dstPE+P, dstPE]`。不混用固定网络 forwarding 和 router，不向源的相邻 PE 做 router 投递。

新增资源与代价保存在 Env 内，克隆、真实提交副本和回溯快照全部保存这些状态。代价包含 hop、新增表项容量罚分和链路负载；smooth 使用连续容量 barrier，piecewise 按表占用率的 50%/75% 阈值分档。串并行 reward 扣除本次搜索新增代价乘 `LAMBDA/P`，autoB 同时扩展保守下界。`--route_barrier_eta` 调节 smooth 的 router 表容量 barrier。`--router 0` 沿用原有路由与 reward。

frontier 的父方向从该源已有 router 树或有空表项的根出发，子方向从已放置目的的 router 反向搜索；只有端点需要空 PE 计算槽。满计算 PE 的 router 可以中转，满表的 router 可以复用同源已有表项，相邻投递无需表项。

remainestimate 分别检查计算槽和 router 表项：计算候选域容量下界、不同源必需的根/目的表项、同源不相交表项需求，以及每个源最少新增 hop 数的全局下界。同源 fanout 共享需求；风险仍在 `[0,1]`，零余量允许提交。它是乐观必要条件，不能保证未来所有路径可同时完成，也没有按周期建模链路吞吐。

## 检查

```powershell
python scripts/check_mcts.py --out E:/MapperSAT/AriadneMapper/mapperfirst/build/router_support/checks --resume --skip-msbuild
python scripts/check_router.py --mapper build/router_support/checks/bin/mapRelease.exe --baseline build/router_support/before/build/baseline_checks/bin/mapRelease.exe
```

`tests/router_routing_test.cpp` 检查路径 ABI、树复用、源计数、容量绕路、Direct 行为、克隆回溯、validator、两个 guard，并枚举 2592 个小阵列资源状态，确认 remainestimate 不拒绝其中有具体完成方案的状态。原有 15 组 C++ 回归、93 项 CLI 检查和 62 组 mesh 映射检查继续执行。

`scripts/check_router.py` 检查 23 项 router CLI、四/八互联在串并行下各 17 组功能组合、三种拓扑的 histogram，以及 144 PE / 单槽预算，共 75 组 router 映射，并独立重建源树、表项和链路负载。两表项容量用小 fanout 图检验，复杂图的最终可映射性仍受容量和搜索预算约束。并行 mesh 使用固定 seed 比较旧/新 map 字节；旧串行入口使用 `random_device`，完整搜索本身不能用 seed 保证逐字节复现。字节比较要求同一编译器。`tests/mesh_compatibility_replay.cpp` 对旧/新 core 重放相同显式动作，比较 map 和完整 PE 转发账本。

`tests/router_hardware/*.scala` 应与 Ariadne router 测试一起编译，设置 `MAPPER_ROUTER_CHECKS` 为 `check_router.py` 输出目录。接口测试逐项比较真实 `RouterCodeEmit` 的源 tag 表、容量、graft/prune 和 AXI 打包。AXI 测试检查延迟提交握手、非法 slot 和运行中配置拒绝。histogram 快速检查使用 6×6、每 PE 16 指令槽、每 router 16 表项的 `RemuSysRouter`。

完整阵列验证使用 `RouterMapperTemporalSuite`，按用户最新要求只运行八互联的 Cursor、carry off；四互联只执行 map 和 map validation。覆盖现有 temporal array 的全部 21 个程序：ATAX、GEMM、SPMV、K2MM、K3MM、FFT、MERGESORT、KMP、NW；autodecoder、covariance、get_tanh、histogram、robot、schedule、triangular、viterbi；bm25、enns_flat、hybrid_topk、lexrank。两种拓扑共生成并校验 42 个 router map。新执行的映射使用 `sim_num=1200`、`backtrack=0`；`--resume` 保留此前已通过校验且源文件/map hash 一致的结果，旧结果的搜索参数保存在报告中。`prepare_router_temporal_tests.py` 从原始测试生成适配类，保留输入、参考计算和结果断言，记录原始/生成源码 hash。完整阵列在重新配置前复位，successMap 的重复 kernel launch 也沿用原测试。

硬件源码快照与验证日志保存在 `build/router_support`，外部 Ariadne 工程未被修改。

本机重新执行阵列仿真：

```powershell
python scripts/map_router_temporal.py --resume --sim-num 1200
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check_router_hardware.ps1
```

脚本使用工作区中的硬件快照与 `temporal_maps` 映射，自动生成适配类并复制新增测试；默认用例选择器为 `topology1`（八互联），完整输出写入 `build/router_support/hardware_array_checks.log`，逐项结果写入 `build/router_support/temporal_array_tests/topology1_carry0.tsv`。可通过 `-HardwareRoot`、`-MapperChecks`、`-SbtLauncher` 指定路径，硬件快照须位于 mapper 工作区。默认每个 bank 深度为 64，能容纳原有全部测试内存；原 covariance/triangular 的较小深度选项在共享阵列中由该容量覆盖。日志中的 BEGIN 仅表示开始执行，只有 PASS 且完成原始数值断言的用例才计为阵列测试通过。

当前不支持 router 下的 II>1 或 cluster。已有 SAT mapper 的接口没有改动。


## 2026-10-09 ????????

???? 18:22:27??? router ???? 6?6?16?Cursor?carry off ?? temporal array ?? **21/21 PASS?0 FAILED**??????? 0?ATAX ? 20,161 cycle????? 50,000??Viterbi 3,009 cycle?Histogram 641 cycle?????? map/validation?17/21 ???schedule?bm25?enns_flat?hybrid_topk ???????

[??????? cycle ???](../build/router_support/temporal_array_tests/topology1_carry0_summary.md)???????????? `SimpleRouter.scala` SHA256 `1fb98e452f6aac22a4a992e52b09a4c88504b67684228164e92d2c668c2eef75` ????????????? TSV ?????
