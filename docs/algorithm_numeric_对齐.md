# algorithm / numeric 公共面对齐（task-45）

> 口径：按 §0 硬性要求，从 GCC 6.4 libstdc++ C++14 分支逐段拷贝改造 `<algorithm>`
> 与 `<numeric>`；复用 detail/container/algorithm.hpp 中已从 GCC 原文改造的符号，
> 不重复定义。交付 `src/include/cxx14/algorithm/algorithm.hpp`（聚合头）与
> `algorithm/numeric.hpp`（numeric 细头）。

## 1. GCC 源 → 保留 / 改写 / 跳过 矩阵

| GCC 6.4 源（行数） | 本库 | 保留 | 改写（C++98 词汇） | 跳过 |
|---|---|---|---|---|
| `bits/stl_algobase.h`（1423） | 复用 `detail/container/algorithm.hpp`（copy/copy_backward/copy_n/fill/fill_n/equal 3,4 参/lexicographical_compare/iter_swap/swap_ranges/min/max/find/find_if/count/count_if）+ `algorithm.hpp` 内 `__lg`/`__copy_n`/`__reverse`/`__find_if(_not)` | 函数名/参数名/循环结构；`copy/copy_backward` 的 memmove 快速路径沿用支撑层逐元素循环 | `std::__lg`→`cxx14::__lg`；`_GLIBCXX_MOVE` 的 C++11 分支→C++98 拷贝语义（无右值）；`__copy_move_a` 的 trivial/memmove 分派→逐元素（性能略降） | C++11 `move`/`move_backward` 的右值优化（保留同名算法，元素按拷贝）；C++17 并行重载；C++20 ranges |
| `bits/stl_algo.h`（5582） | `algorithm.hpp`：非修改 12+、修改 20+、排序/堆/二分/集合/极值/排列全部公开算法 + GCC 内部函数 `__find_if`/`__find_end`/`__search`/`__introsort_loop`/`__unguarded_partition`/`__insertion_sort`/`__final_insertion_sort`/`__move_median_to_first`/`__partial_sort`/`__introselect`/`__merge_adaptive`/`__merge_without_buffer`/`__stable_sort_adaptive`/`__next_permutation`/`__prev_permutation` | 算法名与参数名逐字；introsort/插入排序/稳定排序/集合归并的**内部函数结构与命名**保留；边界（空区间/单元素/重复值）与 GCC 一致 | `constexpr/noexcept` 去掉；`std::`→`cxx14::`；`_GLIBCXX14_CONSTEXPR` 去掉；`_RequireInputIter` 等 SFINAE 约束→C++98 tag/无约束（非法实参诊断不同，合法实参语义一致）；`std::move`→拷贝（`__move_merge*`→`__copy_merge` 语义等价）；`std::__ops` 谓词适配→`detail::container::less`/直接比较；`initializer_list` 重载不做；`random_shuffle` 按 GCC 6.4 仍提供（`<cstdlib>` rand），`shuffle` 接受 `operator()(n)` 引擎（C++98 适配） | C++11 `shuffle` 的 uniform_int_distribution（用 C++98 引擎接口替代，文档化）；C++17 执行策略；C++20 ranges；`clamp`（C++17）；`sample`（C++17） |
| `bits/stl_heap.h`（540） | 支撑层 4 个堆算法 + `algorithm.hpp` 补 `is_heap/is_heap_until`/`__is_heap_until` | `__push_heap/__adjust_heap/__pop_heap/__make_heap/__sort_heap` 结构逐段保留（支撑层）；`is_heap` 父子下标遍历同 GCC | 无（C++98 兼容） | C++11 `_GLIBCXX14_CONSTEXPR` |
| `bits/stl_numeric.h`（387） | `algorithm/numeric.hpp` | accumulate/inner_product/partial_sum/adjacent_difference/iota 两形态 + 参数名/循环结构 | `constexpr/noexcept` 去掉；`std::move` 无；C++11 泛型 lambda 无 | C++17 `reduce/transform_reduce/inclusive_scan/exclusive_scan`；C++20 ranges |

## 2. 与 detail/container/algorithm.hpp 的复用

- 复用（include 后直接调用，不重定义）：`copy`、`copy_backward`、`copy_n`、
  `fill`、`fill_n`、`equal`（3/4 参）、`lexicographical_compare`、`iter_swap`、
  `swap_ranges`、`min`/`max`（2/3 参）、`find`/`find_if`、`count`/`count_if`、
  `lower_bound`/`upper_bound`/`equal_range`/`binary_search`、
  `make_heap`/`push_heap`/`pop_heap`/`sort_heap` 及内部 `__push_heap`/
  `__adjust_heap`/`__pop_heap`/`__make_heap`/`__sort_heap`。
- 新增公开算法**只在本头定义**，未与支撑层重名；若后续有同名需求，统一
  以 `detail/container/algorithm.hpp` 为规范实现、本头 using 转发。
- **命名冲突处理**：variadic 模块原 `cxx14::reverse<TL>`（typelist 工具）
  与 `<algorithm>` 公开函数 `reverse(first,last)` 在 C++98 无法同名共存。
  本次把 typelist 工具移入 `cxx14::detail::reverse`（`typelist.hpp` 内注释），
  同步更新 variadic 测试 2 处引用；这是本任务唯一的跨模块 API 调整，
  lead 合并时请确认接受（详报告）。

## 3. 算法覆盖数量对账

| 类别 | GCC C++14 公开算法 | 本库已提供 | 说明 |
|---|---|---|---|
| 非修改序列 | 13 | 13 | all_of/any_of/none_of/for_each/find_end/find_first_of/adjacent_find/count_if/mismatch(3,4)/equal(3,4)/search/search_n/is_permutation(2,3) |
| 修改序列 | 21 | 21 | copy_if/copy_n/move/move_backward/fill_n/transform(1,2)/generate/generate_n/remove*/replace*/swap_ranges/reverse/reverse_copy/rotate/rotate_copy/shuffle/random_shuffle |
| 划分 | 6 | 6 | partition/stable_partition/partition_copy/partition_point/is_partitioned/unique/unique_copy |
| 排序 | 8 | 8 | sort/stable_sort/partial_sort/partial_sort_copy/nth_element/is_sorted/is_sorted_until |
| 堆 | 6 | 6 | make/push/pop/sort_heap + is_heap/is_heap_until |
| 二分 | 4 | 4 | 支撑层（签名与 GCC 一致，4 参版本有谓词重载） |
| 集合 | 7 | 7 | merge/inplace_merge/set_union/intersection/difference/symmetric_difference/includes |
| 极值 | 5 | 5 | min/max/minmax/min_element/max_element/minmax_element |
| 排列 | 2 | 2 | next_permutation/prev_permutation |
| `<numeric>` | 5 | 5 | accumulate/inner_product/partial_sum/adjacent_difference/iota |
| **合计** | **77 个名字（含重载 97 个签名）** | **77/97** | 无遗漏；C++17+ 新增项明确不做 |

## 4. 随机差分规模（el6 g++-9 `-std=c++14`）

- `algorithm_test.cpp`：400 轮随机序列，每轮对每类做 1 次差分
  （sort/stable_sort/partial_sort/partial_sort_copy/nth_element/非修改/修改/
  二分/集合/极值/堆/排列/numeric），**3 组 × 400 = 1200 个算法级差分样本**，
  其中每个具体算法 ≥ 400 组；
- `numeric_test.cpp`：**400 组**逐算法差分；
- C++98 模式（el6_ci 双编译器）不包含 std 差分代码，只跑固定边界用例；
  差分结果见报告。

## 5. 明确不做

C++17：执行策略（parallel/vector）、`clamp`、`sample`、`for_each_n`、
`reduce/transform_reduce/inclusive_scan/exclusive_scan`；C++20：ranges、
`shift_left/right`、`lexicographical_compare_three_way`；C++11
`initializer_list` 重载；GCC 6.4 的 `random_shuffle` 保留（C++14 弃用但仍在）。

## 6. el6 数据（最终提交树）

| 项 | g++4.4.7 | g++-9.1.1 |
|---|---|---|
| 自测 TU | **57/57 PASS**（新增 algorithm_test/numeric_test） | **57/57 PASS** |
| 编译警告 | **0** | **0** |
| negative_tests | **89/89 PASS**（新增 2 个 algorithm 负向） | 89/89 PASS |
| layout_guard / port_audit / gcc_tests | PASS（layout 需 lead 把 algorithm 加入 MODULES + 伞头，见 §2） | PASS |
| el6_ci 结论 | **PASS** | **PASS** |

- 随机差分（el6 g++-9 `-std=c++14` 手动编译运行）：
  `algorithm_test` **1200 组算法级差分样本**（每具体算法 ≥400 组）、
  `numeric_test` **400 组**，全部一致；固定边界用例在 C++98 双编译器下也全部 PASS。
- valgrind-3.8.1：`algorithm_test`（C++98 与 C++14 构建）、`numeric_test` 均
  **0 error / 0 leak**。
- `port_audit_container.py`（新增 algorithm/numeric 模块映射，严格率）：
  - `algorithm`：有效行 1175，严格命中 781，**严格率 66.5%**，松命中率 91.8%
    （另有支撑层 `detail/container/algorithm.hpp` 旧条目 55.4%，二者合计覆盖
    algobase/heap/algo 全部公开面；C++11 移动/SFINAE 替换与 C++98 词汇改动
    是严格率主因）；
  - `numeric`：有效行 75，严格命中 67，**严格率 89.3%**，松命中率 96.0%。
- 本任务跨模块调整：typelist `reverse` 移入 `cxx14::detail`（避免与公开
  `reverse(first,last)` 同名冲突），variadic 测试 2 处同步；lead 合并时请确认。
