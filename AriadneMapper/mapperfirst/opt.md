# Dynamic CGRA Mapper 性能优化分析

## 1. 分析范围

本文只分析 dynamic mapping 路径，即 `II=1`。不讨论 modulo mapping，也不建议为了加速而改变现有映射约束、路由容量规则或 MCTS reward 定义。

当前结论来自源码静态分析、Release 构建参数核验以及仓库中已有的回归日志。文中的收益数字是后续实现阶段的目标区间，必须通过固定随机种子的基准测试验证，不能直接相乘或视为已经实测达到。

> 2026-08-02 实施状态：共享只读 ProblemData/轻量状态、单元素 map 清理、候选只算
> 一次、无放回 EXPAND 已落地；旧多线程实现也已替换为单写树与持久 rollout pool。
> `USETHREAD`、`USECLUSTER` 已删除，统一由一个 exe 的 `--threads`、`--cluster`
> 参数控制。下文保留的旧源码行号和目标收益用于解释改造依据。

## 2. 总体结论

当前 mapper 的主要瓶颈不是 MCTS 的数学计算，也不是编译优化等级，而是以下几类实现开销：

1. 每次 MCTS expansion 和 rollout 都深拷贝一个非常重的 `Env`。
2. `Env` 拷贝时反复构造 opcode 字符串红黑树和完全无关的 clustering helper。
3. 每个 rollout step 都创建多个小型容器，尤其是只包含一个元素的 `std::map`。
4. 同一状态的 available-PE 和 done 状态被连续重复计算。
5. HIGHQ 每次 simulation 前后都重新扫描完整任务图计算质量。
6. 路由为每条边临时构造稠密矩阵，并再次按值复制给 Dijkstra。
7. cluster 构建下的 LDG partitioner 固定执行 2000 轮，并包含接近四层的重复扫描。

合理的阶段性目标：

| 运行路径 | 不改变搜索目标的合理目标 | 更深入重构后的目标 |
|---|---:|---:|
| Noncluster LOWQ | 3–6 倍 | 4–8 倍 |
| Noncluster HIGHQ / routing-heavy | 4–7 倍 | 5–10 倍 |
| Cluster preprocessing | 10–50 倍（仅 cluster 阶段） | 可进一步并行随机重启 |
| Cluster 端到端 | 约 4–7 倍 | 约 6–9 倍 |

## 3. 当前为一个构建、两个运行时模式

`USETHREAD`、`USECLUSTER` 及工程属性 `MapperUseCluster` 已移除；`USEILP=0` 仍是
既有编译期开关。Release 编译实际已有：

```text
/O2 /Oi /GL /Gy /DNDEBUG
```

因此：

- `--cluster 0`（默认）的首要热点是 MCTS 状态和路由，输出 `.map`。
- `--cluster 1` 的首要热点通常是 LDG clustering，然后才是 MCTS，输出
  `.cluster.map`。
- `--threads 1` 强制权威串行实现；`--threads 2..64` 选择并行 worker；0 表示自动。
- 两种模式由同一份 Release exe 执行。旧 `mapRelease.exe`、`clusterRelease.exe`
  文件名只可作为兼容别名，新脚本必须显式传 `--cluster`；旧
  `/p:MapperUseCluster=...` 不再生效。
- 继续添加 `/O2` 不会带来倍数级收益。
- 根目录旧 `makefile` 没有优化参数且源文件列表不完整，不应作为正式性能基线；如果仍在用它，至少先切换到完整的 x64 Release 构建。

## 4. Dynamic mapping 调用链

非 cluster、`II=1` 的主要调用链为：

```text
RunMapper.cpp:270 main
  -> RunMapper.cpp:173 RunMapper
  -> RunMapper.cpp:22 RunMapperAttempt
  -> montecarlo.h:395 Env 构造
  -> RunMapper.cpp:121 baseEnv->envCopy()
  -> RunMapper.cpp:147 Node
  -> montecarlo.cpp:407 find_solution()
       对每个待映射节点执行：
       -> best_action()
       -> UCTSEARCH(sim_num=300)
            -> TREEPOLICY()
            -> EXPAND() / BESTCHILD()
            -> Env::envCopy()
            -> DEFAULTPOLICY() rollout
            -> BACKUP()
       -> test_stepNew()
       -> 无直接候选时切换到 test_step_mul()
            -> _get_reward_mul()
            -> try_dijkstra()
            -> Dijkstra()
  -> validator / dumpMapping / qualityEstimate
```

若任务图有 `N` 个映射节点、每次决策执行 `S` 次 simulation，完整 rollout 的模拟 placement 数量级接近：

```text
S * N * (N + 1) / 2
```

默认 `S=300`、`N=366` 时约为 2015 万次模拟 placement。因此热循环内哪怕只有一次小型堆分配，也会被放大到非常明显的成本。

仓库现有回归日志也体现出图规模增长后的耗时：

| 用例 | 映射节点数 | mapRelease MCTS 时间 |
|---|---:|---:|
| atax | 约 63 | 约 3–4 秒 |
| fft | 约 179–182 | 约 16–20 秒 |
| kmp | 约 319–336 | 约 35–43 秒 |
| nwno | 约 366–371 | 约 45–48 秒 |

可参考：

- `CsourceTest/result/full_route_cost_regression_20260801_152022/mapper/merge/piecewise/mapRelease/nwno/average8/run.stdout.log`
- `CsourceTest/result/full_route_cost_regression_20260801_152022/mapper/merge/piecewise/mapRelease/kmp/average8/run.stdout.log`
- `CsourceTest/result/release_regression_highq_md_20260729_2225/noncluster/fft/run.log`

## 5. P0：拆分只读 Problem 和动态 MappingState

### 5.1 当前问题

`montecarlo.h:504-550` 的 `Env::envCopy()` 深拷贝了大量数据：

- `op_mapping_list`
- `pe_mapping_list`
- `cgra_type`
- `connectionPEs`
- `lspe`
- `oriop / immop / finalop`
- `routingPath / routingNodePair / resolvedPair`
- `route_mapping_list / current_routepair`
- `alias / addedRoute`
- parser、opcode helper 和 clustering 对象

其中 CGRA 拓扑、任务图、opcode、LS PE、映射顺序等在一次搜索中完全不变，不应该随 simulation 复制。

当前很多二元记录采用 `std::vector<std::vector<int>>`。例如每个 placement 只保存两个整数，但每一行都可能独立申请堆内存，使一次状态复制产生大量小分配。

### 5.2 重复构造 opcode 红黑树

`clustering.h:179-252` 的 `Utils::dic_task_ch` 是约 55 项的 `std::map<std::string, int>`，而 `Utils()` 会完整初始化该表。

`Env` 同时包含：

- `Utils myutil`
- `spectralcluster sc`
- `spectralcluster` 内部的另一个 `Utils myu`

成员默认构造后，`Env` 构造体和 `envCopy()` 又重复赋值 `Utils()`、调用 `dic_task_ch_init()`、构造 `spectralcluster()`。静态估算一次 `envCopy()` 可能伴随数百次字符串红黑树节点插入和销毁，而这与 mapping state 没有关系。

### 5.3 建议数据模型

建议拆成两个层次：

```cpp
struct ProblemData {
    // 一次构造，随后只读共享
    TaskGraph graph;
    CgraTopology topology;
    std::vector<uint8_t> ls_pe;
    std::vector<int> quality_group_of_op;
    OpcodeTable opcodes;
};

struct MappingState {
    // simulation 中真正会变化的内容
    std::vector<int16_t> op_to_pe;
    std::vector<int16_t> pe_load;
    EdgeBitset routed_edges;
    PePairBitset resolved_pe_pairs;
    std::vector<RouteRecord> routes;
    IncrementalQuality quality;
    int current_node;
    int routing_penalty;
    int max_inst;
};
```

具体原则：

1. `Env/MappingState` 持有 `std::shared_ptr<const ProblemData>` 或不可变引用。
2. opcode 字符串查表只用于 DOT 解析，映射阶段直接使用 enum/constexpr 整数。
3. 针对 `II=1`，将 `pe_mapping_list[PE][II]` 扁平化为 `pe_load[PE]`。
4. `op_mapping_list` 可直接保存 `op_to_pe`，最终写输出时再物化固定的 `II=0`。
5. 二元组改为 `std::array<int, 2>`、POD struct 或两个平行数组。
6. cluster 模式应在 cluster 图构建结束后冻结图，再共享给 MCTS；不能共享仍在被 partition/cutting 修改的 `TaskNode`。

第一阶段仍可保留“每次 rollout 复制动态状态”的语义，仅缩小状态。第二阶段再使用预分配 scratch state、checkpoint/undo 或 delta state，让 rollout 原地 apply/rollback。

### 5.4 预期收益

- 只做静态数据共享、去除 helper 重构和容器扁平化：MCTS 核心约 2–4 倍。
- 再做 scratch state + apply/undo：大图可能达到 4–8 倍，并显著降低峰值内存。

## 6. P0：消除热循环中的堆分配和重复计算

### 6.1 单元素 `std::map`

`Env.cpp:186-246` 的 `next_state()` 每个 rollout step 都创建一个只含一项的：

```cpp
std::map<int, Env*>
```

而 `DEFAULTPOLICY()` 调用时甚至忽略其返回值。类似接口还包括：

- `BESTCHILD()` 返回单元素 `std::map<Node*, int>`
- `DEFAULTPOLICY()` 返回单元素 `std::map<int, Env*>`
- `Dijkstra()` 返回单元素 `std::map<double, std::vector<int>>`

建议分别改成：

```cpp
int action;
BestChildResult { Node* node; int action; };
RolloutResult { int reward; DoneStatus done; };
RouteResult { double distance; std::vector<int> path; };
```

这可以删除数百万到数千万个红黑树节点分配。

### 6.2 available-PE 重复计算

一个普通 rollout placement 中，候选 PE 常被完整计算至少三次：

1. `next_state()` 调用 `_find_available_pe()`。
2. `test_stepNew()` 内部调用 `_done_mapping()`，后者再次调用 `_find_available_pe()`。
3. 返回 `DEFAULTPOLICY()` 后再次调用 `_done_mapping()`。

此外：

- `Node::fully_expanded()` 每次访问又重新生成候选列表。
- `find_solution()` 提交最终动作前又算一次候选列表。
- `collect_connection()` 按值复制 `connectionPEs[i]`。

建议让 transition 直接返回：

```cpp
StepResult {
    DoneStatus done;
    CandidateMask next_candidates;
};
```

默认 `cgra_len=36` 时可使用 `uint64_t` candidate mask。CGRA 邻接也可以预计算为 bitmask：

```text
candidate = capacity_mask
          & type_mask
          & adjacency_mask_of_mapped_parents
          & adjacency_mask_of_mapped_children
```

如果将来支持超过 64 个 PE，可以退化为连续 `uint64_t` block 或预分配的 flat byte array。

### 6.3 EXPAND 随机碰撞

`montecarlo.cpp:106-179` 的 `EXPAND()` 会随机生成动作，然后用所有 child state 进行 `envCompare()`。抽中已有动作时会：

1. 删除刚创建的 state。
2. 再次 `envCopy()`。
3. 再执行一次 transition。
4. 再扫描全部 child state。

`tried_num++` 当前还被注释掉了。

对 `K` 个候选完成全部展开，有放回随机抽样的期望次数约为 `K * H(K)`。当 `K=36` 时约需要 150 次抽样，而无放回只需 36 次；最后一个动作平均可能触发 36 次完整 state clone。

建议 Node 初始化时保存合法动作和 `untried_mask`，每次随机选中一个尚未展开的 bit 后直接清除。这样可完全删除 `envCompare()` 和重试循环，同时保持“在未展开动作中均匀选择”的条件分布。

### 6.4 预期收益

单元素 map、候选复用和无放回 EXPAND 与轻量状态一起实施后，noncluster 第一批优化的合理端到端目标是 3–6 倍。

## 7. P1：HIGHQ 质量统计增量化

`montecarlo.cpp:288-327` 在每次 HIGHQ simulation 前后各调用一次 `qualityEstimateFast()`。

`verifying.cpp:105-189` 的当前实现每次都会：

1. 重新发现所有 `(level, inner, depth)` group。
2. 线性扫描已有 group 判断是否重复。
3. 对每个 group 扫描全部原始 op。
4. 对每个 group 扫描全部 route node。
5. 对每个 group 扫描全部 PE。
6. 构造并返回 `std::vector<std::vector<float>>`。

设 group 数为 `G`、原始节点和 route 节点总数为 `N+R`，一次调用复杂度接近：

```text
O((N + R) * G + G * (N + R + P))
```

建议在图解析结束后一次性确定 `quality_group_id`，在 `MappingState` 中维护：

```text
group_pe_count[group][pe]
group_total[group]
group_sum_sq[group]
group_max[group]
all_pe_sum
all_pe_sum_sq
```

placement 或新增 route 时只需更新对应 group 和 PE。当前 reward 实际只使用 group max、variance 聚合以及 PE load distribution，没有必要每次构造完整二维返回值。

PE distribution penalty 也可用下式从 sum 和 sum-square 常数时间计算：

```text
sum((x_i - a)^2) = sum(x_i^2) - 2*a*sum(x_i) + P*a^2
```

预期：

- `qualityEstimateFast()` kernel 本身可提高一个数量级。
- HIGHQ 端到端通常可再提高 1.5–4 倍，取决于 inner node 和 route node 比例。

## 8. P1：重写 dynamic routing 热路径

### 8.1 当前问题

`montecarlo.h:663-785` 的 `try_dijkstra()` 每次都会：

1. 构造 `P x P` 的 `std::vector<std::vector<double>> matrixList`。
2. 根据当前 occupancy 填充整张矩阵。
3. 按值把 `Nodes` 和整张 `Arcs` 传入 `Env.cpp:1136` 的 `Dijkstra()`。
4. 使用稠密 `O(P^2)` 的最短路循环。
5. 即使 target 已经确定也继续处理剩余节点。
6. `findPath()` 递归时继续按值复制 predecessor vector。

`_get_reward_mul()` 对原始 source 和每个 alias 分别重跑一次 Dijkstra。

### 8.2 建议实现

1. 直接遍历已经存在的 `connectionPEs` 稀疏邻接。
2. LOWQ、等权 topology 使用 BFS。
3. HIGHQ piecewise/smooth 动态权重在访问邻接边时即时计算。
4. P=36 较小，应基准比较固定数组的 `O(P^2)` 选最小和 binary heap；重点是先去掉矩阵构造、矩阵复制和堆分配。
5. 原 PE 与全部 alias 作为 multi-source，一次搜索 target。
6. target 被确定后立即停止。
7. `dist / prev / visited / queue` 使用复用 scratch buffer。
8. 路径恢复改成迭代回溯。
9. smooth 模式中的固定三次方可改成 `x * x * x`。

必须保持以下语义：

- 即使 endpoint 满载，仍允许作为 source/target。
- route_weight 和容量检查完全一致。
- piecewise 与 smooth 成本一致。
- alias 起点选择一致。
- 如果要求同 seed 产生完全相同结果，需要显式定义路径 tie-breaking 和邻接访问顺序。

### 8.3 路由 ledger

`_get_reward_nodij()` 和 `_get_reward_mul()` 反复线性扫描：

- `routingNodePair`
- `resolvedPair`
- `alias`

建议：

- 给每条 DFG logical edge 分配 dense `edge_id`，使用 `edge_routed[edge_id]`。
- PE pair 使用 `P x P` bitset/byte matrix。
- dense op id 对应的 alias 使用 `vector<small_vector<int>>` 或连续 offset storage。
- rollout 中只保存紧凑 `RouteRecord`，最终成功后再物化 validator/output 需要的 `TaskNode` 和 nested vector。

预期：

- 最短路 kernel 约 3–10 倍。
- routing-heavy 端到端约 1.3–3 倍。
- 紧凑 ledger 可在此基础上进一步减少 20%–100% 的路由阶段开销。

## 9. Cluster runtime mode 的最高优先级：LDG partitioner

如果生产运行的是 `--cluster 1`，应先处理 `clustering.h:1196-1477`。

### 9.1 当前复杂度

`LDGPartitioner()` 固定执行 `MAXITERS=2000` 轮。在每轮中：

- 对每个未分配 node 遍历全部 cluster。
- 对每个 cluster 再扫描全部 node。
- 对已分配 node 扫描 parent/child 判断是否连接当前候选。
- `evalEdges()` 每轮又对每条 parent/child edge 线性搜索全部 node 以寻找端点。
- 多层 vector 通过线性搜索完成 cluster-edge 去重。

主循环上界接近：

```text
2000 * N * C * N
```

例如 `nwno` 原始约 445 个 node、约 56 个 cluster，该量级可达到约 `2.2e10` 次节点检查。

### 9.2 建议实现

1. 解析后立即建立 `op id -> dense index`。
2. 使用 CSR 或连续 parent/child adjacency。
3. candidate score 只扫描候选自身的已分配邻居，直接累计 `neighbor_count[cluster]`。
4. 如果必须精确保留当前 `toff/offset` 行为，可预计算 candidate/member contribution，并按 cluster 增量维护，无需扫描所有 member。
5. `evalEdges()` 单遍 E，使用两个 `C x C` byte/bit matrix 标记输入和输出 cluster connection。
6. 删除 `evalEdges()` 中最终评分没有使用的 detailed-edge 容器。
7. scores、cluster counts、orders、random centers 全部预分配复用。
8. 先保持固定 2000 轮；无改进早停属于搜索策略变化，应在语义不变优化完成后单独评估。

### 9.3 两次无用的 N×N 矩阵构造

`LDGPartitioner()` 先调用一次 `arrangeDotAsMatrix()`，随后 `SeqCut()` 又调用一次。每次都创建：

- `matrixes`
- `D`
- `L`
- `NL`

即四张 `N x N` double 矩阵，而后续 LDG 逻辑并不使用这些矩阵。LDG 路径只应设置 `reservedNode` 和 adjacency；这些矩阵仅应保留给实际使用它们的 NCut。

### 9.4 现有日志中的占比

仓库日志中：

| 用例 | cluster preprocessing | cluster 后 MCTS |
|---|---:|---:|
| nwno | 约 5.8–6.7 秒 | 约 1.8–2.0 秒 |
| kmp | 约 3.2–5.0 秒 | 约 1.5–1.9 秒 |
| fft | 约 1.0–1.1 秒 | 约 1.0 秒 |

参考：

- `CsourceTest/result/full_route_cost_regression_20260801_152022/mapper/merge/piecewise/clusterRelease/nwno/average8/run.stdout.log`
- `CsourceTest/result/cluster_averageinst_default_20260729_232116/kmp/run.log`
- `CsourceTest/result/cluster_averageinst_default_20260729_232116/fft/run.log`

因此 cluster 模式只优化 MCTS 会受 Amdahl 定律限制。以 nwno 为例，如果 cluster 阶段提高 10–20 倍、MCTS 提高 3 倍，核心时间有机会从约 7.7 秒降到约 0.9–1.2 秒，即约 6–8 倍。

## 10. Parser、日志和重复初始化

这些不是大图 MCTS 的首要瓶颈，但应在后续清理：

1. cluster 路径在 `RunMapper.cpp:38` 先构造一次 base Env，随后又在 `RunMapper.cpp:72` 为每次 range 重新构造和解析。
2. `parsedot_new()` 先使用 `std::regex`，随后又逐字符和反复 `substr()` 解析相同字符串。
3. 建图阶段多次通过线性扫描从 op id 查找 node。
4. 默认打印所有 edge、opcode、level、inner、depth、parallel 数据。
5. `generate_CGRA()` 每次无条件写 `CGRA_shape.txt`。

建议：

- `ProblemData` 只解析一次，在 LOWQ、HIGHQ、cluster 和 ranges retry 之间共享。
- 使用 `string_view/find/from_chars` 或一次明确的 parser pass。
- dense id index 后一次建立 adjacency。
- 默认 quiet，只输出阶段时间和最终摘要；详细图 dump 由 verbosity 控制。

解析阶段自身可提高 2–10 倍，但大图端到端收益通常低于 MCTS/LDG 优化。

## 11. 多线程：旧实现风险与当前替换方案

分析阶段的旧实现会在每次 `UCTSEARCH()` 中重新初始化 queue、mutex、condition
variable 和 worker，包含 busy wait，且 `MULNode` 会引入额外 `envCopy()`。所以当时
不能靠打开 `USETHREAD` 获得可靠加速。

当前已经删除该编译期开关并按以下边界替换：

1. coordinator 是 MCTS 树唯一写者，负责 select、无放回 EXPAND、ordered
   commit、BACKUP 和 reroot。
2. 一次搜索使用持久、阻塞、可 join 的 rollout worker pool；不使用 detached
   thread、忙等或全局任务槽。
3. 每个 worker 从共享只读问题数据创建私有轻量状态，并持有独立 RNG。
4. job 使用单调 id、virtual in-flight 和预分配结果槽，任务完成计数必须守恒。
5. CLI 与环境变量只在入口解析一次，按值传递不可变 `ParallelMctsOptions` 快照；
   `--threads 1` 仍调用权威串行主体。
6. `II!=1` 降级到串行，modulo mapping 不在本次修改范围内。

LDG 的 2000 次随机 restart 彼此独立，比共享 MCTS tree 更容易并行；可在串行复杂度优化后优先并行 clustering restart。

## 12. 推荐实施顺序

### Normal runtime mode (`--cluster 0`)

#### 第一阶段：低风险、语义基本不变

1. opcode 表改成只读静态表，删除 `Env` 和 `envCopy()` 中重复 helper 构造。
2. 拆分 `ProblemData` 与 `MappingState`，静态图和拓扑共享。
3. `II=1` 状态扁平化。
4. 单元素 `std::map` 改为小结构体。
5. candidate/done 每步只计算一次。
6. Node 保存 `untried_mask`，删除 EXPAND 随机碰撞和 `envCompare()`。

目标：端到端 3–6 倍。

#### 第二阶段：HIGHQ 和 routing

1. quality group 和 PE distribution 增量统计。
2. 稀疏、多源最短路和 scratch buffer。
3. edge/PE-pair 位图以及 compact RouteRecord。
4. 成功后才物化输出对象。

目标：HIGHQ、routing-heavy 图总体达到 5–10 倍区间。

#### 第三阶段：更深重构

1. rollout apply/undo 或 delta state。
2. MCTS Node arena / monotonic allocator。
3. 持久线程池并行 rollout。
4. 最后才评估动态 simulation budget、截断 rollout、progressive widening 等会改变搜索质量的策略。

### Cluster runtime mode (`--cluster 1`)

1. dense id 和 CSR adjacency。
2. 重写 LDG candidate score 和 `evalEdges()`。
3. 删除 LDG 路径两次无用 N×N 矩阵构造。
4. 共享一次解析完成的 ProblemData。
5. 再实施 noncluster MCTS 的第一、第二阶段。
6. 最后并行 LDG restart。

## 13. Benchmark 和正确性门禁

### 13.1 随机种子

当前 MCTS 和 rollout RNG 使用 `std::random_device` 初始化，没有 seed CLI。相同参数的运行时间、成功路径和 route 数可能明显波动，所以单次运行不能判断优化效果。

正式优化前应增加：

```text
--seed <uint64>
```

每项优化使用同一组 10–20 个 seed 进行 baseline/candidate 配对测试。

### 13.2 固定基准配置

所有 dynamic mapping 基准应显式指定：

```text
Release x64
--II 1
--upper 16
--cgra_len 36
--max 4
--sim_num 300
--rangesNum 1
--route-cost-mode piecewise
```

分别测试：

1. `--cluster 0`，默认 LOWQ -> 必要时 HIGHQ fallback。
2. `--cluster 0 --highq-only`。
3. `--cluster 1`。
4. piecewise 和 smooth 分开测试。

### 13.3 图集合

- smoke：`get_tanh`、`histogram`、`triangular`
- 中等图：`atax`、`gemm`、`spmv`
- HIGHQ/循环分组：`viterbi`
- 路由和 alias 较重：`kmp`、`nwno`
- 大图：`fft`、`mergesort`
- long-cut forward/backward 用例
- LS PE 限制和容量恰好达到 upper 的边界用例
- 重复 operand edge，例如 `get_tanh`

### 13.4 性能指标

主指标：

- end-to-end wall time
- MCTS search-only time
- cluster preprocessing time

辅助指标：

- median、p90、MAD 或 95% CI
- 成功率和 time-to-solution
- peak RSS / private bytes
- heap allocation count/bytes
- `envCopy()` 次数和复制字节数
- rollout step 数
- `_find_available_pe()` 调用次数
- `qualityEstimateFast()` 调用次数
- Dijkstra 次数和访问节点数

计时应使用 `std::chrono::steady_clock`。当前散布的 `clock()` 不能清楚区分 parse、search、validator 和输出，而且在未来多线程版本中也不适合作为唯一指标。

### 13.5 正确性门禁

每次优化必须满足：

1. `dynamic_mapping_validator` 无错误。
2. 相同状态前缀的旧/新 candidate PE 集合一致。
3. placement、PE load、done、routing penalty 一致。
4. 增量 quality 与原 `qualityEstimateFast()` 逐状态一致。
5. 随机 occupancy、source/target、alias 下的旧/新路由距离一致。
6. piecewise 和 smooth 分别覆盖。
7. success rate、`maxInst`、route PE 数和最终质量分布不退化。

现有回归：

- `tests/route_cost_mode_regression.cpp`
- `tests/quality_estimate_regression.cpp`

还应增加 candidate mask、incremental quality、route equivalence 和 state-copy equivalence 测试，并把它们加入正式构建/CI，而不是只保留为未集成的独立源码。

## 14. 最终建议

最先实施的组合应为：

1. 共享只读 ProblemData。
2. 轻量、扁平的 `II=1` MappingState。
3. 删除 `Env` clone 中的 opcode/clustering helper 构造。
4. 删除热循环中的单元素 `std::map`。
5. available-PE 和 done 每步只计算一次。
6. Node 无放回选择未展开 action。

这一组合基本不改变现有搜索目标和路由规则，是最有把握把 noncluster mapping 提高到 3–6 倍的第一批改造。HIGHQ 增量统计、稀疏路由和 cluster LDG 重写应紧随其后。
