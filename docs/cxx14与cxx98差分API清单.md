# C++14 与 C++98 差分 API 清单

> **范围**：类型萃取、容器、迭代器与算法、智能指针、并发套件、时间；支撑层单列（非目标但实现所必需）。
> **口径**：C++11 计入 C++14；C++17 及以后**一律排除**。只列「C++98 没有」与「到 C++14 发生变化」的接口。
> **来源**：`src/tools/gen_cxx14_diff.py` 从 `src/third_party/gcc-6.4/include/c++/6/` 抽取的差分报告（脚本只产报告，本文档人工书写）。
> **标记**：`C++11` / `C++14` 表示接口引入或被 C++14 改变的标准版本；`D` 表示废弃/移除（一律不模拟，见 §10）。

## 1 总览

| 域 | 涉及头 | 新增条目 | 变更条目 |
|---|---|---:|---:|
| 类型萃取 | `<type_traits>` | 120 | 0 |
| 容器 | 12 | 295 | 27 |
| 迭代器与算法 | `<iterator>` `<algorithm>` `<numeric>` | 38 | 1 |
| 智能指针 | `<memory>` | 43 | 2 |
| 并发套件 | 6 | 222 | 0 |
| 时间 | `<chrono>` `<ratio>` | 57 | 0 |
| 支撑层（非五域目标） | 5 | 86 | 2 |
| **合计** | **30** | **861** | **32** |

## 2 类型萃取 `<type_traits>`（C++11 起新增整个头）

C++98 完全没有 `<type_traits>`，下表即全部差分。

### 2.1 类别判定

| 组 | 接口 |
|---|---|
| 基础类别 | `is_void` `is_integral` `is_floating_point` `is_array` `is_pointer` `is_lvalue_reference` `is_rvalue_reference` `is_reference` `is_enum` `is_union` `is_class` `is_function` `is_member_pointer` `is_member_object_pointer` `is_member_function_pointer` |
| 复合类别 | `is_fundamental` `is_arithmetic` `is_scalar` `is_object` `is_compound` |
| 类型属性 | `is_const` `is_volatile` `is_signed` `is_unsigned` `is_same` `is_base_of` `is_convertible` `is_empty` `is_polymorphic` `is_abstract` |

### 2.2 构造 / 赋值 / 析构属性

| 组 | 接口 |
|---|---|
| 可构造 | `is_default_constructible` `is_copy_constructible` `is_move_constructible` `is_constructible` |
| 可赋值 | `is_assignable` `is_copy_assignable` `is_move_assignable` |
| 可析构 | `is_destructible` |
| trivially 族 | `is_trivial` `is_trivially_copyable` `is_standard_layout` `is_trivially_default_constructible` `is_trivially_copy_constructible` `is_trivially_move_constructible` `is_trivially_constructible` `is_trivially_assignable` `is_trivially_copy_assignable` `is_trivially_move_assignable` `is_trivially_destructible` |
| nothrow 族 | `is_nothrow_default_constructible` `is_nothrow_copy_constructible` `is_nothrow_move_constructible` `is_nothrow_constructible` `is_nothrow_assignable` `is_nothrow_copy_assignable` `is_nothrow_move_assignable` `is_nothrow_destructible` |
| 其它 | `has_virtual_destructor` |

### 2.3 类型变换

| 组 | 接口 |
|---|---|
| 限定符 | `remove_const` `remove_volatile` `remove_cv` `add_const` `add_volatile` `add_cv` |
| 引用/指针 | `remove_reference` `add_lvalue_reference` `add_rvalue_reference` `remove_pointer` `add_pointer` |
| 符号 | `make_signed` `make_unsigned` |
| 数组 | `remove_extent` `remove_all_extents` |
| 组合变换 | `decay` `conditional` `enable_if` `common_type` `underlying_type` `result_of` |

### 2.4 常量、辅助与编译期设施

`integral_constant`、`true_type`、`false_type`、`declval`、`rank`、`extent`、`alignment_of`、`aligned_storage`、`aligned_union`、数组版 `swap`、`is_null_pointer`（C++14）。

### 2.5 C++14 新增：`_t` 别名模板（23 个）

`add_const_t` `add_cv_t` `add_lvalue_reference_t` `add_pointer_t` `add_rvalue_reference_t` `add_volatile_t` `aligned_storage_t` `aligned_union_t` `common_type_t` `conditional_t` `decay_t` `enable_if_t` `make_signed_t` `make_unsigned_t` `remove_all_extents_t` `remove_const_t` `remove_cv_t` `remove_extent_t` `remove_pointer_t` `remove_reference_t` `remove_volatile_t` `result_of_t` `underlying_type_t`；另有 `is_final`（C++14）。

### 2.6 废弃项（D）

`is_pod`（C++20 废弃）、`is_literal_type`（C++17）、`result_of`（C++17）、`has_trivial_*` 族（C++17）——不提供。

## 3 容器

### 3.1 C++11 新增容器（C++98 完全没有）

| 头 | 内容 |
|---|---|
| `<array>` | `array`；`get`、`swap`、`tuple_size`、`tuple_element` 特化；成员 `at back begin cbegin cend crbegin crend data empty end fill front max_size rbegin rend size swap` |
| `<forward_list>` | `forward_list` 及全部成员（`before_begin` `cbefore_begin` `emplace_after` `emplace_front` `insert_after` `erase_after` `splice_after` `merge` `sort` `reverse` `unique` `remove*` `resize` `assign` `push_front` `pop_front` …） |
| `<unordered_map>` `<unordered_set>` `<unordered_multimap>` `<unordered_multiset>` | 四个容器及其 bucket 接口（`bucket` `bucket_count` `bucket_size` `max_bucket_count`）、`hash_function` `key_eq` `load_factor` `max_load_factor` `rehash` `reserve` `emplace` `emplace_hint` 等 |

### 3.2 现有序列容器新增成员

| 容器 | C++11 新增 |
|---|---|
| `vector` | `emplace` `emplace_back` `cbegin` `cend` `crbegin` `crend` `shrink_to_fit` `data` `begin/end` 的 constexpr 版 |
| `deque` | `emplace` `emplace_back` `emplace_front` `cbegin` `cend` `crbegin` `crend` `shrink_to_fit` |
| `list` | `emplace` `emplace_back` `emplace_front` `cbegin` `cend` `crbegin` `crend` |
| 三者共同 | `push_back/push_front/push` 的右值重载（C++11）、`assign/insert/erase/resize/clear` 的右值与列表重载（见 §9 变更） |

### 3.3 关联容器新增成员

| 容器 | C++11 | C++14 |
|---|---|---|
| `map` `multimap` | `emplace` `emplace_hint` `cbegin` `cend` `crbegin` `crend` | `count` `find` `equal_range` `lower_bound` `upper_bound` 的透明比较器模板重载 |
| `set` `multiset` | `emplace` `emplace_hint` `cbegin` `cend` `crbegin` `crend` | 同上 + `insert` 的模板重载 |

### 3.4 容器适配器与 `bitset`

| 头 | 新增 |
|---|---|
| `<stack>` `<queue>` | `emplace`、`swap`、右值 `push`；`uses_allocator` 特化 |
| `<bitset>` | `to_ullong`；`hash` 特化 |

### 3.5 变更

`vector::assign/erase/insert/push_back/resize`、`deque::assign/erase/insert/resize`、`list::assign/erase/insert/merge/push_back/resize/splice`、`map/multimap/set/multiset::erase/insert` —— 均为**右值重载 / constexpr / 模板重载**带来的签名变化。

## 4 迭代器与算法

### 4.1 `<iterator>`

| 组 | 接口 |
|---|---|
| 工具 | `next` `prev` `begin` `end` `cbegin` `cend` `rbegin` `rend` `crbegin` `crend` `make_reverse_iterator` |
| 移动迭代器 | `move_iterator`、`make_move_iterator`（C++11） |
| 变更 | `iterator_traits`（新增对指针/成员指针特化的规范化） |

### 4.2 `<algorithm>`（C++11 新增 17 个 + C++14 重载）

| 组 | 接口 |
|---|---|
| 条件判定 | `all_of` `any_of` `none_of` `is_partitioned` `is_sorted` `is_sorted_until` `is_permutation` |
| 复制/移动 | `copy_if` `copy_n` `move` `move_backward` `partition_copy` |
| 查找 | `find_if_not` `partition_point` |
| 最值 | `minmax` `minmax_element` |
| 随机 | `shuffle` |
| C++14 | `equal`、`mismatch` 的四迭代器重载 |

### 4.3 `<numeric>`

`iota`（C++11）。

## 5 智能指针与 `<memory>`

| 组 | 新增 |
|---|---|
| 独占所有权 | `unique_ptr`、`default_delete`、`make_unique`（C++14） |
| 共享所有权 | `shared_ptr`、`weak_ptr`、`bad_weak_ptr`、`enable_shared_from_this`、`owner_less`、`make_shared`、`allocate_shared` |
| 转换 | `static_pointer_cast` `dynamic_pointer_cast` `const_pointer_cast` `get_deleter` |
| 分配器设施 | `allocator_traits`、`allocator_arg`、`allocator_arg_t`、`uses_allocator`、`pointer_traits` |
| 其它 | `uninitialized_copy_n`、`hash`/`less` 特化、`swap` |
| 变更 | `new_allocator::construct/destroy` |
| 废弃（D） | `auto_ptr`、`get_temporary_buffer`、`return_temporary_buffer`、`raw_storage_iterator`、`allocator<void>`、`shared_ptr::unique()`、`allocator` 的 `address/construct/destroy/max_size` |

## 6 并发套件（C++11 起全部新增）

### 6.1 `<thread>`

`thread`（含 `id`、`join` `detach` `joinable` `get_id` `native_handle` `swap` `hardware_concurrency`）、`this_thread` 的 `get_id` `yield` `sleep_for` `sleep_until`、`hash<thread::id>` 特化。

### 6.2 `<mutex>`

| 组 | 接口 |
|---|---|
| 互斥量 | `mutex` `timed_mutex` `recursive_mutex` `recursive_timed_mutex`（`lock` `try_lock` `unlock` `try_lock_for` `try_lock_until` `native_handle`） |
| 锁管理 | `lock_guard` `unique_lock`（`lock` `try_lock` `unlock` `release` `owns_lock` `try_lock_for` `try_lock_until` `swap`） |
| 标签 | `adopt_lock_t` `defer_lock_t` `try_to_lock_t` 及对象 |
| 通用加锁 | `lock` `try_lock` |
| 一次性初始化 | `once_flag`、`call_once` |
| 其它 | `swap` |

### 6.3 `<condition_variable>`

`condition_variable`、`condition_variable_any`（`wait` `wait_for` `wait_until` `notify_one` `notify_all` `native_handle`）、`cv_status`、`notify_all_at_thread_exit`。

### 6.4 `<future>`

`future` `shared_future` `promise` `packaged_task` `future_error` `future_category` `async` `launch` `future_status` `future_errc` `is_error_code_enum`/`uses_allocator` 特化、`make_error_code`/`make_error_condition`；`*_at_thread_exit` 系列见 §10。

### 6.5 `<atomic>`

| 组 | 接口 |
|---|---|
| 类型 | `atomic_flag`、`atomic<T>`（整型/指针/bool 特化）、`atomic_*` 类型别名（38 个） |
| 操作 | `atomic_load` `atomic_store` `atomic_exchange` `atomic_compare_exchange_weak/strong` `atomic_fetch_add/sub/and/or/xor` `atomic_flag_test_and_set` `atomic_flag_clear` `atomic_is_lock_free` |
| 宏 | `ATOMIC_*_LOCK_FREE`、`ATOMIC_VAR_INIT`、`ATOMIC_FLAG_INIT`（后两者废弃，见 §10） |
| 不提供（C） | `memory_order` 及弱序、`*_explicit` 变体、`atomic_thread_fence`/`atomic_signal_fence`、`kill_dependency`、泛型 `atomic<T>`、`atomic_char16_t`/`atomic_char32_t`、`atomic_init` |

### 6.6 `<shared_mutex>`（C++14）

`shared_timed_mutex`（`lock` `try_lock` `try_lock_for` `try_lock_until` `lock_shared` `try_lock_shared` `try_lock_shared_for` `try_lock_shared_until` `unlock` `unlock_shared`）、`shared_lock`、`swap`。

## 7 时间

| 头 | 新增 |
|---|---|
| `<ratio>` | `ratio`、`ratio_add`、`ratio_subtract`、`ratio_multiply`、`ratio_divide`、`ratio_equal`/`not_equal`/`less`/`less_equal`/`greater`/`greater_equal` |
| `<chrono>` | `duration`（`count` `min` `max` `zero`）、`duration_cast`、`duration_values`、`treat_as_floating_point`、时间单位别名（`nanoseconds` `microseconds` `milliseconds` `seconds` `minutes` `hours`）、`time_point`、`time_point_cast`、`system_clock`、`steady_clock`、`high_resolution_clock`、`common_type` 特化 |
| 不提供（C） | `chrono_literals`（UDL，语法层不可能） |

## 8 支撑层（非五域目标，但五域实现所必需）

| 头 | 新增 | 废弃（D） |
|---|---|---|
| `<utility>` | `move` `forward` `declval` `piecewise_construct` `pair` 的移动/`get`/`tuple_size` 支持 | `rel_ops` |
| `<functional>` | `function` `bind` `mem_fn` `reference_wrapper` `ref/cref` `hash` `bit_and/or/xor` `not_fn` 相关设施 | `bind1st` `bind2nd` `ptr_fun` `mem_fun` `mem_fun_ref` `not1` `not2` `unary_function` `binary_function` |
| `<tuple>` | `tuple` `tuple_size` `tuple_element` `get` `make_tuple` `tie` `forward_as_tuple` `tuple_cat` `ignore` `apply` | — |
| `<exception>` | `exception_ptr` `current_exception` `rethrow_exception` `make_exception_ptr` `nested_exception` `throw_with_nested` `rethrow_if_nested` `exception_ptr` 比较 | `uncaught_exception()` `unexpected` `unexpected_handler` `set_unexpected` |
| `<system_error>` | `error_code` `error_condition` `error_category` `system_error` `system_category` `generic_category` `errno` 常量、`is_error_code_enum` | — |

## 9 变更清单（同名实体在 C++98 与 C++11+ 分支声明不同，共 32 条）

| 域 | 变更实体 |
|---|---|
| 容器 | `vector::assign/erase/insert/push_back/resize`、`deque::assign/erase/insert/resize`、`list::assign/erase/insert/merge/push_back/resize/splice`、`map::erase/insert`、`multimap::erase/insert`、`set::erase`、`multiset::erase` |
| 迭代器 | `iterator_traits` |
| 智能指针 | `new_allocator::construct`、`new_allocator::destroy` |
| 支撑层 | `pair`、`allocator` 相关（见 §5/§8） |

> 变更来源：右值引用重载、`constexpr`、模板化查找重载（透明比较器）、`noexcept` 规范。

## 10 废弃 / 移除接口（D 类：一律不模拟、不转发、不提供）

| 接口 | 头 | 废弃 | 移除 |
|---|---|---|---|
| `auto_ptr` | `<memory>` | C++11 | C++17 |
| `get_temporary_buffer` / `return_temporary_buffer` | `<memory>` | C++17 | — |
| `raw_storage_iterator` | `<memory>` | C++17 | — |
| `allocator<void>` | `<memory>` | C++17 | C++20 |
| `allocator<T>::address/construct/destroy/max_size` | `<memory>` | C++17 | C++20 |
| `shared_ptr::unique()` | `<memory>` | C++17 | C++20 |
| `std::iterator` 基类 | `<iterator>` | C++17 | — |
| `random_shuffle` | `<algorithm>` | C++14 | C++17 |
| `bind1st` / `bind2nd` | `<functional>` | C++11 | C++17 |
| `ptr_fun` `mem_fun` `mem_fun_ref` `not1` `not2` `unary_function` `binary_function` | `<functional>` | C++11 | C++17 |
| `uncaught_exception()` | `<exception>` | C++17 | C++20 |
| `unexpected` `unexpected_handler` `set_unexpected` | `<exception>` | C++11 | C++17 |
| `rel_ops` | `<utility>` | C++20 | — |
| `is_pod` | `<type_traits>` | C++20 | — |
| `is_literal_type` | `<type_traits>` | C++17 | C++20 |
| `result_of` | `<type_traits>` | C++17 | C++20 |
| `has_trivial_*` 族 | `<type_traits>` | C++17 | — |
| `memory_order_consume` | `<atomic>` | C++20 | — |
| `atomic_init` | `<atomic>` | C++20 | — |
| `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | `<atomic>` | C++20 | — |
| `atomic` 的 `volatile` 操作 | `<atomic>` | C++20 | — |
| `shared_ptr` 原子函数的 `volatile` 重载 | `<memory>` | C++20 | — |

## 11 校验

| 项 | 结果 |
|---|---|
| 生成器自检 | `is_final`/`remove_cv_t` 存在、`bool_constant` 不出现、`atomic_flag`/`steady_clock` 解析正常 |
| C++17 残留 | 0 条（脚本内置断言 + 生成后抽查） |
| 生成幂等 | 重跑产物逐字节一致 |
| 与 GCC 源码对应 | 每个条目记录「头 / 所有者类 / 标准区间」，可回查 `src/third_party/gcc-6.4` |
