# Lead 基础设施发现（跨平台矩阵，供模块狩猎接手）

> 来源：ubuntu22 (gcc 11.4 / CMake 3.22 / Python 3.10) `_matrix/run_matrix.sh ubuntu22 smoke-ubuntu22-v2 gcc g++ O2 64`。
> 结论：335/335 PASS（基础设施修复后），但 `-Wall -Wextra -pedantic` 下 48 条告警，需分模块处置。

## 已修复（lead 直接修）

| # | 文件 | 问题 | 修复 |
|---|---|---|---|
| L-1 | `tools/run_gcc_tests.py:289` | 正则 `ISO C++ forbids...` 中 `C++` 未转义 → Python 3.10 报 `re.error: multiple repeat`（gcc_tests 在 ubuntu22 必失败） | `C\+\+` 转义 |
| L-2 | `_matrix/run_matrix.sh` | rsync 排除 `.git` → 远端 `workspace_guard` 报 "not a git worktree" | 包含 `.git`（15MB） |
| L-3 | `_matrix/run_matrix.sh` | 远端父目录不存在 → rsync 失败 | 先 `ssh mkdir -p` |

## 待模块狩猎接手（gcc 11 `-Wall -Wextra -pedantic` 告警）

| # | 位置 | 告警 | 归属任务 |
|---|---|---|---|
| L-4 | `include/cxx14/type_traits/type_traits.hpp`（11 处：1060/1065/1157/1545/1547/1551/1553/1631/1633/1637/1639） | `-Wlong-long`：C++98 `-pedantic` 下 `long long` 非法（GCC 需 `__extension__` 或平台宏收口） | task-40 狩猎 type_traits |
| L-5 | `include/cxx14/iterator/iterator.hpp:586,608,689` | `-Warray-bounds`：reverse_iterator 对 `int[5]` 的负/越界下标（gcc11 -O2 报，疑似真实 UB 或需 ART 断言） | task-30 狩猎 iterator |
| L-6 | `tests/unit/smart_ptr/smart_ptr_exception_paths_test.cpp:59` | `-Wmismatched-new-delete`：`free()` 释放 `new` 的内存（14 条，测试自身 bug） | task-36 狩猎 smart_ptr |
| L-7 | `tests/unit/algorithm/edge_cases_test.cpp:464` | `-Wmaybe-uninitialized`：`hay` 未初始化（5 条） | task-14 狩猎 algorithm（已派） |
| L-8 | `tests/unit/variadic/variadic_construct_test.cpp:24,49,79,183` | `-Wvariadic-macros`（匿名变参宏）+ `-Wpragmas`（未知 `#pragma GCC diagnostic` kind） | task-46 狩猎 variadic |
| L-9 | `tests/unit/container/sequence_vector_extra_test.cpp` | 1 条告警 | task-24 狩猎 container（已派） |

## 验收口径

- 「0 warning」= 项目自身构建（含库目标 PRIVATE 旗标 + 测试目标）在 gcc/clang/msvc 下无告警；
  矩阵脚本全局 `-Wall -Wextra -pedantic` 仅作**额外探针**，其告警按上表分派修复（不得放行/加 pragma 掩盖，
  除非有 GCC 官方文档证明是编译器假阳性并在 findings 记录）。

## 平台冒烟发现（新）

| # | 平台 | 现象 | 根因 | 归属 |
|---|---|---|---|---|
| L-10 | centos6 (gcc 4.4.7, C++98) | `complexity_test` 链接失败：`undefined reference to tt_complexity_std_{count,run,name,check}` | 无 C++14 参考侧时 oracle 用例本应 SKIP，但跳过探测只匹配 `_std_cases(`，漏了 C-API 形式引用 | **lead 已修**（tests/CMakeLists.txt 探测扩展） |
| L-11 | centos6/ubuntu16 | 矩阵脚本用 `cmake -S/-B`（需 ≥3.13）→ 老 CMake 失败 | 矩阵脚本未适配旧 CMake | **lead 已修**（版本自适应 configure/make/ctest） |
