# MCTS 真实提交前缀回退：`--backtrack N` 与 stridedback

日期：2026-10-06。`N` 是最多保留的真实提交前缀数，默认 `0`，关闭该功能。可使用 `--backtrack 8`、`--backtrack 16` 或 `--backtrack=16`；正数自动启用真实候选尝试 `--commit-fallback`。不限制为 8～16，按输入的非负整数保存，按需分配。

2026-10-07 新增 `--stride S`，默认 `1`，正整数。`N>0` 且 `S>1` 时选择 **stridedback**，每隔 S 次真实提交保存一个回溯点，最多保留 N 个；`S=1` 延续原来的逐步保存，`N=0` 始终关闭回退，单独设置 stride 不会启用该功能。

```text
--backtrack 16 --stride 4
```

上例保存最多 16 个回溯点，覆盖约 64 次真实提交的历史。先保存本次搜索的起始前缀，再保存提交 4、8、12… 个操作后的前缀。例如起始进度为 0，回溯点为 `0,4,8,...`；从部分进度 2 开始的搜索则为 `2,6,10,...`。候选重试和回退不移动这个采样网格，队列满时只淘汰最旧的回溯点。

失败时直接跳到最近仍可尝试的采样点；整个中间区间的 placement、routing、alias、容量及进度一起撤销。中间提交不保存快照，其临时候选记录在推进后清空；因此不会把中间节点的已试 PE 误用到另一个操作上。回溯点自身保留各次已试 `(PE, Direct/Routed)`，防止恢复后重复同一分支。**S>1 会跳过中间节点的另一种布局选择**，粒度更粗，扩大历史覆盖不保证提高成功率或降低时间。

串行和并行使用同一个 History；仍只在真实提交时保存和回退，rollout 不增加回退。日志输出 `stride=S`、`mode=backtrack/stridedback` 和 `skipped_commits`（未保存快照的成功提交次数）。`--stride 0`、负数、非整数、溢出及重复参数拒绝；支持 `--stride=4`。

本次新 mapping 验证按用户指定使用 **`--backtrack 8 --stride 16`**，即最多 8 个采样点、约 128 步历史覆盖；`16×4` 保留为采样规则的单元测试例子。此前暂停的 KMP/NW 大图测试不在本次恢复。

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --sim_num 1200 --cgra_len 36 --upper 16 --II 1 --max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --autoB --frontier-guard --backtrack 8 --stride 16
```

```text
x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 --sim_num 1200 --cgra_len 36 --upper 16 --II 1 --max 0 --rangesNum 1 --highq-only --route-cost-mode smooth --child-lookahead --autoB --frontier-guard --backtrack 16
```

支持普通 mapping、II=1、单位指令权重、串行与并行，无额外 PE 数上限。cluster、II>1、非单位权重明确报错。`--frontier-guard`、`--autoB`、`--child-lookahead`、HIGHQ 和 smooth 分别配置；`--backtrack` 本身只自动启用 commit-fallback。

## 保存与恢复

真实试放成功后，在替换真实 Env 之前，若当前前缀位于采样网格，则保存该次提交前的完整动态状态与该前缀已尝试的 `(PE, Direct/Routed)` 记录。默认 stride=1 时每次都保存。快照包括 placement、容量、进度、routing、alias 和代价账本；静态 ProblemData、图和拓扑共享，已有 route 节点沿用共享所有权。

候选顺序保留原来的首选 PE、已扩展动作得分排序和剩余候选顺序；每个 PE 先 Direct，再 Dijkstra。失败候选丢弃整份试放 Env。当前节点候选耗尽时，恢复最近一个仍有未尝试候选的真实前缀；已耗尽的前缀继续向前跳过。恢复后释放旧搜索树，重新建立 MCTS。已试过的 PE/模式不会在同一前缀重试，Direct 和 Routed 分别记录。改动更早的提交后，下游属于旧前缀的记录随旧分支丢弃。

历史队列满 N 时，先释放最旧快照再保存新快照；恢复时弹出历史快照。保存的是 Env 和候选记录，不保存过去的搜索树。搜索根的排除列表独立于树节点，只作用于恢复后的当前决策，不传给未来节点或 rollout。

该功能只在真实提交失败时回退。树扩展、rollout 不加入前缀回退，也不修改 reward、smooth、autoB 公式或正式程序的随机种子生成方式。并行仅由 coordinator 恢复状态，要求所有在途 rollout 已完成，避免 worker 使用已释放的树节点。

## 参数边界与内存

`N` 控制快照数和可恢复的历史窗口，**不是累计回退次数上限**。反复尝试可能显著增加映射时间；有限窗口、固定节点顺序和当前贪心路由均不保证找到所有可行解。窗口内全部分支耗尽后返回映射失败，窗口外被淘汰的早期提交无法恢复。

日志最后打印：

```text
[backtrack] limit=16 saved=... restores=... skipped_exhausted=... evicted=... peak_snapshots=... max_rewind=... peak_container_bytes=...
```

`saved` 是累计保存次数，`restores` 含弹出后发现候选已经耗尽的快照；`skipped_exhausted` 是这些跳过次数。`peak_snapshots <= N`，`max_rewind` 是一次失败位置到恢复前缀的最大节点差。`peak_container_bytes` 只估算保留快照的 Env、动态容器和候选记录负载，不包含分配器/map 树开销、共享节点保留内存和动作缓存的堆空间，**不是 RSS 或进程总内存上限**。共享 route 节点可能因历史快照而延长存活时间。

## 文件与验证

新增 `backtrack.h` 和 `tests/backtrack_test.cpp`。接入 `commit_fallback.h`、`montecarlo.h/.cpp`、`parallel_mcts_v2.h`、`multithreading.cpp`、`RunMapper.cpp`，并在 Visual Studio 工程与 `scripts/check_mcts.py` 中加入配置及检查。

12 项专用检查覆盖默认关闭与克隆、负数拒绝、快照数量上限、前缀独立的候选记录、routing/alias/容量恢复、Direct/Routed 分别尝试、候选有限耗尽、根层排除不影响后续节点、跳过耗尽前缀、串行真正恢复首指令、并行 drain 后恢复以及 144 PE。

统一回归与实际 benchmark 的运行目录为：[`backtrack_20261006_224010_022240`](../build/mcts_backtrack/backtrack_20261006_224010_022240)。最终状态及原始结果以该目录的 `manifest.json`、`checks/manifest.json`、日志与 map 文件为准。

统一回归已通过：12 组 C++、30 项 CLI、38 次 MinGW 与 14 次 MSVC mapping、Makefile 头文件依赖检查。普通/cluster 旧模式、HIGHQ/LOWQ、smooth、autoB、guard、rollout-routing 和 144 PE 都保留覆盖；开启回退时还验证了隐式启用 commit-fallback。专用串行测试关闭回退失败，`N=1` 恢复首指令后成功；专用双 worker 测试确认 `submitted=completed=received=6`，真实前缀恢复后通过最终 validator。

V7 正式工程也已同步并从目标源码重建 MSVC x64 Release：目标专用 12 项、安装后 30 项 CLI 与 14 次 mapping 检查通过。四个已有正式 exe 入口更新为同一构建，源码核心 19 个工程文件逐个匹配；5960 个其他已有目标文件 SHA-256 核对未变。备份和日志保存在目标工程的 `migration_backups/backtrack_20261006_224010_022240` 与 `build/mcts_backtrack/backtrack_20261006_224010_022240/v7_migration`。

## 关闭行为核对与用户暂停

两个开关均关闭的 KMP/NW 同种子对照通过：完整最终部分 placement、全部 commit 尝试计数、forwarding、退出码和拓扑与上一轮 guard-OFF 一致。KMP 显式指定 `--backtrack 0`，NW 省略该参数。见 [对照证据](../build/mcts_backtrack/backtrack_20261006_224010_022240/disabled_behavior/manifest.json)。

开启回退的大图测试已按用户要求暂停，未宣称完成或改善成功率。KMP（PID 7516）与 NW（PID 2740）各运行约 666.8s 后挂起，保留 Env/历史/RNG，分别记录 3490/2468 次恢复，最远真实提交位置 216/285、291/326；后续批次未启动。进程内状态需保持进程存活，重启机器后只能同种子重跑。详见 [部分测试报告与断点](../build/mcts_backtrack/backtrack_20261006_224010_022240/experiment/REPORT.md)。

## 2026-10-07：stridedback 验证与正式工程同步

当前实现检查已通过：12 组 C++ 回归，其中 backtrack/stridedback 专用 22 项（新增 10 项）；38 项 CLI；43 次 MinGW 与 19 次 MSVC 小图 mapping。新增检查覆盖 `16×4` 和指定的 `8×16` 采样/淘汰、非零起点、重试后网格不漂移、跳过节点的候选记录隔离、跨多个提交恢复 routing/alias/容量，以及串行和并行真实落子从节点 15 恢复至节点 0 后成功。`stride=1` 与旧 History 构造方式的状态和候选记录一致；`backtrack=0` 时单独设置 stride 不创建历史。

V7 正式工程已同步源码并从目标源码重新构建 MSVC x64 Release，目标专用 22 项、安装后 38 项 CLI 和 19 次 mapping 均通过，含指定的 `--backtrack 8 --stride 16`、LOWQ、并行及 144 PE。四个现有 exe 入口更新为同一目标构建；原文件先备份，其他 6,783 个已有文件经 SHA-256 核对保持一致。工具链根目录 `MAPPER_MCTS_CHANGES.md` 已追加 mapper 修改、文件清单、优化 pass 与验证说明。

这些是功能回归和小图合法性检查，不是 KMP/NW 大图的成功率实验。此前的大图记录保持原样，未自动恢复或重跑旧测试。

- [本轮记录](../build/mcts_backtrack/stridedback_20261007_120144_547249/manifest.json)、[源工程检查](../build/mcts_backtrack/stridedback_20261007_120144_547249/checks/manifest.json)。
- [V7 迁移、重建与安装后检查](../build/mcts_backtrack/stridedback_20261007_120144_547249/v7_migration/manifest.json)。
- 目标备份：`migration_backups/stridedback_20261007_120144_547249/rollback.json`。
