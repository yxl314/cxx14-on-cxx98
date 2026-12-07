# win11（MSVC）矩阵报告（task-48）

- 主机：`ssh win11`（192.168.253.1）；工具链：MSVC 19.51.36260（VS2022 17.14）、CMake 4.5.1、Ninja 1.13.2、Python 3.14.10，20 logical processors。
- 执行器：`_matrix/run_win11.sh`（`_matrix/run_win11_all.sh` 串行 8 配置）；环境/调用口径见 [`win11.md`](win11.md)。
- 配置：MSVC × {Debug, O1, O2, O3} × {x64, Win32}（O1/O2/O3 = Release + `/O1`//`O2`；MSVC 无 `/O3`，O3→`/O2`）。
- 口径：configure（Ninja+vcvars）→ `cmake --build -j N`（0 `warning C`）→ `ctest` 全量（公开 280 + 集成 11 + infra 45；`--timeout 180`）+ 逐配置结果 `_matrix/results/win11-<config>-<arch>.txt`。

## 1. 矩阵结果（HEAD 见各配置快照）

| # | 配置 | 架构 | build | warning C | ctest | 结果文件 |
|---|---|---|---|---|---|---|
| 1 | Debug | x64 | PASS | 2→0（见 §3） | 342/342 PASS | `results/win11-Debug-x64.txt` |
| 2 | Debug | Win32 | PASS | 2→0（见 §3） | 342/342 PASS | `results/win11-Debug-Win32.txt` |
| 3 | O1 | x64 | 待 | 待 | 待 | `results/win11-O1-x64.txt` |
| 4 | O1 | Win32 | 待 | 待 | 待 | `results/win11-O1-Win32.txt` |
| 5 | O2 | x64 | 待 | 待 | 待 | `results/win11-O2-x64.txt` |
| 6 | O2 | Win32 | 待 | 待 | 待 | `results/win11-O2-Win32.txt` |
| 7 | O3 | x64 | 待 | 待 | 待 | `results/win11-O3-x64.txt` |
| 8 | O3 | Win32 | 待 | 待 | 待 | `results/win11-O3-Win32.txt` |

## 2. 失败项与归因

（随矩阵结果补齐；库缺陷/测试假设/平台差异分别登记。）

## 3. 首轮告警 → 修复

首轮 Debug x64/Win32 构建各 2 条 `warning C`（均在 task-55 已知清单内，但其修复尚未全部进入 main）：

| 告警 | 位置 | 修复 |
|---|---|---|
| C4180（函数类型 cv 限定） | `include/cxx14/move/move.hpp:239` `is_function` 的 `const T` 探测 | 标准 [dcl.fct]/7 合法探测；仅该模板 `#pragma warning(push/disable:4180/pop)`（`CXX14_COMPILER_MSVC` 门控，非全局关告警） |
| C4702（不可达代码） | `tests/unit/error/oracle/error_exception_ptr_stdref.cpp:76` catch 内 return 导致尾部 return 不可达 | 改结果变量收口（与同文件 `std_nested_rethrow_value` 一致） |

修复提交：`5c081f2`。Debug 两配置在修复前快照，warning 计数记 2；修复后快照的配置应 0，最终以复跑为准。

## 4. 复跑

```bash
cd _matrix
CXX14_WIN_JOBS=6 ./run_win11_all.sh        # 8 配置串行（约 8~15 min/配置，视主机负载）
# 单配置：./run_win11.sh win11-Debug-x64 Debug x64
```

注意：win11 与其它队友矩阵任务共享（并发 cl.exe 常见），失败归因需先排除主机负载/超时；`ctest --timeout 180` 对 infra 慢项快速失败并记录。
