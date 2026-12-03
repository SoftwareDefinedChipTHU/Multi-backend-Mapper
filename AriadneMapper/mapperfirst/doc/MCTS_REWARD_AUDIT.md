# MCTS reward 与探索项检查

检查日期：2026-10-06。检查当前工程和 V7 对应源码；仅生成独立诊断程序，没有修改 mapper 算法、默认 exe、smooth、GAMA/THETA/LAMBDA，也没有同步新的算法到 V7。

## 结论

探索项存在且正常参与打分，但当前未归一化的复合 reward 在不同 benchmark、不同搜索阶段变化很大，固定 `SCALAR=2√2` 不具有统一的相对探索强度。访问统计中的零分先验也对分配有可复现影响，不能将其与尺度问题混为一谈。

通用的上置信界公式可以显式包含回报范围或经验方差，随回报单位改变而同步缩放；但没有在不知道回报范围、噪声和评价目标时自动给出最优探索强度的无参数公式。

## 实际检查范围

采用修复后的同一批四邻接核心对象文件，只重新编译诊断副本中的 `Env.cpp`、`montecarlo.cpp` 和独立 probe。其余核心对象复用。生产源文件和 V7 的关键文件 SHA-256 保持不变。

配置：普通 mapping、6×6、16 指令/PE、12 个 LS PE、四邻接＋本地＋边界环绕、II=1、`--max 0`、highq-only、smooth、child-lookahead、commit-fallback，关闭 rollout-routing。

按之前运行的真实提交顺序重放三个根状态：KMP 已提交 0 / 130 / 240 个操作，NW 已提交 0 / 153 / 287 个操作。这些不是新的完整 mapping 运行；中后段使用既有失败运行的布局前缀。

每个状态使用种子 101、202、303，分别运行原统计口径与真实样本口径，每个决策预算 1200。共 **36 个决策、43,200 次模拟**；另外重复一个 1200 次案例核对确定性，CSV 字节完全一致。诊断副本同时固定串行树选择 RNG 和 Env rollout RNG；同种子配对实验的后续搜索路径会因统计策略改变而不同。

实验于 20:32:51—20:33:43（北京时间）完成，约 52.12 秒，包含编译、重放、采样和记录开销。每个案例的墙钟记录在结果 JSON 内，不应作为正式 mapper 性能比较。

本轮仅在串行根决策上采样；并行实现做了源码核对，没有运行对应的并行统计实验。所有决策均完成 1200 次模拟，未直接发现完整 mapping；这不等于重新运行完整 mapper 后的成功率，不能宣称修正计数已经改善 mapping 成功率。

## reward 的实际分布

下表为原统计策略下，三个种子共 3600 个原始 rollout reward 的合并描述统计。标准差用于描述这批样本，不视为独立同分布的置信区间。

| Benchmark | 已提交操作数 | reward 最小值 | reward 最大值 | 样本标准差 |
|---|---:|---:|---:|---:|
| KMP | 0 | 11.175 | 57.595 | 7.735 |
| KMP | 130 | -15.154 | 21.329 | 5.969 |
| KMP | 240 | -26.987 | -26.319 | 0.164 |
| NW | 0 | -84.392 | 39.087 | 9.546 |
| NW | 153 | -16.459 | -10.791 | 0.738 |
| NW | 287 | -33.130 | -30.800 | 0.427 |

例如 KMP 标准差从 7.735 变为 0.164，相差约 47 倍，而探索系数始终是 2.828。故同一系数可能在早期相对较弱、后期相对较强；这些统计还不足以确定最优系数。不能将 reward 的绝对均值与探索项直接比较，应看候选之间的均值差和估计不确定性。

reward 按当前实现拆成：

```text
progress
- GAMA * (quality_before_sum - quality_after_sum)^2
- THETA * quality_variance_sum
- LAMBDA * load_distribution_sum / PE_count
```

组件重建逐样本核对通过。KMP 首节点样本中 GAMA、THETA 两项为 0；NW 首节点 GAMA 项的观察最大值约 138.59，因此早期的 reward 尺度差异与具体图的质量统计有关。不能只除以总节点数就假定总 reward 落在 [0,1]。

两个后段状态中，快速 rollout 的 progress 均为 0，评分只剩质量与负载差异。这是当前策略的实际观测；本检查没有将快速 rollout 改成每步 routing。

## 访问初始化的影响

串行 `Node` 和并行 `ParallelTreeNode` 都从 `visits=1、reward=0` 开始。随后用 `reward/visits` 计算 Q，数学上相当于一个权重为 1 的零分先验。

若只有一个真实 reward 样本 r，当前 Q=r/2。若有 m 个真实样本且真实均值为 μ，当前 Q=mμ/(m+1)。正 reward 会被向下拉，负 reward 会被向 0 抬高，并且访问越少影响越大。它不是与访问次数无关的共同平移。

诊断对照保留所有原计数，仅在串行选择公式中将 Q 和探索项的访问数改成 `visits-1`，同时相应调整父节点数。reward 公式、探索系数、模拟预算、PE 前瞻和路由都保持一致。此处理只适用于该串行诊断，不是已经安装的正式修复；并行未完成任务、零访问分支等还需要单独处理。

| Benchmark / 状态 | 原统计：最大分支平均预算占比 | 真实样本口径 | 原统计：仅一次样本的分支数 | 真实样本口径 |
|---|---:|---:|---:|---:|
| KMP / 0 | 41.9% | 18.5% | 24 | 0 |
| KMP / 130 | 78.9% | 77.4% | 10 | 4 |
| KMP / 240 | 4.1% | 4.8% | 0 | 0 |
| NW / 0 | 35.8% | 26.6% | 6 | 2 |
| NW / 153 | 20.9% | 21.1% | 0 | 0 |
| NW / 287 | 5.3% | 7.6% | 0 | 0 |

分支占比先对每个种子取最高占比，再对三个种子取平均；单次样本分支数为三个决策的总计。例如 KMP / 0 有 3×12=36 个候选分支。对照说明计数影响确实存在，但中后段仍有明显集中或近均匀分配，不能把计数视作唯一原因。

## 还需要区分的两个问题

1. **回传 reward 的评价起点变化。** 串行和并行都按所选树叶的 rollout 起点计算 progress，质量差也从该叶子的状态起算，再将同一 reward 原样回传给祖先。KMP 首节点诊断中，原策略 rollout 起点跨操作序号 1—12。因此不同深度的回报不是按统一根状态衡量的同一个终局目标；需要明确是否要包含树内路径的奖励。仅调整探索系数不能自动解决这个评价口径问题。
2. **并行 virtual loss 的单位。** 并行选择使用 `(reward - in_flight)/(visits + in_flight)`，每个在途任务相当于额外一个 -1 分样本。若以后缩放 reward 或做仿射归一化，必须一起核对先验和 virtual loss 的单位；不能只缩放累计 reward。串行与并行目前同样使用固定 `2√2` 的探索系数。

这两点属于源码检查发现；本轮没有分别做消融实验，更没有修改正式实现。

## 可用的通用公式

设真正的回报范围为 `[L,U]`，`B=U-L`，`n_i` 为真实样本数，`N` 为父节点真实样本总数，`Q_i` 为真实样本均值。直接保留原始 reward 单位，可以写：

```text
UCB1(i) = Q_i + B * sqrt(2 * ln(N) / n_i)
```

它等价于把回报平移缩放至 [0,1] 后使用经典 UCB1 的探索项，不需要改 GAMA/THETA/LAMBDA 的相对权重。没有访问过的候选需优先探索，不应通过虚构一个零分观测来替代。范围 B 必须是合法的回报范围，不能把有限样本的 min/max 当成已证明的边界。[UCT 原论文](https://ics.uci.edu/~dechter/courses/ics-295/fall-2019/papers/2006-csaba.pdf)、[UCB-V 论文对带范围 UCB1 的说明](https://sites.ualberta.ca/~szepesva/papers/ucbtuned-journal.pdf)。

考虑不同候选的噪声差异，标准 UCB-V 的一种形式为：

```text
ell = zeta * ln(max(N,2))
UCB-V(i) = Q_i + sqrt(2 * V_i * ell / n_i) + 3 * B * ell / n_i
```

其中 `V_i` 是真实样本的经验方差，`zeta>1` 是一种有理论分析的设置，论文给出 zeta=1.2 的例子。最后的范围项不能删：仅一个样本时经验方差为 0，若只依赖方差就可能过早停止探索。若 reward 乘以正数 a，则 Q 和 B 乘 a、V 乘 a²，整个打分也乘 a；其分支排序不依赖 reward 的计量单位。[UCB-V 原论文](https://sites.ualberta.ca/~szepesva/papers/ucbtuned-journal.pdf)。

UCB-V 的理论依赖有界回报及随机 bandit 的统计条件。这里的树不断变化、reward 起点也变化，不能直接套用其理论保证。它适合作为经过统计口径检查后的实验方案，不是保证 KMP/NW 必然 map 成功的公式。

平方惩罚使理论回报界可能非常宽，而宽界会造成过强探索。若用日志分位距、观察范围或经验标准差代替理论界，须明确这是经验校准。不存在在任意未知噪声和 reward 下既无需这些信息又总能最优分配 1200 次预算的公式。

## 建议顺序

先明确先验与真实样本数，并确认根节点 reward 的评价起点；再统计完整回报的共同范围和方差，选择范围感知 UCB 或 UCB-V 做单独对照。保持 smooth 和三个质量权重不变，用完整 mapping 的成功率、墙钟时间及成功 map 的 routing 数评价。最低模拟配额可以作为另一个实验开关，不能代替这些检查。

## 原始记录

- [检查 manifest、哈希与全部命令](../build/mcts_reward_checks/scale_audit_20261006_01/manifest.json)
- [36 个案例结果与逐分支统计](../build/mcts_reward_checks/scale_audit_20261006_01/results.json)
- [合并描述统计](../build/mcts_reward_checks/scale_audit_20261006_01/summary.json)
- [重现脚本](../build/mcts_reward_checks/scale_audit_20261006_01/run.py)
- [诊断 probe](../build/mcts_reward_checks/scale_audit_20261006_01/probe.cpp)
- 逐样本 `rewards.csv` 和完整日志位于对应目录下的 `cases/`，包含种子、根前缀长度与统计策略。

脚本目前固定复现本批输入及三阶段前缀。它不会覆盖 mapper 的源码或正式程序，也不会写入 V7 工程；重新执行会重建本检查目录内的诊断记录。

## 补充：当前的 B 与自动计算范围

当前源码没有 `B` 变量，也没有自动计算 reward 上下界。串行和并行都固定使用 `SCALAR=2√2≈2.828`。如果只将现有选择公式与上面的范围感知 UCB1 对照，这相当于采用 2.828 的范围系数，但它不是已经验证过的实际 reward 范围。

### 从既有日志自动计算观察范围

用原统计策略下每个阶段的三个种子、3600 个样本，按真正回传的 float reward 计算 `B_observed=max-min`：

| Benchmark | 已提交操作数 | 观察到的 B |
|---|---:|---:|
| KMP | 0 | 46.4200 |
| KMP | 130 | 36.4824 |
| KMP | 240 | 0.6678 |
| NW | 0 | 123.4789 |
| NW | 153 | 5.6678 |
| NW | 287 | 2.3308 |

这只能描述已经采到的 reward，不能保证后续样本不超出范围。可以在线维护，但若用于自动调整探索项，属于经验方法。

### 从图和容量自动计算保守界

下面推导限定于本轮普通 mapping、单位指令/route 权重、II=1、合法动作保持每 PE 实际占用不超过 C、非负质量权重。M 是 parser 完成后的操作数，P 是 PE 数，C 是每 PE 指令容量，要求 M≤PC。G 是 `qualityEstimateFast()` 使用的 `inner=1` 的不同 `(level,depth)` 分组数；当前插入的 route 继承任务的分组，或设置为 `inner=0`，所以不会增加 G。

令 S 为各组最大 PE 负载之和，V 为各组 PE 负载方差之和，D 为代码中的负载平方惩罚除以 P。注意实际占用是 `pe_mapping_list[pe][0]+1`，而负载惩罚的目标是 `floor(current_node/P)`，不是包含 route 的实际平均占用。

可以自动给出以下界，数学推导按实数算术：

```text
H = min(G,P)
0 <= progress <= M
0 <= S <= H*C             => abs(S_before-S_after) <= H*C
0 <= V <= V_bound
V_bound = min(G*C*C/4, C*C*(P-1)/P)
0 <= D <= C*C

reward_lower = -GAMA*(H*C)^2 - THETA*V_bound - LAMBDA*C*C
reward_upper = M
B_conservative = M - reward_lower
```

S 的界使用组负载不超过 C，且各组节点互不重叠、总节点数不超过 PC。对每组负载 x∈[0,C]，方差不超过 C²/4；另一条总方差界来自
`sum_g Var(x_g) = sum_{g,p} x_gp²/P - sum_g(sum_p x_gp)²/P²`，
`(sum_p x_gp)² >= sum_p x_gp²`，以及每个 PE 的各组占用之和不超过 C。
由于 `floor(current_node/P)` 和每 PE 实际占用都处于 [0,C]，每个负载平方差不超过 C²。这里不能把 D 当成普通方差并直接套用 C²/4。

独立诊断程序调用同一版 parser，确认 KMP / NW 的 G 分别为 2 / 6；未运行新的完整 mapping，也未修改 reward、smooth 或生产程序。

| Benchmark | M | G | 保守 reward 下界 | 保守 reward 上界 | 保守区间宽度 B |
|---|---:|---:|---:|---:|---:|
| KMP | 285 | 2 | -1086.1160 | 285 | 1371.1160 |
| NW | 326 | 6 | -7049.6975 | 326 | 7375.6975 |

这些是覆盖范围的保守界，不是精确最小/最大 reward，也不是推荐的探索系数。多个惩罚分别取最坏情况，未必能同时达到；直接使用这个 B 可能使探索项过大。若正式实现为浮点边界检查，还需留出舍入余量。本轮逐样本检查原统计策略的 21,600 条既有记录，所有 reward 和各组件均落在对应界内；有限样本核对只验证计算与日志一致，界的依据是上述容量和分组推导。

因此，**可以在 parser 后自动算出保守 B，也可以在线算观察 B；精确可达范围目前没有直接公式，需要进一步分析所有可达 placement/routing 状态。当前 mapper 本身尚未使用这两种自动计算。**

- [计算结果、编译命令和检查状态](../build/mcts_reward_checks/range_audit_20261006_01/range.json)
- [自动计算与既有日志核对脚本](../build/mcts_reward_checks/range_audit_20261006_01/run.py)
- [调用 parser 的分组检查程序](../build/mcts_reward_checks/range_audit_20261006_01/probe.cpp)

## 自动 B 的后续完整 mapping 实验

已新增独立的自动 B 程序，并与固定探索系数做 KMP/NW 完整 mapping 对照。程序、配置、十个配对种子的结果和保存位置见 [MCTS_CONSERVATIVE_B.md](MCTS_CONSERVATIVE_B.md)。本实验只在源码副本中接入自动 B，未改动生产 mapper。

## 后续正式接入（2026-10-06）

上述“尚未使用自动计算”对应当时的审计版本。后续完成 smooth 下完整 B 与 B/2 各十个种子的对照，选择完整 B，并新增默认关闭的 `--autoB`。普通 mapping、II=1，串行/并行均支持，不限 smooth；LOWQ 的 B=M。结果、公式、用法与源码见 [MCTS_AUTO_B.md](MCTS_AUTO_B.md)。既有审计和实验记录保留。
