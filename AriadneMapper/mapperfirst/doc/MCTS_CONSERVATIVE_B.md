# 自动 B_conservative 的 MCTS 对照实验

2026-10-06。新增独立实验程序，自动计算 reward 的保守区间宽度并替换串行 MCTS 的探索系数。固定系数与自动 B 使用同一个 exe，通过 `--exploration-b fixed|conservative` 切换。

以下记录对应独立实验完成时的版本：当时生产 mapper 的源码、默认 exe、smooth、质量权重和 V7 工程保持原样。本实验保留原有 `visits=1,reward=0` 先验和叶子起点 reward，只对探索系数做对照，不把其他 reward 修正混入结果。后续 B/2 对照与正式 `--autoB` 接入见 [MCTS_AUTO_B.md](MCTS_AUTO_B.md)。

## 程序与使用方法

- [MCTSConservativeB.cpp](../MCTSConservativeB.cpp)：独立入口、参数解析、选取探索系数、检查 reward 范围、记录每次决策的模拟分配。
- [MCTSConservativeB.h](../MCTSConservativeB.h)：按当前图的操作数、质量分组和 PE 容量计算保守界。
- [try_mcts_conservative_b.py](../scripts/try_mcts_conservative_b.py)：在独立目录构建源码副本、固定两个串行 RNG、编译并执行完整 mapping 对照。构建时复用已经验证过的四互联核心对象；生成副本中的少量接入代码，原工程文件不变。请使用此脚本构建实验程序。

Windows PowerShell 下复现十个配对种子：

```powershell
& 'C:\Users\Admin\AppData\Local\Programs\Python\Python38\python.exe' `
  scripts/try_mcts_conservative_b.py `
  --seeds 101 202 303 404 505 606 707 808 909 1010 --sim-num 1200 --jobs 4 --timeout 1000
```

脚本把 exe、修改过的源码副本、输入副本、命令、完整日志、map 和 JSON 保存到 `build/mcts_reward_checks/conservative_b_<时间>/`；最近一次目录写入 `build/mcts_reward_checks/conservative_b_current.txt`。`--reuse-build <已完成的实验目录>` 可复用源码完全一致的 exe。

直接运行生成的 exe 时，使用原 mapper 参数，再加：

```text
--exploration-b conservative --seed 101
```

使用 `--exploration-b fixed` 切回固定 `2√2`。本实验入口限定普通 mapping、II=1、单线程；输入需要 `--infile`。默认探索模式为 conservative，默认种子为 101。

## 本轮条件与 B

KMP、NW；6×6、16 指令/PE、最后两行 12 个存储 PE、上下左右四互联＋本地连接＋边界环绕。串行 1200 sim、`--max 0 --rangesNum 1 --cluster 0 --highq-only --route-cost-mode smooth --child-lookahead --commit-fallback`，rollout-routing 关闭。

`--max 0` 关闭 fanout 拆分，保留 parser 中的长边处理和 mapping 时的 routing。KMP parser 后 285 个操作；NW parser 后 326 个操作，其中原操作 321、长边 route 5。

按 [reward 审计中的推导](MCTS_REWARD_AUDIT.md)，M 是 parser 后操作数，P 是 PE 数，C 是每 PE 容量，G 是质量分组数：

```text
H = min(G,P)
V_bound = min(G*C*C/4, C*C*(P-1)/P)
penalty_bound = GAMA*(H*C)^2 + THETA*V_bound + LAMBDA*C*C
reward_lower = -ceil(penalty_bound)
reward_upper = M
B = reward_upper - reward_lower

score = reward_sum / visits + selected_scalar * sqrt(2*ln(parent_visits)/visits)
selected_scalar = B              # conservative
selected_scalar = 2*sqrt(2)      # fixed
```

下界向外取整，计算一次覆盖整张图的区间，不使用日志 min/max，也不在每次落子后变更 B。整数取整给本轮小阵列中的浮点回传留余量；计算仍依赖合法占用与单位权重的前提。

| Benchmark | M | G | 理想实数公式的 B | 实际使用 B | 固定 scalar |
|---|---:|---:|---:|---:|---:|
| KMP | 285 | 2 | 1371.1160 | 1372 | 2.828427 |
| NW | 326 | 6 | 7375.6975 | 7376 | 2.828427 |

## 测试与结果

先运行 101、202、303 三个种子，每种配置各三次。初步 KMP 两种均 1/3 成功；NW 固定 0/3、自动 B 2/3，因此继续扩展到每种配置十次，后七个种子复用同一个 exe。两批结果都保存，最终统计使用十个互不重复的种子，不重复计入初步测试。

每个种子同时运行 KMP/NW×fixed/conservative 四个独立单线程进程，一组结束后启动下一组。每个进程上限 1000 秒。总墙钟包含启动、parser、预处理、B 计算、候选/变量生成、搜索、routing、验证和输出，不包含编译及进程退出后的 Python 审计。并发负载会影响墙钟，因此时间用于本轮配置对照，不能当成机器无负载时的单任务速度。

命令行检查通过：help、非法模式、并行线程、cluster、II、负数种子与越界种子共七项。每次运行核对实际四互联矩阵、B 与 scalar；每个被回传的 reward 检查区间。成功 map 必须原生 validator 和 alias-aware 独立审计均通过。

完成时间为 2026-10-06 20:56:01（北京时间）。共 40 次完整 mapping：11 次成功、29 次启发式失败、0 次超时；记录了 13,894,972 次有回传的模拟，未触发 reward 越界检查。11 个成功 map 全部通过两项验证，输入、日志、map、源码副本和 exe 均保留。MinGW 编译器为 `E:/WinLib/mingw64/bin/g++.exe`；两批 exe 的 SHA-256 完全一致，生产文件和 V7 的保护文件 SHA-256 检查通过。

成功 map 的新增 routing 把长边 route 和 forwarding 相加；失败前缀的 forwarding 单独标明，不能作为有效 mapping 的 routing 结果。

### 十次配置的汇总

括号内是最小值、最大值；routing 仅统计成功 map，不混入失败前缀。

| Benchmark | 模式 | 成功次数 | 全部尝试平均总墙钟/s（min,max） | 成功 map 平均新增 routing（min,max） |
|---|---|---:|---:|---:|
| KMP | 固定 2√2 | 2/10 | 35.766（30.845,39.853） | 202.000（202,202） |
| KMP | 自动 B=1372 | 3/10 | 33.059（26.509,36.460） | 248.667（228,278） |
| NW | 固定 2√2 | 2/10 | 45.139（37.396,51.866） | 200.500（196,205） |
| NW | 自动 B=7376 | 4/10 | 43.104（39.337,45.257） | 213.000（202,223） |

| Benchmark | 模式 | 仅成功尝试的平均总墙钟/s（min,max） | 所有尝试的平均已提交操作数 |
|---|---|---:|---:|
| KMP | 固定 2√2 | 36.896（33.938,39.853） | 268.5 / 285 |
| KMP | 自动 B | 35.695（34.319,36.398） | 263.1 / 285 |
| NW | 固定 2√2 | 48.126（46.704,49.548） | 307.7 / 326 |
| NW | 自动 B | 43.776（41.692,45.257） | 318.7 / 326 |

### 配对结果与解释

本轮观察到 KMP 成功比例从 20% 到 30%，NW 从 20% 到 40%，但十个种子不足以证明稳定的总体提升。两种模式成功的种子不重合：KMP 有 2 个种子仅固定模式成功、3 个仅自动 B 成功；NW 分别是 2 个、4 个。自动 B 没有包含固定模式的所有成功 case。

自动 B 的成功 map 平均 routing 更多，说明本轮改善主要表现为找到更多合法布局，没有表现为更少 routing。由于两种模式没有同种子都成功的配对样本，成功耗时和 routing 均值也不能当作同一布局的精确优化幅度。

全部尝试的平均总耗时下降，部分来自失败结束点的变化：例如 KMP 自动 B 在种子 505 / 1010 下仅提交 222 / 216 个操作就失败。因此不能只据平均耗时宣称搜索速度提高。每次尝试的原始耗时和成功/失败状态均列在下面。

首节点模拟分配提供了直接机制证据：

| Benchmark | 模式 | 最大分支平均预算占比 | 仅获一次真实模拟的分支数（十棵树合计） |
|---|---|---:|---:|
| KMP | 固定 2√2 | 48.70% | 82 |
| KMP | 自动 B | 8.37% | 0 |
| NW | 固定 2√2 | 31.97% | 27 |
| NW | 自动 B | 8.33% | 0 |

初始有 12 个存储 PE 候选，自动 B 几乎让每个候选分到 1200/12≈100 次模拟；未加入最低模拟配额。这些保守 B 比固定系数大约 485 / 2608 倍，探索项在本轮预算下很强，接近均匀分配。此结果支持进一步研究探索尺度，但不能说明如此宽的界就是最优设置，也未解决审计中其他 reward/计数问题。本实验作为独立版本保留，没有替换正式 mapper。

### 每个种子的完整结果

FAIL 后括号中的数是失败前缀的 forwarding；PASS 的 routing 数是全部新增 route（NW 含 5 个预处理长边节点）。FAIL 指这次启发式搜索失败，不是 UNSAT。

| Benchmark | 种子 | 固定结果 | 固定总墙钟/s | 固定 routing | 自动 B 结果 | 自动 B 总墙钟/s | 自动 B routing |
|---|---:|---|---:|---:|---|---:|---:|
| KMP | 101 | PASS | 39.853 | 202 | FAIL | 36.460 | 237（前缀） |
| KMP | 202 | FAIL | 33.150 | 225（前缀） | FAIL | 33.731 | 187（前缀） |
| KMP | 303 | FAIL | 30.845 | 202（前缀） | PASS | 34.319 | 228 |
| KMP | 404 | FAIL | 37.375 | 223（前缀） | FAIL | 33.466 | 176（前缀） |
| KMP | 505 | FAIL | 37.247 | 248（前缀） | FAIL | 29.042 | 96（前缀） |
| KMP | 606 | FAIL | 35.951 | 176（前缀） | PASS | 36.367 | 240 |
| KMP | 707 | FAIL | 35.362 | 186（前缀） | FAIL | 35.505 | 194（前缀） |
| KMP | 808 | FAIL | 36.364 | 173（前缀） | PASS | 36.398 | 278 |
| KMP | 909 | FAIL | 37.572 | 147（前缀） | FAIL | 28.796 | 185（前缀） |
| KMP | 1010 | PASS | 33.938 | 202 | FAIL | 26.509 | 160（前缀） |
| NW | 101 | FAIL | 39.697 | 163（前缀） | FAIL | 43.980 | 217（前缀） |
| NW | 202 | FAIL | 42.513 | 219（前缀） | PASS | 43.703 | 216 |
| NW | 303 | FAIL | 44.288 | 219（前缀） | PASS | 41.692 | 202 |
| NW | 404 | FAIL | 47.340 | 216（前缀） | FAIL | 39.337 | 180（前缀） |
| NW | 505 | PASS | 49.548 | 196 | FAIL | 44.594 | 221（前缀） |
| NW | 606 | FAIL | 43.653 | 230（前缀） | PASS | 45.257 | 223 |
| NW | 707 | FAIL | 37.396 | 154（前缀） | FAIL | 43.793 | 201（前缀） |
| NW | 808 | FAIL | 51.866 | 183（前缀） | PASS | 44.454 | 211 |
| NW | 909 | FAIL | 48.386 | 207（前缀） | FAIL | 41.888 | 236（前缀） |
| NW | 1010 | PASS | 46.704 | 205 | FAIL | 42.345 | 196（前缀） |

### 成功 map 的文件

| Benchmark | 种子 | 模式 | map |
|---|---:|---|---|
| KMP | 101 | fixed | [map](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/runs/kmp_seed101_fixed/kmp.ll.dot.map) |
| KMP | 1010 | fixed | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/kmp_seed1010_fixed/kmp.ll.dot.map) |
| KMP | 303 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/runs/kmp_seed303_conservative/kmp.ll.dot.map) |
| KMP | 606 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/kmp_seed606_conservative/kmp.ll.dot.map) |
| KMP | 808 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/kmp_seed808_conservative/kmp.ll.dot.map) |
| NW | 505 | fixed | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/nwno_seed505_fixed/nwno.ll.dot.map) |
| NW | 1010 | fixed | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/nwno_seed1010_fixed/nwno.ll.dot.map) |
| NW | 202 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/runs/nwno_seed202_conservative/nwno.ll.dot.map) |
| NW | 303 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/runs/nwno_seed303_conservative/nwno.ll.dot.map) |
| NW | 606 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/nwno_seed606_conservative/nwno.ll.dot.map) |
| NW | 808 | conservative | [map](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/runs/nwno_seed808_conservative/nwno.ll.dot.map) |

## 原始记录

- 第一批三种子：[manifest](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/manifest.json)、[逐次结果](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/results.json)、[初步统计](../build/mcts_reward_checks/conservative_b_20261006_204646_661444/summary.json)。
- 扩展七种子：[manifest](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/manifest.json)、[逐次结果](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/results.json)、[该批统计](../build/mcts_reward_checks/conservative_b_20261006_205027_908570/summary.json)。
- 十种子合并：[manifest](../build/mcts_reward_checks/conservative_b_comparison_20261006_01/manifest.json)、[40 次原始结果](../build/mcts_reward_checks/conservative_b_comparison_20261006_01/results.json)、[完整统计（含 min/max/中位数/标准差）](../build/mcts_reward_checks/conservative_b_comparison_20261006_01/summary.json)、[合并与检查脚本](../build/mcts_reward_checks/conservative_b_comparison_20261006_01/collect.py)。
- 两批目录的 `runs/<benchmark>_seed<种子>_<模式>/` 保存对应 DOT、完整 mapper 日志、结果 JSON；成功 map 及输出文件一并保留。
