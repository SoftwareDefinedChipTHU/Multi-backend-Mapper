# C benchmark MergeNew 节点缩减报告

测试日期：2026-07-28

## 测试方法

同一个 C benchmark 分别执行：

```bat
runopt.bat benchmark.c benchmark.ll
runoptmerge.bat benchmark.c benchmark.ll
```

- `runopt.bat`：`--merge close --literal-gen open`
- `runoptmerge.bat`：`--merge open --literal-gen open`
- Clang、LLVM opt passes、`parseintrinsics.py`、`parseconst.py` 和
  `LiteralSlotOptimizer` 设置完全相同。
- 15 个 benchmark 的两份最终 LLVM IR 在忽略第一行 ModuleID 临时路径后
  均逐字一致，因此 A/B 的实际变量只有 MergeNew。
- 指令节点数按最终 DOT 中带 `[opcode=...]` 且 opcode 不是 `const` 的节点
  声明统计，与后端日志 `total_op nodes are N` 一致。

## 逐 benchmark 结果

| Benchmark | Merge 关闭 | Merge 开启 | 减少节点 | 缩减率 |
|---|---:|---:|---:|---:|
| `atax` | 52 | 52 | 0 | 0.00% |
| `autodecoder` | 127 | 126 | 1 | 0.79% |
| `covariance` | 91 | 88 | 3 | 3.30% |
| `fft` | 157 | 154 | 3 | 1.91% |
| `gemm` | 68 | 68 | 0 | 0.00% |
| `get_tanh` | 26 | 26 | 0 | 0.00% |
| `histogram` | 34 | 34 | 0 | 0.00% |
| `kernel_2mm` | 87 | 85 | 2 | 2.30% |
| `kernel_3mm` | 122 | 116 | 6 | 4.92% |
| `kmp` | 285 | 268 | 17 | 5.96% |
| `mergesort` | 182 | 175 | 7 | 3.85% |
| `nwno` | 321 | 314 | 7 | 2.18% |
| `spmv` | 69 | 69 | 0 | 0.00% |
| `triangular` | 41 | 41 | 0 | 0.00% |
| `viterbi` | 170 | 169 | 1 | 0.59% |
| **15 个样例合计** | **1832** | **1785** | **47** | **2.57%** |

总缩减率使用加权公式：

```text
(1832 - 1785) / 1832 = 2.57%
```

没有直接平均各 benchmark 的百分比。

如果把 DOT 中额外生成的 `const` 节点也计入，则 15 个样例合计为
`2523 -> 2476`，仍然减少 47 个节点，缩减率为 1.86%。MergeNew 不删除
const，所以两种统计的绝对缩减量相同。

## Merge 类型

47 个被删除的 loopout 中：

- type18 data loopout：45 个；
- type37 control loopout：2 个；
- type37 分别来自 `kmp` 和 `viterbi`。

最终 DOT 的净节点差与每次运行的 `MergeNew removed` 总数完全一致。

9 个 benchmark 产生了节点缩减，6 个 benchmark 没有产生缩减。
单项绝对缩减最多的是 `kmp`：`285 -> 268`，减少 17 个节点。

## `autodecoder` 修复说明

初次测试时，旧 `parseParallelLoad` 只把无 predicate 链首的空 `pred`
字符串复制给后续 load，却没有同步 `haspred`。这使 `%8`、`%12` 形成
`haspred=1, pred=""` 的不一致状态，validator 因而报告：

```text
E_MISSING_OPERAND
@adpcm_decoder %12 loadi operand1: required operand has no source
@adpcm_decoder %8  loadi operand1: required operand has no source
```

`parseParallelLoad` 现已改为原子复制 `haspred`、`pred`、`isreversed`
和内部 predicate 指针。修复后 Merge 关闭和开启均通过 validator，节点数
为 `127 -> 126`；删除的是 1 个 type18 data loopout。

## 结果目录

```text
csourcetest/result/
|-- nomerge/   MergeNew 关闭的 LL、allocateMem、RED、DOT 和运行日志
|-- merge/     MergeNew 开启的 LL、allocateMem、RED、DOT 和运行日志
`-- merge_node_reduction.md
```

全部 15 个样例的两份 DOT 均通过当前 validator。两个结果目录中均没有遗留
`temp_*.ll`。
