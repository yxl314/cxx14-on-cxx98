# main@8d5f7070 win11 严格档验证报告

> 报告日期：2026-12-16
> 验证对象：`cxx14_on_cxx98` 最新 main `8d5f7070`（父提交 `774ad10b`，仅 1 个提交：`test(type_traits): wchar_t make_signed 基线按平台条件化`）
> 验证 worktree：`/home/wpx/桌面/tmp/cxx14-worktrees/108-final-win11`（分支 `feat/108-final-win11`）
> 远程工作目录：win11 `C:/Users/wpx/Desktop/tmp/cxx14-main-774-verify`（MSYS：`/c/Users/wpx/Desktop/tmp/cxx14-main-774-verify`）
> **结论：8 配置中 7 PASS、1 FAIL（clang-O0，Windows 文件系统 rename 瞬态错误，构建期失败、未进入 ctest，不计 PASS）**。7 个 PASS 配置各 247/247、合计 **1729 次测试执行全部 PASS**，0 failed、0 skipped、0 warning、0 error。门禁未跑（按 lead 口径，门禁只在 ubuntu26 执行）。

## 1. 方法与纪律

| 项 | 口径 |
|---|---|
| 严格旗标 | CXX：`-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O0/O1/O2/O3`；C：`-Wall -Wextra -Werror -g -O0/O1/O2/O3` |
| 构建类型 | `-DCMAKE_BUILD_TYPE=`（空，避免生成器附加优化；优化档只由显式旗标控制） |
| 生成器 | Ninja 1.13.2（CMake 4.5.1 / CTest 4.5.1） |
| 构建/测试 | `cmake --build build-<cfg> -j2`；`ctest --test-dir build-<cfg> -j2 --output-on-failure --timeout 600` |
| 并行额度 | gcc-O0..O3、clang-O0 在 2 核额度下 `-j2`；按 lead 新增 6 核额度，clang-O1/O2/O3 改 `-j6`（仍逐配置串行，同一时刻只有一个构建/测试） |
| 矩阵 | MSYS2 GCC 16.2.0 与 MSYS2 Clang 23.1.5 × `-O0/-O1/-O2/-O3` = 8 配置 |
| 纪律 | 所有指令严格串行；每条命令 ≤ 并行额度；仅使用 win11 桌面 tmp；未写系统目录 |
| 源码同步 | 本地 worktree `git archive HEAD` → tar-over-ssh → win11 桌面 tmp；8405 个常规文件逐个 sha256 与本地暂存清单**一致 8405/8405**（双端清单 sha256 同为 `360c4d6f…`） |
| 判定 | FAIL/SKIP 不计 PASS；PASS 配置 0 skipped |

## 2. 验证环境

| 项 | 值 |
|---|---|
| 机器 | `tipray`（ssh 别名 `win11`，192.168.5.183） |
| 系统/架构 | Microsoft Windows 11 Pro，版本 10.0.26300（Build 26300），x86_64 |
| CPU / 内存 | Intel(R) Core(TM) Ultra 7 265K，20 核 / 20 逻辑核；33,664,225,280 B ≈ 31.4 GiB |
| MSYS2 | `D:\Program Files\msys2`，`uname` = `MSYS_NT-10.0-26300 tipray 3.6.12-50c44b7c.x86_64 Msys` |
| 编译器 | `g++ (Rev7, Built by MSYS2 project) 16.2.0`；`clang version 23.1.5`（target `x86_64-w64-windows-gnu`） |
| 构建工具 | CMake 4.5.1、CTest 4.5.1、Ninja 1.13.2 |
| 源码身份 | `main@8d5f7070`（tree `1e0e7c6e…`）；远端 8405 文件与本地 sha256 全同；`include/cxx14/version.hpp` sha256 = `59dc7b38a122a242842e497f3840452ca7c0e6263e7976c54719e98badebe4d5`（双端一致） |

## 3. 严格档矩阵结果（7 PASS + 1 FAIL）

| 配置 | 编译器 | 优化档 | configure | build rc | warnings | errors | ctest | 判定 | 耗时（configure/build/test） |
|---|---|---|---|---|---|---|---|---|---|
| gcc-O0 | g++ 16.2.0 | -O0 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 161 / 424 / 166 s |
| gcc-O1 | g++ 16.2.0 | -O1 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 161 / 499 / 169 s |
| gcc-O2 | g++ 16.2.0 | -O2 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 160 / 509 / 164 s |
| gcc-O3 | g++ 16.2.0 | -O3 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 158 / 546 / 197 s |
| clang-O0 | clang++ 23.1.5 | -O0 | 0 | **1** | 0 | 2 | 未执行（ctest rc=255） | **FAIL** | 221 / 239 / — |
| clang-O1 | clang++ 23.1.5 | -O1 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 218 / 263 / 74 s |
| clang-O2 | clang++ 23.1.5 | -O2 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 220 / 257 / 68 s |
| clang-O3 | clang++ 23.1.5 | -O3 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 206 / 255 / 57 s |

- 7 个 PASS 配置 × 247 = **1729 次测试执行全部 PASS**，每配置 0 failed、0 skipped、0 warning、0 error（`-Werror` 下通过）。
- 每配置注册 `cxx14_std14` 标签 13 项、`cxx14_timing` 标签 4 项，均 Passed。
- 配置命令（以 clang-O1 为例，GCC 仅编译器不同）：
  `cmake -S <repo> -B build-clang-O1 -G Ninja -DCMAKE_BUILD_TYPE= -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_FLAGS="-Wall -Wextra -Werror -g -O1" -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O1"`
- 每配置证据：`logs/<cfg>-flags.txt`、`logs/<cfg>-configure.log`、`logs/<cfg>-build.log`、`logs/<cfg>-ctest.log`、`logs/<cfg>-ctestN.log`（含 std14/timing 标签清单）；逐行汇总见 `results.tsv`。

## 4. clang-O0 失败分析（瞬态文件系统错误，非源码问题）

- 失败位置：build 第 215/216 步（共 535 步）的 `tests/unit/variadic/variadic_typelist_boundary_test.cpp` 与 `tests/unit/variadic/variadic_typelist_test.cpp` 两个对象。
- 原始错误（`logs/clang-O0-build.log`，sha256 `db5e195b1fe848c3a156ce14449400c585f73fc58daa4e5f9e2a2ea28bbad933`）：
  `error: unable to rename temporary '<...>/variadic_typelist_boundary_test.cpp-6aa8a3e2.obj.tmp' to output file '<...>/variadic_typelist_boundary_test.cpp.obj': 'No such file or directory'`
  `error: unable to rename temporary '<...>/variadic_typelist_test.cpp-766e9aaf.obj.tmp' to output file '<...>/variadic_typelist_test.cpp.obj': 'No such file or directory'`
- 判定为非源码/非旗标问题：两条错误均为 clang++ 写对象文件时的临时文件 rename ENOENT（Windows 文件系统/实时扫描竞争的典型瞬态），没有任何编译诊断指向头文件/测试代码；同一份代码在同一机器上 clang++ `-O1/-O2/-O3` 三配置均 247/247 PASS，GCC 四配置亦全 PASS。
- 处置：按 lead 纪律**未修改任何代码/测试/契约，未单独重跑该配置**；原始构建日志完整保留。该项在最终全量复跑（`-j6`）时应复核；在此之前 clang-O0 不计 PASS。
- 过程说明：`774ad10b` 首轮在 win11 严格档因 `type_traits_cxx14_a_review_test.cpp` 的 wchar_t `make_signed/make_unsigned` 基线断言（Windows wchar_t 为 16-bit unsigned short）构建失败，该问题已由 `8d5f7070` 按平台条件化修复；按 lead 要求旧版构建/结果已全部丢弃，不在本报告结论中。

## 5. 证据与日志路径

win11 远程目录：`C:/Users/wpx/Desktop/tmp/cxx14-main-774-verify/`（MSYS：`/c/Users/wpx/Desktop/tmp/cxx14-main-774-verify`，含 8 个 build 目录共约 8.5 GB）

| 内容 | 路径 / sha256 |
|---|---|
| 逐配置汇总（TSV，表头 + 8 行） | `results.tsv`，sha256 `b98a462d27cf1a970c56c5dead02de0bed8c70127dd719ca7c9e338692f38eed` |
| 环境/工具链记录 | `logs/env.log`，sha256 `f9814d73708a46db952719975604ad1c14dcd30eb7033f2a3889d939e4006d97` |
| 构建日志（8 配置） | `logs/<cfg>-build.log`：gcc-O0 `69184b06…`、gcc-O1 `ab96f499…`、gcc-O2 `ec3be30f…`、gcc-O3 `8cadb55b…`、clang-O0 `db5e195b…`、clang-O1 `ed30eee7…`、clang-O2 `d99d93c5…`、clang-O3 `11da1f01…`（完整值见远端） |
| 测试日志（7 PASS 配置） | `logs/<cfg>-ctest.log`：gcc-O0 `27f2be33…`、gcc-O1 `6cc2f065…`、gcc-O2 `fbdcd0be…`、gcc-O3 `0bb21933…`、clang-O1 `0bd661f6…`、clang-O2 `8a32358f…`、clang-O3 `870ab43e…` |
| 注册测试清单 | `logs/<cfg>-ctestN.log`（std14/timing 标签另见 `*-ctestN-std14.log`/`*-ctestN-timing.log`） |
| 旗标/时间戳记录 | `logs/<cfg>-flags.txt`（含 configure/build/ctest 起止、rc、耗时） |
| 驱动脚本（串行） | `scripts/run-one.sh`、`scripts/matrix.sh`（-j2 段）、`scripts/matrix-rest.sh`（-j6 段） |
| 源码同步校验 | 本地暂存清单 `local.sha256` 与远端清单 sha256 同为 `360c4d6f5914b4178173dc3d6c44f7ef44723109107b6af5054f0f32a72eefe9`（8405 行全同）；2 个 `third_party/gcc-6.4/include/**` 符号链接因 Windows 禁止 `ln -s` 未能创建，已排除（不影响构建） |

时间窗口：首配置 configure 开始 `2026-12-16 09:26:01`，末配置 ctest 结束约 `11:05`；中途 10:35 前后驱动任务中断一次，10:38 起以 `-j6` 继续 clang-O1/O2/O3。

## 6. 结论

- `main@8d5f7070` 在 win11 MSYS2 严格档：**8 配置中 7 PASS（gcc O0-O3、clang O1-O3），clang-O0 因 Windows 文件系统 rename 瞬态错误 build FAIL、未进入 ctest**；7 个 PASS 配置合计 **1729 次测试执行全部 PASS**，0 failed、0 skipped、0 warning、0 error。
- 源码同步以逐文件 sha256 校验（8405/8405 一致）确认与 `8d5f7070` 同源；矩阵严格串行、单命令 ≤ 并行额度、仅使用 win11 桌面 tmp。
- **未跑门禁**（INFRA/覆盖率/API/契约/平台/layer/install/tools 均未运行，按 lead 口径门禁只在 ubuntu26 执行）。
- 本报告未 push、未打 tag；报告 commit 后 task-42 标记 complete，clang-O0 待最终全量复跑复核。
