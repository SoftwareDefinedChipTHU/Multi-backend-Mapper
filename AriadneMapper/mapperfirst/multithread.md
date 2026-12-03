# Dynamic CGRA Mapper 多线程重构方案

> 状态：已按“不改串行核心主体”的约束落地第一版（2026-08-02）。  
> 基线：2026-08-01 当前工作区。  
> 范围：只处理 dynamic mapping（`II=1`）；modulo mapping、NCut 和 LDG restart 并行不在本方案范围内。

## 0. 当前落地状态

后续章节保留实施前的风险审计、目标架构和完整演进路线；当前实际落地采用了
对既有单线程代码侵入更小的兼容方案：

- 未修改 `montecarlo.h/.cpp` 和 `Env.cpp` 的权威单线程主体；`clustering.h`
  只删除了失效的 `USETHREAD/USECLUSTER` 编译期宏，cluster 算法主体未改。
  `RunMapper.cpp` 增加 `--threads`、`--cluster` 的 help、解析、校验和显式配置传递。
  并行实现仍集中在 `multithreading.h/.cpp`，新增 `parallel_mcts_v2.h` 与
  `parallel_rollout_executor.h`。
- 不使用 `.ipp`。线程池和并行 MCTS 的声明放在两个新头文件中，实现放在
  `multithreading.cpp` 中。
- coordinator 独占树的 select、EXPAND、ordered commit、BACKUP 和 reroot；
  worker 从只读借用的叶子状态创建私有轻量 `Env` clone，再用独立 RNG 执行
  rollout，clone 开销不再阻塞 coordinator。
- worker pool 为有界、持久、可 join 的阻塞线程池；退出和异常路径均会
  drain/join，不使用 detached thread、忙等、全局任务槽或 `void*` task。
- 每个节点的候选只生成并打乱一次，随后 `pop_back()` 无放回 EXPAND；
  并行在途任务使用单调 job id、virtual in-flight 和按 id 提交。单次搜索的
  pending/result 使用按 job id 直接索引的预分配槽，避免热路径上的 map 分配。
- `--threads 1` 原样进入权威单线程实现；大于 1 才进入并行实现；`II!=1`
  明确降级到原串行路径，不改 modulo mapping。
- 线程数可通过 `--threads N` 设置，CLI 优先于 `ARIADNE_MCTS_THREADS`；cluster
  模式由 `--cluster 0|1` 选择，默认 0。两种模式共用一个 Release exe，分别写
  `.map` 与 `.cluster.map`，并调用各自 validator。其他
  运行时入口为 `ARIADNE_MCTS_INFLIGHT`、
  `ARIADNE_MCTS_ATTEMPTS` 和 `ARIADNE_MCTS_SEED`。threads 未设置或设为 0 时
  自动选择且上限为 4；普通 mapping 默认 in-flight 等于实际 worker 数，HIGHQ
  cluster 在没有显式配置时使用保守窗口 2。实际 worker 数不会超过窗口；并行
  搜索耗尽后最多执行两次独立串行兼容回退。

当前边界：支持“一个 mapper 实例内部的 rollout 并行”和同进程顺序重复调用；
多个完整 `RunMapper` 实例并发仍会受既有全局 `TOPK`、固定输出文件名及
clustering `srand/rand` 影响。共享 `EnvProblemData` 已在 worker 启动前预取可能
插入的 route/loopout 字典项，但由于不能改核心头文件，类型上尚未收紧为
`shared_ptr<const EnvProblemData>`。

### 0.1 最终统一版本验证记录（2026-08-02）

- Windows x64 Release 只需一次构建。`--cluster 0/1` 与 `--threads 0..64` 均由
  同一个 exe 运行时选择；旧 `/p:MapperUseCluster=...` 构建属性已移除。最终交付
  exe 为 427008 bytes，SHA-256：
  `FDD4EAC4095090903C9E560CBE292B64D1BAFAD471FE9D5A1F53537A953F1388`。
- 统一实现以 `threads=4, seed=42, attempts=1` 跑完 CsourceTest mapper
  矩阵：120/120 最终通过，共执行 129 次 attempt，0 timeout、0 validator error。
  9 次额外 attempt 是既有 cluster fallback（`kmp` 4、`nwno` 4、`viterbi` 1）。
- 129 份 attempt 日志均满足 `submitted == completed == received`，未发现重复
  completion、未知 job id 或任务计数错误；模式日志与输出后缀错误均为 0。
  13 份日志进入串行兼容回退，且全部属于 cluster；normal attempt 均未进入回退。
- 同一个 exe 的 14 项 CLI/端到端矩阵全部通过，覆盖 normal/cluster ×
  serial/parallel、默认和自动线程数、空格/等号形式、`averageInst` 模式约束、
  非法值及重复参数。normal 只生成 `.map`，cluster 只生成 `.cluster.map`。
- 最后一次注释同步并重新链接后，又用最终哈希分别执行 normal T4 与 cluster T4
  冒烟：两例 exit 0、validator error 0、任务计数守恒，且输出后缀互斥。
- 从当前源码重新编译的 `quality_estimate_regression`、
  `route_cost_mode_regression` 和 `mcts_state_regression` 均以 exit 0 通过；
  `averageInst` CLI 的 5 个回归也全部通过。
- `threads=1` spot 确认没有并行日志，直接走原串行实现并通过 validator。
  `threads=4, seed=42` 的 atax 并行 spot 独立运行 3 次，map SHA-256 完全一致，
  每次任务计数均为 `18604/18604/18604`，SHA-256 均为
  `A8E1E936B5A61FE1E85F6DE3682A218BBD8B4B65AB0C644621903026315E722B`。

### 0.2 最终性能记录

同一套 120-case CsourceTest 矩阵按 attempt wall time 求和：

| 对比 | 优化后串行基线 | 当前 T4 | 结果 |
| --- | ---: | ---: | ---: |
| 全部 attempt | 448.816 s | 353.775 s | 1.269x |
| map attempt | 266.265 s | 154.478 s | 1.724x |
| cluster attempt | 182.551 s | 199.297 s | 0.916x（慢 9.2%） |

当前并行版对 noncluster map 已有明确收益；cluster 的 13 次内部串行回退抵消了
并行收益，现阶段 cluster 更适合显式使用 `--threads 1`，或在具体图上
profile 后再开启。相对最早归档的 1117.556 s 基线，当前完整矩阵为 3.159x；这个
数字同时包含此前共享只读数据、轻量状态、候选缓存和无放回 EXPAND 等单线程优化，
不能归因于多线程本身。

运行时参数统一前后的同机交替 A/B（同一 `kmp` 配置）为：旧版
`15.453/15.409 s`，统一版 `15.064/14.923 s`；两者提交任务数均为 100504，输出
SHA-256 相同。由此未观察到把 `USETHREAD/USECLUSTER` 改为运行时参数带来的性能
回退；完整矩阵的绝对时间仍会受同时运行负载影响，不宜跨批次直接比较。

确定性边界：显式 seed 能复现未进入兼容回退的并行搜索；既有串行 MCTS 使用
`thread_local random_device`，所以一旦进入串行回退，最终 mapping 不承诺由
`ARIADNE_MCTS_SEED` 完整复现。修复这一点需要给串行核心增加显式 RNG 注入，
不在本次“不改单线程主体”的范围内。

### 0.3 统一 exe 用法

```powershell
# 普通 dynamic mapping
.\mapperRelease.exe --infile graph.dot --cluster 0 --threads 4

# cluster dynamic mapping
.\mapperRelease.exe --infile graph.dot --cluster 1 --averageInst 8 --threads 4

# 强制走权威单线程主体
.\mapperRelease.exe --infile graph.dot --cluster 0 --threads 1
```

`--cluster` 默认 0；`--threads` 的 0 表示自动选择，1 表示串行，2–64 表示并行
worker 数。为了兼容旧脚本，构建目录可保留 `mapRelease.exe` 和
`clusterRelease.exe` 文件名，但它们是同一二进制的别名，不再代表两种构建；
新脚本应显式传 `--cluster`。旧 `/p:MapperUseCluster=0|1` 已弃用且不再生效。

## 1. 最终结论

以下第 1–14 节保留实施前的审计和演进依据。实施前的 `multithreading.cpp`
不适合在原结构上继续补锁，也不能把当时 `clustering.h` 中的 `USETHREAD`
直接改成 1。旧代码同时维护了
另一套 `MULNode/MULMonteCarloTreeSearch`，已经与当前正确的串行 MCTS
发生算法分叉，并存在确定性的任务槽复用 UAF、detached worker 跨代访问、
全局状态互相干扰、错误成功返回和绕过 validator 等问题。

推荐重构为：

**单写 MCTS 树 + 一个持久、可 join 的 rollout worker pool + 有界异步流水线。**

- coordinator 是树的唯一写者，独占 `TREEPOLICY`、候选缓存、无放回
  `EXPAND`、virtual in-flight、`BACKUP`、重根和树释放。
- worker 只拿一个独占的轻量 `Env` clone 执行 rollout，不接触 `Node`、
  parent、children、输出文件或 validator。
- worker pool 在一次 `find_solution()` 开始时创建，在所有 mapping step 的
  `best_action()` 之间复用，结束时 stop、drain、join。
- 串行和并行只保留一套 `MonteCarloTreeSearch/Node` 和一套 reward、终止、
  validator/finalizer 语义；`threads=1` 就是基准串行实现。
- 现有 `MULNode/MULMonteCarloTreeSearch` 在新路径通过全部门禁后删除，
  不再维护第二套算法。

这套结构能直接利用已经完成的共享 ProblemData、轻量 `envCopy()`、
实例级 legal-action cache 和无放回 EXPAND，同时把同步范围限制在线程池队列，
不需要给树上的每个节点加锁。

## 2. 为什么现有实现不能直接启用

### 2.1 P0：并发正确性和生命周期

| 问题 | 源码证据 | 实际后果 |
| --- | --- | --- |
| task slot 提前归还 | simulation worker 在 `multithreading.cpp:231-237` 先把槽放回 `freeNums`，最后才读取并删除 `t->arg`；expand worker 在 `:314-321` 同样处理。槽会在 `:938-951`、`:984-997`、`:1116-1128` 被立即覆盖 | 旧 worker 可能删除新任务的参数，形成 UAF、double-free 和旧参数泄漏 |
| detached worker 跨搜索代际 | worker 在 `:247-257`、`:328-338` detach；每次 UCT 又在 `:827-852` 重建同一组全局 mutex/CV/queue；退出仅等待 `:876-883` 的 idle 标志 | idle 在线程真正返回前已置 1（`:238-244`、`:320-325`）。下一次把 `killed` 重置为 0 后，旧 worker 可能继续消费新队列，并访问正在重建的同步对象 |
| 进程级全局池不可重入 | `killed`、task pool、free set、结果 vector 在 `:14-25`、`:131-159`、`:404-408` 都是全局对象 | 两个 mapper/MCTS 实例会相互 clear、kill、复用任务槽，外层 attempt 也不能安全并行 |
| shutdown 不会可靠 drain | UCT 到达 `moves == budget` 后直接 `killed=1`（`:866-883`）；worker 使用 nonblocking pop，队列、在途任务和已完成结果没有统一状态机 | 任务可能未执行或未提交，virtual visits 可能不回滚；随后的手工 GC 会和 worker 竞争释放对象 |
| 忙等代替阻塞协议 | `:186-190`、`:268-272`、`:879-881`、`:1027-1029`、`:1143-1145` | 空队列和等待结果持续占 CPU；线程越多越容易把 mapping 主线程挤慢 |
| 异常和创建失败无协议 | `thrd_create`、mutex/CV 初始化的返回值未检查；`t->func()` 在 `:195`、`:277` 外没有 catch | worker 异常可能 terminate；任务槽、完成计数和结果永久丢失，主线程可能死等 |

`done_t` 也没有形成屏障：`done_init` 在 `multithreading.cpp:829,838`
被注释，而 worker 仍在 `:196,280` decrement。因此它既不能表示任务完成，
也不能替代 join/drain。

### 2.2 P0：线程版和串行版已经不是同一个算法

当前正确性基准必须是 `montecarlo.cpp` 的串行路径，而不是旧 `MUL*` 路径。

| 分叉 | 线程版 | 当前串行版 |
| --- | --- | --- |
| 容量不足返回值 | `multithreading.cpp:1262-1266` 返回 1，调用方把 1 当成功 | `montecarlo.cpp:328-331` 返回 0 |
| 第一个 placement | `multithreading.cpp:1283-1287` 强制放到 `CGRA_size-1` | `montecarlo.cpp:349-352` 对应代码已禁用 |
| reward | `multithreading.cpp:720-813` 使用旧公式，`THETA` 还是串行值的 3 倍 | `montecarlo.cpp:223-263` 包含当前 quality 和 distribution penalty |
| 候选与 EXPAND | `multithreading.h:141-160`、`multithreading.cpp:588-629` 反复计算候选并随机重抽；`tried_num` 从未递增 | `montecarlo.cpp:106-140` 使用缓存候选并无放回扩展 |
| 输出与验证 | `multithreading.cpp:1357-1433` 直接 dump/返回成功 | `montecarlo.cpp:22-90,477-487` 统一执行 dynamic/cluster validator、写出和 finalization |
| `forget=0` | `multithreading.cpp:1329-1333` 只替换 state，保留旧 children/action | `montecarlo.cpp:429-447` 正确重根并释放兄弟 |

因此即使把内存竞态全部补掉，现有线程版也会改变搜索质量、动作决策和成功判据，
无法作为串行算法的并行实现。

### 2.3 P1：调度、随机性和性能问题

- `TREEPOLICY` 用瞬时 `idle_count()` 决定是否消费结果，而不是维护明确的
  pending 数（`multithreading.cpp:1024-1069,1142-1150`）。
- `:912,1087` 的 `|| 1` 永久打开分支，`:1142` 的 `&& 0` 永久关闭分支，
  原调度约束实际上已经失效。
- `moves` 只在普通结果提交时增加（`:1247`）；成功分支 `:1172-1177`
  不早停、不计数，还泄漏 rollout state、临时节点、result 和 backup。
- 结果的 `seq` 实际是会复用的 task-slot 编号，不是单调 job id；结果按 OS
  完成顺序 `push_back`，无法定义可重复的 winner。
- `srand(time(0))` 在 `:700-701,906` 反复重置全局 RNG，同一秒的选择高度相关，
  并破坏多实例可重入性。
- worker 启动参数在 `:251-255,332-336` malloc 后从不释放；
  `RunMapper.cpp:133-145` 创建的 `MULMonteCarloTreeSearch` 从不 delete，类也没有
  析构；`garbageCollect()` 在 `:429-557` 依赖大段手工 raw-pointer 删除。
- `MULNode(Env*)` 会隐式 clone 再 delete 入参（`multithreading.h:73-90`），
  `node_copy()` 又先 clone 一次（`:92-103`），一次 EXPAND 会产生多余的连续
  `envCopy()`。
- 队列容量、EXPAND 线程和 rollout 线程被固定为 16/2/2
  （`multithreading.h:11-15`），没有硬件、自适应或 CLI 缩放入口。
- 线程版用 `clock()` 统计时间（`multithreading.cpp:1270-1353`）；多线程下它
  可能累计进程 CPU 时间，不能作为 wall-time 加速比。

### 2.4 共享数据还需要真正冻结

`Env::envCopy()` 已经共享 ProblemData 并复制私有 mapping state/cache
（`montecarlo.h:583-611`），这非常适合并行 rollout。但目前
`EnvProblemData` 仍是可写对象，并通过 public 非 const 引用和 `TaskNode*`
暴露（`montecarlo.h:379-451`）。此外 route 路径用
`myutil.dic_task_ch["route"]`/`["loopout"]` 读取共享 map
（`Env.cpp:561,566,791,796`）；`operator[]` 在 key 缺失时会写 map。

线程池启用前必须建立 freeze 边界：parse、cluster、cutting 和图变换完成后，
rollout 只能拿 `shared_ptr<const EnvProblemData>`；共享字典使用 `.at()` 或预先
缓存的 opcode，禁止 worker 触发任何共享写入。

## 3. 架构取舍

| 方案 | 决策 | 原因 |
| --- | --- | --- |
| 修补现有双池 `MUL*` | 拒绝 | 生命周期和算法语义同时损坏，补锁后仍有两套实现长期漂移 |
| 并行 EXPAND | 拒绝 | 当前 EXPAND 已是“缓存候选 + clone + 单步”，任务太细；它直接修改 children/action，收益小而同步风险高 |
| 多线程共享树、节点细锁 | 暂不采用 | 高频 selection/backup 会争锁；当前 parent/raw tree pruning 使锁顺序、UAF 和重复 EXPAND 很难证明 |
| root/portfolio parallelism | 仅后期可选 | 独立树安全，但固定总预算会被切碎、重复探索且内存按线程放大；不能和 leaf pool 默认嵌套 |
| 单写树 + 并行 rollout | **采用** | rollout 是重任务；树无并发写入；能直接复用当前正确算法和轻量 Env clone |

目标结构：

```text
                         ┌─────────────────────────────┐
                         │ MCTS coordinator（唯一树写者） │
                         │ select / EXPAND / reserve   │
                         │ commit / BACKUP / reroot    │
                         └──────────────┬──────────────┘
                                        │ owned RolloutJob
                              bounded job queue
                                        │
                    ┌───────────────────┼───────────────────┐
                    ▼                   ▼                   ▼
              rollout worker 0    rollout worker 1    rollout worker N
              private Env + RNG   private Env + RNG   private Env + RNG
                    └───────────────────┼───────────────────┘
                                        │ RolloutOutcome
                              bounded result queue
                                        │
                         coordinator ordered commit/finalize
```

## 4. 并发与所有权契约

| 对象 | 所有者 | worker 可见性 | 允许的写入者 |
| --- | --- | --- | --- |
| `EnvProblemData` | shared owner | `shared_ptr<const ...>` | freeze 后无人写 |
| MCTS root/tree/children/action/stats | `MonteCarloTreeSearch` | worker 不可见 | coordinator 唯一写 |
| tree-node `Env` | 对应 Node | worker 不直接访问 | coordinator；提交 job 前只 clone |
| rollout `Env` | `RolloutJob`/worker | 独占 | 当前 worker |
| `PendingSimulation` path | coordinator | 不可见 | coordinator |
| RNG | coordinator selection RNG 或 job-local rollout RNG | 不共享 | 各自所有者 |
| 成功 mapping state | `RolloutOutcome` 转移给 MCTS | 完成后只由 coordinator 使用 | coordinator |
| validator、dump、quality print | coordinator | worker 禁止调用 | coordinator |
| job/result queue | `RolloutExecutor` | 通过阻塞 API | 队列内部 mutex 保护 |

重要约束：

1. worker 永远不保存 `Node*`、parent 或 children 指针。
2. coordinator 的 `simulation_id -> PendingSimulation{leaf,path}` 表保留树侧信息。
3. `best_action()` 返回、重根或释放树之前，必须满足 queue empty、active=0、
   pending=0、所有 virtual in-flight 已回滚。
4. 所有状态使用明确的 move ownership；新代码不允许 `void*`、隐式 delete
   入参或“谁最后看到谁 delete”的协议。
5. 一个 executor 属于一个 MCTS 实例，不使用文件级全局 queue、stop flag、
   result vector 或 task pool。

长期应把 `Node::state`、children 和成功 map 改成 `std::unique_ptr`，parent 保留
non-owning 指针。首阶段可以暂时保留 coordinator 内的 raw Node 树，但绝不能把
这些指针发送给 worker。

## 5. 建议接口

项目当前没有显式 C++20 配置，因此首版使用 C++14/17 都可用的
`std::thread + std::mutex + std::condition_variable`，不依赖 `std::jthread`。

```cpp
struct ParallelMctsOptions {
    unsigned workers = 1;
    unsigned max_in_flight = 1;
    std::uint64_t seed = 0;
    bool deterministic_commit = true;
};

enum class RolloutOutcomeKind {
    Completed,
    Solution,
    Blocked,
    Canceled,
    Failed
};

struct RolloutJob {
    std::uint64_t search_epoch = 0;
    std::uint64_t simulation_id = 0;
    std::uint64_t seed = 0;
    PlacementMode initial_mode = PlacementMode::Direct;
    PlacementMode steady_mode = PlacementMode::Direct;
    std::unique_ptr<Env> state;
};

struct RolloutOutcome {
    std::uint64_t search_epoch = 0;
    std::uint64_t simulation_id = 0;
    RolloutOutcomeKind kind = RolloutOutcomeKind::Failed;
    MappingStatus status = MappingStatus::Blocked;
    signed int routing_penalty = -1;
    double reward = 0.0;
    std::unique_ptr<Env> solution;
    std::exception_ptr error;
};

struct PendingSimulation {
    Node* leaf = nullptr;                 // coordinator-only
    std::vector<Node*> reserved_path;     // coordinator-only
};

class RolloutExecutor {
public:
    explicit RolloutExecutor(const ParallelMctsOptions& options);
    ~RolloutExecutor();                   // close + stop + join

    void submit(RolloutJob job);
    RolloutOutcome wait_one();
    void request_stop();
    void drain();

    RolloutExecutor(const RolloutExecutor&) = delete;
    RolloutExecutor& operator=(const RolloutExecutor&) = delete;
};
```

线程池必须满足：

- job queue 有界，默认 capacity 为 `max_in_flight`。
- result queue 至少能容纳全部 in-flight 结果，避免 worker 因结果队列满而和
  coordinator 相互等待。
- 所有 CV wait 都带 `closed/stopping/not_empty/not_full` predicate，不忙等。
- worker loop catch 所有异常，写入 `exception_ptr`，并且每个已接受 job 恰好
  发布一个 outcome。
- 部分线程创建失败时，停止并 join 已创建的线程，再向调用方报告失败。
- destructor 绝不 detach；无论成功、early success、异常还是 mapper 失败，
  都必须有界退出。

`RunMapper.cpp` 不再使用 `USETHREAD` 编译期分支；运行时依据 options 快照选择
权威串行实现或并行 facade。长期统一接口可类似：

```cpp
ParallelMctsOptions options;
options.workers = cli_threads;
options.max_in_flight = std::max(1u, 2u * cli_threads);
options.seed = actual_seed;

MonteCarloTreeSearch search(root, options);
const int result = search.find_solution(...);
```

首版新增 CLI：

- `--threads <n>`：`0` 为自动选择，`1` 强制权威串行路径，`2..64` 为并行
  rollout worker 数；未指定时读取 `ARIADNE_MCTS_THREADS`，环境变量也未指定时
  自动选择。
- `--seed <uint64>`：未指定时生成一次随机 seed，但必须把实际值写入日志。
- `--deterministic-parallel`：测试/复现模式，按 simulation id 提交结果。

不建议把 expand threads 暴露给正式用户；EXPAND 固定由 coordinator 执行。

## 6. 搜索算法

### 6.1 authoritative serial semantics

先把 `montecarlo.cpp` 当前行为定为唯一语义：

- `TREEPOLICY/EXPAND/BESTCHILD` 只保留一份。
- rollout 和 reward 从 `montecarlo.cpp:189-263` 抽成一个可同时被串行和 worker
  调用的 `run_rollout()`。
- `threads=1` 仍调用同一 `run_rollout()`，不经过另一套兼容算法。
- 成功结果最终统一进入 `montecarlo.cpp:22-90` 的 validator/finalizer；worker
  不直接 dump 文件。

### 6.2 异步 leaf pipeline

一次 `UCTSEARCH(budget)` 的 coordinator 逻辑：

```text
submitted = committed = canceled = 0
pending = {}

while committed < budget and no committed solution:
    while submitted < budget and pending.size < max_in_flight:
        leaf, path = TREEPOLICY + coordinator-only EXPAND
        reserve_virtual_in_flight(path)
        id = next monotonic simulation id
        pending[id] = {leaf, path}
        submit(job{id, clone(leaf.state), derived_seed(id), modes})
        submitted++

    outcome = wait_one()
    buffer outcome by simulation id when deterministic mode is enabled

    for each outcome now eligible to commit:
        record = pending.erase(outcome.id)
        release_virtual_in_flight(record.path)
        if outcome.failed:
            stop, drain, propagate error
        else if outcome.solution:
            transfer solution ownership, stop issuing new jobs
        else:
            BACKUP(record.leaf, outcome.reward)
        committed++

if early solution or error:
    cancel queued jobs, collect one terminal outcome per submitted job
drain until pending == 0 and executor active == 0
return solution or BESTCHILD(root, 0)
```

`sim_num` 的定义保持清晰：无 early success 时，最多提交且恰好 commit `budget`
个 rollout；early success 时必须满足：

```text
submitted == committed + canceled
pending == 0
sum(node.in_flight) == 0
```

不能再用“worker 是否刚好 idle”推测任务是否完成。

### 6.3 virtual in-flight

coordinator 连续提交多个 rollout 时，前一个结果尚未回来。如果完全忽略在途任务，
多个 job 会集中选择同一条路径。给 `Node` 增加 coordinator-only 的
`in_flight`（不需要 atomic）：

```text
effective_visits = visits + in_flight
effective_reward = reward - virtual_loss * in_flight
```

selection 使用 effective 值；提交时沿 path `in_flight++`，commit、cancel、异常时
沿同一路径恰好 `--`。建议先用同步 wave 验证语义，再启用异步和 virtual loss；
virtual loss 参数通过统计测试确定，不在第一版拍脑袋改变 reward 尺度。

### 6.4 early success 和确定性 winner

- deterministic 模式按 simulation id 顺序 commit；即使 id=8 先完成，也要等
  id<8 的结果到齐。第一个按 id 提交的成功结果获胜。
- production 可提供 completion-order 模式追求吞吐，但必须明确它是随机搜索策略，
  不能用于固定 seed 的 exact regression。
- 一旦决定 winner，停止提交新任务；已提交任务要 cancel/drain，不能在 worker
  尚持有 Env 时重根或释放树。
- worker 在每次 rollout step 检查实例级 stop flag，以缩短取消延迟。

### 6.5 RNG

当前 `Env.cpp:169-183` 和 `montecarlo.cpp:11-20` 使用由 `random_device`
初始化的 thread-local RNG，旧线程版还调用全局 `srand/rand`。新设计必须显式传 RNG：

```text
job_seed = splitmix64(base_seed ^ hash(mapping_step, simulation_id))
```

- coordinator selection 有自己的 RNG。
- 每个 rollout job 根据稳定 id 得到独立 RNG，随机序列与它被哪个 worker 执行无关。
- `Env::next_state(mode)` 增加接收 RNG 的重载，worker 禁止隐式访问全局 RNG。
- 日志记录 base seed、worker 数、budget 和 commit 模式。

### 6.6 自适应串行旁路

worker pool 持久存在，但不代表每个 decision 都必须并行。以下情况直接在
coordinator 上调用同一个 `run_rollout()`：

- `workers == 1`；
- `budget < 2 * workers`；
- 剩余 mapping step 很少、实测 rollout 粒度不足以覆盖 queue/clone 开销。

短图不要求加速，避免 `get_tanh/histogram` 被线程调度拖慢。阈值必须由计时指标
决定，不应直接硬编码成未经验证的 node 数。

## 7. 静态数据 freeze 和状态复用

在 `RunMapper.cpp` 完成 parse、cluster、cutting、`adoptTaskGraphNodes()` 和 mapping
数组 resize 后，建立搜索 freeze 点：

1. 将 ProblemData 发布为 `shared_ptr<const EnvProblemData>`。
2. worker 可读 `cgra_type/lspe/opnodes_list/connectionPEs/opcode`，不可调用
   `reset()`、`constructConnectionPE()`、`adoptTaskGraphNodes()` 或修改 `sc`。
3. 动态字段 `op_mapping_list/pe_mapping_list/route records/alias/cache/current_node`
   保持 Env 实例私有。
4. 所有共享 lookup 使用 const `find/at`，不使用 `operator[]`。

首版每个 job 拥有一个 `envCopy()`，先保证正确性。后续若 profile 表明 allocator
仍是热点，再为每个 worker 增加可复用 scratch Env，通过 `copy_mutable_state_into()`
复用 vector capacity；不能在第一版引入又一套不清楚的对象池所有权。

## 8. 文件级落地清单

| 文件 | 计划修改 |
| --- | --- |
| `multithreading.h/.cpp` | 删除旧 C11 双池、全局 task slot、`void*` task 和 `MUL*` 搜索；只保留 RAII `RolloutExecutor`、阻塞队列和 worker loop |
| `montecarlo.h` | 增加 `ParallelMctsOptions`、job/outcome、Node `in_flight`；逐步把 state/children/map 改为 `unique_ptr` |
| `montecarlo.cpp` | 抽取唯一 `run_rollout/reward`；把 UCT 改成 coordinator pipeline；保留唯一 finalizer |
| `Env.cpp` / `montecarlo.h` | 给 rollout 显式传 RNG；freeze ProblemData；共享查表改为 const；可选 scratch-state copy API |
| `RunMapper.cpp` | 删除 `USETHREAD/USECLUSTER` 编译期判断；解析 `--threads/--cluster`；传递不可变 options 与 mode |
| `clustering.h` | 移除两个运行模式宏；dynamic parallelism 和 cluster 选择改为运行时参数，II!=1 强制 serial |
| `mapperfirst.vcxproj` | 移除线程和 cluster 构建分叉；一个 Release 配置包含两个运行时模式；加入新增头文件/测试 target |
| `tests/` | 增加 pool、parallel MCTS、determinism、failure injection、reuse stress 测试 |
| `CsourceTest` harness | 增加 threads、seed 维度和线程指标，但沿用当前严格 validator/output 判据 |

## 9. 分阶段实施

### Phase 0：冻结串行语义和测量基线

- 增加显式 seed，并让 selection/rollout 接受 RNG。
- 记录 serial 每个 simulation 的 selected leaf、action、reward、status（测试模式）。
- `threads=1` 跑现有三个 unit 和 CsourceTest 全矩阵。
- 保存当前性能基线：最近完整回归中，60 个 `mapRelease` attempt 累计
  266.265 s；`kmp/nwno` 是主要重图。

退出条件：固定 seed 的串行结果可重复；validator 和当前 120-case 结果不回退。

### Phase 1：合并算法，隔离旧 `MUL*`

- 抽取唯一 `run_rollout()` 和 reward evaluator。
- serial MCTS 先使用新返回结构体，删除 `StepChoice -> std::map` 的线程兼容依赖。
- 所有成功映射统一走同一个 finalizer。

退出条件：新 `threads=1` 与 Phase 0 同 seed 的 action/reward/status trace 一致。

### Phase 2：RAII pool，同步批量 leaf

- 实现一个 worker pool，不实现 EXPAND pool。
- 每批由 coordinator 选择最多 W 个 leaf，提交后 `wait_all`，按 id 顺序 BACKUP。
- 加入 exact-once、close、异常传播和反复创建/销毁测试。

退出条件：ASan/TSAN/压力测试无错误；任务计数守恒；threads=1/2/4 均无挂起。

### Phase 3：异步流水线

- 加 `max_in_flight`、PendingSimulation、ordered commit buffer。
- 加 coordinator-only `in_flight` 和可回滚 virtual loss。
- early success、异常和 stop 都统一 drain。

退出条件：pending/in_flight 永远归零；固定 seed+固定线程数重复结果一致；性能门槛达标。

### Phase 4：所有权和 const freeze

- Node/Env/map 改为 `unique_ptr`，ProblemData 改为 const shared owner。
- 删除共享 map 的非 const lookup。
- 删除手工 `garbageCollect()` 和所有 legacy `MUL*` 代码。

退出条件：两个 MCTS 实例可在同一进程并行运行，互不影响；1000 次 reuse stress
无内存增长、无泄漏、无 worker 残留。

### Phase 5：可选的 attempt portfolio

只有 leaf parallelism 稳定后，才评估并行独立 `rangesNum`。必须有统一 CPU budget，
禁止默认与 rollout pool 嵌套导致 `attempts * workers` 过度订阅。

## 10. 测试方案

### 10.1 新增单元/压力测试

1. `tests/thread_pool_regression.cpp`
   - queue cap={1,2,3,16}；workers={1,2,4,8}；task 数覆盖
     0、1、Q-1、Q、Q+1、10Q。
   - 每个 job id 恰好一次，断言
     `submitted == completed + canceled`、无重复 result、close 后 active=0。
   - 随机短延迟，累计至少 100 万 task。

2. `tests/mcts_parallel_regression.cpp`
   - 复用 `tests/mcts_state_regression.cpp` 的 synthetic Env。
   - 检查静态问题共享、mutable state 隔离、动作无重复、
     `action.size()==children.size()`、父状态不变、完成 rollout 数等于 budget。

3. `tests/mcts_parallel_determinism.cpp`
   - 固定 input/seed/thread count 连跑 20 次。
   - 比较规范化 placement、route records、maxInst 和 action/reward trace；排除时间文本。

4. `tests/mcts_parallel_failure_injection.cpp`
   - 在线程创建、Env clone、rollout、result publish、validator、mapping write 注入失败。
   - 用 barrier 强制逆序完成、queue 满时 cancel、worker 忙时 stop。
   - 每例必须有界退出、join 全部 worker、无部分输出、错误码稳定。

5. `tests/mcts_parallel_reuse_stress.cpp`
   - 同进程连续构造/销毁 search 1000 次。
   - 同时运行两个独立 MCTS 实例，验证无全局 kill/queue/result 干扰。

现有 `quality_estimate_regression`、`route_cost_mode_regression` 和
`mcts_state_regression` 必须对 threads=1 和 parallel evaluator 参数化复用。

### 10.2 race、内存和锁工具

- 把 `RolloutExecutor + synthetic MCTS core` 保持为无 `windows.h`、无 Gurobi 的
  平台中立 target，在 WSL/Linux 用 clang ThreadSanitizer 跑 unit/stress。
- Windows x64 Debug/RelWithDebInfo 使用 MSVC ASan 抓 UAF/OOB/double-free。
- Windows 再用 Application Verifier + pageheap/Locks/Handles；若环境具备 Intel
  Inspector，用它做 race/deadlock 扫描。
- VS Concurrency Visualizer 用于观察利用率、queue wait 和 coordinator stall，
  不能替代 race detector。

### 10.3 CsourceTest 门禁

PR smoke：

- nomerge 的 `{get_tanh, atax, fft, kmp, nwno, viterbi}`；
- 同一个 exe 的 `--cluster {0,1}` × `{piecewise, smooth}`；
- threads={1,4}、seed=42；
- 继续只用 `II=1`。

Nightly：

- 现有 15 benchmark × merge/nomerge × piecewise/smooth × map/cluster，
  即每组 threads/seed 120 个主配置；
- threads={1,2,4,8}、seed=42；
- cluster 保留 kmp/nwno/viterbi 的既定 `averageInst=2` fallback；
- 每例继续要求 exit=0、非空新 map、route mode 日志、所有 validator=0、
  `validation success!`、`Successfully mapped!`、无 timeout。

Weekly stochastic：

- `{atax, fft, mergesort, viterbi, kmp, nwno}`，merge，两个 route mode、两个运行时模式；
- threads={1,best}，使用同一组 30 个固定 seed 做配对比较；
- 同时跑 sanitizer 和 reuse stress。

## 11. 可观测性

使用 `std::chrono::steady_clock`，至少记录：

```text
[mcts] threads=4 seed=42 budget=300 max-inflight=8 deterministic=1
[mcts] submitted=300 committed=300 canceled=0 peak-inflight=8
[mcts] select-ms=... clone-ms=... rollout-worker-ms=...
[mcts] coordinator-wait-ms=... backup-ms=... wall-ms=...
[mcts] queue-high-water=... worker-utilization=...
```

默认只打印 search 汇总；逐 simulation trace 只在测试/调试模式启用。需要区分：

- search-only wall time；
- parser/cluster/finalizer 时间；
- end-to-end mapper wall time。

否则 cluster 预处理或 I/O 会掩盖 rollout 并行的真实收益。

## 12. 验收门槛

### 12.1 硬正确性门槛

- crash、assert、hang、timeout、sanitizer/race 报告均为 0。
- 任何成功结果都必须通过 `validateDynamicMapping` 或
  `validateClusterMapping`；false-positive success 零容忍。
- 每次搜索满足任务计数守恒；drain 后 queue empty、active=0、pending=0、
  所有 Node `in_flight=0`。
- 固定 seed + 固定 thread count 连跑 20 次，deterministic 模式结果完全一致。
- threads=1 与 authoritative serial 在同 seed 下 action/reward/status 一致。
- 两个 MCTS 实例并发执行互不干扰。

统计质量门槛（允许不同线程数得到不同合法 mapping 时）：

- 30 个配对 seed 中，parallel 成功率最多比 threads=1 少 1 次。
- median maxInst、route-PE 数和规范化 quality 不恶化超过 5%；p90 不恶化超过 10%。

### 12.2 性能门槛

每个配置 2 次 warm-up + 7 次 timed，随机化 thread count 执行顺序，比较 median，
同时报告 p90/MAD 或 bootstrap 95% CI。

- 新引擎 threads=1 相比旧串行：heavy 几何平均回退不超过 10%，任何单例不超过 15%。
- heavy search-only：T2 至少 1.30x，T4 至少 1.80x，T8 至少 2.20x。
- 自动选择的最佳线程数相对旧串行至少 2.0x。
- quick 图不强求加速，但回退不能超过 15%；完整 120-case wall time不得回退。
- T8 peak private bytes 不超过 T1 的 2.5x。
- 同进程重复 100 次后，private bytes 漂移小于 `max(5%, 16 MiB)`。
- pool shutdown p99 小于 1 秒，取消路径小于 2 秒。

这些是“允许默认开启”的门槛，不是预先承诺。如果只通过正确性而没有达到性能线，
保留 `--threads 1` 默认值，继续依据 select/rollout/queue 指标优化，不用增加锁复杂度
换取表面并行。

## 13. 上线和回滚策略

1. `--threads` 初始默认 1；parallel 只显式 opt-in。
2. 新引擎 threads=1 和 threads>1 使用同一代码路径，禁止重新引入编译期算法分叉。
3. 已删除 `USETHREAD`；未通过门禁的并行策略只通过 `--threads 1` 回退，不重新引入编译期路径。
4. 达标后先在 heavy noncluster HIGHQ 用例启用自动线程数，再扩大到完整 dynamic mapping。
5. modulo/II>1 遇到 `--threads > 1` 时明确降级为 1 并打印原因，不改变 modulo 行为。
6. 回滚只需把运行时 worker 数设为 1，不需要切换另一套 MCTS 实现。

## 14. Definition of Done

- [ ] 代码中只剩一套 Node/MCTS/reward/finalizer 语义。
- [ ] 不再存在 detached worker、全局 queue/pool/killed、busy wait 或 `void*` task。
- [ ] ProblemData 在 worker 启动前冻结为只读。
- [ ] 每个 job 和 result 有单调 id、明确 ownership 和 exactly-once 状态。
- [ ] early success、异常、取消和正常结束都 drain/join，并回滚 in-flight。
- [ ] threads=1 固定 seed 对齐串行基线。
- [ ] 新增 pool/parallel/determinism/failure/reuse 测试全部通过。
- [ ] sanitizer/race/Verifier 报告为 0。
- [ ] CsourceTest 120/120 通过，0 validator error、0 timeout。
- [ ] 达到性能和质量门槛后才允许把 parallel 改为默认。
