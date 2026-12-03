# 工具依赖

本目录的代码依赖 CaDiCaL 3.0.1，源码及 MIT 许可证已随包提供，默认无需下载。
不依赖 AriadneMapper/MCTS 源码、Gurobi、LLVM 或硬件工程目录。

Windows 编译安装 Cygwin，并选择以下包：

| 工具包 | 用途 |
| --- | --- |
| `gcc-g++`、`gcc-core` | C++17 mapper 及 CaDiCaL 编译 |
| `make`、`binutils` | GNU make、静态库及链接工具 |
| Cygwin 基础 shell/coreutils、`sed`、`grep`、`awk` | CaDiCaL configure 与构建脚本 |
| `python3` | `test-cli` / `test-all` 的 Python 检查 |

已验证 Cygwin GCC 12.4.0、GNU make 4.4.1。Windows 构建应在 Cygwin 终端执行，
确保 `g++`、`gcc`、`make` 来自 Cygwin。Python 检查只使用标准库。

仅运行随包 Windows exe 时，安装 Cygwin 基础运行环境并将其 `bin` 加入 PATH，
让系统能找到 `cygwin1.dll`；无需安装 Gurobi，也无需先编译 MCTS。

Linux 可使用 C++17 GCC/G++、GNU make、POSIX shell 工具和 Python 3 重新编译，
生成的本机可执行文件保持 makefile 中的 `.exe` 命名。
