# MCTS 已实现优化与开关

此清单更新至 2026-10-07，覆盖普通、cluster、串行及并行入口。它列出已实现的功能；`opt.md` 和 `multithread.md` 中的后续设想需要分别验证其实施状态。

| 功能 | 实现与行为 | 默认/范围 |
|---|---|---|
| 共享 ProblemData、轻量 Env 克隆 | 图、拓扑、opcode、clustering 静态数据共享；placement、routing、alias 和动作缓存分别复制 | 串行与并行 |
| 热循环移除单元素 map | rollout 使用明确的 action/state 返回类型 | 串行与并行 |
| 合法动作缓存 | Direct/Routed 分别缓存，真实状态或拓扑变化时失效 | 串行与并行 |
| 无放回扩展 | 保留实际 PE 编号，每个状态的候选不重复扩展 | 串行与并行 |
| 持久 rollout pool | coordinator 独占树；worker 使用私有 Env 与 RNG；任务有界、按 job id 提交，退出 drain/join | `--threads 1` 串行；`2..64` 并行；`0` 自动 |
| 统一普通与 cluster 入口 | 一个 exe 使用 `--cluster 0/1`；普通输出 `.map`，cluster 输出 `.cluster.map`，各自验证 | 默认普通 |
| HIGHQ 与路由代价 | 保留 `--highq-only` 和 `--route-cost-mode piecewise/smooth`，克隆保留配置 | 默认 piecewise；HIGHQ-only 需显式打开 |
| 自动 reward 宽度探索系数 | `--autoB` 按解析后的图、质量组和容量计算保守 B，缓存为每棵树的探索系数；HIGHQ/LOWQ 分别计算，独立于 smooth | 默认关闭；普通、II=1，串行/并行，无额外 PE 数限制；见 MCTS_AUTO_B.md |
| 质量统计按 op_num 索引 | 长边预处理改变列表顺序时，质量统计仍读取对应操作的真实 placement | 串行与并行 |
| alias routing 插入修正 | 路径起点和终点不重复创建 forwarding；普通 II=1 按源操作＋PE 复用 alias，节点账本与容量统一更新；不同源值和 cluster bundle 分别计费 | 默认生效，串行与并行；详见 MCTS_ALIAS_ROUTING.md |
| Direct 候选筛选修正 | 移除 child 数必须不大于空闲邻居数量的误剪枝；保留容量、存储类型和已放置父子节点连接限制 | 默认生效 |
| 路由失败即停止 rollout | `routing_penalty<0` 不再继续模拟后面的操作 | 默认生效，串行与并行 |
| 每步真实路由 rollout | `--rollout-routing` 调用真实路由；不加入候选回退 | 默认关闭；支持普通和 cluster |
| Child 共同邻域与容量前瞻 | `--child-lookahead` 计算已放置父子约束的共同候选域及子集容量；仅调整 preferred，不删除其余合法动作；不额外调用 Dijkstra | 默认关闭；普通、II=1；PE 数无额外 64 限制 |
| 动态 PE 掩码 | 首个 64 位字内联，更多 PE 使用附加字，入/出邻域和存储 PE 掩码共享 | 已覆盖 81/100/144 PE 与跨字边界 |
| 真实落子候选回退 | `--commit-fallback` 保留首选 PE，再按已扩展动作平均分和剩余合法候选尝试；每个 PE 先直连，再在同一原状态副本上 Dijkstra，再换 PE | 默认关闭；普通、II=1；只在真实落子启用 |
| 真实提交前沿检查 | `--frontier-guard` 在候选实际路由后检查总/LS 容量及全部剩余前沿的乐观可达域，失败丢弃副本并继续候选；检查自身不调用 Dijkstra | 默认关闭；要求 `--commit-fallback`；普通、II=1、单位权重；串/并行，无额外 PE 上限；见 MCTS_FRONTIER_GUARD.md |
| 剩余连接容量估计 | `--remainestimate` 将可证明的必经门口容量不足加入 frontier guard，并在未完成 rollout 结束后按保守余量施加 `[0,1]` 的 reward 惩罚；autoB 宽度相应增加 1；无新增 Dijkstra | 默认关闭；自动启用 guard 和 commit-fallback；普通、II=1、单位权重，串/并行，无额外 PE 上限；见 [MCTS_REMAINESTIMATE.md](MCTS_REMAINESTIMATE.md) |
| 真实提交前缀回退 | `--backtrack N` 保留最近最多 N 个提交前 Env 与已试 PE/模式；当前候选耗尽后恢复较早前缀，释放旧树并重选，历史满时淘汰最旧快照 | 默认 `0` 关闭；正数自动启用 commit-fallback；普通、II=1、单位权重、串/并行；见 MCTS_BACKTRACK.md |
| 间隔保存前缀 stridedback | `--backtrack N --stride S` 按初始前缀及每隔 S 次真实提交保存，最多 N 个；失败直接跳到采样点并完整撤销中间动态状态，采样网格不受重试影响 | 默认 stride=1 延续逐步回退；S>1 为 stridedback；N=0 时 stride 不启用回退，串/并行；见 MCTS_BACKTRACK.md |
| 回退事务与重新建树 | 失败尝试丢弃其 Env、路由与 alias；成功才提交；恢复候选、历史前缀或模式变化时丢弃过时子树。并行先完成全部在途工作，再由 coordinator 执行 | rollout/树扩展均不重试 |
| `--max 0` | 两个 fanout 拆分入口均跳过拆分；保留原始高扇出，长边预处理与映射 routing 继续按原配置执行 | 默认仍为 `--max 4` |
| 完整 mapping 验证 | 检查原操作、依赖、路由网络、alias、存储 PE 和全部 `addedRoute` 占用。外部检查支持 alias 路径从已有转发点开始的语义 | 普通/cluster 使用各自 validator |
| 构建依赖 | Makefile 生成并加载 `.d`，头文件变化会重新编译对应 cpp；Visual Studio 列出新头文件 | Makefile 与 VS 工程 |

开关会随 Env 克隆传播，串行/并行采用相同含义。前瞻只做一步必要条件检查；未放置 child 超过 8 个时只检查非空候选和总联合容量。2026-10-06 后续修复了 alias 起点重复占槽；贪心路由顺序仍可能导致失败，新增的 `--backtrack N` 仅恢复有限历史窗口。修复范围及验证见 [MCTS_ALIAS_ROUTING.md](MCTS_ALIAS_ROUTING.md) 和 [MCTS_BACKTRACK.md](MCTS_BACKTRACK.md)。

默认参数保持：36 PE、16 指令/PE、八邻接＋本地连接＋边界环绕、II=1、300 simulations、fanout=4。`--rollout-routing`、`--child-lookahead`、`--commit-fallback`、`--autoB`、`--frontier-guard`、`--remainestimate` 均默认关闭，`--backtrack 0 --stride 1`。普通和 cluster 的选择始终由 `--cluster` 指定。

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --sim_num 1200 --cgra_len 36 --upper 16 --II 1 --max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --commit-fallback
```

上例采用快速 rollout，仅在真实落子执行候选回退。添加 `--rollout-routing` 可以启用每步真实路由的实验策略。

```text
python scripts/check_mcts.py --out build/mcts_checks/new_run
```

检查脚本使用独立的新输出目录，覆盖 C++ 回归、SAT 成功布局候选回放、CLI 校验、普通/cluster 串行与并行 mapping、144 PE、max=0、autoB/guard/backtrack/stride/remainestimate 的 HIGHQ/LOWQ 与开关组合、头文件依赖及 Visual Studio Release 构建。其中 stridedback mapping 使用 `--backtrack 8 --stride 16`。编译器、Gurobi、make 和 MSBuild 路径可通过脚本参数调整；具体结果以输出目录的 `manifest.json` 与日志为准。

## 2026-10-07：运行时权重与 longcut

新增 `--GAMA`、`--THETA`、`--LAMBDA`、`--route_barrier_eta` 和 `--longcut 0|1`；默认依次为 `√2/2`、`√2`、`√2/2`、`1.0`、`1`。四个权重接入普通/cluster、串行/并行，并由 Env 克隆、回退快照和 fallback 保留；autoB 使用实际 reward 权重，eta 只影响 smooth routing。longcut=0 保留原依赖和真实路由能力。详见 [MCTS_PARAMETERS.md](MCTS_PARAMETERS.md)。

新增 `tests/mcts_parameters_test.cpp` 和 `tests/longcut_test.cpp`。完整检查现在包含 15 组 C++ 回归、93 项 CLI、62 次 MinGW 与 28 次 MSVC mapping；检查非法权重、别名重复、默认 reward 一致、B 动态计算、eta 改变真实路径、longcut 保留依赖、自定义/零权重以及既有优化组合。默认阵列拓扑沿用原实现。
