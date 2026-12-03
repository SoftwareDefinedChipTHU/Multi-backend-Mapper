# MCTS 剩余连接容量估计：--remainestimate

2026-10-09：router 模式分别估计 PE 计算槽和源-tag 表项需求，支持同源树复用、表项门口与最少新增 hop 数下界。仍自动启用 frontier-guard/commit-fallback，并使用原有有界 slack reward。见 [ROUTER_SUPPORT.md](ROUTER_SUPPORT.md)。下文描述原 mesh 模式。

2026-10-07。用于普通 mapping、II=1、单位指令权重，支持串行、并行和超过 64 PE。默认关闭；添加 `--remainestimate` 自动启用 `--frontier-guard` 与 `--commit-fallback`，不自动启用 autoB、rollout-routing 或 backtrack。原来的 smooth 路由代价、默认阵列和随机种子策略保持原值。

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --II 1 --cgra_len 144 --upper 8 --sim_num 1600 --max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --autoB --remainestimate --backtrack 0
```

## 容量不足如何证明

满载 PE 上的操作还需要连接未来操作时，新增计算或 forwarding 必须占用周围某些尚有空槽的 PE。把这些必经邻居集合记作 G，容量 `C(G)=Σ(upper−实际占用)`。

- 已放置源 s、未放置消费者 t：至少需要在源的空闲出邻居中放 `F(s)` 或 `C(t)`。`F` 表示转发该源值，`C` 表示计算该操作。
- 未放置源 s、已放置消费者 t：至少需要在消费者的空闲入邻居中放 `F(s)` 或 `C(s)`。
- 已有其他 PE 上的源 alias 时，乐观地允许借用它，跳过相应出端需求。只在同一 PE 重复出现的 alias 不算绕行出口。

需求不是直接按边数计数：同一个源的 fanout 可共享 forwarding，同一个计算操作也可同时满足多个输入/输出。程序把每条需求写成二选一指令集合，贪心选取两两不相交的集合，得到所需新增指令数的**下界** `D_lb(G)`。不同满载端点如果必须经过同一个门口，也一起计入；门口包含的更小必经集合也合并计入。

`S(G)=C(G)−D_lb(G)` 是保守余量。只有 `S(G)<0` 才以 `bottleneck-capacity` 拒绝真实提交副本；零余量仍然允许。理由是这些不相交需求必需使用不同指令槽，而所有必经槽的总数已不足。检查支持有向拓扑，分别使用入邻居和出邻居，不调用 BFS 或 Dijkstra。

这是必要条件检查：只覆盖满载端点邻域及其入/出联合门口，需求下界也不是最紧下界；检查通过不保证未来能路由，未满载端点或更远区域的瓶颈仍可能漏检。当前实现不做完整全局最小割或未来路径联合匹配。

## 搜索如何使用余量

在一次未完成 rollout 结束后计算一次风险，不在每个 rollout 步骤运行检查：

```text
risk(G) = 1 / (1 + max(0, S(G)))
risk = max_G risk(G)              # 没有需求时为 0
reward_new = reward_old − 1.0 * risk
```

例如余量 0、1、3 对应惩罚 1、0.5、0.25。这个有界惩罚用于同等进度下偏好有余量的局部布局；已找到完整合法解时沿用原成功返回。真实提交阶段的硬拒绝与 rollout 的软评分分开处理。没有增加 rollout 回退，也没有额外 Dijkstra 调用。

打开 autoB 时，将 reward 的保守下界再减 1，宽度 B 增加 1，上界不变；LOWQ 和 HIGHQ 都覆盖。未打开 autoB 时沿用手动探索系数。`--remainestimate` 关闭时不执行估计，原 reward 与 B 不变。

## NW 失败前缀回放

对先前 12×12×8、八互联、1600 sim 的 NW 失败记录逐步重放，复现全部 170 次真实提交和 19 个 forwarding。旧 guard 允许最终前缀；新增联合容量检查在提交**节点 162（从 0 计数，即第 163 次提交）**后已发现必经门口 `{119,143}` 容量只有 **2**，至少需要 **5** 个新增指令，余量 **−3**。最终前缀 `{119}` 为容量 1、需求下界 5、余量 −4。

此前只分析过 `162→170` 与 `177→98` 两条需求；完整扫描还找到 `111→181`、`112→182`、`113→183`。所以某个替代落子即便能通过旧 guard、能直接放下接下来一个节点，也不代表剩余布局可完成：新检查对该替代前缀仍发现另外 4 个需求争用 1 个槽。

回放证据：[replay_final.log](../build/mcts_remainestimate/remain_20261007_140030_047618/replay_final.log)。这证明新检查能提前识别该已知死局，不等于证明 MCTS 会选到最终成功布局。

## 完整随机运行

12×12、8 指令/PE、八互联＋本地＋环绕、24 LS PE、II=1、串行 1600 sim、max=0、HIGHQ-only＋smooth＋child-lookahead＋完整 autoB＋remainestimate，快速 rollout、backtrack=0。NW/KMP 各运行一次，两个 mapper 进程同时运行，每个总超时 1000s；使用正式 random_device，无固定种子。墙钟包括启动、parser、预处理、候选生成、搜索、routing、原生验证和输出，不包括事后的 Python 审计。

| Benchmark | 结果 | 总墙钟/s | 处理后操作 | 预处理长边 route | 路径 forwarding | 总新增 routing | 最大 PE 占用 | B | 本轮容量拒绝数 |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| NW | PASS | 124.283230 | 326 | 5 | 372 | 377 | 8 | 2092 | 0 |
| KMP | PASS | 109.586857 | 285 | 0 | 317 | 317 | 8 | 558 | 0 |

两个 map 均通过原生完整 validator 和独立 alias-aware 依赖、路由、容量审计。NW 原图 321 节点，预处理加入 5 个长边 route；KMP 原图 285 节点。`--max 0` 关闭 fanout 拆分，不关闭长边预处理与正常路径 routing。本轮未运行 temporal simulator。

这两次是新随机样本，未与旧版共享种子，也没有重复统计；且本轮新容量硬拒绝次数均为 0。因此不能据此宣称成功率提高或加速，不能把 NW 成功单独归因于新评分。新增检查的明确收益是已知容量死局可以提前识别；当前默认仍关闭。

- [完整配置和程序哈希](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/manifest.json)、[结果及审计](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/results.json)。
- NW：[map](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/runs/nwno/nwno.ll.dot.map)、[日志](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/runs/nwno/mapper.log)。
- KMP：[map](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/runs/kmp/kmp.ll.dot.map)、[日志](../build/mcts_remainestimate/remain_20261007_140030_047618/experiment/runs/kmp/mapper.log)。

## 正确性与关闭行为检查

- 统一检查：13 组 C++ 回归、42 项 CLI、50 次 MinGW 和 22 次 MSVC 原生 mapping，含串行/并行、144 PE、HIGHQ/LOWQ、cluster 的旧模式、autoB、guard、backtrack/stride 组合，全部通过。
- 独立小图完成性枚举 2,880 个状态，972 个有解、1,680 个被新检查判定不足，**没有拒绝任何枚举出的有解状态**。覆盖 fanout/多输入/输入输出计算共享、已有 alias、有向拓扑、144 PE 和无副作用。
- 实际提交事务专测：第一个 PE 的 Direct 与 Routed 都被容量证据拒绝，随后第二个 PE Direct 成功；失败试放的 placement、routing 和 alias 均丢弃。
- 六个已有成功布局共 1,880 个前缀回放，通过原生路由重放、容量检查与新 guard，无误拒绝。
- 关闭开关：三个串行诊断副本用相同 RNG 初态比较，落子/拒绝记录、退出码和 map 字节一致；没有修改正式串行 RNG。两个并行对照采用相同 seed、in-flight=1（并行入口实际一个 worker），去除计时字段后记录及 map 字节一致。真正双 worker 的原生 mapping 另外由统一回归覆盖。
- Makefile 直接修改新头文件时间戳后的 dry-run 确认两个搜索实现和入口都重新编译；时间戳已恢复。当前正式入口已更新，实际 Cygwin bash 下的新开关 mapping 和独立审计通过。

证据目录：[checks](../build/mcts_remainestimate/remain_20261007_140030_047618/checks/manifest.json)、[事务测试](../build/mcts_remainestimate/remain_20261007_140030_047618/transaction_test.log)、[成功前缀](../build/mcts_remainestimate/remain_20261007_140030_047618/positive_replays/results.json)、[串行关闭对照](../build/mcts_remainestimate/remain_20261007_140030_047618/off_equivalence/serial_results.json)、[并行关闭/Cygwin/依赖](../build/mcts_remainestimate/remain_20261007_140030_047618/finish_checks/manifest.json)。首次并行比较错误地包含 guard 耗时字段，原始记录另存 `finish_checks_initial_timing_comparison`，最终比较排除计时，状态与 map 不作过滤。

新增 `remain_estimate.h`、`tests/remainestimate_test.cpp`、`tests/remainestimate_replay.cpp`、`scripts/benchmark_remainestimate.py` 与本文。修改 Env 配置/克隆、串并行 rollout reward、frontier guard、提交日志计数、autoB 界、CLI、工程及统一检查。benchmark 脚本支持 `--run`、`--out`、`--inputs`、`--topology` 指向已有验证构建及输入，新输出必须不存在；原测试的脚本快照和全部 map/log 保留。
