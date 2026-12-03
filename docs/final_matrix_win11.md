# Win11 最终矩阵执行报告（MinGW 12 组 + MSVC 2 组）

> **当前基线证据（非历史快照）**：本文是 `main = 2937b68` 代码基线的 Win11 最终矩阵真实执行结果；
> 工具链含 `0902fa2`（矩阵汇总修复）与 `feeb948`（`move_exception_test` MSVC 异常开关修复）。
> 结果目录全部在桌面持久盘（禁止 `/tmp`），未使用系统临时盘。

- 日期：2026-12-03
- 代码基线：`main = 2937b68`（B4 原子兼容包装直连）；工具链 `0902fa2`（B5 汇总）+ `feeb948`（测试开关）
- 工作树：`/home/wpx/桌面/tmp/platform-team/m63`，分支 `platform/m63`，干净
- 执行机：Windows 11（MSYS2），经 `ssh win11`，同一时刻只跑一个矩阵/一个组合（串行）
- 结果目录：
  - MinGW：`/home/wpx/桌面/tmp/final-matrix/win11-mingw/`（EXIT=0）
  - MSVC：`/home/wpx/桌面/tmp/final-matrix/win11-msvc/`（EXIT=0）

## 1. Win11 MinGW 12 组（ucrt64 gcc/clang 64 + mingw32 gcc 32 × 4 优化档）

执行器：`tools/cross_matrix/drive_matrix.sh --only win11 --results <dir> --jobs 1`
（串行锁 + 逐组串行；结果由 `0902fa2` 的 `--summarize-only` 从 12 个真实 JSON 重建，
旧驱动汇总误报已修复）。每组合真实执行 86 个用例。

| 组 | 编译/链接/运行 | 结果 |
| --- | --- | --- |
| mingw-gcc64 Debug/O1/O2/O3 | 86/86 each | **PASS**（warnings 0/8/0/0） |
| mingw-gcc32 Debug/O1/O2/O3 | 86/86 each | **PASS**（warnings 0/8/0/0） |
| mingw-clang64 Debug/O1/O2/O3 | 86/86 each | **PASS**（warnings 3/3/3/3） |

- `summary.tsv`：12 行全部 `PASS`，`fail=0`，总 1032 个用例执行（12×86），`EXIT=0`。
- 证据：`win11-mingw/summary.tsv`、`win11-mingw/win11.log`（每组 GROUP-START/END + UTC）、
  `win11-mingw/serial.log`、`win11-mingw/win11/*.json`（12 个）、`win11-mingw/run_meta.txt`。

## 2. Win11 MSVC x64/x86（各 86 用例，独立锁，逐 arch 串行）

执行器：`tools/msvc/run_matrix.sh --arch "x64 x86" --strict --timeout 300`。

| arch | 用例 | compile | link | run | public_matrix_pass |
| --- | --- | --- | --- | --- | --- |
| x64 | 86（native 76 + win32-emulation 10） | 86/86 | 86/86 | **86/86 PASS** | 76（仅 native） |
| x86 | 86（native 76 + win32-emulation 10） | 86/86 | 86/86 | **86/86 PASS** | 76（仅 native） |
| 合计 | 172 | 172/172 | 172/172 | **172/172 PASS** | 152（native 口径） |

- `consistency=ok`（结果表与 runner 自报 summary 逐项对账一致）；`EXIT=0`。
- 分列硬性口径：`win32-emulation` 的 20 条 PASS 单列在 `win32_emulation.txt`，
  **不计入** `public_matrix_pass`，不冒充 POSIX/公开矩阵通过；库 TU 用 native 编法。
- 证据：`win11-msvc/{build_results.txt,run_results.txt,summary,top_errors.txt,win32_emulation.txt,EXIT}`、
  `win11-msvc/x64|.x86/` 原始日志、`run_meta.txt`。

## 3. 本轮发现并修复的真实失败（如实记录）

1. **`move_exception_test` MSVC COMPILE_FAIL（两 arch，x64/x86 各 1）**：
   测试用 `#if !defined(__EXCEPTIONS)` 判定异常开关；MSVC 19.51 在 `/EHsc` 下定义
   `_CPPUNWIND` 而非 `__EXCEPTIONS`。已按 lead 授权修 `src/tests/unit/move/move_exception_test.cpp`：
   `#if !defined(__EXCEPTIONS) && !defined(_CPPUNWIND)`（不 skip、不削弱断言），
   提交 `feeb948`；全量重跑后两 arch 均 PASS。首次失败日志保留在
   `/home/wpx/桌面/tmp/final-matrix-invalidated/win11-round6-msvc-firstfail/`。
2. **x86 win32-emulation `ConditionVariable.timeouts` RUN-FAIL（偶发）**：
   首轮 x86 全量中 1 次失败（`st == cv_status::timeout` false，125ms；同组 7/8 通过）。
   按 lead 要求单用例 x86 连跑 **5 次全部 PASS**（`win11-msvc-retry/run1..run5`），
   判定为偶发（模拟层定时等待对机器负载敏感），未用重试掩盖：首轮失败日志已归档，
   全量重跑后未复现。该层不计入公开矩阵口径。
3. 历史轮次（`unique_ptr` 花式指针比较、32 位宽原子撕裂、MinGW32 `__cxa_throw` 声明等）
   的旧结果全部保留在 `/home/wpx/桌面/tmp/final-matrix-invalidated/win11-round{2..5}/`，
   不用旧 main 结果充当最终证据。

## 4. 串行与零容忍口径

- 同一 win11 同一时间只跑一个矩阵/一个组合：MinGW 机器锁 + 组内串行；MSVC 独立锁 + 逐 arch
  串行；MSVC 在 MinGW 完全 DONE 后才启动。`serial.log`/`run_meta.txt` 记录 UTC 起止。
- 无 allowlist / skip / 重试放行；失败即失败，`--strict` 门禁退出码如实记录。
- 未覆盖：Win11 clang32 4 组（task-132 补验，环境已由 lead 配好，待本矩阵完成后串行执行）；
  B6（AArch64 `current_exception` sret）仅 AArch64，不涉及 Win11。
