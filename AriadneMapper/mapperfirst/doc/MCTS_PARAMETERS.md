# MCTS 运行时权重与 longcut

更新日期：2026-10-07。本次将 reward 与 smooth routing 的权重接入命令行；默认配置沿用原值。`longcut` 的运行时开关一并同步到 V7 正式 mapper。

| 命令行参数 | 默认值 | 作用 |
|---|---:|---|
| `--GAMA X` | `√2/2 ≈ 0.7071067811865476` | HIGHQ reward 的质量指标变化平方惩罚 |
| `--THETA X` | `√2 ≈ 1.4142135623730951` | HIGHQ reward 的分组负载方差惩罚 |
| `--LAMBDA X` | `√2/2 ≈ 0.7071067811865476` | HIGHQ reward 的整体 PE 负载离散度惩罚 |
| `--route_barrier_eta X` | `1.0` | smooth routing 对接近容量上限的中间 PE 的惩罚 |
| `--longcut 0\|1` | `1` | 是否执行按节点顺序距离拆长边的预处理 |

各参数接受 `--选项 值` 和 `--选项=值`。权重支持小数、科学计数法和 0，要求有限、非负，且在当前阵列的 reward / routing 数值范围内。0 仅关闭对应惩罚，硬容量约束继续执行。`longcut` 只接受整数 0 或 1。

别名：`--gama`、`--theta`、`--lambda`、`--route-barrier-eta`。同一参数及其别名重复出现会报错；负数、NaN、无穷、缺值、尾随字符和数值溢出均报错。根号表达式需先换算成数字，不能直接传 `sqrt(2)`。

三个 reward 权重只在 `HIGHQ=1 && II=1` 生效，普通/cluster、串行/并行均从 Env 的同一份 `MctsParameters` 读取。LOWQ 的进度 reward 沿用原算法。

```text
reward = Δmapped
       - GAMA * (S_before - S_after)^2
       - THETA * V_after
       - LAMBDA * Σ(load_pe - floor(current_node/P))² / P
       - remainestimate_penalty  # 仅开启 remainestimate 时
```

`load_pe` 包含新增 routing，因此 LAMBDA 项同时受占用离散度和 routing 占用影响。它不等同于纯负载方差。

`route_barrier_eta` 只在 `smooth && HIGHQ && upper>1` 的中间 PE 上使用：

```text
cost = base_cost
     + 16 * (((L+w)/C)^2 - (L/C)^2)
     + route_barrier_eta * ((L+w)/(C-L-w+1))^3
```

`C=upper`，`L` 为当前负载，`w` 为 route 权重。起点、终点、LOWQ 和 piecewise 沿用原代价。`route_penalty_lambda=16`、barrier 指数 3 均保持原值。

`--autoB` 开启时，串行与并行均按实际 GAMA / THETA / LAMBDA 计算保守 B；修改 reward 权重会同时改变探索系数。eta 不直接进入 reward 或 B 的公式。不开 autoB 时，原 UCT 系数继续使用 `2√2`。autoB 仍限普通 mapping、II=1、单位指令权重。

Env 克隆、真实提交的试放、backtrack/stridedback 快照、重建搜索树、独立重试和并行失败后的串行 fallback 均保留这些参数；不使用可变全局权重。

`--longcut 0` 跳过长边预处理，保留原始依赖；fanout 拆分继续由 `--max` 控制，真实落子的 Dijkstra routing 仍可插入 forwarding。NW 在 `--max 0 --longcut 0` 下保留原始 321 个节点、636 条唯一依赖；默认 longcut 开启时为 326 个节点。

例如，在 Cygwin 工程目录内将 LAMBDA 翻倍，并关闭长边预处理：

```bash
./x64/Release/mapRelease.exe --infile input.dot --threads 1 --cluster 0 \
  --cgra_len 36 --upper 16 --II 1 --max 0 --sim_num 2400 \
  --highq-only --route-cost-mode smooth --child-lookahead --autoB \
  --remainestimate --backtrack 0 --longcut 0 \
  --GAMA 0.7071067811865476 --THETA 1.4142135623730951 \
  --LAMBDA 1.4142135623730951 --route_barrier_eta 1
```

省略这些参数即可使用默认值。启动日志会打印实际四个权重、longcut；autoB 日志打印实际参与计算的 reward 权重和 B。

实现文件：`RunMapper.cpp`（解析、校验、分派），`montecarlo.h`（参数、克隆、smooth routing），`montecarlo.cpp` / `multithreading.cpp`（reward、autoB），`auto_b.h`（权重日志），`clustering.h` / parser（longcut）。新增回归为 `tests/mcts_parameters_test.cpp` 与此前的 `tests/longcut_test.cpp`，检查入口为 `scripts/check_mcts.py`。

`tests/mcts_parameters_test.cpp` 验证默认 reward 计算一致、各权重独立生效、克隆和相等性、不同搜索之间的隔离、LAMBDA 翻倍后 NW 的 B 从 7372 变为 7553，以及 eta 确实改变 Dijkstra 路径而不会绕过硬容量检查。`longcut_test.cpp` 验证默认与显式开启一致、关闭后保留全部原依赖、fanout 独立和 Env 克隆。集成检查覆盖串行/并行、LOWQ、cluster、自定义和零权重、autoB、回退以及默认拓扑。

此前 LAMBDA 翻倍实验的 NW 仍未成功：2400 sim、6×6×16 开放 8 互联 mesh、max=0、longcut=0、backtrack=0；提交 301/321，含 parser 总墙钟 171.044s，失败前缀 forwarding=155、剩余槽位=120。默认 LAMBDA 的上一轮为 250/321、138.430s。两轮种子不同且各一次，不能据此认定稳定性改善；本次将权重做成输入参数，正式默认值不采用翻倍值。
