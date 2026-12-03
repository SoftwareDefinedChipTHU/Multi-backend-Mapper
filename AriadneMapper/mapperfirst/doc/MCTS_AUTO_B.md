# MCTS --autoB：smooth 对照与正式接入

2026-10-06。按映射成功率优先，本轮选择完整 `B_conservative`，不采用 B/2。新增输入开关 `--autoB`，默认关闭；未指定时原探索系数 `2√2` 保留。

## smooth 配对对照

KMP、NW，各配置各 10 次，共 40 次；种子为 101、202、303、404、505、606、707、808、909、1010。每个种子同时运行 KMP/NW × B/B2 四个独立单线程进程，一组结束后运行下一组。两个配置使用同一 exe、相同种子和源码，只改变探索系数。

条件：6×6、16 指令/PE、最后两行 12 个存储 PE、上下左右四互联＋本地连接＋边界环绕；普通 mapping、II=1、串行 1200 sim、`--max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --commit-fallback`，rollout-routing 关闭，单项超时 1000s。本次性能对照只测试 smooth。

总墙钟包含启动、parser、预处理、B 计算、候选生成、搜索、routing、验证和输出；不含编译和退出后的外部审计。并发负载会影响时间，不能作为空载单进程耗时。

| Benchmark | 探索 scalar | 成功/10 | 全部运行墙钟均值/s | 最小/s | 最大/s | 成功 map 新增 routing 均值 | routing 最小–最大 | 已提交操作均值 |
|---|---:|---:|---:|---:|---:|---:|---|---:|
| KMP，完整 B | 1372 | 3 | 34.891 | 26.920 | 39.951 | 248.667 | 228–278 | 263.1/285 |
| KMP，B/2 | 686 | 0 | 31.780 | 25.372 | 37.384 | — | — | 236.8/285 |
| NW，完整 B | 7376 | 4 | 44.725 | 41.951 | 49.234 | 213 | 202–223 | 318.7/326 |
| NW，B/2 | 3688 | 0 | 40.713 | 22.848 | 48.090 | — | — | 300.4/326 |

完整 B 成功运行的墙钟均值：KMP 36.833s，最小/最大 35.890/37.402s；NW 46.035s，最小/最大 43.269/49.234s。新增 routing 包含 parser 长边 route 和 forwarding；失败前缀的 forwarding 单独保存在 JSON，不算有效 map 的 routing。

40 次中 7 次成功、33 次启发式失败、0 次超时，未触发 reward 越界检查。7 个成功 map 均通过原生 validator 和 alias-aware 外部审计。完整 B 的 20 次结果，其成功/失败、已提交节点和 forwarding 数均与前轮完整 B 相同。B/2 的较短耗时伴随更多失败、更少已提交操作，本轮不以此作为速度改善。

这是两张图、十个种子的试验；选择完整 B 不代表其他图或模式的普遍最优系数。前轮固定 `2√2` 对照保存在 [MCTS_CONSERVATIVE_B.md](MCTS_CONSERVATIVE_B.md)。本轮没有运行 temporal simulator。

- [40 次详细结果与完整命令](../build/mcts_auto_b/auto_b_20261006_211235_764672/half_comparison/results.json)
- [均值/中位数/标准差/最小/最大及选择依据](../build/mcts_auto_b/auto_b_20261006_211235_764672/half_comparison/selection.json)
- [逐次输入、日志和成功 map](../build/mcts_auto_b/auto_b_20261006_211235_764672/half_comparison/runs/)
- [实验源码副本](../build/mcts_auto_b/auto_b_20261006_211235_764672/half_comparison/source/)

## 正式开关

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --II 1 --highq-only --route-cost-mode smooth --child-lookahead --commit-fallback --autoB
```

删去 `--autoB` 即恢复原探索系数；并行入口使用同一含义。此开关无数值参数，`--autoB=0` 和重复选项会报错。支持普通 mapping、II=1、单位操作权重、串行/并行，PE 数无额外 64 限制；cluster 或 II>1 在 CLI 阶段拒绝。

autoB 与 smooth 独立：前者调整 UCT 探索项，smooth/piecewise 决定 routing 代价。非 smooth 也会启用 autoB，本次不做 piecewise 性能比较。HIGHQ 使用带质量惩罚的范围；LOWQ 仅有 progress，范围 `[0,M]`，B=M。不加 `--highq-only` 时，每个质量阶段对新 Env 分别计算 B。

M 是 parser 后操作数；P 是 PE 数；C 是每 PE 容量；G 是 `inner=1` 的不同 `(level,depth)` 质量组数。保守范围为：

```text
H = min(G,P)
V_bound = min(G*C*C/4, C*C*(P-1)/P)
lower = -ceil(GAMA*(H*C)^2 + THETA*V_bound + LAMBDA*C*C)  # HIGHQ
lower = 0                                              # LOWQ
upper = M
B = upper - lower
UCT score = Q + B * sqrt(2*ln(parent_visits)/child_visits)
```

推导和容量前提见 [MCTS_REWARD_AUDIT.md](MCTS_REWARD_AUDIT.md)。B/2 实验只将探索 scalar 除 2，不缩小保守范围。正式程序按整个解析后的图计算一次并缓存，在选根、落子和 Env 克隆后保留，不随叶子深度变化。串行使用该翻译单元实际 GAMA/THETA/LAMBDA；并行使用其原有 reward 权重。日志输出 engine、HIGHQ、节点/分组数、上下界、B、scale=1 和 scalar。

探索系数属于每棵搜索树，不写入全局 SCALAR，不影响同进程中关闭 autoB 的其他搜索。原 reward、`visits=1,reward=0` 先验、smooth、贪心路由、真实落子排行及 virtual loss 均保留。不增加 Dijkstra 调用，也不强制给候选分配最低模拟次数。

## 文件与验证

- 新增 [auto_b.h](../auto_b.h)：范围、正式探索系数和日志。
- 新增 [tests/auto_b_test.cpp](../tests/auto_b_test.cpp)：KMP/NW 范围、LOWQ、无质量组、144 PE、克隆/比较、树间隔离、实际 UCT 选择和非法输入。
- 修改 `montecarlo.h`、`RunMapper.cpp`、`montecarlo.cpp`、`parallel_mcts_v2.h`、`multithreading.cpp`：CLI、配置传播和两种引擎接入。
- 更新 VS 工程及 filters、`scripts/check_mcts.py`，核对 Makefile 对新头文件的依赖。
- 独立实验保留 `fixed/conservative/half`；脚本使用归档的四互联源码，避免将生产接入混入历史对照。

MinGW：10 组 C++ 回归、16 项 CLI 检查、25 项实际 mapping、头文件依赖均 PASS。MSVC：x64 Release Rebuild、autoB C++ 回归、8 项实际 mapping 均 PASS。mapping 检查覆盖串行/并行、HIGHQ/LOWQ、144 PE、max=0、全部开关及默认/cluster；普通 mapping 同时通过原生 validator 和外部审计。

安装及 V7 核对最终状态见 [迁移清单](../build/mcts_auto_b/auto_b_20261006_211235_764672/manifest.json)；[MinGW 检查](../build/mcts_auto_b/auto_b_20261006_211235_764672/checks/manifest.json)；[MSVC mapping](../build/mcts_auto_b/auto_b_20261006_211235_764672/msvc_smoke/manifest.json)。mapping 冒烟使用 atax、30 sim，只验证行为和输出合法性，困难图的效果依据本页配对对照。
