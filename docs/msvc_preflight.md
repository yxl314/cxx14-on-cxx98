# MSVC 测试矩阵前置自测报告

> **历史证据（非当前基线）**：本文是 P36 时点（`main 0f2cee4`）的自测快照；§2 的 89/82 与 §4 的 strict 失败
> （x64/x86 各 4 用例：2 编译通过+运行通过、2 编译失败；strict 退出码 2）均为历史结果，**不得当当前通过依据、不得写成通过**。
> 本文撰写时基线 `main = 86f2042`（历史时点，已过时；当前以 `git log -1` 为准），MSVC 运行时选择 **84 个公开测试**；
> 当前结果必须用 `tools/msvc/run_matrix.sh --strict` 新跑为准。

> **计数更新（P41 合入后）**：当前公开模块测试 **91**（unit 84 + integration 7），
> MSVC 运行时选择 **84**、`CANONICAL_TESTS=84`；本文 §2 的 89/82 为 P36 自测时快照。

- 日期：2026-12-03
- 环境：Windows 11 + MSVC 19.51.36260（x64 / x86），经 `ssh win11` 远程执行
- 工作树：`/tmp/platform-team/p36`，分支 `platform/p36`，基线 `main 0f2cee4`
- 范围：只做 harness 合成自测 + 最小真实过滤矩阵；不跑全矩阵、不跑 Linux 测试、不改库代码
- harness：`tools/msvc/run_matrix.sh`（未改动）

> 说明：主分支在本报告完成后重写了提交信息（`main 13f9b63`）；本分支按要求**不 rebase/merge**，由负责人 cherry-pick。

## 1. 结论摘要

| 项目 | 结果 |
| --- | --- |
| harness 传输/工具链/编译链接/运行/超时通路（合成自测） | **x64、x86 均 PASS** |
| harness 测试布局与 gtest 布局 | **一致，无问题** |
| harness 测试计数常量 | **过期**：`CANONICAL_TESTS=82`，当前树实际 **89**（7 个新增用例） |
| 最小真实过滤矩阵（4 用例 × 2 架构，strict；**历史证据，非当前基线**） | **4/8 通过，4/8 编译失败**，strict 门禁退出 2（历史失败，不是通过） |
| 失败分类 | 2 个用例 × 2 架构：均为 **Windows SDK/SAL 保留宏名冲突**（1 个库代码、1 个测试代码），**非环境问题** |
| 修复后的预期 | 两个根因均为一两行级改名；修复后同一过滤命令应 8/8 编译+运行通过 |

## 2. 测试布局与计数核对

### 2.1 发现规则与实际数量

`run_matrix.sh` 的用例发现规则（第 207 行附近）：

```bash
find src/tests/unit src/tests/integration \
  -type f -name '*_test.cpp' ! -name '*_cxx14_diff_test.cpp'
```

当时分支实测（历史证据，非当前基线）：`unit/` 82 个 + `integration/` 7 个 = **89 个**（相对该规则无遗漏）；
`*_cxx14_diff_test.cpp` 按设计排除。

### 2.2 `CANONICAL_TESTS` 已过期

- `tools/msvc/run_matrix.sh:64` 仍写 `CANONICAL_TESTS=82`（最后一次更新在 `f7eb58e`）。
- 与当前树 89 个相比**少 7 个**；相对 `f7eb58e` 无删除用例，新增 7 个：

| # | 新增用例 |
| --- | --- |
| 1 | `unit/concurrency/callable_cross_test.cpp` |
| 2 | `unit/container/container_hashtable_overaligned_test.cpp` |
| 3 | `unit/container/vector_insert_paths_test.cpp` |
| 4 | `unit/functional/functional_addressof_test.cpp` |
| 5 | `unit/memory/memory_allocator_odr_forward_test.cpp` |
| 6 | `unit/memory/memory_allocator_odr_reverse_test.cpp` |
| 7 | `unit/smart_ptr/unique_ptr_layout_boundary_test.cpp` |

- 影响：该常量只在**全量（无 --filter）**运行时用于打印 NOTE（`run_matrix.sh:233`），
  不会阻断运行；但全量 summary 的 `canonical_tests` 会是 82、实际 `expected_tests_per_arch`
  会按实际用例数（89）计算，两者不一致易误读。进入最终全矩阵前应更新为 89 或改为动态计数。
- 另（P36 时点观察）：`tools/msvc/README.md` 与 `docs/evidence/msvc_historical_snapshots/history.md` 当时仍按 **78 测试**描述（比 82 更旧）；当前文档已按零容忍清理，见最新 README，
  建议随计数一并刷新（不阻塞 harness 运行）。

### 2.3 gtest 布局

`run_one.bat` 期望：`third_party/googletest/src/gtest-all.cc`、`src/gtest_main.cc`、
`include/gtest/gtest.h`；当前树实际布局一致（`src/third_party/googletest/{src,include}` 均存在）；
`libs.cpp` 与 `tests/msvc` 兼容层路径也与脚本一致。**布局无问题。**

### 2.4 过滤选择

`--filter` 按用例文件基名做正则匹配。`--filter 'exception|future|callable_cross'`
命中 4 个用例（两架构一致）：

- `unit/concurrency/callable_cross_test.cpp`（新增用例，不在 canonical 82 内，仍被正确镜像/计数）
- `unit/concurrency/future_test.cpp`
- `unit/move/move_exception_test.cpp`
- `unit/smart_ptr/unique_ptr_bug_exception_safety_test.cpp`

## 3. 合成自测（`--selftest --arch "x64 x86"`）

命令：

```bash
tools/msvc/run_matrix.sh --selftest --arch "x64 x86"
```

结果：**SELFTEST PASSED**（每架构 3 个合成用例 + stub `libs.cpp`，逐项断言通过）。

| 指标 | x64 | x86 |
| --- | --- | --- |
| `tests_total` / `compile_pass` / `compile_fail` | 3 / 3 / 0 | 3 / 3 / 0 |
| `link_ok` / `link_fail` / `link_skip` | 3 / 0 / 0 | 3 / 0 / 0 |
| `run_pass` / `run_fail` / `run_timeout` | 1 / 1 / 1 | 1 / 1 / 1 |
| `libs_compile_rc` | 0 | 0 |

合计：`tests=6 compile_pass=6 link_ok=6 run_pass=2 run_fail=2 run_timeout=2`，`consistency=ok`。
结论：远程镜像（无 rsync 的打包/scp 路径）、`vcvarsall`/`cl`/`link`、运行与超时判定、
结果文件回传与汇总链路均正常。

## 4. 最小真实过滤矩阵（strict）

命令（使用独立 `--out` 与 `--remote-root`，避免与其它 job 互相干扰）：

```bash
tools/msvc/run_matrix.sh --arch "x64 x86" \
  --filter 'exception|future|callable_cross' --strict \
  --out /tmp/p36-filter-out \
  --remote-root 'D:\Program Files\msys2\tmp\cxx14-msvc-p36-filter' \
  --label p36-preflight
```

结果：**strict 门禁失败（退出码 2）**，详见下表。

| 指标 | x64 | x86 | 合计 |
| --- | --- | --- | --- |
| `tests` | 4 | 4 | 8 |
| `compile_pass` / `compile_fail` | 2 / 2 | 2 / 2 | 4 / 4 |
| `link_ok` / `link_fail` / `link_skip` | 2 / 0 / 0 | 2 / 0 / 0 | 4 / 0 / 0 |
| `run_pass` / `run_fail` / `run_timeout` | 2 / 0 / 0 | 2 / 0 / 0 | 4 / 0 / 0 |
| `libs_compile_rc` / `gtest_compile_rc` | 0 / 0 | 0 / 0 | 0 / 0 |

错误统计：`error_lines=18`、`fatal_errors=0`、`warnings=20`、`consistency=ok`；
错误码：`C2059 ×10`、`C2512 ×8`。

逐用例（x64 与 x86 完全一致）：

| 用例 | 编译 | 运行 |
| --- | --- | --- |
| `unit/concurrency/callable_cross_test` | **COMPILE_FAIL**（C2059 ×5） | — |
| `unit/concurrency/future_test` | **COMPILE_FAIL**（C2512 ×4） | — |
| `unit/move/move_exception_test` | BUILD_OK | PASS |
| `unit/smart_ptr/unique_ptr_bug_exception_safety_test` | BUILD_OK | PASS |

## 5. 失败分类与根因

### 5.1 `future_test` —— 库代码问题（MSVC 保留宏名冲突，回归）

- 首个错误：`src/include/cxx14/concurrency/thread.hpp(341): error C2512:
  'cxx14::thread::_State_impl<_Bound>::_State_impl': 没有合适的默认构造函数可用`
  （"尝试匹配参数列表 ()"）。
- 根因：MSVC 下 `thread.hpp` 的包含链会引入 Windows SDK 的 SAL 注解头
  `<specstrings.h>`，其中定义了宏 `__bound`（非 `_PREFAST_` 构建展开为空）。
  `thread.hpp` 中新增的标识符 `__bound`（4 处：`_State_impl` 构造参数、
  `_M_bound(__bound)` 初始化、`_S_make_state_from` 参数、
  `new _State_impl<_Bound>(__bound)`）被宏替换为空，等价于
  `_M_bound()` / `new _State_impl<_Bound>()` → 触发 C2512。
- 证据链：
  1. 用真实头文件 + `cl` 的最小 TU（`cxx14::thread` 分别绑 0/1/2 个参数）可独立复现，
     x64/x86 一致；GCC/Clang 路径不受影响（该宏只来自 Windows SDK）。
  2. `#ifdef __bound` 检查：裸 TU 未定义，仅包含真实头后成立；`#pragma message`
     显示该宏展开为**空**。
  3. 影子副本把 `thread.hpp` 中 4 处 `__bound` 全部改名后，同一 `cl` 命令编译 **rc=0**。
  4. 同一 harness 在 `f7eb58e`（P17 合入后）上运行同一过滤矩阵时，
     `future_test` 在 x64/x86 均 BUILD_OK 且运行 PASS；回归由后续 callable/thread
     统一重构引入（`f680faa` 新增 `_State_impl<_Bound>` / `_S_make_state_from`
     及 `__bound` 标识符）。
- 建议修复（库代码负责人）：将 `thread.hpp` 中 `__bound` 改为不冲突的名字
  （如 `__b`）；并可顺带以 SAL/Windows SDK 宏名清单扫描一次 `src/include`。
  本次扫描结果：库内仅 `__bound` 4 处命中，无其它命中。

### 5.2 `callable_cross_test` —— 测试代码问题（MSVC 保留宏名冲突）

- 首个错误：`callable_cross_test.cpp(50/66/68/71/100): error C2059: 语法错误: "->"`。
- 根因：测试代码用 `__out` 作参数名（10 处），而 `<sal.h>` 定义了宏 `__out`
  （同样在普通构建下展开为空），`__out->store(...)` 预处理后变成 `->store(...)`。
- 证据：`#include <sal.h>` + `void g(A *__out) { __out->f(); }` 的最小样例用 `cl` 复现
  完全相同的 C2059；该失败仅出现在 MSVC（Linux 构建未见）。
- 建议修复（测试代码负责人）：重命名该测试中的 `__out` 参数（如 `__dst`），
  或在该 TU 内 `#undef __out`；本次全仓扫描未发现其它测试/库头命中 SAL 宏名。

### 5.3 环境问题 —— 排除

harness 合成自测双架构 PASS；`libs.cpp` 与 gtest 在双架构编译 rc=0；两类失败在
x64/x86 与重复运行中稳定复现，18 条错误行全部落在上述两类。判定为**代码/测试问题**，
不是远程传输、工具链、测试布局或超时问题。

## 6. 后续动作

1. 修复库代码 `__bound` 与 SAL 宏冲突（阻断 `future_test` 的模式），修复测试
   `__out` 与 SAL 宏冲突；两者修复后建议用第 4 节同一命令回归，预期 8/8 编译+运行通过。
2. `CANONICAL_TESTS` 已同步为 84（公开模块测试 91 − 7 个 C++14 差分）；
   `tools/msvc/README.md` / `docs/evidence/msvc_historical_snapshots/history.md` 的计数已同步。
3. 本次自测的 4 个用例不涉及 `allocate_shared`，与 allocator 真实缺陷修复无耦合，
   无需延迟复测。
4. 本报告未跑全矩阵、未跑 Linux 测试、未修改库代码；原始输出保存在
   `/tmp/p36-selftest-out/` 与 `/tmp/p36-filter-out/`（含 `summary`、`build_results.txt`、
   `run_results.txt`、`top_errors.txt`、`failed_logs/{x64,x86}/`），远端临时目录已清理。

## 7. 当前口径（非本文历史快照）

- 本文撰写时基线 `main = 86f2042`（已过时，当前以 `git log -1` 为准）；MSVC harness 当前选择 **84 个公开测试 × x64/x86**，不是本文 P36 的 89/82。
- 本文 §4 的 `4/8 通过、4/8 编译失败、strict 退出码 2` 是历史失败，**不得当通过**；当前结果必须用
  `tools/msvc/run_matrix.sh --strict` 新跑，历史 89/82 与 strict 失败均只作历史证据。
- 历史 78/80 测试基线见 `docs/evidence/msvc_historical_snapshots/history.md`（已明确非当前基线、不提供豁免）。
