# Monte Carlo mapping 参数默认值

2026-10-09：新增 `--router 0|1`（默认 0）、`--router-slots`（默认 16）、`--router-like 0|1|2`（默认 1）。router 的 `II=1、非 cluster` 模式支持原有搜索选项，包括 frontier-guard 和 remainestimate。参数与硬件接口见 [ROUTER_SUPPORT.md](doc/ROUTER_SUPPORT.md)。

2026-10-07 更新：新增运行时 `--GAMA`、`--THETA`、`--LAMBDA`、`--route_barrier_eta`，以及 `--longcut 0|1`。四个权重默认依次为 `√2/2`、`√2`、`√2/2`、`1.0`，longcut 默认为 `1`；不传参数时沿用原值。串行/并行、Env 克隆与 fallback 均传递同一份参数；autoB 按实际 reward 权重计算。详细用法、生效条件与回归说明见 [MCTS_PARAMETERS.md](doc/MCTS_PARAMETERS.md)。下表原行号为早期记录，最新实现以该说明和源码为准。

记录日期：2026-10-04。依据当前工作目录的 `RunMapper.cpp`、`montecarlo.cpp/.h`、`Env.cpp`、`multithreading.cpp`、`parallel_mcts_v2.h` 和 `clustering.h`。

这里的“默认”指当前源码在未传相应命令行参数、未设置相应环境变量时的行为。表中区分搜索超参数、阵列配置、可选模式参数和未生效的历史常量；输入图和已有 benchmark 日志中的参数不作为默认值。

## 1. MCTS 搜索超参数

| 参数 | 默认值 | 含义 / 生效条件 | 来源（文件:行） |
| --- | --- | --- | --- |
| `sim_num` / `simulations_number` | `300` | 每次 placement 决策的模拟预算，通过 `--sim_num` 设置；找到完整可行 mapping 可以提前结束。预算是每次决策的总 rollout 数，并行时不会给每个 worker 各分配 300 次。 | `RunMapper.cpp:306`；`montecarlo.cpp:215` |
| `SCALAR` / 并行 `scalar` | `2√2 ≈ 2.8284271247` | UCT 探索项的系数。串行和并行实现各自保存一份相同的常量。 | `montecarlo.cpp:95`；`multithreading.cpp:729` |
| 树选择中优先访问已有子节点的概率 | `0.15` | 节点已有子节点时，以该概率走 `BESTCHILD`；否则优先扩展尚未尝试的合法动作，已经完全展开时仍走 `BESTCHILD`。 | `montecarlo.cpp:287`；`multithreading.cpp:730` |
| 最终动作选择的探索系数 | `0` | 当前决策模拟结束后，以平均 reward 选择动作，不再叠加 UCT 探索奖励；同分时随机选择。 | `montecarlo.cpp:272`；`multithreading.cpp:961` |
| 节点初始 `visits` | `1` | 访问计数的初始化值，用于避免 UCT 除零；串行和并行一致。 | `montecarlo.h:875`；`multithreading.cpp:249` |
| `forget` | `1` | 入口固定开启周期性清空搜索树；没有命令行开关。 | `RunMapper.cpp:141`；`RunMapper.cpp:155` |
| `FORGETBUDGET` | `500` | 已提交 placement 动作的计数阈值；当前代码先判断再递增，因此连续提交第 501 个动作时重建整棵树。这里计数的是动作，不是 rollout。 | `clustering.h:46`；`montecarlo.cpp:398`；`multithreading.cpp:1089` |
| `rangesNum` | `1` | 每个质量等级的独立 mapping 尝试上限，通过 `--rangesNum` 设置；成功即停止。并行引擎内部的 retry / 串行 fallback 另行计数，见第 5 节。 | `RunMapper.cpp:308`；`RunMapper.cpp:73` |
| `backtrack_depth` / `--backtrack N` | `0`（关闭） | 保存最近最多 N 个真实提交前 Env 及该前缀已试 PE/模式。正数自动启用 commit-fallback；当前节点耗尽后恢复历史前缀并重新建树。仅普通 mapping、II=1、单位权重；串行/并行，无额外 PE 上限。N 是历史快照数，不是累计回退次数；见 [MCTS_BACKTRACK.md](doc/MCTS_BACKTRACK.md)。 | `RunMapper.cpp`；`montecarlo.h`；`backtrack.h` |
| `backtrack_stride` / `--stride S` | `1` | 正整数；每隔 S 次真实提交保存一个回溯点，仍最多 N 个。S>1 且 N>0 为 `stridedback`；N=0 时无效。先保存初始前缀，再按固定间隔保存；回退与重试不改变采样位置。 | `RunMapper.cpp`；`montecarlo.h`；`backtrack.h` |
| `remainestimate` / `--remainestimate` | `false`（关闭） | 自动启用 frontier-guard 和 commit-fallback；拒绝可证明的未来门口容量不足，对未完成 rollout 追加有界余量惩罚。普通、II=1、单位权重，串行/并行，无额外 PE 上限。见 [MCTS_REMAINESTIMATE.md](doc/MCTS_REMAINESTIMATE.md)。 | `RunMapper.cpp`；`remain_estimate.h` |
| 余量评分权重 `kRewardWeight` | `1.0` | 开关启用时 `reward -= 1/(1+max(0,slack))`，取全部检查门口的最大风险；无需求风险为 0。autoB 的保守下界减 1、B 增 1；关闭时原 reward/B 不变。 | `remain_estimate.h`；`auto_b.h` |
| `multiple` | `0` | 入口固定为成功后停止后续 `rangesNum` 尝试，没有命令行开关。 | `RunMapper.cpp:546`；`RunMapper.cpp:144` |

串行 UCT 公式，以及并行没有待完成 rollout 时的公式：

```text
score(child) = child.reward / child.visits
             + SCALAR * sqrt(2 * log(parent.visits) / child.visits)
```

因此如果把探索项写成 `C * sqrt(log(N) / n)`，对应的 `C` 是 `4`，而源码中的 `SCALAR` 是 `2√2`。

EXPAND 在尚未尝试的合法动作中均匀随机采样，rollout 在当前合法动作中均匀随机采样；上述 `0.15` 控制树选择流程。当前 BACKUP 将相同的 reward 累加到沿途节点，实际没有逐层折扣。

## 2. HIGHQ 奖励权重与质量模式

| 参数 | 默认值 | 含义 / 生效条件 | 来源（文件:行） |
| --- | --- | --- | --- |
| `high_quality` / 日志中的 `HIGHQ` | 初始 `false` / `0` | 默认先运行 LOWQ；出现可重试失败且 `II=1` 时，用新的 Env 再运行 HIGHQ。 | `montecarlo.h:404`；`RunMapper.cpp:226`；`RunMapper.cpp:254` |
| `highq_only` | `false` | 传 `--highq-only` 后直接运行 HIGHQ；该选项要求 `II=1`。 | `RunMapper.cpp:283`；`RunMapper.cpp:192` |
| `GAMA` / 并行 `gamma` | `√2/2 ≈ 0.7071067812` | HIGHQ reward 中质量指标变化的平方惩罚系数；它不是 BACKUP 的折扣因子。 | `montecarlo.cpp:7`；`multithreading.cpp:613` |
| `THETA` / 并行 `theta` | `√2 ≈ 1.4142135624` | HIGHQ reward 中各组 PE 负载方差之和的惩罚系数。 | `montecarlo.cpp:8`；`multithreading.cpp:614` |
| `LAMBDA` / 并行 `lambda` | `√2/2 ≈ 0.7071067812` | HIGHQ reward 中整体 PE 负载离散度的惩罚系数。 | `montecarlo.cpp:9`；`multithreading.cpp:615` |

奖励计算如下，三个权重仅在 `high_quality=true && II=1` 时参与计算：

```text
LOWQ:  reward = Δmapped
HIGHQ: reward = Δmapped
               - GAMA * (S_before - S_after)^2
               - THETA * V_after
               - LAMBDA * D_after / P
```

`Δmapped` 是 rollout 中 `current_node` 的增量；`P` 是 PE 数。`qualityEstimateFast()` 按 `inner=1` 的 `(level, inner, depth)` 分组，统计各组的 PE 指令负载，包含新增 route 指令：`S` 是各组最大 PE 负载之和，`V` 是各组 PE 负载方差之和。`D_after = Σ(load_pe - floor(current_node_after/P))²`，其中 `load_pe = pe_mapping_list[pe][current_II]+1`。完整可行 mapping 会直接返回成功，而不是继续比较 reward。

质量指标见 `verifying.cpp:105`；串行 reward 见 `montecarlo.cpp:241`，并行 reward 见 `multithreading.cpp:587`。

## 3. 阵列配置与图预处理参数

| 参数 | 默认值 | 含义 / 生效条件 | 来源（文件:行） |
| --- | --- | --- | --- |
| `cgra_len` | `36` | PE 数，即 `6×6`；通过 `--cgra_len` 设置，当前入口要求正完全平方数。 | `RunMapper.cpp:304`；`RunMapper.cpp:523` |
| `upper` | `16` | 每个 PE 的指令容量，通过 `--upper` 设置。 | `RunMapper.cpp:303` |
| `II` | `1` | Initiation interval，通过 `--II` 设置；`II!=1` 使用串行 MCTS。 | `RunMapper.cpp:307`；`multithreading.cpp:1179` |
| `maxFanOut` | `4` | 普通模式预处理的最大 fan-out，通过 `--max` 设置；超过时插入 fan-out route 节点。 | `RunMapper.cpp:305`；`montecarlo.cpp:1142` |
| `use_cluster` | `0` | 默认普通 mapping，`--cluster 1` 开启 cluster mapping。 | `RunMapper.cpp:312` |
| `FULLYCONNECT` | `0` | 不开启全互连；默认生成带边界环绕的二维阵列，自连接与八邻居连接的基础代价均为 `1`。 | `clustering.h:35`；`clustering.h:90` |
| `routerLike` / `--router-like` | `1` | `0` 十二邻居，`1` 八邻居，`2` 四邻居；保持本地连接和边界回绕，与硬件拓扑一致。 | `montecarlo.h`；`clustering.h` |
| `keji` | 固定 `0` | `generate_CGRA` 的调用参数；不开启距离 2 的对角连接。 | `montecarlo.h:484`；`clustering.h:134` |
| 支持 load/store 的 PE 数 | `2√P`，默认 `12` | `upper>1` 时，编号最后的 `2√P` 个 PE 支持 load/store；`upper=1` 时为全部 PE。 | `montecarlo.h:485`；`clustering.h:77` |
| `SPLITLONGDIST` | `1` | 开启长边拆分预处理；当前实际拆分要求 `II=1` 且 `maxFanOut != UPPEROUT`。 | `clustering.h:42`；`montecarlo.cpp:1168` |
| 长边阈值比例 | `0.5` | `longdist = floor(0.5*N)`；距离是节点顺序位置之差。这里 `N` 是剔除常量并完成 fan-out 处理后、长边拆分前的节点数。 | `montecarlo.cpp:1165` |
| `TOPK` 的比例 | `0.1` | parser 设置 `TOPK=floor(0.1*N)`，控制被拆分的长边数量；检查条件为 `splits > TOPK`，实际最多可处理 `TOPK+1` 条边。它不限制新增 route 节点总数。 | `montecarlo.cpp:1166`；`montecarlo.cpp:567` |
| `LONGDISTITER` | `1` | 长边拆分的最大轮数。 | `clustering.h:43`；`montecarlo.cpp:1204` |

`Env` 的空对象成员 `maxFanOut=0`、`cgra_len=0` 是初始化占位值，正常运行会被入口传入的 `4` 和 `36` 覆盖。全局 `TOPK` 的初始 `0` 也会被 parser 覆盖。

## 4. 路由策略与代价参数

| 参数 | 默认值 | 含义 / 生效条件 | 来源（文件:行） |
| --- | --- | --- | --- |
| `should_route` | `0` | Env 构造和 `find_solution` 的入口实参均固定为 `0`，搜索从 Direct 模式开始；阻塞时由现有流程尝试 Routed 模式。 | `RunMapper.cpp:42`；`RunMapper.cpp:141` |
| `ALWAYSROUTE` | `0` | 不强制每次使用 Routed 模式；改为 `1` 会强制走对应分支。 | `clustering.h:39`；`montecarlo.cpp:357` |
| `route_cost_mode` | `piecewise` | 通过 `--route-cost-mode piecewise\|smooth` 设置；HIGHQ 路由使用所选代价函数。 | `RunMapper.cpp:313`；`montecarlo.h:806` |
| piecewise 第一负载阈值 `ave` | `floor(num_nodes/P)` | 根据本次 Env 的节点数动态计算；节点数包含预处理生成的节点。 | `montecarlo.h:734` |
| piecewise 第二负载阈值 | `ave + (upper-ave)/2` | 后半项为 C++ 整数除法。比较对象是 `pe_mapping_list` 的占用索引，即实际指令负载减 `1`。 | `montecarlo.h:735`；`montecarlo.h:840` |
| piecewise 三档倍率 | `1`、`P/2`、`P²/4` | `P=36` 时为 `1`、`18`、`324`；分别用于两阈值以下、之间和以上的目标 PE。LOWQ 或 `upper=1` 使用基础代价。 | `montecarlo.h:835` |
| smooth `route_penalty_lambda` | `16.0` | 归一化平方负载增量的权重。只有 `smooth && HIGHQ && upper>1` 的中间 PE 使用该惩罚。 | `montecarlo.h:815` |
| smooth `route_barrier_eta` | `1.0` | 接近容量上限时的 barrier 惩罚权重，生效条件同上。 | `montecarlo.h:816` |
| smooth `route_barrier_power` | `3.0` | barrier 的指数，生效条件同上。 | `montecarlo.h:817` |
| smooth 剩余容量分母偏移 | `+1.0` | `remaining_capacity = upper-projected_load+1.0`。 | `montecarlo.h:826` |
| `MAXPENALTY` | `65536*10 = 655360` | 表示无直接互连等情形的哨兵值，同时参与合法性判断。属于实现常量。 | `clustering.h:29` |
| `INF` | `65536*32760 = 2146959360` | Dijkstra 不可用连接的代价哨兵值。属于实现常量。 | `clustering.h:34` |

smooth 的代价公式，令 `C=upper`、`L=当前目标 PE 的实际负载`、`w=route_weight`：

```text
cost = base_cost
       + 16 * (((L+w)/C)^2 - (L/C)^2)
       + 1 * ((L+w)/(C-L-w+1))^3
```

起点、终点和 LOWQ 使用基础代价。普通模式 `route_weight=1`；cluster 模式根据要路由的实际指令数计算，属于图数据派生值。

当前 MCTS 路由通过容量约束和 Dijkstra 决定路径；入口没有设置最大 route 节点数或固定秒数超时的参数。

## 5. 并行 MCTS 参数

| 参数 | 默认值 | 含义 / 覆盖方式 | 来源（文件:行） |
| --- | --- | --- | --- |
| `worker_count` | 自动：`H<=1` 时 `1`，否则 `min(4,H-1)` | `H=std::thread::hardware_concurrency()`。设置顺序是显式 `--threads` 优先于 `ARIADNE_MCTS_THREADS`，否则自动；`0` 表示自动，`1` 走串行，`2..64` 请求并行。 | `multithreading.cpp:23`；`multithreading.cpp:344` |
| 自动 worker 上限 | `4` | 常规默认最多 4 个 rollout worker，另有 1 个 coordinator。 | `multithreading.cpp:33` |
| `kMaxRolloutWorkers` | `64` | 显式 worker 请求的上限；CLI 超过 `64` 报错，环境变量超过时截到 `64`。 | `parallel_mcts_v2.h:19`；`RunMapper.cpp:508` |
| `max_in_flight` | 自动取请求的 worker 数 | `ARIADNE_MCTS_INFLIGHT` 未设置或为 `0` 时自动；正数为显式覆盖。控制同时尚未提交结果的 rollout 数。 | `multithreading.cpp:372`；`multithreading.cpp:385` |
| HIGHQ cluster 的自动窗口上限 | `2` | `cluster=1 && HIGHQ=1` 且没有显式正数 `ARIADNE_MCTS_INFLIGHT` 时，窗口最多为 `2`。 | `multithreading.cpp:495` |
| 实际 worker / 窗口限制 | 至少 `1`；不超过模拟预算 | worker 还不会超过有效窗口。因此 HIGHQ cluster 自动模式通常最多 2 个 worker；`sim_num` 很小时也会减少实际 worker 数。 | `multithreading.cpp:477`；`multithreading.cpp:504` |
| 并行 virtual loss 系数 | `1.0` | 每个待完成 rollout 暂减 `1` reward，并将待完成数加入有效 visits；源码直接使用 `child->in_flight`，没有独立配置项。 | `multithreading.cpp:700` |
| `search_attempts` | `1` | `ARIADNE_MCTS_ATTEMPTS` 设置，每次 facade 调用中并行失败重试的上限；范围截到 `[1,8]`。 | `multithreading.cpp:338`；`multithreading.cpp:390` |
| `serial_attempts` | `2` | 并行尝试全部失败后，最多进行两次独立串行 fallback；固定在源码中。 | `multithreading.cpp:1232` |
| 并行基础 `seed` | `0xA17AD0C6A5EED123` | `ARIADNE_MCTS_SEED` 设置，支持十进制及 `0x`；按 facade 调用、attempt 和 job 派生不同随机种子。 | `multithreading.cpp:339`；`multithreading.cpp:126`；`multithreading.cpp:455` |
| 串行树搜索 / rollout 种子 | `std::random_device` 生成 | 两处各用自己的 `thread_local std::mt19937`；当前没有固定默认种子，也不读取 `ARIADNE_MCTS_SEED`。串行 fallback 同样如此。 | `montecarlo.cpp:12`；`Env.cpp:170` |

并行有待完成 rollout 时的 UCT 使用 `effective_visits = visits+in_flight`，平均 reward 项为 `(reward-in_flight)/effective_visits`。`ARIADNE_MCTS_ATTEMPTS` 只作用于并行 facade；直接 `--threads 1` 时由 `rangesNum` 控制外层重试。

默认 `rangesNum=1` 表示每个质量等级的一次外层尝试，其中仍可能发生并行尝试加最多两次串行 fallback；LOWQ 可重试失败后，还可能进入 HIGHQ。

## 6. cluster 模式的额外参数

以下参数在默认 `--cluster 0` 下不参与 cluster 分区；当前 cluster 入口实际调用 `LDGPartitioner`。

| 参数 | 默认值 | 含义 / 覆盖方式 | 来源（文件:行） |
| --- | --- | --- | --- |
| `averageInst` | `8` | 初始 cluster 的目标原始指令数，通过 `--averageInst` 设置；cluster 模式要求 `averageInst<upper`。 | `RunMapper.cpp:310`；`RunMapper.cpp:518` |
| `clusterNum` | `ceil(N_cluster/averageInst)` | 由 cluster 模式重新解析后的图节点数计算，不是固定 cluster 个数。 | `RunMapper.cpp:88` |
| `splitsNum` / `Env::splits` | `4` | cluster fan-out 拆分阈值，通过 `--splitsNum` 设置；入口要求至少 `2`。 | `RunMapper.cpp:309`；`RunMapper.cpp:103` |
| `UPPEROUT` | `1000` | cluster 重建 Env 时传入的 parser fan-out 阈值，也使该次解析跳过长边拆分。 | `clustering.h:50`；`RunMapper.cpp:76` |
| `MAXITERS` | `2000` | LDG 分区迭代次数上限。 | `clustering.h:30`；`clustering.h:1226` |
| `CLUSTERPAR` | `0.01` | 分区评价中 cluster 负载不均衡惩罚的系数：`totalEdges + 0.01*Σabs(ave-clusterWeight)`。 | `clustering.h:31`；`clustering.h:1189` |
| `USECONNECTED` | `1` | 初始化 cluster 时从随机中心沿邻接关系生长。 | `clustering.h:32`；`clustering.h:1273` |
| 随机中心初始化分支概率 | `0.01` | 该概率下从打乱的全图节点顺序取中心；其余情况从各个顺序分段中取随机中心。 | `clustering.h:1246` |
| 优先尝试子节点生长的概率阈值 | `0.3` | 还有父/子候选是否耗尽的判断，不等于整个生长过程固定 30% 选子节点。 | `clustering.h:1291` |
| 接受更差分区的概率阈值 | `0.0001*0 = 0` | 更差分区不会通过这个随机接受分支替换当前最优分区。 | `clustering.h:1464` |
| cluster 分区随机种子 | `srand(time(NULL))` | 依赖当前时间，不受 `ARIADNE_MCTS_SEED` 控制。 | `clustering.h:1196` |

## 7. 已声明但未生效的参数与修改位置

| 名称 | 声明 / 传入值 | 当前状态 | 来源（文件:行） |
| --- | --- | --- | --- |
| `TREEGAMA` | `0.9` | 使用它的折扣 BACKUP 行被注释，当前有效逐层折扣相当于 `1`。 | `clustering.h:48`；`montecarlo.h:982` |
| `MAXNODEDIST` | `90` | parser 的该宏引用被注释；当前实际长边阈值为 `floor(0.5*N)`。 | `clustering.h:41`；`montecarlo.cpp:1165` |
| `ALPHA` | `0.5` | 在 `Env.cpp` 中仅定义，没有实际引用。 | `Env.cpp:4` |
| `BETA` | `1.0` | 在 `Env.cpp` 中仅定义，没有实际引用。 | `Env.cpp:5` |
| `kcharater` | `8` | 对应 NCut 调用被注释；当前使用 LDGPartitioner，不参与现有分区。 | `RunMapper.cpp:87`；`RunMapper.cpp:101` |
| `num_moves_lambda` | 传入 `0` | `TREEPOLICY` 使用 `(void)num_moves_lambda`，不影响搜索。 | `montecarlo.cpp:217`；`montecarlo.cpp:276` |

`USEILP=0`（`clustering.h:37`）是当前使用 Monte Carlo 分支的算法选择开关。`DEBU=1`（`montecarlo.cpp:6`）控制调试输出，`Makefile` 的 `-O2` 是编译优化设置，均不属于 MCTS 搜索超参数。

命令行与环境变量参数可以在运行时调整；宏、局部常量和概率字面量需要修改源码并重新编译。调整 `SCALAR`、树选择概率和 HIGHQ 的 `GAMA/THETA/LAMBDA` 时，需要同时同步 `montecarlo.cpp` 与 `multithreading.cpp` 的两份实现。路由代价常量位于共享的 `montecarlo.h` 中。
