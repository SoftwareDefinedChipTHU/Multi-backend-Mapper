# 独立 SAT Mapper

`satmapper` 支持原 PE mesh 和独立 router array，不依赖 MCTS 或 Gurobi。
这里的 mapper 源码与当前工程 SAT 源码一致，CaDiCaL 3.0.1 源码及许可证包含在
`CaDiCaL/` 中。编译使用本目录内的相对路径，可以整体复制到其他位置。

| 文件/目录 | 用途 |
| --- | --- |
| `SATMapper.cpp/.h`、`SATModel.h` | DOT parser、共享 SAT 模型、结果解码及独立合法性检查 |
| `RunSATMapper.cpp` | mesh/router 主程序入口 |
| `SATMapperMinRouting.cpp/.h`、`RunSATMapperMinRouting.cpp` | 原 mesh 最小转发优化版本 |
| `CaDiCaL/` | 求解器完整源码、构建脚本、测试及 MIT 许可证 |
| `makefile` | 独立编译及回归测试 |
| `tests/`、`examples/` | 模型对照测试、CLI 检查及小型输入 |
| `bin/` | 本机验证过的 Windows Cygwin 可执行文件 |

## 编译

Windows 使用 Cygwin 的 GCC/G++ 和 GNU make。在 Cygwin 终端切换到本目录后：

```bash
export PATH=/usr/bin:/bin:$PATH
make -j2 all minrouting
make install-bin
```

第一次编译会自动配置并编译包内 CaDiCaL。输出为 `build/sat/satmapper.exe`
与 `build/sat/satmapper_minrouting.exe`；`install-bin` 将它们放入 `bin/`。
工具安装要求见 [rely.md](rely.md)。本目录不包含编译缓存、历史日志或历史 map。

## mesh / router 开关

八互联 router、6×6×16 的静态映射配置：

```bash
./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 --router 1 --router-like 1 --router-slots 16 --max-fanout 4 --max-route 3 --time-limit 2000 --output result-router --json result-router.json
```

四互联设置 `--router-like 2`。原 mesh 设置 `--router 0`：

```bash
./bin/satmapper.exe --dot examples/tiny.ll.dot --cgra 36 --upper 16 --ls-count 12 --router 0 --router-like 1 --max-fanout 4 --max-route 3 --time-limit 2000 --output result-mesh --json result-mesh.json
```

`--dot` 可以指向任意输入 DOT，`--topology FILE` 可导入自定义有向矩阵，
只有值 1 表示物理链路，兼容 `CGRA_shape.txt` 的格式。

| 参数 | 默认值与含义 |
| --- | --- |
| `--router` | 默认 0；0=PE mesh，1=独立 router 树 |
| `--router-like` | 默认 1；1=八互联，2=四互联，含本地连接及边界环绕 |
| `--cgra` / `--upper` | 36 PE / 每 PE 16 条指令 |
| `--router-slots` | 16；大于 1 的二次幂，限制每 router 不同 source-tag 数 |
| `--max-fanout` | mesh 默认 4，router 默认 0；0 关闭 fanout 拆分 |
| `--max-route` | 默认 2；mesh 计 PE 链路，router 计 router-to-router 链路 |
| `--ls-count` | upper>1 时默认最后两行，否则所有 PE；显式 N 表示最后 N 个 PE 支持 LS |
| `--time-limit` | 默认 1000 秒，0 无限制；约束 CaDiCaL 求解阶段 |
| `--output` | 输出前缀，默认输入 DOT 路径 |
| `--json` / `--dump-cnf` | 统计 JSON / DIMACS 及 `.vars` 变量索引 |

mesh 中，原指令和不同 source 的中间转发均计入 PE 容量。
router 中，PE 只计指令，router 单独计 source-tag 表项；同源多播共享树，
注入和回收端的 router 也计表项，并检查唯一上游及合法树结构。
router 路径编码是 `PE -> PE+P -> ... -> PE+P -> PE`，P 是 PE 总数。
直接互联依赖保留 PE 两端路径，注入/回收不计入 router 跳数。

输出为 `<前缀>.sat.map` 和 `<前缀>.sat.txt`。成功 map 自动经过路径、
LS、PE/router 容量等独立检查，JSON 的 `validation` 为 `PASS`。
退出码：0=SAT，2=UNSAT，3=UNKNOWN/求解超时，1=输入或输出错误。
参数沿用原 SAT 主程序的 `--option value` 写法。

这是静态 placement/routing mapper，阵列数值执行由硬件项目的 TB 检查。
`--time-limit` 不包含整个进程的 parser/建模耗时，需要总进程上限时应由调用者
设置外部 watchdog。

## 运行测试

```bash
make -j2 test-all
```

包含 mesh 独立穷举对照、router 384 组有向拓扑对照、最小转发优化检查，
以及四/八互联、三跳路径 ABI、DIMACS/赋值导出、无解和错误参数的 CLI 检查。
测试输出写入本目录的 `build/`。

可单独执行 `test`、`test-router`、`test-minrouting` 或 `test-cli`。
模型测试与 CLI 测试不启动阵列仿真。

## Windows PowerShell 使用

将安装的 Cygwin `bin` 加入 PATH 后，可直接运行：

```powershell
./bin/satmapper.exe --dot examples/tiny.ll.dot --router 1 --router-like 1 --max-fanout 4 --max-route 3 --output result --json result.json
```

预编译文件已静态链接 C++/GCC 运行库，只需要 Cygwin 的 `cygwin1.dll`。
它们包含自己的 SAT 求解器，不会调用外部 MCTS 或 ILP 程序。
