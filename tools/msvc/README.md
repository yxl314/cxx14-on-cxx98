# MSVC 19.51（VS2022）编译 + 运行矩阵

本目录是后端构建/测试组的 MSVC 矩阵工具：在 Linux 侧一条命令，把当前工作树的
`src/include`、`src/src/libs.cpp`、`src/tests/*.cpp`（以及测试专用的
`src/tests/msvc/` 兼容层）同步到 Windows 11 主机，用 VS2022 的 MSVC 19.51 分别
以 **x64 / x86** 编译 `libs.cpp + 每个测试`，链接成 exe 并运行，最后把结果拉回
Linux 汇总。

**测试层分列（native / win32-emulation）**：MSVC 没有 `<pthread.h>`，而部分测试
源码自己 include 了 POSIX 头。`src/tests/msvc/` 提供**测试专用** Win32 兼容层，
但只有这些用例的 TU 才加入 `-I "<src>\tests\msvc"`（`run_one.bat` 的
`TEST_INCLUDES`），并标为 `win32-emulation`；其余用例、以及库 TU（`libs.cpp`）
一律按 `native` 编译（库本体只走自身 Win32 backend）。两层都真实编译/链接/运行，
但结果必须分开看：**win32-emulation 的 PASS 只代表模拟层行为，不计入
`public_matrix_pass`，不得写成 POSIX/公开矩阵通过**（逐项差异见
`src/tests/msvc/README.md`）。

当前基线结果**不要引用** [history.md](../../docs/evidence/msvc_historical_snapshots/history.md) 的旧数字：该文件是历史 78/80 测试快照证据，**非当前基线、不提供豁免**。
本矩阵当前 staged **86 个公开 C++98 运行时用例 × x64/x86**（native 76 + win32-emulation 10；7 个
`*_cxx14_diff` 差分用例不进本矩阵），当前结果以 `tools/msvc/run_matrix.sh --strict` 新跑为准；
`CANONICAL_TESTS=86` 与当前 staged 数一致（emulation 的 PASS 单列、不计入 `public_matrix_pass`）。
注意 CMake/CTest 口径是 **93 个公开目标**（native 83 + win32-emulation 10，多出的 7 个 native 是
C++14 差分用例），与矩阵 staged 数不是同一口径，勿互相引用。历史计数口径见
`docs/msvc_preflight.md`（历史文档）；最近一次真实 MSVC 过滤矩阵结果见
`docs/msvc_allocator_verify.md`（过滤矩阵，不是全量）。历史 78/80 时期结果只能作为历史证据，不能当通过。

## 目录内容

| 文件 | 作用 |
| --- | --- |
| `run_one.bat` | Windows 侧单架构矩阵：调 vcvarsall，编译库 TU 和每个测试，链接、运行并记录 rc |
| `_run_exe.bat` | `run_one.bat` 的内部辅助：后台启动一个 exe、写 rc 文件、清 “running” 标记 |
| `run_matrix.sh` | Linux 侧编排：ssh 同步源码（含 manifest 选中测试的 `oracle/**` 支持资产与参考侧）→ x64/x86 依次跑 `run_one.bat` → 拉回结果 → 调 `analyze.py` |
| `analyze.py` | 解码日志（UTF-8，GB18030 兜底）、合并两架构结果、统计 top 错误、复制失败日志 |
| `docs/evidence/msvc_historical_snapshots/history.md` | **历史 78/80 测试快照证据（非当前基线、不提供豁免）**；当前 86 测试结果以矩阵新跑为准 |
| `docs/evidence/msvc_historical_snapshots/` | **历史快照原始证据（已迁移，非当前基线、不提供豁免）**：`README.md` + `history.md` + `results/`（build/run 结果表、summary、top_errors、逐测试首错）；当前 86 用例结果以矩阵新跑为准 |
| `out/` | 每次运行的本地结果目录（`.gitignore` 忽略，不入库） |

## 环境前提

- Linux 侧：`bash`、`ssh`、`tar`、`python3`、`git`。
- Windows 11 主机可免密登录：默认 `ssh win11`（可用 `--ssh` 或 `MSVC_SSH` 改）。
- VS2022 / MSVC 19.51 已安装在 Windows 上，vcvarsall 默认路径：

  ```text
  D:\Program Files\Microsoft Visual Studio\VC\Tools\MSVC\14.51.36231\..\..\..\Auxiliary\Build\vcvarsall.bat
  ```

  实际就是 `...\Microsoft Visual Studio\VC\Auxiliary\Build\vcvarsall.bat`（可用
  `--vcvarsall` 或 `MSVC_VCVARSALL` 覆盖）。
- Windows 侧工作目录默认：

  ```text
  D:\Program Files\msys2\tmp\cxx14-msvc-harness\
  ```

  目录名带空格，脚本已按 cmd 规则处理引号；每次运行前会清空并重建该目录。

## 测试支持资产 staging 与 oracle 参考侧（task-131）

矩阵 staging 除 manifest 选中的 `*_test.cpp` 外，还会镜像每个入选测试所在目录下的测试支持资产：

- `oracle/**`：双标准 oracle 用例表（`*_cases.hpp` / `*_util.hpp` / `*.inc`）与参考侧
  `*_stdref.cpp` 源码（旧实现不 stage 这些文件 → Windows 侧 `C1083: 无法打开包括文件`）；
- 同目录非测试辅助头（`*_test_helpers.hpp` 等；**不含**其它 `*_test.cpp`，manifest 仍只决定
  编译哪些 TU）。

`run_one.bat` 复刻 `src/CMakeLists.txt` 的 `cxx14_add_gtest_test()` oracle 语义：

- `<test-dir>/oracle` 存在 → 加入被测 TU 的 `/I` include 路径（测试以 `#include "xxx_cases.hpp"`
  引用 oracle 目录下的头）；
- `<test-dir>/oracle/<stem>_stdref.cpp` 存在（`<stem>` = 测试文件名去掉 `_test`）→ 以
  `/std:c++14` 单独编译为参考侧对象，并链接进同名测试 exe（被测侧仍按 harness 口径编译）。

这两步缺一不可：只补 staging 会把 `C1083` 变成链接缺 `*_std_cases()` 的 `LINK_FAIL`。

层判定（native / win32-emulation）也随 support 资产扩展：测试源码**或其直接引用的
support 头**（`oracle/**`、同目录 `*.hpp/*.inc`）出现 `<pthread.h>` / `<sys/time.h>` /
`<unistd.h>` include 时，该测试自动判为 `win32-emulation`（编译时加 `tests\msvc` 测试
专用 POSIX 兼容层）。旧实现只看测试源码，helper 头 include `<pthread.h>` 时会误判
native → `C1083: pthread.h`。

## 快速开始

```bash
cd <repo-root>
tools/msvc/run_matrix.sh                         # x64 + x86 公开模块 86 测试（native 76 + emulation 10；默认 300s/测试超时）
tools/msvc/run_matrix.sh --arch x64              # 只跑一个架构
tools/msvc/run_matrix.sh --arch x86
tools/msvc/run_matrix.sh --filter '^smoke$'      # 只跑文件名匹配 ^smoke$ 的测试（自检/调试用）
tools/msvc/run_matrix.sh --strict                # 有任一测试未编译/链接/通过时 exit 2（CI 门禁用）
tools/msvc/run_matrix.sh --out /tmp/msvc-run     # 指定本地结果目录
tools/msvc/run_matrix.sh --selftest              # harness 自检（见下文），不跑真实测试
```

常用参数：`--timeout N`、`--ssh HOST`、`--remote-root DIR`、`--vcvarsall PATH`、
`--keep-remote`、`--label TEXT`。`--help` 看完整说明。

退出码：`0` = 矩阵完整跑完且有结果文件（**编译失败不算 harness 失败**）；
`1` = harness/传输问题；`2` = `--strict` 门禁失败。

## 结果目录与语义

每次运行在 `--out`（默认 `tools/msvc/out/<时间戳>/`）下产出：

```text
build_results.txt     arch|test|compile_rc|link_rc|status|layer|log   （两架构合并）
run_results.txt       arch|test|rc|status|layer|log                   （两架构合并）
summary               每架构计数（合并 + native/win32-emulation 分列）、
                      编译器 banner、一致性检查、top 错误码、public_matrix_pass
top_errors.txt        首错阻塞分类、top 错误码、top 文件、top (文件, 错误码)
win32_emulation.txt   每个 win32-emulation 用例的 build/run 状态单列
failed_logs/<arch>/   失败日志的 UTF-8 解码副本
<arch>/              该架构原始结果：build_results.txt、run_results.txt、summary.txt、
                     logs/（每个测试的 compile/link/run 原始日志）、bin/、obj/、tmp/
<arch>.remote.log    该架构 run_one.bat 的远程 stdout/stderr
```

`layer` 取值：`native`（不带测试专用兼容层，库本体走自身 Win32 后端）/
`win32-emulation`（测试 TU 使用 `src/tests/msvc` 的 POSIX 模拟层，见下节）；
`__libs__`/`__gtest__` 记账行为 `-`。

`status` 取值与含义（**编译失败是结果，不是通过**）：

| status | 含义 |
| --- | --- |
| `BUILD_OK` | 编译 + 链接成功，且必有一条 run 记录 |
| `COMPILE_FAIL` | cl 返回非 0（含 fatal error 等），不会进入链接 |
| `LINK_FAIL` | 编译通过、link 返回非 0 |
| `LINK_SKIP` | 测试自身编译通过，但 `libs.cpp` 这个库 TU 失败，无法按规范 “test.obj + libs.obj” 链接。**不算通过** |
| `PASS`（run） | exe 存在且返回 0 |
| `FAIL`（run） | exe 返回非 0（含 Windows 异常码，如 `-1073741819`） |
| `TIMEOUT`（run） | 超过超时时间被 taskkill 终止 |

### 测试层语义（native / win32-emulation）

| layer | 怎么来的 | 能不能算通过 |
| --- | --- | --- |
| `native` | 测试源码不 include POSIX 头：不加 `tests\msvc` include 路径，库本体只走自身 Win32 backend | 只有 native 层的 run PASS 进入 `public_matrix_pass` |
| `win32-emulation` | 测试源码 include 了 `<pthread.h>`/`<sys/time.h>`/`<unistd.h>`（`run_matrix.sh` 按源码分类后写入 `tests/manifest.txt`，`run_one.bat` 据此只给该 TU 加兼容层 include 路径） | 照常编译/运行，但结果单列；PASS **不计入** `public_matrix_pass`，不得当 POSIX/公开矩阵通过 |

`summary` 里 `consistency=ok` 表示 `analyze.py` 用 `run_one.bat` 自己写的
`summary.txt` 与结果表逐项对账一致（测试数、编译/链接/运行计数、运行行数、
native/win32-emulation 分列计数与 `public_matrix_pass`），防止“结果表与真实执行
不符”或分列统计漂移。

## 实现要点

- **编译器选择**：`call "<vcvarsall>" x64|x86` 后先用 `cl` banner 校验目标架构
  （`... for x64` / `... for x86`），不匹配直接按 harness 错误退出（防止 PATH 里
  残留另一个架构的 cl 导致静默错架构构建）。
- **编码**：脚本执行 `chcp 65001`，cl 统一 `/utf-8`，因此诊断日志在本机上是
  UTF-8；`analyze.py` 仍先按 UTF-8、失败再按 GB18030 解码（兼容仍输出本地代码页
  的机器/编译器）。中文诊断不会乱码入库/入报告。
- **超时**：每个测试用 `start "" /b cmd /c call _run_exe.bat ...` 后台启动，写
  “running” 标记文件；主脚本用 `ping -n 2 127.0.0.1`（1 秒）轮询标记，超时则
  `taskkill /F /IM <test>.exe` 并记 `TIMEOUT`。不使用不存在的 GNU `timeout`，也
  不用交互式 `timeout /t`（非交互 ssh 会话里会报错）。
- **x86 在 x64 Windows 上运行**：x86 exe 走 WOW64 正常执行；`run_one.bat` 的
  `cl_arch` 字段记录实际编译器目标架构，可用 `dumpbin /headers` 复核 exe machine。
- **测试层分类写进 manifest**：`run_matrix.sh` 按测试源码 include 把
  `path|layer` 写进 `tests/manifest.txt`（与 `src/CMakeLists.txt` 的
  `cxx14_test_uses_win32_emulation()` 同一规则，不是 allowlist、不跳过任何用例）；
  `run_one.bat` 只对 `win32-emulation` TU 加兼容层 include 路径，库 TU 永远不加。
- **只扫 `src/tests/*.cpp`**：与 `src/CMakeLists.txt` 的 `file(GLOB tests/unit|integration/*_test.cpp)`
  口径一致，86 个公开 C++98 运行时用例（18 个公开模块：`tests/unit/<模块>/`、`tests/integration/<模块>/` 与伞头映射目录 `unit/cxx14/`；排除 `integration/composite`、`unit/numeric`、`unit/smoke`、`cross`、`gcc`、`diff`、`negative`；native 76 + win32-emulation 10）。
- **测试是独立 main**（不依赖 gtest），rc=0 视为通过；负向测试等不属于本矩阵。

## harness 自检（`--selftest`）

真实库代码当前状态以 `tools/msvc/run_matrix.sh --strict` 的 86 测试新跑结果为准（历史快照只是证据，不能用来说明当前是否可编译）；自检用的是**合成树**（桩
`libs.cpp` + `hello_pass` / `hello_rc3` / `hello_hang` 三个小测试）跑完整
“编译→链接→运行→超时杀进程”链路：

```bash
tools/msvc/run_matrix.sh --selftest
```

自检内部断言每个架构必须满足：`libs_compile_rc=0`、3/3 编译通过、3/3 链接成功、
`run_pass=1`、`run_fail=1`（预期 rc=3）、`run_timeout=1`（5 秒超时被杀）、
`tests_native=3`、`tests_win32_emulation=0`、`public_matrix_pass=1`、
`cl_arch=<arch>`、`result=complete`，任一不符即整体失败（exit 1）。

2026-12-02 在本机（Windows 11 + MSVC 19.51.36260 中文版）历史实测通过（历史证据，非当前基线；当前以重跑为准）：

```text
[run_matrix] SELFTEST PASSED: x64 and x86 each compiled+linked 3 exes and
  observed PASS(rc=0), FAIL(rc=3) and TIMEOUT(kill) exactly as expected
```

另外用 `dumpbin /headers` 人工复核过自检产物：x64 exe machine=8664，x86 exe
machine=14C 且 “32 bit word machine”。

历史 84 测试口径下，公开模块矩阵也在 x64/x86 各自产出过完整结果文件（85 行 build 结果、
run_results、summary、top_errors、failed_logs），`consistency=ok`。

## 手工在 Windows 上直接调用

如需在 Windows 本机调试（不经过 ssh）：

```bat
cd /d "D:\Program Files\msys2\tmp\cxx14-msvc-harness"
call tools\msvc\run_one.bat x64 src out 300
call tools\msvc\run_one.bat x86 src out 300
```

`src` 需含 `include\cxx14\cxx14.hpp`、`src\libs.cpp`、`tests\*.cpp`
（`tests\manifest.txt` 可选，一行一个测试名）；结果写在 `out\<arch>\` 下。

## 已知边界 / 注意事项

- 远程工作目录会被**整个删除重建**：不要把它指向有其它内容的目录。
- 同一远程目录不要并发跑两个矩阵实例（会互相覆盖）。
- 日志里是 Windows 路径与中文诊断；`failed_logs/` 已转成 UTF-8，可直接查看。
- MSVC 默认错误数超过 100 时会 `fatal error C1003` 停止；这类 TU 的真实错误数
  可能被截断，基线统计中已注明。
- 并发/线程相关测试在历史 78 测试基线下未适配（见 BASELINE 历史记录）；当前
  86 测试矩阵已包含这些用例（不再有 WIN32 跳过），其中直接 include POSIX 头的
  用例按 `win32-emulation` 单列，**结果以新跑矩阵为准**，历史失败不算通过、
  也不构成豁免。

## API 门禁（Windows 专属规则，零 SKIP）

`src/tools/api_guard.py` 的 `win32_time_api` 规则只在 Windows 目标 AST 上可见。
Linux 上未覆盖该规则会 **FAIL（退出 1）**，绝不当作 PASS；Windows job 必须实际
执行同一规则集：

```powershell
# 在 Windows + LLVM（clang-query.exe 在 PATH）上：
powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1
# 可选：从 Windows 构建的 compile_commands.json 提取目标标志
powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1 `
    -CompileDb C:\build\compile_commands.json
```

契约（未验证=FAIL）：
- 必须有 Windows clang-query.exe 与 clang/clang-cl 驱动；`_WIN32` 预检失败退出 2。
- 无 allowlist/baseline/skip/waiver；`Sleep`/`QueryPerformanceCounter`/
  `GetSystemTimeAsFileTime` 等真实命中即违规，退出码非 0 即 FAIL。
- Linux 侧复现：`python3 src/tools/api_guard.py --repo src` 会报告
  `win32_time_api（platforms=['windows']）` 未覆盖并 FAIL。
