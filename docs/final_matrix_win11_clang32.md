# Win11 clang32 补验报告（4 组，有效矩阵 92→96）

> **当前基线证据**：本文是 `main = 2937b68` 代码基线的 Win11 clang32 补验真实执行结果。
> 结果目录在桌面持久盘（禁止 `/tmp`），串行执行（与 task-63 的 MinGW/MSVC 矩阵不并发）。

- 日期：2026-12-03
- 代码基线：`main = 2937b68`；工作树 `/home/wpx/桌面/tmp/platform-team/m132`，分支 `platform/m132`
- 执行机：Windows 11（MSYS2 junction `C:\msys2` -> `D:\Program Files\msys2`），`ssh win11`
- 结果目录：`/home/wpx/桌面/tmp/final-matrix/win11-clang32/`（`summary.tsv`、`EXIT=0`、4 个 JSON、逐组日志）

## 1. 工具链与真实执行

- 编译器：`C:/msys2/ucrt64/bin/clang++.exe`（Clang 23.1.5，MSYS2），目标 `--target=i686-w64-mingw32`，
  头文件/库用 `C:/msys2/mingw32`（GCC 16.2 i686）sysroot；`run_group.py` 单进程串行。
- 执行器：`tools/cross_matrix/run_group.py`，4 组（Debug/O1/O2/O3），每组 **86 个真实用例**
  （与 MinGW 12 组、MSVC 同口径）。
- 结果：

| 组 | 用例 | 结果 |
| --- | --- | --- |
| win11-clang32-Debug | 86 | **PASS 86/86**（warnings 3） |
| win11-clang32-O1 | 86 | **PASS 86/86**（warnings 3） |
| win11-clang32-O2 | 86 | **PASS 86/86**（warnings 3） |
| win11-clang32-O3 | 86 | **PASS 86/86**（warnings 3） |

- `EXIT=0`；串行证据：`clang32.console.log` 中 GROUP-START/END 均带 UTC 时间戳，逐组串行。
- 有效矩阵：**92 → 96 组**（Win11 由 12 组 MinGW + 2 组 MSVC + 4 组 clang32 补验 = 18 组）。

## 2. 环境适配（均为真实踩坑，已在执行器中固化）

1. **GCC 16.2 的 intrinsic 头目录不能直接 `-isystem`**：`C:/msys2/mingw32/lib/gcc/i686-w64-mingw32/16.2.0/include`
   含 GCC 版 `mmintrin.h`/`emmintrin.h`，clang 解析其 `__builtin_ia32_*` 名会报未声明（`gtest-all.cc` DEP-FAIL）。
   去掉该目录、由 clang 自带 resource-dir 头接管即可。
2. **clang 23 驱动直链的 EH ABI 失效**：用 clang 直接链接时，`throw/catch`（含 `throw 1; catch(int)` 最小复现）
   全部 terminate；改由 **mingw32 g++ 链接**（clang 只负责编译）后异常正常。
   已实现 `clang32wrap.exe` 调度器：编译/预处理/汇编走 clang++，链接走 `/mingw32/bin/g++.exe`。
3. **g++ 链接两个必要条件**：必须显式 `-m32`；且**不能带 `-B C:/msys2/mingw32/lib`**（会选错启动文件/运行时，
   同样导致 EH 失效）。wrapper 在链接时剥掉 `-B` 及其参数并补 `-m32`，编译时保留 `--target=i686-w64-mingw32`。
4. **i686 运行时 DLL**：运行 exe 前 `PATH` 必须含 `/mingw32/bin`（libstdc++-6/libgcc_s_dw2-1/libwinpthread-1），
   否则 86 个用例全部空 detail 的 RUN-FAIL（Windows 进程加载失败）。

## 3. 结论与边界

- Win11 clang32 4 组真实 86/86 PASS；排除清单中 Win11 clang32 一项可移除，有效矩阵 92→96。
- 该工具链是"clang 编译 + g++ 链接"的交叉组合（非纯 clang 工具链），环境细节已固化在
  `/home/wpx/桌面/tmp/cxx14-clang32-stage/wrap.c` + `run_clang32.sh`，可复现。
- 无 skip/allowlist；失败与重跑历史：首轮 51/86（EH 未启用）、次轮 0/86（wrapper 把 `--target` 也剥掉导致
  对象格式错误）均保留在 `win11-clang32/out/*.log` 与 `run_meta.txt` 的轮次记录中，最终轮才 PASS。
- B6（AArch64 `current_exception` sret）仅 AArch64，不涉及 Win11。
