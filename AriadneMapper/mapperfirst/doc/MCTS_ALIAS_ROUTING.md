# MCTS alias routing 插入修复

日期：2026-10-06。本修改属于 mapper，修正 `Env.cpp` 的真实 routing insertion，普通串行、并行与 routing rollout 共用同一实现；没有增加 Dijkstra 调用，也没有新增开关。

## 问题与修复

路径搜索可以从源操作的已有 alias PE 出发，但旧插入循环用原始源 PE 排除端点。已有 `A→R` 后连接相邻消费者 B，增量路径 `[R,B]` 仍把 R 当成新的中间 routing，重复增加 alias、`addedRoute` 和 PE 容量占用，甚至把合法的满载 alias 错误计成超限。

两处分支现在共用 `append_routing_forwarders`：只遍历路径内部位置，起点和终点不新增 forwarding；普通 mapping、II=1 下按源操作＋PE 检查已有 alias，只对新增节点更新 alias、routing ledgers、容量和 `maxInst`。不同源值在同一 PE 仍分别占槽；cluster 的多个加权 bundle 不合并。原路径记录、loopout 跨层元数据、克隆隔离、快速 rollout、真实落子回退和默认参数保持原语义。没有将现有 alias 存储结构改成无序容器。

修改文件：`Env.cpp`、`scripts/check_mcts.py`、`doc/MCTS_OPTIMIZATIONS.md`。新增：`tests/alias_routing_test.cpp`、本文件。测试脚本自动包含新增回归；VS 和 Makefile 的核心文件列表不需要变更。

## 验证

| 检查 | 结果 |
|---|---|
| 新检查链接旧版核心 | 11 项中 7 项失败，复现满载 alias、parent/child、重复依赖、克隆扩展及高扇出问题 |
| 修复后 MinGW 新检查 | 13 项 PASS；额外两项检查 forwarding 元数据及 loopout 跨层元数据 |
| 修复后 MSVC 新检查 | 同样 13 项 PASS |
| 完整 C++ 回归 | 9 组 PASS |
| CLI | 12 项 PASS |
| MinGW 实际 mapping | 16 项 PASS，覆盖普通/cluster、串行/并行、开关组合、max=0、144 PE |
| MSVC x64 Release | Rebuild PASS，4 项实际 mapping PASS |
| Makefile 头文件依赖 | PASS |

普通 mapping 使用原生完整 validator 和 alias-aware 外部审计；检查中实际出现已有 alias 起点，源值连通性与全部节点容量均通过。cluster 使用原生 validator。MSVC 新检查首次在沙箱中写对象文件遇到权限拒绝，随后授权构建通过；失败日志保留。

## KMP/NW 四邻接重测

配置：6×6、16 指令/PE、12 个存储 PE、上下左右＋本地连接＋边界环绕、II=1、`--max 0`、串行 1200 sim、highq-only、smooth、child-lookahead、commit-fallback，rollout-routing 关闭。每项一次，两个独立单线程进程并发，总进程超时 1000s。总墙钟包括进程启动、parser、预处理、搜索与输出，不含编译。

| Benchmark | 版本 | 结果 | 总墙钟/s | 耗尽节点/处理后节点 | 失败前缀 forwarding |
|---|---|---|---:|---|---:|
| KMP | 修复前单次 | FAIL | 34.483174 | 268/285 | 259 |
| KMP | 修复后单次 | FAIL | 35.285610 | 260/285 | 187 |
| NW | 修复前单次 | FAIL | 47.935471 | 306/326 | 211 |
| NW | 修复后单次 | FAIL | 45.088663 | 307/326 | 217 |

随机种子未固定，前缀与失败节点不同，不能用这些单次结果隔离性能影响、估计成功率，或反推出旧前缀中的重复 routing 数。FAIL 表示当前启发式搜索无法继续，不是 UNSAT。本次修复不解决贪心路由顺序或早期布局不可回退的问题。KMP/NW 未产生有效 map，因此本轮没有运行 temporal simulator；旧记录只追加、不删除。

## 记录与同步

- 当前工程的详细 benchmark 结果追加在 `doc/MCTS.md`。
- 源码、测试日志、旧版基线与构建记录：`build/mcts_alias_routing/fix_20261006_190407_234164/`。
- 四邻接程序、完整源码快照、输入与失败日志：`build/topology_experiments/alias_fix_commit_fallback_sim1200_four_neighbor_max0_20261006_190848_748410/`。
- V7 同步的文件清单、备份及安装后核对，以对应 `build/mcts_alias_routing/fix_20261006_190407_234164/manifest.json` 为准；工具链根目录的 `MAPPER_MCTS_CHANGES.md` 记录同步结果。
