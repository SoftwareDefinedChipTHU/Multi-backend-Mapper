# AriadneMapper Bug 审查汇总

审查日期：2026-07-30

## 1. 审查范围

本报告重点审查当前两个 Release 变体的活跃路径：

- `II=1`
- `maxFanOut>=2`
- `mapRelease.exe`（`USECLUSTER=0`）
- `clusterRelease.exe`（`USECLUSTER=1`）
- DOT 解析、图重写、placement、routing、HIGHQ、validator、cluster 解码、CLI、构建及测试链路

按约定，本报告不考虑：

- modulo mapping / `II>1`
- `maxFanOut=1`

`USETHREAD=1` 和 `NCut` 当前没有启用，因此不计入当前 Release 的主要风险；其已确认问题单独记录在附录。

## 2. 结论摘要

当前最严重的问题不是搜索算法本身，而是 DOT 解析器采用 fail-open 策略：

1. 合法节点可能被漏解析；
2. 未知类型可能被当作 `const` 删除；
3. 缺失端点可能被静默绑定到 node 0 或其他错误节点；
4. validator 只检查解析后的内部图，无法发现输入 DFG 已被错误篡改。

因此，当前 Release 确实可能：

- 对错误 DFG 完成 mapping；
- validator 报告 `0 error(s)`；
- 输出 `validation success!` 并以 0 退出。

### 2.1 问题清单

| ID | 严重度 | 分类 | 简述 | 状态 |
|---|---|---|---|---|
| FUNC-001 | P0 | 错误 mapping | 缺少 `level` 时漏节点，并把悬空边错误绑定到其他节点 | 已用仓库样例复现 |
| FUNC-002 | P0 | 类型/解析 | 节点类型取自节点名，不取 `[opcode=...]` | 静态确认 |
| FUNC-003 | P0 | 类型/解析 | 未知类型在 Release 中变成 `0/const` 后被删除 | 静态确认 |
| VAL-001 | P1 | Validator | 路由内部 PE 与 route resource ledger 没有精确双向对应 | 静态确认 |
| FUNC-004 | P1 | HIGHQ | `qualityEstimate*` 把节点元数据与错误 placement 组合 | 仓库图已确认触发 |
| FUNC-005 | P1 | 输入链路 | 测试脚本把 `noundef` 错改成 `noalias`，可能改变程序语义 | 静态确认，依赖输入别名 |
| FAIL-001 | P2 | 假失败 | 重复 operand 边被重复计入物理邻接需求 | 仓库图已确认触发形态 |
| CLI-001 | P2 | CLI/cluster | cluster 的 `--max` 只影响临时预检图，不约束最终图 | 静态确认 |
| IDX-001 | P2 | 索引/元数据 | loopout 使用错误 edge 下标和原始 op ID 索引 `levels` | 静态确认 |
| TYPE-001 | P2 | 类型模型 | 两对 opcode 共用相同类型 ID | 待 ISA 规格确认 |
| TYPE-002 | P3 | 类型拼写 | `philoop/controlphiloop` 大小写错误 | 已确认，当前分支结果相同 |
| META-001 | P3 | 元数据解析 | 多位数 `canParallel` 被拆成多个前缀数值 | 静态确认 |
| BUILD-001 | P2 | 构建 | 非 Release-x64 配置不遵守 `MapperUseCluster` | 静态确认 |
| BUILD-002 | P2 | 构建 | 旧 makefile 未链接 validator 源文件 | 静态确认 |
| TEST-001 | P2 | 测试覆盖 | 脚本没有运行 mapper/validator，且无 `udiv/rem/urem` 样例 | 静态确认 |

## 3. 功能性错误：会导致错误 mapping

### FUNC-001：缺少 `level` 会漏节点并把边错误接到 node 0

严重度：**P0**

相关位置：

- `montecarlo.cpp:872`
- `montecarlo.cpp:894-944`
- `montecarlo.cpp:1171-1182`
- `montecarlo.cpp:1250`
- `montecarlo.cpp:1377-1401`

#### 原因

节点正则为：

```cpp
std::regex pattern0(
    "([a-zA-Z]+)(\\d+)\\[opcode=[a-zA-Z]+\\].*\\[level=(\\d+)\\]");
```

该正则强制要求节点具有 `[level=数字]`。但后续代码又试图支持缺少 level 时使用默认值 0：

```cpp
else {
    levels.push_back(0);
}
```

由于节点必须先通过正则，缺省分支对没有 level 的节点实际上不可达。

节点被跳过后，边仍然会被解析。转换边端点时：

- 源端点找不到，`mmk` 保持初值 0；
- 目标端点找不到，`mmk` 可能沿用源端点的值；
- 失败只由 `assert` 阻止；
- Release 定义了 `NDEBUG`，断言被移除。

结果是边被静默改接到 node 0、错误终点或形成错误自环。

#### 已复现案例

`balanced-accumulate.dot:22`：

```dot
const20[opcode=const];
```

该节点没有 level。原边为：

```dot
const20->store15[operand=1][size=32];
```

正确解析时，`const20` 应作为常量节点删除，其出边也应删除。但当前解析器先漏掉该节点，因此它不会进入 `toRemove`，原边被保留。

Release 运行结果：

```text
not find 20
[validator] 0 error(s)
validation success!
EXIT_CODE=0
```

生成 map 的 `connections` 中出现：

```text
[0, 11]
```

即原本不应存在的 `const20 -> store15` 被改成 internal `op0 -> op11`。

另一个现有样例 `balanced-mults2.dot` 的 42 个节点全部缺少 level。全部节点被跳过后，代码在：

```cpp
int min = tmpNum[0];
```

访问空数组，Release 以 `0xC0000005` 退出。

#### 语料扫描

根目录 56 个 DOT 文件中，共发现 43 个缺少 level 的节点：

- `balanced-accumulate.dot`：1 个；
- `balanced-mults2.dot`：42 个。

#### 建议修复

1. 不应在节点主正则中强制 level；
2. 从正则捕获结果读取 node ID、opcode 和可选属性；
3. 在图重写前验证每条边的两端都存在；
4. 查找端点失败必须返回 fatal parse error，不能使用默认下标；
5. 空图或全 const 图应显式处理，不能访问 `tmpNum[0]`；
6. validator 应保留输入图摘要，并验证解析前后的节点及边转换关系。

### FUNC-002：节点类型取自节点名，而不是 `[opcode=...]`

严重度：**P0**

相关位置：

- `montecarlo.cpp:872`
- `montecarlo.cpp:896-913`
- `montecarlo.cpp:1044-1049`
- `dynamic_mapping_validator.cpp:211-214`
- `dynamic_mapping_validator.cpp:261-264`

#### 原因

正则虽然匹配了 `[opcode=...]`，但代码没有使用捕获到的 opcode，而是从整行开头手工读取节点 ID 的字母前缀。

例如：

```dot
add0[opcode=udiv][level=0];
```

会被编码为：

```text
add = 2
```

而不是：

```text
udiv = 52
```

如果节点行有缩进，手工解析还会把前导空格加入 `myType`，使一个已知类型变成“未知类型”，随后触发 FUNC-003。

#### 影响

- 指令类型语义错误；
- 可能绕过对某些特殊类型的 placement 限制；
- 两个 Release 变体均受影响；
- validator 只看到错误生成但仍在字典中的数值类型；
- 原始 opcode 字符串没有保存在 `TaskNode` 中，因此 validator 无法恢复并比较。

#### 当前语料状态

根目录现有 DOT 中没有发现“节点名前缀与 opcode 属性不一致”的行，但解析器本身的行为已静态确认。

#### 建议修复

- `[opcode=...]` 应是操作类型的唯一来源；
- 节点 ID 只用于获取原始 op number；
- 节点名前缀可以作为可选一致性检查，但不能决定类型；
- validator 应能对照输入 opcode 与内部 `node_type`。

### FUNC-003：未知类型在 Release 中变成 `const` 并被删除

严重度：**P0**

相关位置：

- `mapperfirst.vcxproj:129`
- `montecarlo.cpp:1044-1049`
- `montecarlo.cpp:1156-1183`
- `clustering.h:187`

#### 原因

Release-x64 定义：

```text
NDEBUG
```

未知类型只会打印：

```text
Wrong type ...
```

随后依赖 `assert` 中断。但 Release 移除断言后，代码继续执行：

```cpp
taskint.push_back(this->dic_task_ch[myType]);
```

`std::map::operator[]` 会为未知键插入默认值 0，而 0 正是 `const` 的类型 ID。

之后该真实操作会被当作常量节点删除。它的出边被删除；仍然指向它的入边可能再经 FUNC-001 的端点回退改接到错误节点。

#### 影响

- 真实操作被静默删除；
- 数据依赖被截断或改写；
- parser 仍可能构造出可映射的错误 DFG；
- validator 只检查删错后的内部图，因此可能报告成功。

此前缺少 `udiv/rem/urem` 时会进入该通用路径。现在三个名字已补入：

```text
udiv = 52
rem  = 53
urem = 54
```

但通用的 fail-open 机制仍未修复。

#### 建议修复

- 类型查找使用 `find()` 或 `at()`；
- 未知 opcode 必须立即返回 parse failure；
- 禁止用 `operator[]` 查询类型；
- parse failure 必须向 `RunMapperAttempt` 传播为 fatal failure。

### FUNC-004：HIGHQ 奖励使用错误操作的 placement

严重度：**P1**

相关位置：

- `montecarlo.cpp:289-327`
- `montecarlo.cpp:1460-1490`
- `Env.cpp:343-344`
- `Env.cpp:998-999`
- `verifying.cpp:55-59`
- `verifying.cpp:154-158`

#### 原因

真实 placement 按操作 ID 写入：

```cpp
op_mapping_list[opnodes_list[current_node]->op_num]
```

但 `qualityEstimate()` 和 `qualityEstimateFast()` 在检查：

```cpp
opnodes_list[k]
```

的 level、inner、depth 后，却读取：

```cpp
op_mapping_list[k]
```

long-edge 优化会重排 `opnodes_list`，此后：

```text
opnodes_list[k]->op_num != k
```

因此一个操作的循环元数据会和另一个操作的 PE 位置组合。

#### 已确认触发

按当前源码规则复算：

- `atax.ll.dot`：
  - `opnodes_list[7]->op_num = 8`
  - `opnodes_list[9]->op_num = 12`
- `balanced-mac.dot`：
  - `opnodes_list[3]->op_num = 8`

错误统计直接用于 HIGHQ MCTS reward，因此搜索会按错误质量选择动作。

#### 影响

- 最终 mapping 通常仍满足合法性 validator；
- 但 HIGHQ 选择的不是正确目标函数下的 mapping；
- 可能造成负载分布、loop depth 分布和 routing 质量退化。

#### 建议修复

读取 placement 时使用：

```cpp
op_mapping_list[opnodes_list[k]->op_num]
```

同时增加测试，强制覆盖 `currentOrder` 非恒等的图。

### FUNC-005：测试输入链路把 `noundef` 错改成 `noalias`

严重度：**P1**

相关位置：

- `CsourceTest/runopt.bat:54`
- `CsourceTest/runoptmerge.bat:54`

当前脚本执行：

```powershell
-replace '\bptr noundef\b', 'ptr noalias'
```

`noundef` 表示参数值不能包含未定义位；`noalias` 则是更强的指针别名承诺。两者不是可替换属性。

如果两个普通 C 指针参数可能别名，错误增加 `noalias` 后，LLVM 优化器可以基于虚假的不别名假设改变程序，生成语义不同的 IR 和 DFG。

#### 建议修复

- 删除该文本替换；
- 如果某些输入确实满足 noalias，应从源程序 `restrict`、前端属性或经过验证的分析中产生；
- 增加允许指针别名的回归用例。

## 4. Validator 功能缺口

### VAL-001：内部 routing PE 与 route resource ledger 没有精确双向对应

严重度：**P1**

相关位置：

- `Env.cpp:622-674`
- `Env.cpp:852-904`
- `dynamic_mapping_validator.cpp:428-435`
- `dynamic_mapping_validator.cpp:518-590`
- `dynamic_mapping_validator.cpp:593-633`
- `cluster_mapping_validator.cpp:1529-1534`

#### 正常不变量

对于一条路径：

```text
A -> B -> C
```

B 是内部 routing PE。正常 mapping 应同步：

1. 把 B 加入 `current_routepe`；
2. 增加 B 的 `pe_mapping_list` 占用；
3. 创建对应 `addedRoute`；
4. 创建对应 `route_mapping_list`；
5. cluster 模式下使用正确的 `route_weight`。

#### 当前漏检

validator 只检查：

- 已存在的 route node 是否位于任意一条路径的内部 PE 集合中；
- route 相关 vector 的长度是否一致；
- 当前已有 route node 重算出的容量是否匹配 occupancy。

它没有验证：

- 每一次内部 path PE 使用都有对应 route node；
- route node 与具体 DFG edge、path 和内部位置的精确对应；
- 同一 PE 多次被不同路径使用时的 multiplicity；
- route node 的 `clusterWeight` 是否等于真实 `route_weight`；
- `current_routepair` 是否属于正确的源、目标和 path。

由于内部 PE 使用被压成一个集合，一份 route node 还可能错误地“覆盖”多次使用。

#### 最小错误状态

路径仍记录为：

```text
A -> B -> C
```

但同时删除：

- B 对应的 route node；
- B 的 occupancy；
- 对应 ledger 项。

路径端点、hop、可达性、vector size 和由现有 route node 重算的容量仍可能全部通过。

#### 影响

validator 本身不会创建坏 mapping，但它不能保证 routing resource 完整性，可能接受实际容量被低估的 mapping。cluster 的多单元 `route_weight` 会放大该风险。

#### 建议修复

从每条 `routingPath` 重建期望 route resource 多重集合：

```text
(source_op, destination_op, internal_pe, occurrence, expected_weight)
```

再与：

- `addedRoute`
- `route_mapping_list`
- `current_routepe`
- `current_routepair`
- `pe_mapping_list`

做精确双向比较。

## 5. 功能性假失败与 CLI 错误

### FAIL-001：重复 operand 边被重复计入物理邻接需求

严重度：**P2**

相关位置：

- `montecarlo.cpp:1443-1457`
- `montecarlo.cpp:1496-1516`
- `Env.cpp:17`
- `Env.cpp:43`
- `Env.cpp:84`
- `Env.cpp:683-697`
- `Env.cpp:716-730`

代码已经计算唯一 `(src,dst)` 边，但构造 `child_nodes/parent_nodes` 时仍遍历未去重边。

`_find_available_pe()` 使用：

```cpp
childNum = n->child_nodes.size();
```

并要求候选 PE 的可用连接数至少为 `childNum`。同一 producer 同时连接同一 consumer 的两个 operand 时，会被错误当作需要两个不同物理邻接。

实际 routing 逻辑又按 `(src,dst)` 去重，只生成一条物理 route。

#### 现有样例

`get_tanh.ll.dot:77-78`：

```dot
bor22->fmul24[operand=0][size=32];
bor22->fmul24[operand=1][size=32];
```

根目录 DOT 中共发现 7 组重复 `(src,dst)`：

- `get_tanh.ll.dot`：1 组；
- `mNew.cluster.ll.dot`：2 组；
- `mNew.ll.dot`：2 组；
- `m_opt.ll.dot`：2 组。

#### 影响

合法候选 PE 可能被提前排除，最终表现为可映射图错误失败或搜索空间无谓缩小。

#### 建议修复

明确 fan-out 和物理 route 的语义是：

- 按 operand edge 计数；或
- 按唯一 consumer 计数。

当前 routing 按唯一 `(src,dst)` 处理，因此 candidate filter、fan-out reduction 和 validator 应使用同一规则。

### CLI-001：cluster 模式的 `--max` 只影响临时预检图

严重度：**P2**

相关位置：

- `RunMapper.cpp:32`
- `RunMapper.cpp:42`
- `RunMapper.cpp:63`
- `RunMapper.cpp:90-96`
- `RunMapper.cpp:291`

执行流程：

1. 先用用户 `maxFanOut` 构造 `baseEnv`；
2. 使用这张临时图做节点容量预检；
3. cluster 真正开始时重新以 `UPPEROUT=1000` 解析；
4. 最终 cluster fan-out 由 `splitsNum` 控制。

#### 影响

- `--max` 没有约束最终 cluster graph；
- 较小的 `--max` 可能在临时图插入更多 route node；
- 临时图可能因此触发 `Too many nodes`；
- 本来可由 cluster 路径完成的图被错误提前拒绝。

当前证据能确认 CLI 语义错误和假失败风险，但不足以证明它会让非法 cluster mapping 通过。

#### 建议修复

- cluster 模式不应构造两张采用不同 fan-out 规则的图做预检；
- 明确区分 `--max` 与 `--splitsNum` 的语义；
- help 中说明两者分别约束哪一层图；
- 预检必须针对真正进入 mapping 的最终图。

## 6. 类型、索引与元数据问题

### IDX-001：loopout 使用错误下标读取目标 level

严重度：**P2**

相关位置：

- `montecarlo.cpp:638`
- `montecarlo.cpp:786`

当前代码：

```cpp
levels[Dsts[v]]
```

存在两个独立错误：

1. `v` 是当前源节点出边列表中的位置，应先使用 `index[v]` 获取全局 edge；
2. `Dsts[...]` 是原始 op ID，不是 `levels` 的紧凑 vector 下标。

#### 影响

- 错误判断 loopout 的 route 是否跨 level；
- 给插入的 route node 写错 level、inner、depth 和 canParallel；
- HIGHQ 可能据此计算错误质量；
- op ID 超出 vector 大小时会发生越界和未定义行为。

#### 建议修复

先取真实目标 ID：

```cpp
const int destination_id = Dsts[index[v]];
```

再通过 `opnum` 建立的 `id -> compact index` 映射访问 `levels`。

### TYPE-001：类型 ID 非单射

严重度：**P2，待规格确认**

相关位置：

- `clustering.h:197-198`
- `clustering.h:230-232`

当前冲突：

```text
phiLoop       = 37
fadd          = 37
controlphiLoop = 38
fmul           = 38
```

字典有 57 个键，但只有 55 个唯一数值。`TaskNode` 只保存整数类型，解析后无法区分上述两对 opcode。

当前 mapper 没有对这两对类型设置不同 PE 约束，因此尚不能直接证明 placement 非法。如果 ISA 规定它们语义或资源需求不同，则必须分配唯一 ID。

### TYPE-002：`philoop/controlphiloop` 大小写错误

严重度：**P3**

相关位置：

- `clustering.h:434`
- `clustering.h:453`

字典中的正确键为：

```text
phiLoop
controlphiLoop
```

代码却查询：

```text
philoop
controlphiloop
```

`operator[]` 会插入两个值为 0 的新键，使类型判断本身失效。

当前对应的 if/else 分支最终都把矩阵权重设置为 5，所以目前没有改变聚类结果，但这是确定的类型拼写错误。

### META-001：多位数 `canParallel` 解析错误

严重度：**P3**

相关位置：

- `montecarlo.cpp:1023-1032`

当前代码在读取每个字符后立即执行一次：

```cpp
tParallel.push_back(std::stoi(level));
```

例如：

```text
12,13
```

会解析为：

```text
1,12,1,13
```

当前 `II=1` 主路径中相关 canParallel 评分代码基本未启用，因此属于低优先级元数据错误。

## 7. 构建与测试覆盖

### BUILD-001：非 Release-x64 配置不遵守 `MapperUseCluster`

严重度：**P2**

相关位置：

- `mapperfirst.vcxproj:27`
- `mapperfirst.vcxproj:78-110`
- `mapperfirst.vcxproj:123-129`
- `clustering.h:39-41`

只有 Release-x64 把：

```text
MapperUseCluster
```

传入：

```text
USECLUSTER
```

Debug-x64 和 Win32 配置缺少该定义，会落到 `USECLUSTER=0` 的默认值。因此即使传 `/p:MapperUseCluster=1`，Debug 构建也仍可能得到 noncluster 程序。

### BUILD-002：旧 makefile 未链接 validator

严重度：**P2**

相关位置：

- `makefile:4-17`
- `montecarlo.cpp:22-68`

makefile 没有编译：

- `dynamic_mapping_validator.cpp`
- `cluster_mapping_validator.cpp`

但 `montecarlo.cpp` 无条件引用其中函数，因此该构建路径会产生未解析符号。

### TEST-001：没有 mapper/validator 端到端覆盖

严重度：**P2**

相关位置：

- `CsourceTest/runopt.bat:71-78`
- `CsourceTest/runoptmerge.bat:71-78`

两个脚本在 postprocessing 成功后直接返回 0，没有运行：

- `mapRelease.exe`
- `clusterRelease.exe`
- dynamic validator
- cluster validator

当前已生成 DOT 中也没有发现：

```text
opcode=udiv
opcode=rem
opcode=urem
```

因此新增三种 opcode 虽已编译进入两个 Release，但现有脚本不能证明它们能被两个变体正确解析和映射。

## 8. Release 产物核验

当前产物与 `CsourceTest` 副本一致：

### mapRelease.exe

```text
SHA-256:
DBDD0BC1D0A83B1AD160FFCB871A9FEB37D7B719B8DC88CC277BA6EEF2C28D15
```

以下两份相同：

- `x64/Release/mapRelease.exe`
- `CsourceTest/mapRelease.exe`

### clusterRelease.exe

```text
SHA-256:
BE1B4EA6B7C616EDEF4C78233A8875E87F70FB0584846859D608E559B99714D7
```

以下两份相同：

- `x64/Release/clusterRelease.exe`
- `CsourceTest/clusterRelease.exe`

因此，之前重新编译和复制 Release 产物的结果没有混淆。

## 9. 建议修复顺序

### 第一批：阻止错误图被成功映射

1. 修复缺 level 节点解析；
2. 删除端点查找的默认下标回退；
3. 使用 `[opcode=...]` 作为唯一类型来源；
4. 未知 opcode 立即 fatal failure；
5. 增加输入图与内部图的一致性验证。

### 第二批：增强最终正确性保障

1. validator 精确核对 routing path 与 resource ledger；
2. 修复 HIGHQ placement 索引；
3. 删除 `noundef -> noalias` 替换；
4. 修复 loopout destination level 索引。

### 第三批：消除假失败和配置分歧

1. 统一重复边的 fan-out/route 语义；
2. 统一 cluster 的 `--max` 和 `--splitsNum` 行为；
3. 修复类型 ID、大小写和 canParallel；
4. 统一所有构建配置；
5. 增加两个 Release 的端到端回归测试。

## 10. 建议新增回归测试

至少增加以下测试：

1. 节点无 level，但应默认 level 0；
2. 所有节点无 level，程序应返回明确 parse error，不得崩溃；
3. 节点名前缀与 opcode 不一致；
4. 节点行带缩进和空格；
5. 未知 opcode；
6. `udiv/rem/urem` 在 map 和 cluster 两个变体中分别运行；
7. 边引用不存在节点；
8. 仅包含 const 的图；
9. 同一 `(src,dst)` 连接多个 operand；
10. `currentOrder` 非恒等的 HIGHQ 图；
11. routing path 内部 PE 缺 route ledger；
12. cluster `route_weight>1` 被低报；
13. cluster 的不同 `--max`/`--splitsNum` 组合；
14. 允许指针别名的 C 输入。

## 附录 A：当前未启用路径中的已确认问题

以下问题不影响当前 `USETHREAD=0`、LDG cluster Release，因此不计入主要风险排序。

### A-001：USETHREAD 容量不足反而返回成功

- `multithreading.cpp:1262-1266`
- `RunMapper.cpp:127-132`

`num_nodes > II * CGRA_size * upper` 时打印 `Nodes too much` 后返回 1，而调用方把 1 解释为成功。

### A-002：USETHREAD 的 `forget=0` 会保留旧动作树

- `multithreading.cpp:1302-1314`
- `multithreading.cpp:1329-1333`

只替换 `root->state`，却保留上一节点的 `children/action`，下一轮可能把旧动作直接用于当前节点。

### A-003：USETHREAD detached worker 存在线程生命周期竞态

- `multithreading.cpp:247-257`
- `multithreading.cpp:328-338`
- `multithreading.cpp:827-883`

worker 被 detach，主线程只等待 idle 标志，没有 join；下一轮会立即重置全局状态并重新初始化同步对象，旧 worker 可能继续访问它们。

### A-004：NCut 使用错误步长读取特征矩阵

- `clustering.h:829-833`
- `RunMapper.cpp:88`

矩阵以 `i*nDim+j` 保存，但 NCut 使用 `i*k+j` 读取。当前 NCut 调用已注释。

### A-005：JacbiCor 遇到重复特征值可能解引用 `map::end()`

- `clustering.h:591-605`

`std::map<double,int>` 会丢失重复特征值，循环条件又通过逗号运算符忽略 `iter!=end()`。当前只影响未启用的 NCut 路径。
