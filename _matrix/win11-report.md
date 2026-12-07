# win11（MSVC）矩阵报告（task-48）

- 主机：`ssh win11`（192.168.253.1）；工具链：MSVC 19.51.36260（VS2022 17.14 x64/x86）、CMake 4.5.1、Ninja 1.13.2、Python 3.14.10，20 logical processors。
- 执行器：`_matrix/run_win11.sh`（单配置）/ `_matrix/run_win11_all.sh`（8 配置串行）；工具链/调用口径见 [`win11.md`](win11.md)。
- **快照口径**：`git archive` 冻结 commit **`a4fd69b`**（`CXX14_WIN_SNAP_REF=a4fd69b`），8 配置测同一 HEAD；结果行记录 `head=a4fd69b`。
- 配置：MSVC × {Debug, O1, O2, O3} × {x64, Win32}（O1/O2/O3 = Release + `/O1`//`O2`；MSVC 无 `/O3`，O3→`/O2`）。
- 口径：configure（Ninja+vcvars64/32）→ `cmake --build -j 6`（计数 `warning C`）→ `ctest -j 6 --timeout 180` 全量（公开 280 + 集成 11 + infra 44~45，含可审计 MSVC SKIP）。

## 1. 8 配置结果（全 PASS）

| # | 配置 | 架构 | build | warning C | ctest | 结果文件 |
|---|---|---|---|---|---|---|
| 1 | Debug | x64 | PASS | **0** | **342/342 PASS** | `results/win11-Debug-x64.txt` |
| 2 | Debug | Win32 | PASS | **0** | **342/342 PASS** | `results/win11-Debug-Win32.txt` |
| 3 | O1 | x64 | PASS | **0** | **342/342 PASS** | `results/win11-O1-x64.txt` |
| 4 | O1 | Win32 | PASS | **0** | **342/342 PASS** | `results/win11-O1-Win32.txt` |
| 5 | O2 | x64 | PASS | **0** | **342/342 PASS** | `results/win11-O2-x64.txt` |
| 6 | O2 | Win32 | PASS | **0** | **342/342 PASS** | `results/win11-O2-Win32.txt` |
| 7 | O3 | x64 | PASS | **0** | **342/342 PASS** | `results/win11-O3-x64.txt` |
| 8 | O3 | Win32 | PASS | **0** | **342/342 PASS** | `results/win11-O3-Win32.txt` |

- 全配置 `rc=0`、`warns=0`、`100% tests passed out of 342`、`head=a4fd69b`。
- MSVC SKIP（可审计，`SKIP_RETURN_CODE 77`，非放行）：`gcc_tests`、`negative_tests`、`std_deps_guard`、4 个 `atomic_backend_sync*`（运行期无 `__sync_*` 后端）→ 测试数 342。

## 2. 失败项 / 修复（平台差异，非库缺陷）

本轮矩阵前/中暴露并修复 4 处 MSVC 平台问题（均已进 main，commit 见下）：

| # | 现象 | 根因 | 归因 | 修复 |
|---|---|---|---|---|
| 1 | 全配置构建 `[316/692]` 失败：C3861/C2923/C2955 `__typeof__` 找不到 | `tests/unit/tuple/tuple_converting_ctor_test.cpp` 用 GNU `__typeof__` 做 make_tuple 类型断言；MSVC 无此扩展 | 测试假设（GCC 扩展），非库缺陷 | MSVC 用 `decltype`（本就 /std:c++14）、GCC/Clang C++98 保持 `__typeof__`（`CXX14_TEST_TYPEOF` 宏）。提交 `825e08a`（8.2.0 集成后丢失，已重放于 `a4fd69b`） |
| 2 | Debug x64/Win32 各 2 条 warning C | `move.hpp:239` `is_function` 用 `const T` 探测函数类型（[dcl.fct]/7 合法）→ C4180；error stdref `std_nested_capture_nonnull` catch 内 return → 尾部不可达 C4702 | 告警口径（MSVC /W4 信息性告警/测试写法） | C4180 仅该模板 `warning(push/disable:4180/pop)`；C4702 改结果变量收口。提交 `5c081f2` |
| 3 | O1/O2/O3 六配置 `install_export_guard` 假红（`future.hpp` `#error 无可用异常 ABI` C1189） | 矩阵用 `-DCMAKE_CXX_FLAGS=/O1` 覆盖 CMake 默认 CXX 旗标；守卫把该值继承给下游消费者工程 → 消费者失去 `/EHsc`（Debug 因外层 CXX_FLAGS 为空未触发） | infra 脚本平台假设（守卫反向继承旗标不完整） | `tools/install_export_guard.py` 在 cl.exe 时幂等补齐 `/EHsc` `/utf-8`。提交 `570170f` |
| 4 | 8.2.0 集成后 tuple 修复丢失、矩阵再次 C3861 | 发布分支合并覆盖了平台修复文件 | 集成顺序回归 | 重放修复于 `a4fd69b`（并 `run_win11.sh` 支持 `CXX14_WIN_SNAP_REF` 冻结快照） |

最小复现：
- #1：win11 上 `cmake -G Ninja ... && cmake --build build --target cxx14_test_unit_tuple_tuple_converting_ctor_test` → C3861。
- #3：`-DCMAKE_CXX_FLAGS=/O1` 配置后 `ctest -R install_export_guard -V` → 消费者编译命令缺 `/EHsc`（见 `_matrix/logs/` 旧日志 `ie.log` 记录）。

## 3. 跨平台回归

- 本机（GCC 15.2）：Release 全量构建 **0 warning**、`ctest` **343/343 PASS**、`run_all` **14/14 PASS（违规 0）**（在 `a4fd69b` 上复验）。
- 修复均为 MSVC 门控（`#if CXX14_COMPILER_MSVC`）或测试侧 `_MSC_VER` 宏，GCC/Clang 代码路径不变。
- 其它平台矩阵（ubuntu16/centos6/ubuntu22/macos，task-49/50/51）由对应执行器复跑；本任务的 4 个修复已在其分支/HEAD 中，不改变非 MSVC 行为。

## 4. 复跑

```bash
cd _matrix
CXX14_WIN_JOBS=6 ./run_win11_all.sh                                  # 8 配置，HEAD 滚动
CXX14_WIN_JOBS=6 CXX14_WIN_SNAP_REF=a4fd69b ./run_win11_all.sh       # 冻结快照复现本报告
# 单配置：./run_win11.sh win11-Debug-x64 Debug x64
```

注意：win11 与其它队友矩阵任务共享（并发 `cl.exe` 常见）；被杀会话可能残留远端构建进程，`run_win11.sh` 用唯一远端目录隔离；`ctest --timeout 180` 对 infra 慢项快速失败并记录。
