# MSVC 19.51（VS2022）编译 + 运行矩阵

本目录是后端构建/测试组的 MSVC 矩阵工具：在 Linux 侧一条命令，把当前工作树的
`src/include`、`src/src/libs.cpp`、`src/tests/*.cpp`（以及测试专用的
`src/tests/msvc/` 兼容层）同步到 Windows 11 主机，用 VS2022 的 MSVC 19.51 分别
以 **x64 / x86** 编译 `libs.cpp + 每个测试`，链接成 exe 并运行，最后把结果拉回
Linux 汇总。

测试编译命令带 `-I "<src>\tests\msvc"`（`run_one.bat` 的 `TEST_INCLUDES`）：
MSVC 没有 `<pthread.h>`，该目录提供**测试专用**的 pthread/sys-time 兼容层，让
`src/tests/*.cpp` 里的 POSIX/pthread 并发自测可以原样在 cl 下构建（POSIX 门禁不
受影响，见 `src/tests/msvc/README.md`）；库 TU（`libs.cpp`）不加该 include 路径。

当前基线结果**不要引用** [BASELINE.md](BASELINE.md) 的旧数字：该文件是历史 78/80 测试快照证据，**非当前基线、不提供豁免**。
本矩阵当前只跑 **84 个公开模块测试 × x64/x86**，当前结果以 `tools/msvc/run_matrix.sh --strict` 新跑为准；
当前 84 计数口径与 harness 自测见 `docs/msvc_preflight.md`，最近一次真实 MSVC 过滤矩阵结果见
`docs/msvc_allocator_verify.md`（过滤矩阵，不是全量）。历史 78/80 时期结果（含失败）只能作为历史证据，不能当通过。

## 目录内容

| 文件 | 作用 |
| --- | --- |
| `run_one.bat` | Windows 侧单架构矩阵：调 vcvarsall，编译库 TU 和每个测试，链接、运行并记录 rc |
| `_run_exe.bat` | `run_one.bat` 的内部辅助：后台启动一个 exe、写 rc 文件、清 “running” 标记 |
| `run_matrix.sh` | Linux 侧编排：ssh 同步源码 → x64/x86 依次跑 `run_one.bat` → 拉回结果 → 调 `analyze.py` |
| `analyze.py` | 解码日志（UTF-8，GB18030 兜底）、合并两架构结果、统计 top 错误、复制失败日志 |
| `BASELINE.md` | **历史 78/80 测试快照证据（非当前基线、不提供豁免）**；当前 84 测试结果以矩阵新跑为准 |
| `baseline/` | 历史快照原始证据（build/run 结果表、summary、top_errors、逐测试首错；非当前基线） |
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

## 快速开始

```bash
cd <repo-root>
tools/msvc/run_matrix.sh                         # x64 + x86 公开模块 84 测试（默认 300s/测试超时）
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
build_results.txt     arch|test|compile_rc|link_rc|status|log   （两架构合并）
run_results.txt       arch|test|rc|status|log                   （两架构合并）
summary               每架构计数、编译器 banner、一致性检查、top 错误码
top_errors.txt        首错阻塞分类、top 错误码、top 文件、top (文件, 错误码)
failed_logs/<arch>/   失败日志的 UTF-8 解码副本
<arch>/              该架构原始结果：build_results.txt、run_results.txt、summary.txt、
                     logs/（每个测试的 compile/link/run 原始日志）、bin/、obj/、tmp/
<arch>.remote.log    该架构 run_one.bat 的远程 stdout/stderr
```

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

`summary` 里 `consistency=ok` 表示 `analyze.py` 用 `run_one.bat` 自己写的
`summary.txt` 与结果表逐项对账一致（测试数、编译/链接/运行计数、运行行数），
防止“结果表与真实执行不符”。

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
- **只扫 `src/tests/*.cpp`**：与 `src/CMakeLists.txt` 的 `file(GLOB tests/*.cpp)`
  口径一致，84 个测试（18 个公开模块：`tests/unit/<模块>/`、`tests/integration/<模块>/` 与伞头映射目录 `unit/cxx14/`；排除 `integration/composite`、`unit/numeric`、`unit/smoke`、`cross`、`gcc`、`diff`、`negative`）。
- **测试是独立 main**（不依赖 gtest），rc=0 视为通过；负向测试等不属于本矩阵。

## harness 自检（`--selftest`）

真实库代码当前状态以 `tools/msvc/run_matrix.sh --strict` 的 84 测试新跑结果为准（BASELINE.md 只是历史证据，不能用来说明当前是否可编译）；自检用的是**合成树**（桩
`libs.cpp` + `hello_pass` / `hello_rc3` / `hello_hang` 三个小测试）跑完整
“编译→链接→运行→超时杀进程”链路：

```bash
tools/msvc/run_matrix.sh --selftest
```

自检内部断言每个架构必须满足：`libs_compile_rc=0`、3/3 编译通过、3/3 链接成功、
`run_pass=1`、`run_fail=1`（预期 rc=3）、`run_timeout=1`（5 秒超时被杀）、
`cl_arch=<arch>`、`result=complete`，任一不符即整体失败（exit 1）。

2026-12-02 在本机（Windows 11 + MSVC 19.51.36260 中文版）历史实测通过（历史证据，非当前基线；当前以重跑为准）：

```text
[run_matrix] SELFTEST PASSED: x64 and x86 each compiled+linked 3 exes and
  observed PASS(rc=0), FAIL(rc=3) and TIMEOUT(kill) exactly as expected
```

另外用 `dumpbin /headers` 人工复核过自检产物：x64 exe machine=8664，x86 exe
machine=14C 且 “32 bit word machine”。

公开模块 84 测试矩阵本身也在 x64/x86 各自产出了完整结果文件（85 行 build 结果、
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
- 并发/线程相关测试（`thread_test`、`mutex_test`、`condition_variable_test` 等
  依赖 pthread 的用例）在历史 78 测试基线下未适配（见 BASELINE 历史记录）；当前 84 测试矩阵
  已包含这些用例，**结果以新跑矩阵为准**，历史失败不算通过、也不构成豁免。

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
