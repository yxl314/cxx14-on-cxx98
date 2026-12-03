# 公开模块测试范围预审计（task-30，只读）

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = f04f300` 时点的只读审计快照，
> 计数/映射已随测试范围与门禁改造变化；文中“已知例外”等旧口径已废止，相关项按 must_fix 缺陷处理，
> 当前测试范围以 `src/CMakeLists.txt`、门禁与实跑为准。本审计**不得引用为“已通过/可放行”依据**，
> 也不构成 allowlist/baseline/skip 豁免口径。历史快照统一索引见 [历史文档索引](历史文档索引.md)。

- 基线：`main = f04f300`（P24 已合入）；工作树 `/tmp/platform-team/p30`，分支 `platform/p30`
- 口径：只做盘点 —— `cmake -S src -B /tmp/p30-build && ctest -N` + 对 `src/tests/**` 静态 include 扫描；**未运行任何库测试**
- 模块清单（task-27 口径，18 项）：algorithm、atomic、bitset、chrono、concurrency、container、cxx14.hpp、error、functional、iterator、memory、move、smart_ptr、tuple、typeindex、type_traits、utility、variadic
- 分类规则：测试 TU 直接 `#include` 的 `cxx14/<模块>/**`（聚合头或细头）计为该模块覆盖；仅含 `<cxx14/cxx14.hpp>` 记为“伞头（集成）”；`cxx14/detail/**`、`cxx14/<模块>/detail/**` 单独列 detail 清单

## 1. 结论摘要

- **CTest 实际测试目标数：110**（unit 79 + integration 14 + composite/cross 7 + 脚本门禁 10）
- 18 个模块**均有**直接 include 覆盖，无“零测试”模块；`utility` 无专属用例目录（由 tuple/utility、core_headers_smoke 覆盖），`cxx14.hpp` 伞头无专属用例（由 composite 集成用例覆盖）
- 93 个 unit/integration gtest 目标中：**76 个直接包含具体模块头**，17 个仅含伞头（集成口径）；只统计 18 模块判定范围内的 84 个目标时为 73 直接 / 11 仅伞头
- **直接 include detail 的测试：1 个**（`cxx14_cross_compile_fail_repro_ext_shim_first` → `cxx14/detail/ext_shim.hpp`），属 composite/cross 已知例外（旧口径；P27 已删除该 detail 测试并取消例外，见 §8.3）
- 非 18 模块判定范围内的 CTest 目标：**26 个**（numeric 1、smoke 1、composite 集成 7、composite/cross 探针 7、gcc_tests 1、negative_tests 1、工具门禁 8）
- CTest 之外另有 `src/tests/msvc/**`（4 TU + 兼容头）与 `src/tests/win32/**`（1 TU + bat），由 `tools/msvc/run_matrix.sh` 远端 MSVC/MinGW 矩阵使用，未注册 CTest

## 2. 18 个公开模块覆盖表

| 模块 | 直接 include 该模块头的目标数 | 代表目标 | 结论 |
| --- | --- | --- | --- |
| algorithm | 3 | `cxx14_test_unit_algorithm_algorithm_test`、`cxx14_test_unit_numeric_numeric_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有测试 |
| atomic | 13 | `cxx14_test_unit_atomic_atomic_cxx14_compat_test`、`cxx14_test_unit_atomic_atomic_gcc_source_test`、`cxx14_test_unit_atomic_atomic_seq_cst_api_test` | 已有测试 |
| bitset | 3 | `cxx14_test_unit_bitset_bitset_test`、`cxx14_test_integration_bitset_bitset_typeindex_cxx14_diff_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有测试 |
| chrono | 4 | `cxx14_test_unit_chrono_chrono_ratio_test`、`cxx14_test_unit_concurrency_condition_variable_test`、`cxx14_test_unit_concurrency_future_test` | 已有测试 |
| concurrency | 6 | `cxx14_test_unit_concurrency_concurrency_gthread_test`、`cxx14_test_unit_concurrency_condition_variable_test`、`cxx14_test_unit_concurrency_future_test` | 已有测试 |
| container | 28 | `cxx14_test_unit_bitset_bitset_test`、`cxx14_test_unit_concurrency_condition_variable_test`、`cxx14_test_unit_concurrency_future_test` | 已有测试 |
| cxx14.hpp | 22 | `cxx14_test_unit_atomic_atomic_futex_test`、`cxx14_test_unit_concurrency_callable_cross_test`、`cxx14_test_unit_container_container_support_test` | 伞头（22 个目标直接包含；无专属用例，集成用例覆盖） |
| error | 2 | `cxx14_test_unit_concurrency_condition_variable_test`、`cxx14_test_unit_error_error_system_error_test` | 已有测试 |
| functional | 3 | `cxx14_test_unit_functional_functional_test`、`cxx14_test_integration_composite_core_headers_smoke_test`、`cxx14_test_integration_functional_functional_cxx14_diff_test` | 已有测试 |
| iterator | 3 | `cxx14_test_unit_iterator_iterator_test`、`cxx14_test_integration_composite_core_headers_smoke_test`、`cxx14_test_integration_iterator_iterator_cxx14_diff_test` | 已有测试 |
| memory | 4 | `cxx14_test_unit_memory_memory_allocator_odr_forward_test`、`cxx14_test_unit_memory_memory_allocator_odr_reverse_test`、`cxx14_test_unit_memory_memory_allocator_test` | 已有测试 |
| move | 8 | `cxx14_test_unit_move_move_align_test`、`cxx14_test_unit_move_move_bug_carrier_lifecycle_test`、`cxx14_test_unit_move_move_bug_random_test` | 已有测试 |
| smart_ptr | 12 | `cxx14_test_unit_memory_memory_include_order_test`、`cxx14_test_unit_smart_ptr_shared_ptr_bug_align_test`、`cxx14_test_unit_smart_ptr_shared_ptr_bug_ref_deleter_test` | 已有测试 |
| tuple | 2 | `cxx14_test_unit_tuple_tuple_utility_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有测试 |
| typeindex | 2 | `cxx14_test_unit_typeindex_typeindex_test`、`cxx14_test_integration_bitset_bitset_typeindex_cxx14_diff_test` | 已有测试 |
| type_traits | 4 | `cxx14_test_unit_type_traits_type_traits_cxx14_compat_test`、`cxx14_test_unit_type_traits_type_traits_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有测试 |
| utility | 2 | `cxx14_test_unit_tuple_tuple_utility_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有覆盖（无专属目录：tuple_utility / core_headers_smoke） |
| variadic | 3 | `cxx14_test_unit_variadic_variadic_bug_macro_matrix_test`、`cxx14_test_unit_variadic_variadic_test`、`cxx14_test_integration_composite_core_headers_smoke_test` | 已有测试 |

## 3. 测试目标全表（110 项）

### 3.1 unit（79）

| CTest 目标 | 源文件 | 模块（直接 include） | detail 直接 include | 建议 |
| --- | --- | --- | --- | --- |
| `cxx14_test_unit_algorithm_algorithm_test` | `unit/algorithm/algorithm_test.cpp` | algorithm | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_cxx14_compat_test` | `unit/atomic/atomic_cxx14_compat_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_futex_test` | `unit/atomic/atomic_futex_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_atomic_atomic_gcc_source_test` | `unit/atomic/atomic_gcc_source_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_seq_cst_api_test` | `unit/atomic/atomic_seq_cst_api_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_std_diff_test` | `unit/atomic/atomic_std_diff_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_sync_wide_test` | `unit/atomic/atomic_sync_wide_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_atomic_test` | `unit/atomic/atomic_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_bug_atomic_alias_macros_test` | `unit/atomic/bug_atomic_alias_macros_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_bug_atomic_narrow_overflow_test` | `unit/atomic/bug_atomic_narrow_overflow_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_bug_atomic_ptr_arith_test` | `unit/atomic/bug_atomic_ptr_arith_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_stress_atomic_refcount_test` | `unit/atomic/stress_atomic_refcount_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_atomic_stress_atomic_seq_cst_test` | `unit/atomic/stress_atomic_seq_cst_test.cpp` | atomic | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_bitset_bitset_test` | `unit/bitset/bitset_test.cpp` | bitset, container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_chrono_chrono_ratio_test` | `unit/chrono/chrono_ratio_test.cpp` | chrono | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_callable_cross_test` | `unit/concurrency/callable_cross_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_concurrency_concurrency_gthread_test` | `unit/concurrency/concurrency_gthread_test.cpp` | concurrency | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_condition_variable_test` | `unit/concurrency/condition_variable_test.cpp` | chrono, concurrency, container, error | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_future_test` | `unit/concurrency/future_test.cpp` | atomic, chrono, concurrency, container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_mutex_test` | `unit/concurrency/mutex_test.cpp` | concurrency | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_shared_mutex_test` | `unit/concurrency/shared_mutex_test.cpp` | concurrency | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_concurrency_thread_test` | `unit/concurrency/thread_test.cpp` | atomic, concurrency | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_array_test` | `unit/container/container_array_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_deque_test` | `unit/container/container_deque_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_forward_list_test` | `unit/container/container_forward_list_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_hashtable_overaligned_test` | `unit/container/container_hashtable_overaligned_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_hashtable_test` | `unit/container/container_hashtable_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_list_test` | `unit/container/container_list_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_map_test` | `unit/container/container_map_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_multimap_test` | `unit/container/container_multimap_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_multiset_test` | `unit/container/container_multiset_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_priority_queue_test` | `unit/container/container_priority_queue_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_set_test` | `unit/container/container_set_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_stack_queue_test` | `unit/container/container_stack_queue_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_support_test` | `unit/container/container_support_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_container_container_transparent_lookup_test` | `unit/container/container_transparent_lookup_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_tree_test` | `unit/container/container_tree_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_unordered_map_test` | `unit/container/container_unordered_map_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_unordered_multimap_test` | `unit/container/container_unordered_multimap_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_unordered_multiset_test` | `unit/container/container_unordered_multiset_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_unordered_set_test` | `unit/container/container_unordered_set_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_container_container_vector_test` | `unit/container/container_vector_test.cpp` | container | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_error_error_system_error_test` | `unit/error/error_system_error_test.cpp` | error | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_functional_functional_test` | `unit/functional/functional_test.cpp` | functional | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_iterator_iterator_test` | `unit/iterator/iterator_test.cpp` | container, iterator | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_memory_memory_allocator_odr_forward_test` | `unit/memory/memory_allocator_odr_forward_test.cpp` | memory, cxx14.hpp(伞头) | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_memory_memory_allocator_odr_reverse_test` | `unit/memory/memory_allocator_odr_reverse_test.cpp` | memory, cxx14.hpp(伞头) | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_memory_memory_allocator_test` | `unit/memory/memory_allocator_test.cpp` | memory | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_memory_memory_include_order_test` | `unit/memory/memory_include_order_test.cpp` | memory, smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_align_test` | `unit/move/move_align_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_bug_carrier_lifecycle_test` | `unit/move/move_bug_carrier_lifecycle_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_bug_random_test` | `unit/move/move_bug_random_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_bug_swap_exchange_test` | `unit/move/move_bug_swap_exchange_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_move_move_bug_trivial_matrix_test` | `unit/move/move_bug_trivial_matrix_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_exception_test` | `unit/move/move_exception_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_optim_test` | `unit/move/move_optim_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_move_move_test` | `unit/move/move_test.cpp` | move | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_move_move_utility_test` | `unit/move/move_utility_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_numeric_numeric_test` | `unit/numeric/numeric_test.cpp` | algorithm | — | 保留但标注非 18 模块（numeric / 框架自检） |
| `cxx14_test_unit_smart_ptr_shared_ptr_bug_align_test` | `unit/smart_ptr/shared_ptr_bug_align_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_shared_ptr_bug_ref_deleter_test` | `unit/smart_ptr/shared_ptr_bug_ref_deleter_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_shared_ptr_bug_void_raw_test` | `unit/smart_ptr/shared_ptr_bug_void_raw_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_shared_ptr_test` | `unit/smart_ptr/shared_ptr_test.cpp` | move, smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_unique_ptr_bug_exception_safety_test` | `unit/smart_ptr/unique_ptr_bug_exception_safety_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_unique_ptr_bug_fancy_pointer_test` | `unit/smart_ptr/unique_ptr_bug_fancy_pointer_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_unique_ptr_bug_gcc_skip_adapted_test` | `unit/smart_ptr/unique_ptr_bug_gcc_skip_adapted_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smart_ptr_unique_ptr_test` | `unit/smart_ptr/unique_ptr_test.cpp` | smart_ptr | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_smoke_gtest_smoke_test` | `unit/smoke/gtest_smoke_test.cpp` | — | — | 保留但标注非 18 模块（numeric / 框架自检） |
| `cxx14_test_unit_tuple_tuple_utility_test` | `unit/tuple/tuple_utility_test.cpp` | tuple, utility | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_type_traits_type_traits_cxx14_compat_test` | `unit/type_traits/type_traits_cxx14_compat_test.cpp` | type_traits | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_type_traits_type_traits_test` | `unit/type_traits/type_traits_test.cpp` | type_traits | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_typeindex_typeindex_test` | `unit/typeindex/typeindex_test.cpp` | container, typeindex | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_variadic_variadic_bug_cv_queries_test` | `unit/variadic/variadic_bug_cv_queries_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_variadic_variadic_bug_index_of_contract_test` | `unit/variadic/variadic_bug_index_of_contract_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_variadic_variadic_bug_macro_matrix_test` | `unit/variadic/variadic_bug_macro_matrix_test.cpp` | variadic, cxx14.hpp(伞头) | — | 保留（公开模块单元用例） |
| `cxx14_test_unit_variadic_variadic_bug_ref_construct_test` | `unit/variadic/variadic_bug_ref_construct_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_variadic_variadic_bug_smart_ptr_test` | `unit/variadic/variadic_bug_smart_ptr_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_variadic_variadic_bug_tuple_ref_test` | `unit/variadic/variadic_bug_tuple_ref_test.cpp` | cxx14.hpp(伞头) | — | 保留；仅含伞头 → 归入 cxx14.hpp/集成组（非单模块） |
| `cxx14_test_unit_variadic_variadic_test` | `unit/variadic/variadic_test.cpp` | variadic | — | 保留（公开模块单元用例） |

### 3.2 integration（14）

| CTest 目标 | 源文件 | 模块（直接 include） | detail 直接 include | 建议 |
| --- | --- | --- | --- | --- |
| `cxx14_test_integration_bitset_bitset_typeindex_cxx14_diff_test` | `integration/bitset/bitset_typeindex_cxx14_diff_test.cpp` | bitset, typeindex | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_composite_core_headers_smoke_test` | `integration/composite/core_headers_smoke_test.cpp` | algorithm, bitset, chrono, container, functional, iterator, move, tuple, type_traits, utility, variadic | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_diamond_resource_test` | `integration/composite/diamond_resource_test.cpp` | cxx14.hpp(伞头) | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_platform_test` | `integration/composite/platform_test.cpp` | cxx14.hpp(伞头) | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_shared_atomic_stress_test` | `integration/composite/shared_atomic_stress_test.cpp` | smart_ptr | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_smoke_test` | `integration/composite/smoke_test.cpp` | cxx14.hpp(伞头) | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_std_interop_after_test` | `integration/composite/std_interop_after_test.cpp` | cxx14.hpp(伞头) | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_composite_std_interop_test` | `integration/composite/std_interop_test.cpp` | cxx14.hpp(伞头) | — | 保留（跨模块集成/平台专项，非单模块） |
| `cxx14_test_integration_container_container_deque_cxx14_diff_test` | `integration/container/container_deque_cxx14_diff_test.cpp` | container | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_container_container_vector_array_cxx14_diff_test` | `integration/container/container_vector_array_cxx14_diff_test.cpp` | container | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_functional_functional_cxx14_diff_test` | `integration/functional/functional_cxx14_diff_test.cpp` | functional | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_iterator_iterator_cxx14_diff_test` | `integration/iterator/iterator_cxx14_diff_test.cpp` | container, iterator | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_smart_ptr_unique_ptr_cxx14_diff_test` | `integration/smart_ptr/unique_ptr_cxx14_diff_test.cpp` | smart_ptr | — | 保留（C++14 差分，公开 API） |
| `cxx14_test_integration_type_traits_type_traits_cxx14_diff_test` | `integration/type_traits/type_traits_cxx14_diff_test.cpp` | type_traits | — | 保留（C++14 差分，公开 API） |

### 3.3 composite/cross 探针（7）

| CTest 目标 | 源文件 | 模块（直接 include） | detail 直接 include | 建议 |
| --- | --- | --- | --- | --- |
| `cxx14_cross_odr_4tu` | `integration/composite/cross/odr_main.cpp` | — | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_odr_2tu` | `integration/composite/cross/odr_main_min.cpp` | — | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_probe_macro_scope` | `integration/composite/cross/probe_macro_scope.cpp` | cxx14.hpp(伞头) | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_compile_probe_false_skip_dr1401` | `integration/composite/cross/probe_false_skip_dr1401.cpp` | cxx14.hpp(伞头) | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_compile_repro_new_delete_elision` | `integration/composite/cross/repro_new_delete_elision.cpp` | — | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_compile_fail_repro_void_neg` | `integration/composite/cross/repro_void_neg.cpp` | cxx14.hpp(伞头) | — | 保留（编译门禁/ODR/宏作用域探针） |
| `cxx14_cross_compile_fail_repro_ext_shim_first` | `integration/composite/cross/repro_ext_shim_first.cpp.in` | smart_ptr | cxx14/detail/ext_shim.hpp | **P27 已删除**（detail 测试不再保留，见 §8.3） |

### 3.4 脚本门禁/专项（10）

| CTest 目标 | 扫描/驱动的测试资产 | 性质 | 建议 |
| --- | --- | --- | --- |
| `gcc_tests` | src/tests/gcc/**（GCC 原文复现用例，编译门禁） | 非模块专项 gate | 保留 |
| `layout_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `test_include_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `module_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `negative_tests` | src/tests/negative/**（公开 API 负向用例正则门禁） | 非模块专项 gate | 保留 |
| `platform_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `platform_guard_selftest` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `layer_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `layer_guard_selftest` | —（工具脚本自身） | 非模块专项 gate | 保留 |
| `std_deps_guard` | —（工具脚本自身） | 非模块专项 gate | 保留 |

## 4. 直接 include `cxx14/detail/**` 或 `cxx14/<模块>/detail/**` 的测试

| CTest 目标 | 源文件 | 直接 include | 说明 |
| --- | --- | --- | --- |
| `cxx14_cross_compile_fail_repro_ext_shim_first` | `integration/composite/cross/repro_ext_shim_first.cpp.in` | `cxx14/detail/ext_shim.hpp` | **P27 已删除**（detail 测试/例外均取消，见 §8.3） |

其余 109 个目标均未直接 include detail 头；`composite/cross` 之外没有 detail 直连测试。库内 detail 覆盖经由公开模块/伞头间接发生。

## 5. 非公开模块/专项测试清单

| 目标 | 源文件 | 性质 | 建议 |
| --- | --- | --- | --- |
| `cxx14_test_unit_numeric_numeric_test` | `unit/numeric/numeric_test.cpp` | numeric（不在 18 模块） | 保留；若 task-27 严格按 18 模块统计，移出公开模块清单并标注数值扩展 |
| `cxx14_test_unit_smoke_gtest_smoke_test` | `unit/smoke/gtest_smoke_test.cpp` | gtest 框架自检 | 保留（非模块） |
| `cxx14_test_integration_composite_core_headers_smoke_test` | `integration/composite/core_headers_smoke_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_diamond_resource_test` | `integration/composite/diamond_resource_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_platform_test` | `integration/composite/platform_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_shared_atomic_stress_test` | `integration/composite/shared_atomic_stress_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_smoke_test` | `integration/composite/smoke_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_std_interop_after_test` | `integration/composite/std_interop_after_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `cxx14_test_integration_composite_std_interop_test` | `integration/composite/std_interop_test.cpp` | composite 集成/平台专项 | 保留（非单模块；platform_test 属平台层专项） |
| `gcc_tests` | `src/tests/gcc/**` | GCC 原文复现编译门禁 | 保留（专项） |
| `negative_tests` | `src/tests/negative/**` | 公开 API 负向用例门禁（覆盖 17 个模块前缀） | 保留（专项） |
| `layout_guard` / `layer_guard(_selftest)` / `module_guard` / `test_include_guard` / `platform_guard(_selftest)` / `std_deps_guard` | 工具脚本 | 布局/分层/平台/依赖门禁 | 保留（工具门禁；`api_guard` 默认 OFF，需 `-DCXX14_ENABLE_API_GUARD=ON` 单独开启） |

## 6. CTest 之外的测试资产

| 位置 | 内容 | 注册方式 | 建议 |
| --- | --- | --- | --- |
| `src/tests/msvc/**` | 4 个 TU（atomic/error 的 MSVC standalone + header smoke）+ `pthread.h`/`unistd.h`/`sys` 兼容头 | `tools/msvc/run_matrix.sh` 远端矩阵（未注册 CTest） | 保留（Windows/MSVC 专项） |
| `src/tests/win32/**` | `win32_thread_test.cpp` + `run_win32_thread_test.bat` | 远端 Windows 手工/矩阵（未注册 CTest） | 保留（Win32 专项） |

## 7. 供 task-26/task-27 的建议

1. 18 模块口径下无“零测试”模块，**不需要补最小公开 API 测试**；若 task-27 要求“每模块至少一个专属目标”，则仅 `utility`（建议 `unit/utility/` 或复用 tuple/utility 目标）与伞头 `cxx14.hpp`（建议明确不要求专属用例）需要决策。
2. 公开模块测试统计建议排除 26 项（`unit/numeric`、`unit/smoke`、`integration/composite/*` 7 项含 platform_test、`composite/cross` 7 项、`gcc_tests`、`negative_tests`、10 个脚本门禁），保留 **84 个 unit/integration gtest 目标**（其中 73 个直接含模块头、11 个仅含伞头）。
3. ~~detail 直连唯一例外 `cxx14_cross_compile_fail_repro_ext_shim_first` 建议保留~~ → **P27 决策：删除该 detail 测试、取消 checker 例外**（见 §8.3）。
4. `negative_tests`（216 个负向 TU + 正则期望门禁）按文件名前缀覆盖 16 个模块：algorithm 5、atomic 20、bitset 4、chrono 8、container 35、error 1、functional 13、iterator 8、memory 7、move 12、smart_ptr 4、tuple 4、type_traits 36、typeindex 1、utility 1、variadic 4；其余 53 个为 thread/future/mutex/unique_ptr/carrier 等子项前缀（仍属 concurrency/smart_ptr/move 的负向面）。它可作为模块负向覆盖证据，但不应计作“模块单元/集成测试”。

## 8. P27 最终收敛结果（`platform/p27`，待 cherry-pick）

> 本节是 task-27 的最终口径；上面的 §1-§7 是 task-30 的**只读预审计**（基线
> `main = f04f300`，110 目标），保留作历史对照。

### 8.1 CTest 分组（`ctest -N`）

| 组 | 默认 | 数量 | 说明 |
| --- | --- | --- | --- |
| 公开模块测试 | **ON** | **91** | unit 84 + integration 7；`LABELS=cxx14_public`，每目标另带 `cxx14_module_<模块>`；`ctest -L cxx14_public` |
| infra 单列组 | OFF | 27 | `-DCXX14_ENABLE_INFRA_TESTS=ON` 后注册；`LABELS=cxx14_infra`；`ctest -L cxx14_infra` |
| 合计（infra ON） | — | 118 | 默认 `ctest -N` 只有 91 个公开模块测试 |

infra 27 项明细：`integration/composite` 7、`composite/cross` 7、`unit/numeric` 1、
`unit/smoke` 1、`gcc_tests` 1、`negative_tests` 1、脚本门禁 9
（layout / test_include / module / platform(+selftest) / layer(+selftest) /
std_deps / test_scope）。`api_guard` 仍由 `CXX14_ENABLE_API_GUARD=ON` 单独开启
（计入其自身开关，不在默认计数内）。

### 8.2 18 公开模块 → 公开测试源映射（目录即主映射）

由 `src/tools/test_scope_matrix.py --repo src` 生成并作为 infra 门禁
`test_scope_guard`；每个模块至少一个公开测试源：

| 模块 | 目标数 | 模块 | 目标数 |
| --- | --- | --- | --- |
| algorithm | 1 | memory | 4 |
| atomic | 12 | move | 9 |
| bitset | 2 | smart_ptr | 11 |
| chrono | 1 | tuple | 1 |
| concurrency | 7 | typeindex | 1 |
| container | 24 | type_traits | 3 |
| error | 1 | utility | 1（新增 `unit/utility/utility_test.cpp`） |
| functional | 3 | variadic | 7 |
| iterator | 2 | cxx14.hpp（伞头） | 1（新增 `unit/cxx14/umbrella_test.cpp`） |

### 8.3 删除/退出项

- 删除 `src/tests/integration/composite/cross/repro_ext_shim_first.cpp.in` 及其
  `cxx14_cross_compile_fail_repro_ext_shim_first` 注册：这是全库唯一直接
  include `detail/ext_shim.hpp` 的 detail 测试；公开包含顺序回归由
  `memory_allocator_odr_forward/reverse_test` 覆盖。
- 默认退出 CTest（迁移到 infra 单列组）：`integration/composite/*`（7）、
  `composite/cross/*`（7）、`unit/numeric`（1）、`unit/smoke`（1）、
  `gcc_tests`、`negative_tests`、9 个脚本门禁。
- `src/tools/check_test_includes.py` 删除 composite/cross 整目录 detail 例外，
  现在 0 违规；同时禁止测试源码位于 `detail/` 目录。

### 8.4 矩阵与文档计数

- MSVC `tools/msvc/run_matrix.sh`：`CANONICAL_TESTS=84`，选择器改为只跑
  18 公开模块目录 + 伞头映射目录，排除 composite/numeric/smoke/cross/gcc/
  diff/negative。
- 跨系统 `tools/cross_matrix/run_group.py`：`discover_tests` 同步只发现
  公开模块测试（84 个运行时用例）。
- README、`tools/msvc/README.md`、`docs/evidence/msvc_historical_snapshots/history.md`（历史注记）同步。

### 8.5 计数基线（P41/P42 合入后复核）

P41（allocate_shared 构造/析构回归）与 P42（未初始化告警）均已合入 main：
公开模块测试 **91**（unit 84 + integration 7）、infra 单列 **27**、
infra ON 合计 **118**；MSVC/跨系统矩阵运行时用例 **84**（= 91 − 7 个 C++14
差分）。P45（Windows SAL 形参改名）不增删测试，不影响计数。
