# MCTS 真实提交前沿检查

2026-10-09：支持 `--router 1`；端点使用 PE 计算槽，中转使用 router 表项，并可复用该源已有 router 树。`--router-like 2` 可直接选择四互联，原有 mesh 默认及逻辑保留。见 [ROUTER_SUPPORT.md](ROUTER_SUPPORT.md)。下文是原 mesh 检查的设计记录。

2026-10-06：实现方案第 1 项，新增 `--frontier-guard`，默认关闭。回归、已知布局重放及 40 次随机种子配对实验全部完成。第 2 项早期提交的前缀回退仍未实现。

## 接入位置与用法

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --sim_num 1200 --cgra_len 36 --upper 16 --II 1 --max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --commit-fallback --autoB --frontier-guard
```

此命令使用工程原有拓扑；四互联实验使用独立源码副本，仅在副本中移除四条对角互联。生产程序默认仍为八互联＋本地连接＋边界环绕。

`--frontier-guard` 必须与 `--commit-fallback` 一同启用，支持普通 mapping、II=1、单位指令权重和串行/并行入口。使用动态 PE 掩码，无 64 PE 限制。cluster、II>1、无提交回退的组合在入口报错；解析后检查实际权重和状态尺寸。开关随 Env 克隆传播。

每个真实候选先在原始前缀的私有 Env 中 Direct 试放，必要时在同一个 PE 的另一副本上 Dijkstra 试放。即时放置、容量和路由成功后，才检查这个副本的剩余前沿。检查拒绝则丢弃副本，包括其新增路由和 alias，再继续尝试。Direct 被 guard 拒绝后，仍尝试同 PE 的 Routed。

guard 不进入 rollout 或树扩展，不调整 smooth、reward、autoB，也不把 guard 拒绝写成 `routing_penalty=-1`。检查自身不调用 Dijkstra、不分配 forwarding、不抽取随机数。更多拒绝可能增加真实路由尝试及重新建树次数，因此总体运行时间仍可能增加。

## 第一版的检查

试放后，用真实账本计算 `free[p] = upper - (pe_mapping_list[p][0] + 1)`，包括操作和已插入 forwarding。先检查剩余操作总数不超过剩余总槽数，剩余 load/store 操作不超过 LS PE 的剩余槽数。

对每个未放置且至少有一个已放置父/子操作的前沿操作 u，构造候选域：

```text
D(u) = 有空槽且类型匹配的 PE
       ∩ 每个已放置父操作的前向可达 PE
       ∩ 每个已放置子操作的反向可达 PE
```

前向 BFS 从父操作所在 PE 及该父操作已有的同源 alias PE 同时出发。起点允许满载，路径内部只经过有空槽的 PE。反向 BFS 从已放置子操作的实际 PE 出发，目标端允许满载；不把该子操作的输出 alias 当作其输入接收点。最终候选落点必须有至少一个空槽，load/store 还必须落在 LS PE。

所有 BFS 使用 `connectionPEs` 中的真实有向邻接，保留本地、边界环绕及当前四/八互联语义；不使用坐标距离。一次检查内按父 op_num、子目标 PE 缓存可达集合。检查全部剩余前沿，不只检查当前操作的直接 children。

空候选域说明：在此前 placement/routing 固定、容量只增不减的模型下，这个前缀已不能完成剩余映射。已有同源 alias 是有效起点；未来新增 alias 也需要从现有可达区域沿尚有容量的路径插入，无法穿过满载且没有该值 alias 的内部 PE。

非空域仅代表未发现上述矛盾。第一版没有为多个未来操作或路径分配具体槽位，没有容量匹配/最大流，也没有多步前缀回退；因此通过检查不保证最终成功。BFS 的乐观估计也可能允许多个路径竞争最后一个槽，这会漏检矛盾，但不会仅因此拒绝可行前缀。

## 文件与日志

| 文件 | 作用 |
|---|---|
| [frontier_guard.h](../frontier_guard.h) | 只读检查、容量必要条件、alias-aware BFS、动态 PE 掩码和诊断结果 |
| [commit_fallback.h](../commit_fallback.h) | 在即时试放成功后检查、拒绝副本、统计检查成本 |
| [montecarlo.h](../montecarlo.h) | Env 开关及复制/状态比较 |
| [RunMapper.cpp](../RunMapper.cpp) | CLI、组合校验、解析后配置校验，两个入口传播参数 |
| [tests/frontier_guard_test.cpp](../tests/frontier_guard_test.cpp) | 新检查及真实提交事务回归 |
| [scripts/check_mcts.py](../scripts/check_mcts.py) | CLI、串/并行、LOWQ、144 PE、构建依赖检查 |
| mapperfirst.vcxproj / .filters | Visual Studio 头文件清单 |

拒绝日志记录当前提交节点、候选 PE、Direct/Routed、原因、被堵塞的未来操作、已放置父子 PE、剩余容量与完整占用。汇总记录 checks、rejected、empty_domain、total_capacity、memory_capacity、frontier_nodes、bfs_queries、cache_hits、seconds 和 max_seconds。seconds 只包含检查函数本身；mapper 墙钟耗时包含 parser、预处理、变量/候选生成、MCTS、路由、检查、验证和输出。

## 已完成的回归

隔离输出：[guard_20261006_215917_591828](../build/mcts_frontier_guard/guard_20261006_215917_591828/)。

- 11 组 C++ 回归通过，包含原有状态、候选、rollout、child-lookahead、commit-fallback、fanout=0、alias 和 autoB 检查。
- 新模块 26 组检查通过，覆盖满载起点/终点、最后一个槽、同 PE、满载中间节点、同源/异源 alias、有向正反向路由、绕路、总/存储容量、全部旧前沿、扇出缓存、跨 64 位掩码、操作编号重排、Unsupported、失败副本回滚，以及不进入 rollout/扩展。
- 其中穷举 1152 个小图状态，与独立的简单路径枚举比较单依赖可达域。
- 21 项 CLI 检查通过；31 次 MinGW 和 10 次 MSVC mapping 检查通过，覆盖串/并行、普通/cluster 旧模式、HIGHQ/LOWQ、144 PE 与组合开关。普通 map 经原生及外部独立验证。
- Makefile 自动头文件依赖检查通过，Visual Studio Release 构建通过。首次 MSVC 构建因沙箱拒绝 FileTracker 初始化失败；关闭文件追踪后全量 Rebuild 成功，原失败日志保留，没有跳过编译或映射检查。
- Cygwin bash 启动带 guard 的正式八互联构建成功，生成的 atax map 同样通过原生与独立验证，见 [cygwin_smoke/result.json](../build/mcts_frontier_guard/guard_20261006_215917_591828/cygwin_smoke/result.json)。

详细依据：[checks/manifest.json](../build/mcts_frontier_guard/guard_20261006_215917_591828/checks/manifest.json)。

## 已知布局重放

16 个旧失败前缀全部检出，其中 15 个在原失败节点之前检出。6 个成功布局（4 个 NW、1 个 MCTS KMP、1 个 SAT 零 routing KMP）的全部 1880 个前缀检查均通过，没有误拒绝。重放核对实际 placement、forwarding、占用与 alias 账本，完整布局通过原生验证。详见 [probe/manifest.json](../build/mcts_frontier_guard/guard_20261006_215917_591828/probe/manifest.json)。

## 四互联、1200 sim 的配对实验

6×6、16 指令/PE、12 LS PE、上下左右四互联＋本地＋环绕，普通 II=1、串行 1200 sim、max=0、highq-only＋smooth、child-lookahead＋commit-fallback＋完整 autoB，关闭 rollout-routing。每次超时 1000s，四进程一批。KMP/NW 各 10 对，每对生成新的随机 MCTS/rollout 种子，OFF/ON 复用这一对种子，两组仅相差 guard 开关。实际种子保留在每次结果中。

| Benchmark | OFF 成功 | ON 成功 | OFF 全部耗时均值 s | ON 全部耗时均值 s | ON 成功新增 routing 均值 [最小, 最大] |
|---|---:|---:|---:|---:|---:|
| KMP | 3/10 | 3/10 | 32.086 | 31.731 | 236.7 [229, 251] |
| NW | 0/10 | 2/10 | 41.638 | 41.354 | 210.0 [206, 214] |

KMP 的 3 对成功完全重合，成功 forwarding 数也相同。NW 第 6、8 对为 OFF 失败、ON 成功；没有出现 OFF 成功、ON 失败。所有成功 map 都通过原生与独立验证。没有超时或运行错误。

耗时包含 parser、预处理和候选生成等完整流程，且包含失败运行；均值降低可能来自更早拒绝失败前缀，不能当作成功映射的稳定加速。四进程共用 CPU，表中时间对应这种并发条件。

KMP 的检查函数平均累计耗时 0.014618s，NW 为 0.020918s，分别约占墙钟的 0.0463%、0.0509%。两者各拒绝 196 次候选：KMP 全部为空域，NW 194 次为空域、2 次为总容量不足。此计时不包含 Env 克隆、拒绝日志和重新建树。完整最小/最大值、成功/失败时间、全部 routing 和逐次种子见 [完整实验报告](../build/mcts_frontier_guard/guard_20261006_215917_591828/experiment/REPORT.md)。原始 [results.json](../build/mcts_frontier_guard/guard_20261006_215917_591828/experiment/results.json)、map、日志、实验源码和二进制均保留。

## 为什么仍不能稳定映射

该检查能防止接受明显会堵死未来操作的候选，但不能更改此前已经提交的布局，也没有处理所有未来路径之间的容量竞争。

例如本次 KMP 第 1 次 ON 在 current=202 停止，原前缀仍有 278 个空槽、32 个有空槽的 PE。32 个 Routed 候选均通过即时试放，却都让未来候选域变空：30 个堵塞 op260，2 个堵塞 op203。NW 第 4 次 ON 在 current=272 停止，仍有 167 个空槽；32 次 Direct/Routed 试放均因未来 op288 的空域被拒绝。这里不是没有空槽，也不是当前指令没有即时路由，而是当前固定前缀下每种试放都会堵塞另一项必要依赖。详见各次 result.json 和拒绝日志。

因此此次对 NW 有初步帮助，KMP 成功率没有改善，不能宣称稳定求解。解决这些失败还需要更早发现多操作/路径竞争，或实现方案第 2 项的前缀回退。保持新开关默认关闭，保留第一版供后续对照。

## 正式构建与范围

正式 `x64/Release/mapRelease.exe` 使用已经验证的完整八互联源码构建更新；不安装实验目录中的四互联、随机种子或额外诊断插桩版本。默认参数和生产随机数方式保留；Env.cpp、montecarlo.cpp、multithreading.cpp 的文件哈希没有改变。

用户随后确认 V7 工程也属于正式程序，已经同步并完成目标工程 MSVC Release 构建、目标 guard 的 26 组回归、安装后 21 项 CLI 与 10 项 mapping 检查。四个统一程序入口已更新，覆盖前备份保留，其余 5013 个原文件的哈希不变。工具链根目录的 `MAPPER_MCTS_CHANGES.md` 已追加说明。同步清单、目标工程构建、安装后验证及备份见 [v7_migration/manifest.json](../build/mcts_frontier_guard/guard_20261006_215917_591828/v7_migration/manifest.json)。
