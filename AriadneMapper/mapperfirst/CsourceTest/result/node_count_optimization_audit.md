# CGRA DOT 节点构成与减指令优化审计

审计日期：2026-07-28

本报告基于以下两套已经生成并通过当前 validator 的最终 DOT，只做静态读取与
统计，没有重新编译 benchmark：

- `nomerge/`：`--merge close --literal-gen open`
- `merge/`：`--merge open --literal-gen open`

测试集为 15 个 C benchmark。MergeNew 的原始 A/B 结果见
[merge_node_reduction.md](merge_node_reduction.md)。

## 1. 结论摘要

节点数较大的主要原因是循环、分支和跨 region 的 token 传递被显式表示，不是
普通算术没有折叠，也不是当前 DCE 遗留了大量死节点。

| 指标 | 未开启 MergeNew | 开启 MergeNew | 变化 |
|---|---:|---:|---:|
| 实际指令节点（non-const） | 1832 | 1785 | -47（-2.57%） |
| const 声明 | 691 | 691 | 0 |
| raw DOT 总节点 | 2523 | 2476 | -47（-1.86%） |
| 循环骨架 | 746 | 699 | -47 |
| 分支/控制 | 408 | 408 | 0 |
| 全部结构类指令 | 1154（62.99%） | 1107（62.02%） | -47 |

关键判断：

1. MergeNew 只改变了 `loopout`：`345 -> 298`，其余 opcode 数量完全不变。
2. Merge 后仍有 1107/1785，即 62.02% 的指令用于循环、PHI、分支和控制 token。
3. 263 个 `phiLoop` 中有 166 个 operand1 自回边。这些节点负责逐迭代重放
   live-through token，不能按普通 copy 删除。
4. 剩余 298 个 `loopout` 中有 275 个被 PHI/control-PHI 的当前硬件端口合同挡住。
5. 当前结果没有零出度动态计算节点；每图只有一个 emitter 无条件输出但未使用的
   `const0`。因此普通 late DCE 对这 15 个图没有明确的指令收益。
6. 当前最有潜力的 parser-stage 新优化是专用的 `BorGateFusion`，结构候选上限
   为 74 个 original-op；它不能实现成普通的 `x | 0 -> x`。

## 2. 统计口径

### 2.1 实际指令与 raw DOT 节点

`const` 只是 immediate/constant marker，不生成 Temporal instruction，也不进入
`original ops!`。因此：

```text
raw DOT 总节点 = non-const 实际指令 + const 声明
```

当前 emitter 为每个 literal operand 分别打印 const，见
[FileDump.cpp:173](../../FileDump.cpp#L173)，并在每个函数开头无条件打印一个
`const0`，见 [FileDump.cpp:79](../../FileDump.cpp#L79)。

### 2.2 互斥分类

以下六个指令类别互斥，并且逐 benchmark 严格合计为 non-const 总数：

| 类别 | 包含 opcode |
|---|---|
| 循环骨架 | `loopout + phiLoop + controlphiLoop` |
| 分支/控制 | `phi + controlphi + gen + bor + mergepred` |
| LSU | `loadi + storei` |
| add/mul | `add + mul` |
| 比较 | `eq/lt/gt/slt/sgt/uneq/leq/geq/sleq/sgeq` |
| 其他 | 其余 non-const opcode |

合并与未合并两套图中的“其他”均为：

```text
sub 17, band 8, fmul 8, bxor 7, fadd 7,
bshr 6, fsub 4, bshl 1, div 1
```

## 3. 总体节点去向

| 类别 | 未合并 | 未合并占比 | 已合并 | 已合并占比 | 变化 |
|---|---:|---:|---:|---:|---:|
| 循环骨架 | 746 | 40.72% | 699 | 39.16% | -47 |
| 分支/控制 | 408 | 22.27% | 408 | 22.86% | 0 |
| LSU | 198 | 10.81% | 198 | 11.09% | 0 |
| add/mul | 297 | 16.21% | 297 | 16.64% | 0 |
| 比较 | 124 | 6.77% | 124 | 6.95% | 0 |
| 其他 | 59 | 3.22% | 59 | 3.31% | 0 |
| **实际指令合计** | **1832** | **100%** | **1785** | **100%** | **-47** |

MergeNew 删除了 47/345，即 13.62% 的原始 loopout。由于 loopout 本来只占未合并
图的 18.83%，最终全图缩减 2.57% 与当前 pass 的作用范围相符。

## 4. 逐 benchmark 的 Merge A/B 总览

“结构类”是“循环骨架 + 分支/控制”。

| benchmark | 未合并指令 | 已合并指令 | 减少 | 缩减率 | 未合并结构类 | 已合并结构类 |
|---|---:|---:|---:|---:|---:|---:|
| atax | 52 | 52 | 0 | 0.00% | 25（48.1%） | 25（48.1%） |
| autodecoder | 127 | 126 | 1 | 0.79% | 75（59.1%） | 74（58.7%） |
| covariance | 91 | 88 | 3 | 3.30% | 45（49.5%） | 42（47.7%） |
| fft | 157 | 154 | 3 | 1.91% | 109（69.4%） | 106（68.8%） |
| gemm | 68 | 68 | 0 | 0.00% | 37（54.4%） | 37（54.4%） |
| get_tanh | 26 | 26 | 0 | 0.00% | 9（34.6%） | 9（34.6%） |
| histogram | 34 | 34 | 0 | 0.00% | 19（55.9%） | 19（55.9%） |
| kernel_2mm | 87 | 85 | 2 | 2.30% | 42（48.3%） | 40（47.1%） |
| kernel_3mm | 122 | 116 | 6 | 4.92% | 62（50.8%） | 56（48.3%） |
| kmp | 285 | 268 | 17 | 5.96% | 213（74.7%） | 196（73.1%） |
| mergesort | 182 | 175 | 7 | 3.85% | 136（74.7%） | 129（73.7%） |
| nwno | 321 | 314 | 7 | 2.18% | 220（68.5%） | 213（67.8%） |
| spmv | 69 | 69 | 0 | 0.00% | 45（65.2%） | 45（65.2%） |
| triangular | 41 | 41 | 0 | 0.00% | 25（61.0%） | 25（61.0%） |
| viterbi | 170 | 169 | 1 | 0.59% | 92（54.1%） | 91（53.8%） |
| **总计** | **1832** | **1785** | **47** | **2.57%** | **1154（63.0%）** | **1107（62.0%）** |

## 5. 未开启 MergeNew：逐 benchmark 节点去向

| benchmark | DOT 总节点 | 实际指令 | const | 循环骨架 | 分支/控制 | LSU | add/mul | 比较 | 其他 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| atax | 69 | 52 | 17 | 22 | 3 | 10 | 14 | 3 | 0 |
| autodecoder | 190 | 127 | 63 | 40 | 35 | 13 | 12 | 13 | 14 |
| covariance | 127 | 91 | 36 | 38 | 7 | 9 | 28 | 7 | 2 |
| fft | 215 | 157 | 58 | 55 | 54 | 18 | 8 | 5 | 17 |
| gemm | 89 | 68 | 21 | 32 | 5 | 7 | 19 | 5 | 0 |
| get_tanh | 39 | 26 | 13 | 7 | 2 | 5 | 3 | 2 | 7 |
| histogram | 48 | 34 | 14 | 13 | 6 | 8 | 4 | 2 | 1 |
| kernel_2mm | 121 | 87 | 34 | 36 | 6 | 9 | 30 | 6 | 0 |
| kernel_3mm | 170 | 122 | 48 | 53 | 9 | 9 | 42 | 9 | 0 |
| kmp | 387 | 285 | 102 | 116 | 97 | 36 | 17 | 16 | 3 |
| mergesort | 243 | 182 | 61 | 81 | 55 | 11 | 17 | 14 | 4 |
| nwno | 443 | 321 | 122 | 134 | 86 | 24 | 45 | 26 | 6 |
| spmv | 96 | 69 | 27 | 31 | 14 | 11 | 10 | 3 | 0 |
| triangular | 61 | 41 | 20 | 15 | 10 | 4 | 6 | 3 | 3 |
| viterbi | 225 | 170 | 55 | 73 | 19 | 24 | 42 | 10 | 2 |
| **总计** | **2523** | **1832** | **691** | **746** | **408** | **198** | **297** | **124** | **59** |

## 6. 开启 MergeNew：逐 benchmark 节点去向

| benchmark | DOT 总节点 | 实际指令 | const | 循环骨架 | 分支/控制 | LSU | add/mul | 比较 | 其他 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| atax | 69 | 52 | 17 | 22 | 3 | 10 | 14 | 3 | 0 |
| autodecoder | 189 | 126 | 63 | 39 | 35 | 13 | 12 | 13 | 14 |
| covariance | 124 | 88 | 36 | 35 | 7 | 9 | 28 | 7 | 2 |
| fft | 212 | 154 | 58 | 52 | 54 | 18 | 8 | 5 | 17 |
| gemm | 89 | 68 | 21 | 32 | 5 | 7 | 19 | 5 | 0 |
| get_tanh | 39 | 26 | 13 | 7 | 2 | 5 | 3 | 2 | 7 |
| histogram | 48 | 34 | 14 | 13 | 6 | 8 | 4 | 2 | 1 |
| kernel_2mm | 119 | 85 | 34 | 34 | 6 | 9 | 30 | 6 | 0 |
| kernel_3mm | 164 | 116 | 48 | 47 | 9 | 9 | 42 | 9 | 0 |
| kmp | 370 | 268 | 102 | 99 | 97 | 36 | 17 | 16 | 3 |
| mergesort | 236 | 175 | 61 | 74 | 55 | 11 | 17 | 14 | 4 |
| nwno | 436 | 314 | 122 | 127 | 86 | 24 | 45 | 26 | 6 |
| spmv | 96 | 69 | 27 | 31 | 14 | 11 | 10 | 3 | 0 |
| triangular | 61 | 41 | 20 | 15 | 10 | 4 | 6 | 3 | 3 |
| viterbi | 224 | 169 | 55 | 72 | 19 | 24 | 42 | 10 | 2 |
| **总计** | **2476** | **1785** | **691** | **699** | **408** | **198** | **297** | **124** | **59** |

## 7. 为什么剩余 loopout 不能继续直接 Merge

Merge 后仍有 298 个 loopout。下面六类互斥并且合计为 298：

| 剩余类别 | 数量 | benchmark 分布 | 当前结论 |
|---|---:|---|---|
| type18 -> `phi/phiLoop` | 204 | atax 2、autodecoder 29、fft 16、histogram 5、kmp 43、mergesort 30、nwno 60、spmv 7、triangular 5、viterbi 7 | PHI 没有 active-outer lowering |
| type37 -> `controlphi/controlphiLoop` | 71 | atax 2、autodecoder 1、covariance 8、fft 6、kernel_2mm 4、kernel_3mm 8、kmp 8、mergesort 8、nwno 11、spmv 3、triangular 1、viterbi 11 | control-PHI 同样没有 active outer |
| type18 -> multi-cycle FU | 4 | covariance 1、fft 1、get_tanh 2 | 目标明确 `multiCycleFUHas=1` 后可开放 |
| type18 -> 已有 inner 的 store | 15 | covariance 1、fft 2、kernel_2mm 2、kernel_3mm 3、kmp 4、mergesort 2、viterbi 1 | store inner/outer 不能共存 |
| type37 -> 已有 inner 的 store | 2 | kmp 1、viterbi 1 | 同一 store 端口限制 |
| 自身已有 outer 的 type18 -> add | 2 | nwno 2 | 继续穿透需要第二个 outer |
| **合计** | **298** |  |  |

对应实现与约束：

- PHI consumer 拒绝：
  [MergeNew.cpp:782](../../MergeNew.cpp#L782)；
- control-PHI consumer 规划：
  [MergeNew.cpp:837](../../MergeNew.cpp#L837)；
- multi-cycle capability：
  [MergeNew.cpp:668](../../MergeNew.cpp#L668)；
- 每个目的节点最多一个 active outer：
  [dot constraints.md:239](../../dot%20constraints.md#L239)；
- 当前 PHI/control-PHI/mergepred 没有 active-outer lowering：
  [dot constraints.md:685](../../dot%20constraints.md#L685)；
- store inner/outer 互斥：
  [dot constraints.md:915](../../dot%20constraints.md#L915)。

因此当前 MergeNew 的 all-or-nothing fanout 检查不是主要漏优化来源。对含 PHI
consumer 的 loopout 做部分 merge 既删不掉 loopout，还会占用其他 consumer 唯一的
outer 槽。

## 8. 优化候选及数据证据

### 8.1 `BorGateFusion / ControlTokenCanonicalization`

Merge 图中有 137 个 `bor`，其中 136 个是：

```text
bor x, 0 + Boolean predicate
```

它们不是普通代数冗余。Temporal 的 predicated bor 使用真实的 Boolean gate，将
有值 token 转换为“选中分支才产生 arrival”的 token。直接改写成 `x` 会改变
firing 与 false-path 消费语义。

其中 123 条 `gen -> bor` 边全部来自 `gen(1)`；这些 bor 的 consumer 分布为：

| consumer | 边数 | 协议 |
|---|---:|---|
| `controlphi operand2` | 53 | Boolean/control token |
| `controlphiLoop operand1` | 53 | Boolean/control token |
| `loadi operand1` | 12 | arrival predicate |
| `storei operand2` | 5 | arrival predicate |
| **合计** | **123** |  |

可规划两类互斥 fusion：

1. producer 只有这个 bor 一个 use：把 bor gate 合回 producer，净删一个 bor；
2. `1 gen -> 2 个互补 polarity bor`：把两条分支规范化为两个 gated gen，
   `gen + bor + bor` 从 3 个节点变为 2 个。

逐 benchmark 静态候选：

| benchmark | gated `bor x,0` | `gen(1)->bor` 边 | 单 use producer 可删 | 互补 bor pair 可净删 | 合计上限 |
|---|---:|---:|---:|---:|---:|
| autodecoder | 8 | 4 | 4 | 2 | 6 |
| fft | 26 | 26 | 6 | 10 | 16 |
| histogram | 3 | 3 | 3 | 0 | 3 |
| kmp | 31 | 30 | 1 | 14 | 15 |
| mergesort | 23 | 22 | 2 | 10 | 12 |
| nwno | 30 | 28 | 6 | 11 | 17 |
| spmv | 6 | 6 | 0 | 3 | 3 |
| triangular | 4 | 4 | 0 | 2 | 2 |
| viterbi | 5 | 0 | 0 | 0 | 0 |
| **总计** | **136** | **123** | **22** | **52** | **74** |

结构候选上限：

```text
1785 - 74 = 1711
74 / 1785 = 4.15%
```

这只是 original-op 上限。合法 fusion 必须逐项证明：

- `gen` 无 native inner 时，使用 native-gated gen，不能直接添加 active outer；
- `gen` 已有 inner 时，保留 inner，把 bor gate 作为 outer；
- gen outer 的 false path 必须消费原 inner，mask 只能选合法的 `2/3`，不能用
  会永久等待 inner 的 `1`；
- `add/sub` 反向融合 gate 时，false path 必须消费原来的全部动态 data；
- predicate polarity 映射保持一致；
- producer 没有其他 use，也没有不可叠加的 outer；
- source-output 的 Boolean/arrival 合同保持一致；
- 修改后仍通过单 const、必需 operand、consumer 协议和 loopout 类型验证。

相关硬件合同见：

- [dot constraints.md:643](../../dot%20constraints.md#L643)；
- [dot constraints.md:682](../../dot%20constraints.md#L682)；
- [dot constraints.md:708](../../dot%20constraints.md#L708)。

建议 pass 放在 `tagInst` 之后、MergeNew 之前，使 level/depth/region scope 已确定，
位置可参考 [runBackend.cpp:586](../../runBackend.cpp#L586)。

### 8.2 严格 CSE / control-token coalescing

将 const source 按 literal 值归一，同时要求其余输入、edge 属性、level、inner、
depth、predicate、outer 完全相同后，得到：

| benchmark | 相同 gen 净可删 | 排除喂 bor 的 gen 后 | 相同 loopout 净可删 | 纯计算 CSE 净可删 |
|---|---:|---:|---:|---:|
| atax | 1 | 1 | 0 | 0 |
| autodecoder | 0 | 0 | 1 | 1 |
| covariance | 2 | 2 | 0 | 0 |
| fft | 5 | 0 | 0 | 0 |
| get_tanh | 0 | 0 | 1 | 0 |
| histogram | 2 | 0 | 0 | 0 |
| kernel_2mm | 1 | 1 | 0 | 0 |
| kernel_3mm | 2 | 2 | 0 | 0 |
| kmp | 3 | 3 | 0 | 0 |
| mergesort | 1 | 0 | 0 | 0 |
| nwno | 5 | 0 | 0 | 0 |
| viterbi | 2 | 2 | 0 | 1 |
| **总计** | **24** | **11** | **2** | **2** |

纯计算 CSE 的两个明确候选是：

1. `autodecoder` 的 `bxor66` 与 `bxor102`：均为 `uneq64 xor 1`；
2. `viterbi` 的 `add42` 与 `add45`：均为 `phiLoop24 + 1`，只是 add operand 顺序
   交换。

相同 loopout 的两组是：

1. `autodecoder` 的 `loopout32 + loopout34`；
2. `get_tanh` 的 `loopout22 + loopout23`。

如果不考虑 BorGateFusion，严格结构匹配的 original DOT 上限是：

```text
gen CSE 24 + loopout coalescing 2 + pure CSE 2 = 28
28 / 1785 = 1.57%
```

但这些数字不能与 74 个 BorGateFusion 候选直接相加：

- 多数组内相同 gen 正在喂 bor，先做 gate fusion 后签名会改变；
- 排除所有喂 bor 的 gen 后，独立 gen CSE 上限只剩 11；
- `get_tanh` 的 loopout coalescing 与 multi-cycle Merge 候选重叠；
- coalescing 会提高 fanout，mapper 可能插入 synthetic route instruction；
- 无 inner 的 gen 只有在 consumer firing/control domain 等价时才能共享；
- loopout 是带 handshake/state 的边界节点，合并前还需证明 fanout/backpressure
  不改变可达性和 token 次数。

因此必须同时比较：

```text
original ops
fanout reduced ops
synthetic route ops
edge/path 数量
PE occupancy
```

不能把 original DOT 的减少量直接当作最终映射后的硬件指令减少量。

### 8.3 target-aware multi-cycle MergeNew

当前有 4 个 loopout 只因目标能力未知而跳过：

| benchmark | consumer | 可删 loopout |
|---|---|---:|
| covariance | `div` | 1 |
| fft | 两个 `fmul` consumer，共享一个 loopout | 1 |
| get_tanh | `fmul` | 2 |
| **合计** |  | **4** |

若目标明确 `multiCycleFUHas=1`：

```text
1785 -> 1781
相对未合并 1832 共减少 51，即 2.78%
```

建议把能力作为 MergeNew 的显式 target capability；未知时继续 fail closed，不能
默认开启。

### 8.4 LLVM/region 形成前的标量优化

当前 C 流水线见 [runopt.bat:36](../runopt.bat#L36)：

```text
mem2reg
simplifycfg
loop-simplify
fix-irreducible
loop-rotate
gvn
structurizecfg

手工加入 noalias

dce
sccp
helloworld
```

存在以下优化顺序缺口：

1. `noalias` 在 GVN 之后才加入，GVN 不能利用最终 alias 合同；
2. `dce` 在 `sccp` 之前，SCCP 新产生的死分支没有再经过 `adce/dce`；
3. SCCP 之后没有再次运行 `simplifycfg`；
4. `instcombine` 缺失；
5. `helloworld` 新生成的 gen/bor/loopout/control token 不再经过任何 LLVM CSE；
6. parser 的 DCE 在 region、parallel-load、MergeNew 和 LiteralSlotOptimizer 之前，
   见 [runBackend.cpp:471](../../runBackend.cpp#L471)。

建议只在 stock LLVM/private `helloworld` 之前，对以下标量 pass 做逐项 A/B：

```text
instcombine
sccp
adce/dce
simplifycfg
noalias 生效后的第二次 gvn
indvars / loop-reduce
```

评价指标必须是最终 DOT 和 mapped instruction，而不是只看 LLVM IR 行数。尤其：

- 消掉一个跨 region live value，可能同时减少多层 phiLoop 和 loopout；
- LICM 虽减少动态执行，可能为静态 token 传递增加 phiLoop；
- loop-reduce 可能减少 mul/add，也可能增加 pointer induction PHI；
- 不应直接使用会引入 vector、unroll 或新 unsupported opcode 的通用 `-O3`。

### 8.5 最少节点模式下的 `LOADPARALLEL` 策略

`parseParallelLoad` 会把一组串行 load 改成并行 load，并插入 `N-1` 个
`mergepred`，见 [runBackend.cpp:403](../../runBackend.cpp#L403)。

当前它由编译期宏固定开启：

```cpp
#define LOADPARALLEL 1
```

见 [runBackend.cpp:7](../../runBackend.cpp#L7)。

当前 Merge 图共有 8 个 mergepred。关闭该优化的静态候选约为 8 个节点
（0.45%），但会牺牲 load 并行度，并且可能改变后续 Merge 机会。因此它适合作为：

```text
minimum-node 模式：关闭或保守开启
maximum-parallelism 模式：保持开启
```

不建议为了节点数默认关闭。

### 8.6 constant fold 与 late mark-sweep

当前常量传播主要覆盖 add/sub/mul、部分 bitwise 和浮点双 literal。比较、shift、
div/rem 等双 literal 仍可能留到 `LiteralSlotOptimizer`，后者会为双 const
合法化插入 gen，见
[LiteralSlotOptimizer.cpp:149](../../LiteralSlotOptimizer.cpp#L149)。

现有 fixed-point 状态还存在一个待修正点：

```cpp
else {
    changed = 0;
}
```

见 [LLVMparser.cpp:2560](../../LLVMparser.cpp#L2560)。遇到一个“不支持 folding 的
双 literal opcode”会覆盖本轮此前已经发生的 `changed=1`，可能提前终止 fixed
point。

可以补充：

- 16/32-bit 精确 comparison/shift/div/rem folding；
- 无 native/outer predicate 时的 `x+0`、`x-0`、`x*1`、shift0 copy propagation；
- fold 后重新做常量传播和 DCE。

但本批最终图中没有发现普通的 `add 0/mul 0/mul 1/sub 0/xor 0/band -1`
候选；136 个 predicated `bor x,0` 不能纳入这类代数化简。因此该项对当前 15 个图
收益较低，主要改善未来输入。

建议以后新增一次完整 use-graph 的 late mark-sweep，而不是直接复用现有
`nouseEliminationOnFunction()`：

- 当前实现只扫描 `source[0/1]` 与 `pred`，见
  [FileDump.cpp:463](../../FileDump.cpp#L463)；
- 它不扫描后来加入的 `mergePred`；
- 新 pass 应扫描 source、pred、mergePred、define 指针和隐藏 GEP 字段；
- root 至少包含真实 store/return/control side effect。

当前 15 个图没有死动态节点，所以它首先是优化后清理与健壮性保证，不是当前主要
减指令来源。

### 8.7 只缩 DOT、不减少指令的 const interning

691 个 const 中：

```text
data=0: 267
data=1: 241
其他:   183
```

按每个图的 literal 值合并，理论上可把 691 个 const 声明缩到约 123 个，raw DOT
少约 568 个节点；另可不再无条件输出 15 个未使用 `const0`。

但 const 不生成 Temporal instruction，因此：

```text
raw DOT/Graphviz 节点会明显减少
original instruction 数不变
```

这应作为输出紧凑化处理，不能计入减指令收益。

## 9. 地址计算与硬件能力上限

Merge 图共有 198 个 LSU：

| benchmark | LSU | 地址直接来自 add | 该 add 只服务 LSU 地址 |
|---|---:|---:|---:|
| atax | 10 | 7 | 5 |
| autodecoder | 13 | 5 | 4 |
| covariance | 9 | 9 | 8 |
| fft | 18 | 10 | 4 |
| gemm | 7 | 4 | 3 |
| get_tanh | 5 | 3 | 2 |
| histogram | 8 | 4 | 3 |
| kernel_2mm | 9 | 7 | 6 |
| kernel_3mm | 9 | 9 | 9 |
| kmp | 36 | 12 | 12 |
| mergesort | 11 | 8 | 8 |
| nwno | 24 | 16 | 16 |
| spmv | 11 | 6 | 6 |
| triangular | 4 | 4 | 3 |
| viterbi | 24 | 17 | 15 |
| **总计** | **198** | **121** | **104** |

当前 LSU 只有一个完整 address operand，没有 base+offset/index addressing。GEP 被
展开为必要的 mul/add 后，parser 单独无法把这些 add 吸收到 LSU。

如果未来硬件、assembler 和 DOT schema 增加可靠的 base+offset/index addressing，
当前图中“只服务 LSU 地址”的 104 个 add 是 original-op 的静态研究上限：

```text
104 / 1785 = 5.83%
```

这不是现有 ISA 下可直接实现的 parser peephole。

类似地，若未来为 PHI/control-PHI 增加第四动态端口或专用 active-outer encoding，
理论上可重新研究约 240 个当前被挡住的 loopout；当前格式不能安全表达，因此不列入
现阶段优化收益。

## 10. 优化优先级与收益边界

下表中的“上限”不能直接相加，重叠关系见各小节。

| 优化 | 当前样例 original-op 静态上限 | 置信度/限制 | 建议优先级 |
|---|---:|---|---:|
| literal-normalized 纯计算 CSE | 2 | 风险最低，仍需检查 fanout | 1 |
| `BorGateFusion` | 74 | 收益最大；必须证明 Boolean/arrival、polarity、mask 和 false-drop | 1 |
| multi-cycle MergeNew | 4 | 仅 `multiCycleFUHas=1` 时明确合法 | 1 |
| 非 bor 的相同 gen CSE | 11 | firing domain 与 fanout/backpressure 需证明 | 2 |
| 相同 loopout coalescing | 2 | state/handshake 与 route fanout 需证明 | 2 |
| LLVM/pre-region 标量优化 | 未量化 | 可能一次减少多层结构节点，需完整 A/B | 2 |
| minimum-node 模式关闭 parallel load | 约 8 | 明确牺牲并行度 | 3 |
| 扩充 folding + late mark-sweep | 当前接近 0 | 主要改善未来输入和优化后清理 | 3 |
| const interning | raw DOT -568，指令 0 | 只缩输出，不算减指令 | 输出优化 |
| LSU base+offset/index | 最多约 104 | 需要硬件/assembler/schema 扩展 | 硬件方向 |
| PHI active outer | 最多约 240 | 需要新端口或专用 lowering | 硬件方向 |

推荐实现顺序：

1. 实现严格 `BorGateFusion`，先覆盖 single-use producer，再覆盖互补 bor pair；
2. 加入两个明确纯计算 CSE，并把保守 control-token CSE 做成单独 pass；
3. 为 MergeNew 接入显式 `multiCycleFUHas` capability；
4. 对 LLVM/pre-region pass 顺序做逐项 A/B；
5. 最后增加全字段 late mark-sweep，负责清理优化产生的孤儿。

## 11. 不建议的“优化”

以下做法会改变 token/arrival 语义或在现有硬件合同下无法表达：

- 把 predicated `bor x,0` 当普通 `x|0=x` 删除；
- 把 166 个自回 `phiLoop` 当普通 copy 删除；
- 强行把剩余 loopout merge 到 PHI/control-PHI；
- 对某个 loopout 只 merge 部分 consumer；
- 放宽 predstore 的 inner/outer 互斥；
- 用 ordinary binary mode-00 predicate 冒充 active outer；
- 继续穿透已经携带 outer 的 nested loopout；
- 在缺少 alias、volatile、memory-order 元数据的 parser 阶段做激进 load
  forwarding 或 DSE；
- 为减少节点引入 vectorization、unroll 或无意义的位宽转换；
- 只统计 original DOT 减少而忽略 fanout-reduced route instruction。

## 12. 汇总 opcode A/B

| opcode | 未合并 | 已合并 | 变化 |
|---|---:|---:|---:|
| const | 691 | 691 | 0 |
| loopout | 345 | 298 | -47 |
| phiLoop | 263 | 263 | 0 |
| add | 245 | 245 | 0 |
| loadi | 145 | 145 | 0 |
| controlphiLoop | 138 | 138 | 0 |
| bor | 137 | 137 | 0 |
| gen | 116 | 116 | 0 |
| phi | 94 | 94 | 0 |
| slt | 68 | 68 | 0 |
| storei | 53 | 53 | 0 |
| controlphi | 53 | 53 | 0 |
| mul | 52 | 52 | 0 |
| sub | 17 | 17 | 0 |
| eq | 17 | 17 | 0 |
| uneq | 12 | 12 | 0 |
| sgt | 10 | 10 | 0 |
| sleq | 10 | 10 | 0 |
| mergepred | 8 | 8 | 0 |
| band | 8 | 8 | 0 |
| fmul | 8 | 8 | 0 |
| fadd | 7 | 7 | 0 |
| sgeq | 7 | 7 | 0 |
| bxor | 7 | 7 | 0 |
| bshr | 6 | 6 | 0 |
| fsub | 4 | 4 | 0 |
| bshl | 1 | 1 | 0 |
| div | 1 | 1 | 0 |
| **non-const 合计** | **1832** | **1785** | **-47** |
| **raw DOT 合计** | **2523** | **2476** | **-47** |
