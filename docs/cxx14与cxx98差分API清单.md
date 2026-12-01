# C++14 与 C++98 差分 API 清单（五域）

> **范围**：STL + 智能指针 + 并发套件 + 时间 + 类型萃取。
> **收录规则**：只列三类接口 ——
> ① C++98 **没有**的接口（C++11/14 新增）；
> ② 到 C++14 **发生改变**的接口（签名/语义变化）；
> ③ 在 C++14 **及其之后被废弃/移除**的接口（C++98 有但不该再移植）。
>
> 每项给出编号，供 [`cxx14差分API模拟分析.md`](cxx14差分API模拟分析.md) 逐项判定。
> 编号前缀：`TR`=类型萃取、`CT`=容器、`IT`=迭代器、`AL`=算法、`MP`=内存/智能指针、
> `CC`=并发、`TM`=时间、`DP`=C++98 已有但已废弃。

---

## 1. 类型萃取 `<type_traits>`（整头 C++11 新增）

C++98 的 `<type_traits>` **不存在**（C++98 只有 `<limits>` 的 `numeric_limits`）。
因此本域**全部为 C++11/14 新增**（C++98 无任何 type traits 设施）。

### 1.1 主类型类别

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-01 | `is_void` | 新增 C++11 | 无 |
| TR-02 | `is_integral` | 新增 C++11 | 无 |
| TR-03 | `is_floating_point` | 新增 C++11 | 无 |
| TR-04 | `is_array` | 新增 C++11 | 无 |
| TR-05 | `is_pointer` | 新增 C++11 | 无 |
| TR-06 | `is_lvalue_reference` / `is_rvalue_reference` | 新增 C++11 | 无 |
| TR-07 | `is_member_object_pointer` / `is_member_function_pointer` | 新增 C++11 | 无 |
| TR-08 | `is_enum` | 新增 C++11 | 无 |
| TR-09 | `is_union` | 新增 C++11 | 无 |
| TR-10 | `is_class` | 新增 C++11 | 无 |
| TR-11 | `is_function` | 新增 C++11 | 无 |
| TR-12 | `is_null_pointer` | **新增 C++14** | 无 |

### 1.2 复合类别

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-13 | `is_reference` / `is_arithmetic` / `is_fundamental` | 新增 C++11 | 无 |
| TR-14 | `is_object` / `is_scalar` / `is_compound` / `is_member_pointer` | 新增 C++11 | 无 |

### 1.3 类型属性

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-15 | `is_const` / `is_volatile` | 新增 C++11 | 无 |
| TR-16 | `is_trivial` / `is_trivially_copyable` / `is_standard_layout` | 新增 C++11 | 无 |
| TR-17 | `is_pod` | 新增 C++11（**C++20 废弃**） | 无 |
| TR-18 | `is_literal_type` | 新增 C++11（**C++17 废弃**） | 无 |
| TR-19 | `is_empty` / `is_polymorphic` / `is_abstract` | 新增 C++11 | 无 |
| TR-20 | `is_final` | **新增 C++14** | 无 |
| TR-21 | `is_signed` / `is_unsigned` | 新增 C++11 | 无 |
| TR-22 | `is_constructible` / `is_trivially_constructible` / `is_nothrow_constructible` | 新增 C++11 | 无 |
| TR-23 | `is_default_constructible` / `is_copy_constructible` / `is_move_constructible`（及 trivial/nothrow 变体） | 新增 C++11 | 无 |
| TR-24 | `is_assignable` / `is_trivially_assignable` / `is_nothrow_assignable` | 新增 C++11 | 无 |
| TR-25 | `is_copy_assignable` / `is_move_assignable`（及 trivial/nothrow 变体） | 新增 C++11 | 无 |
| TR-26 | `is_destructible` / `is_trivially_destructible` / `is_nothrow_destructible` | 新增 C++11 | 无 |
| TR-27 | `has_virtual_destructor` | 新增 C++11 | 无 |

### 1.4 属性查询与关系

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-28 | `alignment_of` / `rank` / `extent` | 新增 C++11 | 无 |
| TR-29 | `is_same` / `is_base_of` / `is_convertible` | 新增 C++11 | 无 |

### 1.5 类型变换

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-30 | `remove_cv` / `remove_const` / `remove_volatile` / `add_cv` / `add_const` / `add_volatile` | 新增 C++11 | 无 |
| TR-31 | `remove_reference` / `add_lvalue_reference` / `add_rvalue_reference` | 新增 C++11 | 无 |
| TR-32 | `remove_pointer` / `add_pointer` | 新增 C++11 | 无 |
| TR-33 | `make_signed` / `make_unsigned` | 新增 C++11 | 无 |
| TR-34 | `remove_extent` / `remove_all_extents` | 新增 C++11 | 无 |
| TR-35 | `aligned_storage` / `aligned_union` | 新增 C++11 | 无 |
| TR-36 | `decay` | 新增 C++11 | 无 |
| TR-37 | `enable_if` / `conditional` | 新增 C++11 | 无 |
| TR-38 | `common_type` | 新增 C++11 | 无 |
| TR-39 | `underlying_type` | 新增 C++11 | 无 |
| TR-40 | `result_of` | 新增 C++11（**C++17 废弃**） | 无 |

### 1.6 基础工具

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| TR-41 | `integral_constant` / `true_type` / `false_type` | 新增 C++11 | 无 |
| TR-42 | `bool_constant` | 新增 C++17（超范围，仅记录） | 无 |
| TR-43 | `*_t` 别名模板（`decay_t`/`enable_if_t`/…） | **新增 C++14** | 无 |
| TR-44 | `*_v` 变量模板 | 新增 C++17（超范围，仅记录） | 无 |

---

## 2. STL 容器

### 2.1 新增容器（C++11）

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| CT-01 | `std::array` | 新增 C++11 | 无 |
| CT-02 | `std::forward_list` | 新增 C++11 | 无 |
| CT-03 | `std::unordered_map` / `unordered_set` / `unordered_multimap` / `unordered_multiset` | 新增 C++11 | 无 |

### 2.2 所有容器（含 `vector/deque/list/map/set/multimap/multiset/stack/queue/priority_queue`）的变更

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| CT-04 | `emplace` / `emplace_back` / `emplace_front` / `emplace_hint` | 新增 C++11 | 无（只能 `push_back(const T&)`） |
| CT-05 | `push_back(T&&)` / `push_front(T&&)` / `insert(T&&)`（右值重载） | 新增 C++11 | 无 |
| CT-06 | 接受 `initializer_list` 的构造 / `assign` / `insert` | 新增 C++11 | 无 |
| CT-07 | allocator-aware 构造（`uses_allocator` 语义） | 新增 C++11 | 无 |
| CT-08 | 移动构造 / 移动赋值 | 新增 C++11 | 无（只有拷贝） |
| CT-09 | `cbegin` / `cend` | 新增 C++11 | 无 |
| CT-10 | `crbegin` / `crend` | **新增 C++14** | 无 |
| CT-11 | `data()`（`vector`/`array`/`basic_string`） | 新增 C++11 | 无 |
| CT-12 | `shrink_to_fit()` | 新增 C++11 | 无 |
| CT-13 | `map::at()` / `unordered_map::at()` | 新增 C++11 | 无（只有 `operator[]`） |
| CT-14 | `array::fill()` / `array::front()` / `array::back()` / `array::data()` | 新增 C++11 | 无 |
| CT-15 | 透明比较器查找（`map/set/multimap/multiset` 的 `find/count/lower_bound/upper_bound/equal_range` 模板版） | **新增 C++14** | 无 |
| CT-16 | `bitset::to_ullong()` | 新增 C++11 | 无（C++98 只有 `to_ulong`/`to_string`） |
| CT-17 | 容器 `constexpr` 成员 | 新增 C++14/17（本库不承诺） | 无 |

---

## 3. 迭代器 `<iterator>`

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| IT-01 | `std::begin` / `std::end` | 新增 C++11 | 无 |
| IT-02 | `std::next` / `std::prev` | 新增 C++11 | 无 |
| IT-03 | `move_iterator` / `make_move_iterator` | 新增 C++11 | 无 |
| IT-04 | `std::cbegin` / `cend` / `rbegin` / `rend` / `crbegin` / `crend` | **新增 C++14** | 无 |
| IT-05 | `make_reverse_iterator` | **新增 C++14** | 无 |
| IT-06 | `std::size` / `empty` / `data` | 新增 C++17（超范围，仅记录） | 无 |
| IT-07 | 插入迭代器右值 `operator=(T&&)` | 新增 C++11 | 无 |
| IT-08 | `std::iterator` 基类 | C++98 有（**C++17 废弃**） | 有 |

---

## 4. 算法 `<algorithm>` / `<numeric>`

### 4.1 新增 C++11

| 编号 | 接口 | C++98 |
|---|---|---|
| AL-01 | `all_of` / `any_of` / `none_of` | 无 |
| AL-02 | `copy_if` / `copy_n` | 无 |
| AL-03 | `move` / `move_backward`（算法） | 无 |
| AL-04 | `is_sorted` / `is_sorted_until` | 无 |
| AL-05 | `is_heap` / `is_heap_until` | 无 |
| AL-06 | `is_partitioned` / `partition_copy` / `partition_point` | 无 |
| AL-07 | `is_permutation`（3 迭代器版） | 无 |
| AL-08 | `minmax` / `minmax_element` | 无 |
| AL-09 | `shuffle` | 无 |
| AL-10 | `numeric::iota` | 无 |

### 4.2 新增 C++14

| 编号 | 接口 | C++98 |
|---|---|---|
| AL-11 | `equal(first1,last1,first2,last2)` 四迭代器重载 | 无（只有 3 迭代器版） |
| AL-12 | `mismatch(first1,last1,first2,last2)` 四迭代器重载 | 无 |
| AL-13 | `is_permutation(first1,last1,first2,last2)` 四迭代器重载 | 无 |

### 4.3 变更 / 废弃

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| AL-14 | 全部算法加 `constexpr` | 新增 C++14/17 | 无 |
| AL-15 | `std::random_shuffle` | C++98 有（**C++14 废弃 / C++17 移除**） | 有 |

---

## 5. 智能指针与 `<memory>`

### 5.1 新增（C++11）

| 编号 | 接口 | C++98 |
|---|---|---|
| MP-01 | `unique_ptr<T>` / `unique_ptr<T[]>` / `default_delete<T>` / `default_delete<T[]>` | 无 |
| MP-02 | `shared_ptr<T>` / `weak_ptr<T>` / `bad_weak_ptr` | 无 |
| MP-03 | `enable_shared_from_this<T>` | 无 |
| MP-04 | `make_shared` / `allocate_shared` | 无 |
| MP-05 | `owner_less<T>` / `owner_less<void>` | 无 |
| MP-06 | `get_deleter` / `shared_ptr` 别名构造 / 比较运算符（`owner_before`、`operator<` 等） | 无 |
| MP-07 | shared_ptr 原子自由函数：`atomic_load/store/exchange/compare_exchange_weak/strong`（含 `_explicit` 变体） | 无 |
| MP-08 | `addressof` | 无 |
| MP-09 | `align` | 无 |
| MP-10 | `allocator_traits` | 无 |
| MP-11 | `allocator_arg_t` / `allocator_arg` / `uses_allocator` | 无 |
| MP-12 | `pointer_traits` | 无 |
| MP-13 | `destroy` / `destroy_n` | 无 |
| MP-14 | `allocated_ptr`（实现细节） | 无 |

### 5.2 新增 C++14

| 编号 | 接口 | C++98 |
|---|---|---|
| MP-15 | `make_unique<T>` / `make_unique<T[]>` | 无 |

### 5.3 变更 / 废弃

| 编号 | 接口 | 类别 | C++98 |
|---|---|---|---|
| MP-16 | `allocator<T>` 的 `construct` / `destroy` / `address` / `pointer` / `rebind` | C++11 变更；`construct/destroy/address/pointer` **C++17 废弃 / C++20 移除** | 有（C++98 形态） |
| MP-17 | `allocator<void>` | C++98 有（**C++17 废弃 / C++20 移除**） | 有 |
| MP-18 | `std::auto_ptr` | C++98 有（**C++11 废弃 / C++17 移除**） | 有 |
| MP-19 | `get_temporary_buffer` / `return_temporary_buffer` | C++98 有（**C++17 废弃**） | 有 |
| MP-20 | `raw_storage_iterator` | C++98 有（**C++17 废弃**） | 有 |
| MP-21 | `shared_ptr::unique()` | C++98 无（C++11 新增，**C++17 废弃**） | 无 |
| MP-22 | shared_ptr 原子函数的 `volatile` 重载 | C++11 新增（**C++20 废弃**） | 无 |

---

## 6. 并发套件

C++98 标准库**没有任何并发设施**，因此本节除「废弃」外全部为新增。

### 6.1 `<thread>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| CC-01 | `thread` / `thread::id` / `thread::native_handle_type` |
| CC-02 | `this_thread::get_id` / `yield` / `sleep_for` / `sleep_until` |
| CC-03 | `thread::join` / `detach` / `joinable` / `hardware_concurrency` / `swap` |
| CC-04 | `thread::id` 的比较与 `hash` |

### 6.2 `<mutex>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| CC-05 | `mutex` / `recursive_mutex` / `timed_mutex` / `recursive_timed_mutex` |
| CC-06 | `lock_guard` / `unique_lock`（含 `owns_lock`/`try_lock`/`unlock`/`swap`/`release`） |
| CC-07 | `once_flag` / `call_once` |
| CC-08 | `lock` / `try_lock` |
| CC-09 | `defer_lock_t` / `try_to_lock_t` / `adopt_lock_t` 与 `defer_lock`/`try_to_lock`/`adopt_lock` |

### 6.3 `<condition_variable>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| CC-10 | `condition_variable`（`wait`/`wait_for`/`wait_until`/`notify_one`/`notify_all`） |
| CC-11 | `condition_variable_any` |
| CC-12 | `notify_all_at_thread_exit` |
| CC-13 | `cv_status`（`no_timeout`/`timeout`） |

### 6.4 `<future>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| CC-14 | `future<T>` / `shared_future<T>`（`get`/`valid`/`wait`/`wait_for`/`wait_until`/`share`） |
| CC-15 | `promise<T>`（`set_value`/`set_exception`/`set_value_at_thread_exit`/`set_exception_at_thread_exit`/`get_future`） |
| CC-16 | `packaged_task<R(Args...)>`（`operator()`/`get_future`/`make_ready_at_thread_exit`/`reset`） |
| CC-17 | `async` / `launch`（`async`/`deferred`/`any`） |
| CC-18 | `future_status`（`ready`/`timeout`/`deferred`） |
| CC-19 | `future_error` / `future_errc` |

### 6.5 `<atomic>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| CC-20 | `atomic<T>` 主模板 + `atomic<bool>` / 整型特化 / `atomic<T*>` 特化 |
| CC-21 | `atomic_flag` / `ATOMIC_FLAG_INIT` / `test_and_set` / `clear` |
| CC-22 | `atomic_*` 类型别名（`atomic_bool` … `atomic_uintptr_t` 等 37 个） |
| CC-23 | `memory_order` / `memory_order_relaxed/consume/acquire/release/acq_rel/seq_cst` |
| CC-24 | `atomic_is_lock_free` / `atomic_init` |
| CC-25 | `atomic_store/load/exchange/compare_exchange_weak/strong`（含 `_explicit`） |
| CC-26 | `atomic_fetch_add/sub/and/or/xor`（含 `_explicit`） |
| CC-27 | `atomic_thread_fence` / `atomic_signal_fence` |
| CC-28 | `ATOMIC_VAR_INIT` / `ATOMIC_*_LOCK_FREE` 宏 |
| CC-29 | `kill_dependency` |

### 6.6 `<shared_mutex>`（**新增 C++14**）

| 编号 | 接口 |
|---|---|
| CC-30 | `shared_mutex` |
| CC-31 | `shared_timed_mutex` |
| CC-32 | `shared_lock` |

### 6.7 废弃 / 移除

| 编号 | 接口 | 类别 |
|---|---|---|
| CC-33 | `memory_order_consume` | C++11 新增（**C++20 废弃**） |
| CC-34 | `atomic` 的 volatile 成员函数 / volatile 参数自由函数 | C++11 新增（**C++20 废弃**） |
| CC-35 | `atomic_init` | C++11 新增（**C++20 废弃**） |
| CC-36 | `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | C++11 新增（**C++20 废弃**） |

---

## 7. 时间 `<chrono>` / `<ratio>`

C++98 只有 `<ctime>`（`time_t`/`tm`/`clock`），本节全部为新增。

### 7.1 `<ratio>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| TM-01 | `ratio<N,D>` |
| TM-02 | `ratio_add` / `ratio_subtract` / `ratio_multiply` / `ratio_divide` |
| TM-03 | `ratio_equal` / `ratio_not_equal` / `ratio_less` / `ratio_less_equal` / `ratio_greater` / `ratio_greater_equal` |
| TM-04 | SI 词头别名（`atto`…`exa`、`yocto`…`yotta`）与 `milli`/`micro`/`nano`/… |

### 7.2 `<chrono>`（新增 C++11）

| 编号 | 接口 |
|---|---|
| TM-05 | `duration<Rep,Period>` / `duration_values` / `treat_as_floating_point` / `duration_cast` |
| TM-06 | `time_point<Clock,Duration>` / `time_point_cast` |
| TM-07 | `system_clock` / `steady_clock` / `high_resolution_clock` |
| TM-08 | `nanoseconds`/`microseconds`/`milliseconds`/`seconds`/`minutes`/`hours` 等 duration 别名 |
| TM-09 | `common_type` 对 duration/time_point 的特化 |

### 7.3 新增 C++14 / 废弃

| 编号 | 接口 | 类别 |
|---|---|---|
| TM-10 | `chrono_literals`（`""h`/`""min`/`""s`/`""ms`/`""us`/`""ns`，`std::literals::chrono_literals`） | **新增 C++14** |
| TM-11 | `duration`/`time_point` 的 `constexpr` 增强 | 新增 C++14（本库不承诺编译期求值） |

---

## 8. C++98 已有但在 C++14 及之后被废弃 / 移除的接口（总表）

> **处置硬规则（D 类：明确不模拟）**：本节列出的接口**一律不模拟、不转发、不提供**（不进入 `cxx14` 承诺面）。
> 原因与边界见 [`cxx14差分API模拟分析.md`](cxx14差分API模拟分析.md) §0.1：
> 废弃接口的未来是"消失"，为它们写实现只会增加维护面与误导面；若本库直接复用
> C++98 标准库类型而"天然携带"某些后来被废弃的成员，本库不新增、不承诺。

| 编号 | 接口 | 所属 | 废弃 | 移除 |
|---|---|---|---|---|
| DP-01 | `std::auto_ptr` | `<memory>` | C++11 | C++17 |
| DP-02 | `get_temporary_buffer` / `return_temporary_buffer` | `<memory>` | C++17 | — |
| DP-03 | `raw_storage_iterator` | `<memory>` | C++17 | — |
| DP-04 | `std::iterator` 基类 | `<iterator>` | C++17 | — |
| DP-05 | `bind1st` / `bind2nd` | `<functional>` | C++11 | C++17 |
| DP-06 | `ptr_fun` | `<functional>` | C++11 | C++17 |
| DP-07 | `mem_fun` / `mem_fun_ref` | `<functional>` | C++11 | C++17 |
| DP-08 | `not1` / `not2` | `<functional>` | C++11 | C++17 |
| DP-09 | `unary_function` / `binary_function` | `<functional>` | C++11 | C++17 |
| DP-10 | `std::random_shuffle` | `<algorithm>` | C++14 | C++17 |
| DP-11 | `uncaught_exception()` | `<exception>` | C++17 | C++20 |
| DP-12 | `unexpected` / `unexpected_handler` / `set_unexpected` | `<exception>` | C++11 | C++17 |
| DP-13 | `allocator<T>::address` / `construct` / `destroy` / `pointer` | `<memory>` | C++17 | C++20 |
| DP-14 | `allocator<void>` | `<memory>` | C++17 | C++20 |
| DP-15 | `shared_ptr::unique()` | `<memory>` | C++17 | C++20 |
| DP-16 | `is_literal_type` | `<type_traits>` | C++17 | — |
| DP-17 | `is_pod` | `<type_traits>` | C++20 | — |
| DP-18 | `rel_ops` | `<utility>` | C++20 | — |
| DP-19 | `memory_order_consume` | `<atomic>` | C++20 | — |
| DP-20 | `atomic` volatile 操作 / `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | `<atomic>` | C++20 | — |

---

## 9. 统计

| 域 | 新增 C++11 | 新增 C++14 | 变更 | 废弃/移除 | 合计 |
|---|---:|---:|---:|---:|---:|
| 类型萃取 | 41 组 | 4 项（`is_null_pointer`/`is_final`/`_t`/…） | — | 2 | 47 |
| 容器 | 3 个容器 + 13 项变更 | 3 项 | — | — | 19 |
| 迭代器 | 4 组 | 2 组 | 1 | 1 | 8 |
| 算法 | 10 组 | 3 组 | 1 | 1 | 15 |
| 内存/智能指针 | 14 组 | 1 组 | 2 | 6 | 23 |
| 并发 | 36 项 | 3 项 | — | 4 | 43 |
| 时间 | 9 组 | 2 项 | — | — | 11 |
| C++98 废弃 | — | — | — | 20 | 20 |
| **合计** | | | | | **≈186 项（按组）** |

> 注：`TR` 的 41 组是「按 trait 族分组」的近似计数，实际单 trait 名约 90 个。
