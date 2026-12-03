# MCTS 稳定映射方案：提交前沿检查与前缀回退

记录日期：2026-10-06。本文最初记录设计；后续第 1 项已加入默认关闭的 `--frontier-guard` 开关，回归、已知布局重放和 40 次配对实验均完成。实现与实际验证结果见 [MCTS_FRONTIER_GUARD.md](MCTS_FRONTIER_GUARD.md)。第 2 项有限前缀回退现已接入 `--backtrack N`，默认 `0` 关闭；配置、内存边界及验证见 [MCTS_BACKTRACK.md](MCTS_BACKTRACK.md)。下文保留原设计及其扩展方向；其中容量匹配、增量缓存、冲突指导跳回及 undo log 等后续方案不属于当前实现。

本文件记录两项方向：

| 项目 | 作用 | 本文范围 |
|---|---|---|
| 1. 真实提交后的剩余依赖可达性检查 | 在接受当前落子之前，拒绝已经使剩余操作无处可放的候选 | 详细算法、正确性条件、接口、接入点和验证方案 |
| 2. 失败时回退此前的真实提交 | 恢复造成阻塞之前的布局，重选早期候选 | 保存基本设计，与第 1 项分开实现和验证 |

## 已有证据与当前实现

四互联、6×6、16 指令/PE、max=0、autoB＋smooth 的 1600 sim 随机试验中，KMP 成功 0/10，NW 成功 4/10。全部 16 个失败前缀已经确定性重放；428 个合法 Routed 候选，每个都至少有一条与已放置操作的依赖不可达。单位边权也没有可行候选，alias 唯一性和容量账本核对通过。见 [全部失败重放](../build/mcts_reward_checks/auto_b_sim1600_four_neighbor_20261006_213039_274095/diagnosis/all_failures.json)。

随后 KMP 1200 sim 的新随机试验成功 1/10，成功 map 新增 forwarding=205。见 [详细结果](../build/mcts_reward_checks/auto_b_kmp_sim1200_four_neighbor_random_20261006_214307_721424/REPORT.md)。两轮不是相同种子的配对实验，不能将差异只归因于 sim 数量。

目前已有两个相关功能，但范围不同：

- [Env.cpp](../Env.cpp) 的 `preserves_child_domains()`：只针对当前操作尚未放置的 children，以直连入/出邻域构造候选域，并检查 child 子集容量；`legal_actions()` 仅将通过者列为 Direct preferred。它不检查本次真实 Dijkstra 消耗之后的剩余前沿。
- [commit_fallback.h](../commit_fallback.h) 的 `try_actions()`：当前指令的每个 PE 先 Direct、再 Routed，各试放从同一个原 Env 克隆；第一次满足即时路由/容量条件便接受。所有候选失败时结束，不撤销早先落子。

新第 1 项不直接把现有直连偏好变成硬过滤。距离超过一跳的操作可能通过合法 routing 完成，直连共同邻域为空不足以否定它。

## 1. 真实提交后的前沿可达性检查

### 1.1 第一版的确定范围

建议开关：`--frontier-guard`，默认关闭。第一版显式要求同时开启 `--commit-fallback`，使拒绝候选后能继续尝试其他 PE；缺少此开关时在 CLI 中报错，避免出现开关已打印但未执行的情况。

支持普通 mapping、II=1、单位操作/forwarding 权重；串行与并行采用同一检查函数，不设置 64 PE 上限。前沿中的“操作”包含 parser 后任务图中的 fanout/长边 route 操作。cluster bundle、非单位权重、II>1 第一版明确拒绝启用，不能悄悄当作检查通过。

检查只在真实提交候选的私有 Env 上执行；树扩展和 rollout 不调用它。不修改 smooth、reward、autoB 或当前逐 PE 的 Direct→Routed 尝试顺序。

检查本身不调用 Dijkstra，不创建新的 forwarding，不抽取随机数。拒绝更多候选可能让后续真实试放次数和 Dijkstra 总调用数增加，因此必须记录开销，不能承诺 mapper 时间不变。

### 1.2 接入顺序：先试放及真实路由，再检查

接入 `try_actions()` 内的 `attempt(action, mode)`：

1. 克隆本次真实落子之前的 Env。
2. 原样执行 `test_stepNew(action, 0, 1)` 或 `test_step_mul(action, 0)`。
3. 检查即时路由成功、各 PE 容量合法、当前节点已正确推进。
4. 对这个试放后的 Env 执行前沿检查。
5. 检查通过才移动该 Env 到 `CommitResult.state`，成为真实状态；否则丢弃整个副本，继续原候选流程。

必须使用第 2 步之后的 occupancy 和 alias：一个本身可放置的操作，可能通过本次 forwarding 消耗把其他必要通道填满。仅对操作落点扣一槽的预检查看不到这种情况。

guard 拒绝记录独立 reason，不把 `routing_penalty` 改为 -1。即时路由失败与“路由成功但剩余前沿已无解”是两种不同情况；原 Env 必须保持一致。

如果 Direct 试放通过即时条件但被 guard 拒绝，仍按已有流程在同一个 PE 尝试 Routed，再尝试下一 PE；第一版不为省时跳过这一顺序。

### 1.3 剩余容量与静态拓扑

对于试放后的状态 S，PE p 的剩余槽数为：

```text
free[p] = upper - (pe_mapping_list[p][0] + 1)
F = { p | free[p] >= 1 }
```

`pe_mapping_list` 保存最后一个已占用槽的索引，因此必须加 1；这里包含原操作、预处理 route 以及实际保留的 forwarding，不能只数普通指令。

物理有向边使用 `cgra_type[p][q] < MAXPENALTY`，沿用当前拓扑的本地连接、边界环绕及实际四/八互联。不要根据 PE 坐标自行构造 Manhattan 邻域。边权只用于真实路由选择，本检查只使用物理连通性和剩余容量。

先检查两个必要的总量条件：

```text
尚未放置的单位操作数 <= sum(free[p])
尚未放置的 load/store 数 <= sum(free[p] for lspe[p] != 0)
```

第一版存储类型判断与当前候选生成一致，即 `node_type==24 || node_type==25`。未来如果增加 opcode 功能类型限制，必须让 guard 和合法动作共用同一个类型判断。

这些总量检查不预估未来 forwarding，因此是乐观下界。不能用“每条未完成边至少一条 route”累加成硬容量条件：同 PE/直连不需要 forwarding，同源依赖还可以共享 alias。

### 1.4 检查哪些节点

用 `op_mapping_list[task->op_num][1] >= 0` 判断已放置，不把 `current_node` 当作操作编号。`current_node` 是排序后的决策位置，长边预处理可能使其与 `op_num` 不同。

设 U 为全部尚未放置的任务操作。前沿为：

```text
frontier = { u in U | u 至少有一个已放置 parent 或已放置 child }
```

必须同时覆盖两种方向：

- 已放置生产者的尚未放置消费者，防止未来输入被封住。
- 已放置消费者的尚未放置生产者，防止未来输出无法送到消费者。

不能只检查当前操作的 children。已经很早放置的 op130/PE24，即使与本次落子不是直接父子关系，也可能被本次占槽或 routing 封住。

第一版每次扫描整个 U 来收集前沿，不先设计复杂增量更新。仅检查“本次落点附近”会漏掉长路径中间 PE 容量耗尽造成的远处阻塞。

不属于前沿的 U 节点仍纳入总容量和 LS 容量检查；其与其他未放置节点之间的依赖，第一版暂不传播约束。

### 1.5 已放置 parent → 未放置 u：包含同源 alias 的正向 BFS

对每个已放置 parent a，起点集合是：

```text
sources(a) = { PE(a) } union alias[a.op_num]
```

只使用这个源操作的 alias；同一 PE 上其他值的 alias 不能替代 a。去重后以全部起点进行一次多源 BFS。

扩展规则：起点允许满载；新增中间 forwarding 的 PE 必须在 F 中。输出 `R_out(a)` 为从这些起点能够到达的空闲 PE 集合。空闲起点自身也包含在输出中，所以同 PE 消费以及在已有 alias PE 消费不会被误删。

满载 alias 仍可作为起点，这是已有值的可复用位置，不需要再插一条相同 forwarding。不能把所有满载 PE 都放开，否则会把需要新增 forwarding 的满载中间点误当作通道。

也不应把其他 source 的满载 alias 放开。已有同源 route 链上的可复用中间 PE 已经包含在 `sources(a)`，从各 alias 起步覆盖这种复用，不需要把所有 route 指令视为通用通路。

### 1.6 未放置 u → 已放置 child b：反向 BFS

从消费者实际所在的 `PE(b)`，沿物理边的反向做 BFS，得到能向它送值的空闲 PE 集合 `R_in(b)`。

目标 b 所在 PE 允许满载，因为接收该依赖不会新增一个 b 指令；其余需要新增 forwarding 的中间 PE 必须在 F 中。实现上可以先从这个目标 PE 的入邻居启动，再只在空闲 PE 子图中扩展。

这里不能把 `alias[b.op_num]` 当作目标：它们保存的是 b 的输出，而未放置 u 要提供的是 b 的输入。未放置 u 还没有有效同源 alias；发现相反状态应报数据不一致，不能猜测它属于可复用输出。

有向拓扑必须使用入边，不能假设 `cgra_type[p][q]` 与 `cgra_type[q][p]` 对称。当前四互联本身对称，也仍应按有向接口设计。

### 1.7 构造每个前沿操作的候选域

对尚未放置 u，先取有空槽且类型允许的 PE：

```text
TypeFree(u) = F                          # 普通操作
TypeFree(u) = F intersect LS             # load/store

D(u) = TypeFree(u)
       intersect R_out(a)，对所有已放置 parent a
       intersect R_in(b)，对所有已放置 child b
```

交集的含义是：u 最终需要在**同一个 PE** 同时获得所有已知输入，并向所有已知消费者提供输出。分别给每条依赖找到不同的可达 PE，不代表 u 有一个共同落点。

只要任意前沿节点 `D(u)` 为空，本次真实候选便拒绝，并记录是哪一个 u、哪些已知依赖及候选域造成的冲突。

这里计算域时，尚未实际扣除 u 的未来一槽，也未同时插入所有未来路径。它有意允许不同依赖重复使用剩余容量，是乐观检查。u 将来落在最后一个空槽上时，该 PE 可作为源/目标端点，即使它因此满载；因此不能要求其放置后还必须有一槽用于“接收”。

### 1.8 为什么这种硬拒绝不会误删固定前缀的可行延伸

正确性条件是：普通 II=1、单位 forwarding 计费，现有 placement/route 不撤销，后续只追加操作和同源 forwarding。

假设当前前缀存在合法完整延伸，考虑其中某个前沿 u 的实际 PE q：

1. q 当前必有空槽且类型合法，否则后续不能追加 u。
2. 对已放置 parent a，完整延伸中的输送路径可以从原源或已有同源 alias 出发；需要新 forwarding 的中间 PE 当前必须有空槽。因此 q 必然在乐观的 `R_out(a)` 中。
3. 对已放置 child b，同理，q 必然在 `R_in(b)` 中；满载目标端点不要求再放一个消费者。
4. 所以 q 必然属于 `D(u)`。

因此 `D(u)` 为空可以否定**保留这个前缀、仅追加映射**的合法延伸。未来 alias 只能沿当前可达通道新建，不能穿过当前没有该源值且已经满载的中间 PE 来修复不可达。

反过来，全部候选域非空不保证完整延伸存在：多条路由可能竞争槽数，尚未放置节点之间的依赖还没有检查，实际贪心路径选择也可能失败。guard 的通过只表示未找到这类必要条件冲突，最终 validator 继续负责完整 map。

第 2 项如果回退/重路由，会改变前缀和容量；必须对恢复后的新状态重新检查，不能沿用旧拒绝结论。

### 1.9 多个未放置节点竞争同一候选域

第一版硬条件确定为：总槽数、LS 槽数、前沿候选域非空。第二阶段可增加一个独立的容量匹配层：

```text
source -> 未放置操作 u        capacity=1
u -> p，只在 p in D(u)        capacity=1
p -> sink                    capacity=free[p]
```

前沿节点使用已知依赖域；非前沿节点使用 `TypeFree(u)`。最大流小于未放置操作数时，剩余操作单独就没有容量可行分配，可以拒绝候选。

一个 PE 可放多个操作，不能用“一节点占一 PE”的二分图匹配；不需要枚举所有 child 子集，也不设置 fanout≤8 的限制。

该层同样忽略未来 routing 对容量的消耗，所以匹配失败是必要条件冲突，匹配成功仍不是完整 mapping。建议先单独验证 BFS/空域版本，再评估容量匹配的收益与开销，避免同时引入两层后无法区分效果。

### 1.10 在已有失败中的作用

KMP 1600 sim 第 1 次，当前 op258 的已放置消费者 op130 位于满载 PE24；PE24 的四个邻居 PE18、25、29、30 也全满。当前源未放置且没有 alias。反向 BFS 不能到达任何空闲 PE，`D(op258)` 为空。

NW 第 3 次，当前 op295 的输入 op144 位于满载 PE32；源无 alias，其四个邻居 PE2、26、31、33 全满。多源正向 BFS 没有空闲可达点，`D(op295)` 为空。

新 guard 应在这两个前沿成为空域的**那次较早提交**就拒绝候选，而不是等操作轮到当前节点才失败。具体能提前多少步，需要对归档提交序列逐步重放，找到第一次出现空域的位置，本方案尚未测量。

不采用“有未完成边就禁止 PE 满载”或“每个 PE 强制留一槽”：如果源已有可用 alias，或者所需通信不再经过该 PE，填满它可以完全合法。检查的是必要可达性，不是固定的容量阈值。

### 1.11 推荐接口与文件修改点

以下均为拟议接口，当前工程尚不存在这些文件/选项：

```cpp
enum class FrontierGuardStatus { Pass, DeadEnd, Unsupported };
enum class FrontierGuardReason {
    None, TotalCapacity, MemoryCapacity, EmptyDomain
};

FrontierGuardResult check_frontier(const Env& trial);
```

`FrontierGuardResult` 包含状态、原因、失败操作的 op_num、其已放置依赖及候选域、满载边界诊断、检查计数；满载边界只是阻塞定位信息，不称为已证明的最小割。Unsupported 在已启用配置中明确报错，不能按 Pass 接受。

| 文件 | 拟议修改 |
|---|---|
| 新增 frontier_guard.h / frontier_guard.cpp | 只读检查、正/反向 BFS、候选域、结果与统计结构 |
| montecarlo.h | Env 增加默认 false 的 frontier_guard；envCopy/envCompare 传播与比较；复用动态 PeMask |
| EnvProblemData / constructConnectionPE | 如需反向邻接列表，在共享静态数据中一次构建；不要在每次克隆中复制图 |
| commit_fallback.h | 即时试放成功之后、移动 trial 之前调用检查；保留逐 PE Direct→Routed 顺序；增加独立拒绝统计 |
| RunMapper.cpp | CLI、帮助、依赖/模式校验，所有普通 HIGHQ/LOWQ 入口传播配置；图解析后核对单位权重 |
| montecarlo.cpp | 复用共同提交 helper；候选因 guard 被拒后选择不同状态时重建 root，沿用原有事务逻辑 |
| multithreading.cpp | coordinator 完成所有在途 rollout 后，通过同一 helper 检查与提交；worker 不执行 guard |
| tests/frontier_guard_test.cpp | 必要条件、alias、容量、事务、串并行与大阵列检查 |
| scripts/check_mcts.py、Makefile、VS 工程及 filters | 新模块编译、回归入口、CLI 检查和头文件依赖 |

使用 `op_num` 作 alias key 和 placement 下标，与普通 routing 一致；不使用 name/决策序号混合作缓存键。guard 不改写 TaskNode、alias、占用、路由路径或共享 ProblemData。

`try_actions()` 已是串行和并行真实提交的共同入口；应在那里统一实现，避免两份算法出现差异。搜索中直接找到完整 map 的路径仍先执行最终 validator；完整 map 没有剩余前沿，不需要重新路由。

### 1.12 缓存与复杂度

第一版仅在一次试放检查内部缓存：

- 每个已放置源 a 的 `R_out(a)` 只计算一次，复用给多个未放置消费者。
- 每个已放置目标 PE 的 `R_in` 只计算一次，复用给多个未放置生产者。
- 候选域使用当前可扩展到超过 64 PE 的 `PeMask`。

设物理 PE 数 P，物理有向边 E，前沿不同输入源 K，不同已放置目标 PE 数 T，前沿已知依赖数 A。邻接列表版约为 `(K+T)*(P+E)` 的 BFS，加 A 次掩码交集与任务扫描。若直接扫描矩阵，每次 BFS 可能是 P²，文档/统计不能仍声称 P+E。

这些计算每个真实候选一次，不乘上 1200/1600 次 rollout。36 PE 下是否足够便宜需要实际测量，大阵列也不应设置人为 64 PE 限制。

第一版不跨 Env 缓存。后续缓存至少要识别剩余容量状态、实际源位置/alias 集合和前沿依赖变化；只用 current_node 或满载 PE 集合作键不够。同一个满载集合下，当前操作位置和 alias 也可能不同。

### 1.13 诊断日志与验收指标

建议输出有限的拒绝证据，汇总每次 mapping 的：

```text
guard checks / empty-domain rejects / total-capacity rejects / memory rejects
guard total wall time / maximum single-check wall time
checked frontier nodes / BFS queries / within-check cache hits
real candidate trials / real Dijkstra calls / committed forwarding
```

拒绝记录至少含真实决策编号、尝试 PE、Direct/Routed、失败 op_num、相关已知依赖和完整前缀负载。即使最后所有候选失败，也能区分即时 routing 失败与剩余域失败，供第 2 项回退定位。

状态日志不能把 optimistic Pass 写成“remaining graph feasible”。不可达原因也不笼统写为 routing_penalty=-1。时间统一包含 parser、预处理、检查、搜索、真实 routing、验证与输出。

### 1.14 测试与实施顺序

**先做离线检查，再接入候选拒绝。**

1. 离线重放归档的 16 个失败前缀，以及其逐次真实提交。核对终点空域，记录第一次空域出现的位置和具体触发提交。这验证能否提前发现已确认阻塞。
2. 重放已有完整有效 MCTS map 的真实提交序列。有效完成的每一个真实前缀都必须通过，尤其覆盖 KMP 的 205 forwarding 解和 NW 的 alias 复用布局。
3. 使用 SAT 正例核对时，先对齐任务图、预处理和节点编号。KMP max=0 的 285 节点可直接核对；NW 的 SAT 原图为 321，MCTS 解析后为 326，不能直接把 321 个位置套到 326 节点上。需构造同图 fixture 或先给额外 route 找到并验证合法布局。
4. 小图测试覆盖：满载源仍能经空邻居输出、满载目标能接收、同源满载 alias 可起路、不同源 alias 不可复用、同 PE 依赖、多个输入分别可达但共同域为空、绕路可行而直连域为空、LS 域耗尽、自环/循环依赖、有向边、本地连接、边界环绕、fanout>8、144 PE 和跨掩码字边界。
5. 用小规模完全合法 placement/routing 延伸的枚举或已知完成序列作独立正例，核对不会误拒。必须包含 routing/alias；只枚举无 route 的 placement 不足以检验安全性。
6. 事务测试：guard 拒绝 Routed trial 后，原 Env 的 placement、容量、alias、addedRoute 和路径保持一致；下一个候选可正常接受；Direct guard 拒绝后仍尝试同 PE Routed；unsupported 配置明确报错。
7. 完成串行/并行、开关传播、CLI 和编译检查后，仅打开第 1 项做 KMP/NW 四互联与 ENNS/hybrid/BM25 八互联完整 mapping 对照。第 2 项和 reward 不同时改动。

各配置至少保持此前每项 10 次的规模，保留每次 seed、耗时最小/最大/均值、routing、成功率和 guard 开销。若要隔离配置变化，可在隔离实验入口为每对试验新随机生成 MCTS/rollout seed，然后同一对使用相同 seed；这是随机配对，不使用手写固定 seed 序列。生产随机默认行为保持原样。若各配置独立新 seed，则按未配对试验报告，不作单变量因果结论。

第 1 项通过验收的最低要求是：已知完整正例零误拒、归档阻塞有解释明确的拒绝证据、原生/独立最终验证通过、默认关闭行为保留。成功率和开销的改善须以完整 mapping 对照结果判断，不预先承诺稳定成功。

## 2. 候选耗尽后的真实前缀回退：保留的后续方向

此项与当前 `--commit-fallback` 区分：后者换当前指令 PE；拟议前缀回退撤销以前已经提交的操作及相关 routing。仅在真实 mapping 协调流程执行，rollout 不做回退。

基本流程：

1. 为真实提交保留受控数量的 checkpoint、当时已尝试动作/模式及新增 forwarding/占槽记录。
2. 当前候选全部失败或 guard 全拒时，利用第 1 项的空域依赖、满载边界和最近消耗记录，定位相关的较早提交。先实现有界回退；边界信息只提供候选定位，不能当成唯一原因或最小冲突集合。
3. 恢复完整 Env：op/PE placement、current_node、alias、current_routepe/current_routepair、addedRoute/route_mapping_list、routingPath/routingNodePair、resolvedPair、maxInst、routing_penalty、配置与动作缓存一致性。
4. 在恢复的同一个前缀下排除已试分支，重新选择并按 Direct→Dijkstra→guard 提交。不能用新 RNG 抽样代替已试分支记录，否则可能循环重走同一个坏前缀。
5. 丢弃与新前缀不一致的树和缓存。并行必须先收齐/清理在途 rollout，不能让旧结果回传到恢复后的树。
6. 为回退深度、总回退次数、搜索/墙钟预算设置明确界限；耗尽时报告启发式失败。有限回退不构成完整性或 100% 成功保证。

最初使用完整 Env checkpoint，不先通过手动减计数“撤销最近 route”：同源 alias 被后续多条依赖复用，简单删除可能破坏其他路径。完整恢复与全量最终 validator 是第一版必要条件。

第 2 项需要单独比较 baseline、第 1 项、第 1＋2 项，记录回退深度/次数、重新搜索量、内存、成功率和最终 routing。当前真实函数的修改规模比第 1 项更大，本轮只记录这个方向，详细事务实现另行设计。

## 建议采用的先后顺序

先完成第 1 项的纯只读检查和离线正/反例验证，再将其接到真实候选提交并做完整 mapping 对照。保留结果后再单独实现第 2 项。两者分别处理“避免提交已证实无法延伸的前缀”和“撤销尚未被必要条件提前发现的坏前缀”。

本方案没有采用固定留一槽、直接收紧原 child 邻域、每步 rollout 精确路由或以经验分数为由硬拒绝。第一版硬拒绝只来自在上述支持模型中成立的必要条件。
