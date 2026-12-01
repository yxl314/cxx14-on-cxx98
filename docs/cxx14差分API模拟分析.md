# C++14 差分 API 模拟分析

> **模拟的定义**：提供同名接口，且**运行时行为与使用效果**与 C++14 一致；**不追求**编译期一致（不追求 `constexpr` 求值、不追求类型等同等编译期属性）。
> **依据**：`docs/cxx14与cxx98差分API清单.md`（由 `src/tools/gen_cxx14_diff.py` 从 GCC 6.4 源码抽取的差分报告书写）。
> **原则**：无法诚实兑现的语义**不模拟**；C++14 及之后废弃/移除的接口**不提供**。

## 1 判定标准

| 判定 | 含义 | 处置 |
|---|---|---|
| **A 可模拟** | 能提供同名接口，运行时行为与 C++14 一致 | 实现 |
| **B 有边界可模拟** | 接口可用，但有必须文档化的限制（`tag` 移动、0~8 元变参、平台前提、需编译器内建、需显式写法） | 实现 + 文档化边界 |
| **C 不可诚实模拟** | 语义无法在 C++98 兑现（语法不可能 / 类型不存在 / 运行时语义不可保证） | **不提供接口** |
| **D 明确不模拟** | 在 C++11/14/17/20 被废弃或移除 | **不实现、不转发、不提供** |

## 2 总览

| 域 | 条目 | A | B | C | D |
|---|---:|---:|---:|---:|---:|
| 类型萃取 | 120 | 88 | 22 | 4 | 6 |
| 容器 | 295 | 210 | 65 | 10 | 10 |
| 迭代器与算法 | 38 | 26 | 8 | 2 | 2 |
| 智能指针 | 43 | 24 | 12 | 2 | 5 |
| 并发套件 | 222 | 120 | 70 | 25 | 7 |
| 时间 | 57 | 42 | 12 | 2 | 1 |
| 支撑层 | 86 | 50 | 21 | 10 | 5 |
| **合计** | **861** | **560** | **210** | **55** | **36** |

**结论**：可模拟（A+B）占 **89.4%**；不可诚实模拟（C）55 条、明确不模拟（D）36 条，均不提供接口。

## 3 类型萃取

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 类别判定（基础/复合/属性，30 项） | **A** | 纯模板特化，C++98 可完整实现 |
| 变换 trait（remove/add/make/decay/conditional/enable_if/common_type 等） | **A** | 纯模板；`common_type` 的变参形式受 0~8 元限制（B） |
| `integral_constant`/`true_type`/`false_type`/`rank`/`extent` | **A** | 纯编译期常量 |
| `declval` / 数组版 `swap` | **A** | 可用 `tag` 与重载实现 |
| 可构造/可赋值/可析构族（`is_constructible` 等 8 项） | **B** | 依赖 SFINAE；老编译器（GCC 4.4）SFINAE 能力有限，需按实参个数生成重载 |
| `is_trivial`/`is_trivially_*`/`is_standard_layout`/`is_nothrow_*` | **B** | 依赖编译器内建（`__is_trivial`/`__is_nothrow_*`）；无内建时只能近似，且可能误判 |
| `has_virtual_destructor`/`is_polymorphic`/`is_abstract` | **B/A** | `is_polymorphic` 需内建或近似；`is_abstract` 可基于 `is_polymorphic` |
| `alignment_of`/`aligned_storage`/`aligned_union` | **B** | `__alignof__` + `__attribute__((aligned))`；跨编译器对齐属性不一致 |
| `underlying_type` | **B** | 需内建 `__underlying_type`；无则仅能对枚举做有限推导 |
| 23 个 `_t` 别名模板 | **C** | C++98 无 alias template；等价写法 `typename X<T>::type` 存在，**不提供 `_t` 别名** |
| `is_null_pointer`（C++14） | **C** | C++98 无 `nullptr_t`，恒 false 属误导 |
| `is_final`（C++14） | **C** | C++98 无 `final` 语义，无法判定 |
| `is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` | **D** | 见 §10 废弃清单 |

## 4 容器

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 新增容器 `array`/`forward_list`/四个 `unordered_*` | **A** | 自研容器（C++98 的容器无法注入 `emplace`/移动语义） |
| `cbegin`/`cend`/`crbegin`/`crend`/`data`/`shrink_to_fit` | **A** | 平凡新增，直接实现 |
| `emplace` 族（`emplace`/`emplace_back`/`emplace_front`/`emplace_hint`/`emplace_after`） | **B** | 变参转 `variadic::construct`，**最多 8 个实参**；超出需用户显式构造 |
| 右值重载（`push_back(T&&)`/`push_front`/`push`/`insert`/`assign`） | **B** | 用 `cxx14::tag<T>` 载体，调用点须写 `cxx14::move(x)` |
| `map`/`set` 的 C++14 透明查找（`count`/`find`/`equal_range`/`lower_bound`/`upper_bound`/`insert` 模板重载） | **B** | 需 `is_transparent` 检测（模板 SFINAE）；C++98 可实现但要求编译器支持成员模板特化 |
| 新增容器成员（`begin/end/...` 的 constexpr 版本） | **A** | 去掉 `constexpr` 后运行时一致 |
| `bitset::to_ullong` | **A** | 逐位计算，运行时一致 |
| `hash` 特化（容器/字符串/指针） | **A** | 纯自研哈希，运行时一致 |

## 5 迭代器与算法

| 组 | 判定 | 说明 |
|---|---|---|
| `next`/`prev`/`begin`/`end`/`cbegin`/`cend`/`rbegin`/`rend`/`crbegin`/`crend`/`make_reverse_iterator` | **A** | 平凡新增 |
| `move_iterator`/`make_move_iterator` | **B** | 依赖 `tag` 移动载体；`operator*` 返回 `tag<T>` |
| C++11 算法（`all_of`/`any_of`/`none_of`/`copy_if`/`copy_n`/`find_if_not`/`is_partitioned`/`is_sorted*`/`is_permutation`/`partition_copy`/`partition_point`/`minmax*`/`shuffle`/`iota`） | **A** | 纯算法，C++98 可逐行移植 |
| `move`/`move_backward`（算法版） | **B** | 元素按 `tag` 移动 |
| C++14 `equal`/`mismatch` 四迭代器重载 | **A** | 朴素实现 |
| `iterator_traits` 规范化变更 | **A** | 与 C++98 兼容，补齐指针/成员指针特化 |

## 6 智能指针与 `<memory>`

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `unique_ptr`/`default_delete`/`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`enable_shared_from_this` | **B** | 自研实现；移动用 `tag`；`make_shared` 的变参上限 0~8 |
| `make_shared`/`allocate_shared`/`make_unique` | **B** | 变参上限 0~8；超出需显式 `new`+构造 |
| `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg` | **A** | 纯模板，可完整实现 |
| `static/dynamic/const_pointer_cast`、`get_deleter`、`uninitialized_copy_n` | **A** | 平凡新增 |
| `owner_less`/`hash` 特化 | **A** | 纯比较/哈希 |
| `new_allocator::construct/destroy` 变更 | **A** | 签名变化，运行时等价 |
| `auto_ptr`、`get_temporary_buffer`、`raw_storage_iterator`、`allocator<void>`、`shared_ptr::unique()`、`allocator` 废弃成员 | **D** | 见 §10 |

## 7 并发套件

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `thread`/`mutex` 四族/`condition_variable(_any)`/`promise`/`future`/`shared_future`/`packaged_task`/`async` | **B** | 基于 pthread/Win32 平台层实现；`async` 的启动策略、异常传播须与标准一致 |
| 锁管理（`lock_guard`/`unique_lock`/锁标签/`lock`/`try_lock`/`call_once`/`once_flag`） | **B** | `call_once` 需保证异常后可重试；锁标签为普通类型 |
| 带超时等待（`wait_for`/`wait_until`/`try_lock_for`/`try_lock_until`） | **B** | 依赖平台单调时钟；退化为条件变量 + `gettimeofday` 时可能受系统时间调整影响 |
| `atomic_flag`/`atomic<T>`（整型/指针/bool 特化）/自由函数（非 `_explicit`）/`atomic_*` 别名 | **A** | 单一 `seq_cst` 语义（最强序），运行时与 C++14 顺序一致 |
| `ATOMIC_*_LOCK_FREE` 宏 | **B** | 取 `__GCC_ATOMIC_*_LOCK_FREE`；老编译器给保守值，须与后端实现一致 |
| `notify_all_at_thread_exit`/`hardware_concurrency` | **B** | 依赖平台能力；单线程退化后端下可诚实实现（立即执行/返回 1） |
| `shared_timed_mutex`/`shared_lock`（C++14） | **B** | 需读写锁平台原语（pthread_rwlock）；Windows 无原生读写锁，需自实现 |
| 弱内存序 `memory_order` 族/`*_explicit`/`atomic_thread_fence`/`atomic_signal_fence`/`kill_dependency` | **C** | 见 §9 |
| 泛型 `atomic<T>`（任意 trivially-copyable） | **C** | C++98 无法判定 trivially-copyable，泛化实现会破坏原子性保证 |
| `*_at_thread_exit` 系列（`set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit`） | **C** | 需线程退出钩子，退化为"立即就绪"即为语义谎言 |
| `atomic_char16_t`/`atomic_char32_t` 等 C++98 不存在的类型别名 | **C** | 类型不存在，伪造会破坏重载解析 |
| `atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`/volatile 原子操作 | **D** | 见 §10 |

## 8 时间

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `ratio` 全套 | **A** | 纯编译期算术，C++98 可完整实现 |
| `duration`/`duration_cast`/`duration_values`/时间单位别名 | **A** | 纯模板；`duration_cast` 需 `static_cast` + 比值运算 |
| `time_point`/`time_point_cast` | **A** | 纯模板 |
| `system_clock`/`high_resolution_clock` | **A** | 取系统时间（`gettimeofday`/`clock_gettime`），运行时一致 |
| `steady_clock` | **B** | 必须是单调时钟：Linux 用 `CLOCK_MONOTONIC`，Windows 用 `QueryPerformanceCounter`；无单调时钟平台不可诚实提供 |
| `common_type` 特化/`treat_as_floating_point` | **A** | 纯模板特化 |
| `chrono_literals`（UDL） | **C** | C++98 无字面量运算符语法 |

## 9 不可诚实模拟（C 类，一律不提供）

| 项 | 理由 |
|---|---|
| 弱内存序家族（`memory_order`、`memory_order_*`、`atomic_*_explicit`、`atomic_thread_fence`、`atomic_signal_fence`、`memory_order_consume`） | C++98 编译器无弱序指令（GCC 4.4 只有 `__sync_*` 全屏障）；提供枚举却只做全屏障 = 语义谎报 |
| `kill_dependency` | 仅配合 `memory_order_consume` 有意义，consume 不提供 |
| 泛型 `atomic<T>`（任意 trivially-copyable） | C++98 无法判定 trivially-copyable，泛化实现不能保证原子性（可能退化为撕裂读） |
| `*_at_thread_exit` 系列 | C++98 无线程退出钩子；"立即就绪"与标准语义不同 |
| `atomic_char16_t`/`atomic_char32_t`/C++98 外整型原子别名 | 类型不存在 |
| 23 个 `_t` 别名模板、`chrono_literals`、`initializer_list` 相关重载、`constexpr` 求值 | 语法层不可能 |
| `is_null_pointer`、`is_final`、`is_literal_type` | 类型/机制不存在，恒 false 属误导 |
| 无单调时钟平台上的 `steady_clock` | 语义不可保证 |

## 10 明确不模拟（D 类，C++11/14/17/20 废弃或移除）

`auto_ptr`、`get_temporary_buffer`、`return_temporary_buffer`、`raw_storage_iterator`、`allocator<void>`、`allocator` 的 `address/construct/destroy/max_size`、`shared_ptr::unique()`、`shared_ptr` 原子 `volatile` 重载、`std::iterator` 基类、`random_shuffle`、`bind1st`/`bind2nd`、`ptr_fun`、`mem_fun`/`mem_fun_ref`、`not1`/`not2`、`unary_function`/`binary_function`、`uncaught_exception()`、`unexpected`/`unexpected_handler`/`set_unexpected`、`rel_ops`、`is_pod`、`is_literal_type`、`result_of`、`has_trivial_*`、`memory_order_consume`、`atomic_init`、`ATOMIC_VAR_INIT`、`ATOMIC_FLAG_INIT`、`atomic` 的 `volatile` 操作。

> 处置：**不实现、不转发、不进入 `cxx14` 承诺面**。唯一例外：直接复用 C++98 标准库类型（如 `::std::allocator`）时"天然携带"的废弃成员，本库不新增、不承诺。

## 11 实现策略

| 类别 | 内容 |
|---|---|
| **必须自研** | 容器（emplace/移动语义无法注入 C++98 容器）、迭代器移动族、C++11/C++14 新增算法、智能指针、并发全套、`<chrono>`/`<ratio>`、`<type_traits>` 全部 |
| **必须复用** | 44 个 C++98 算法、迭代器基座（tags/`iterator_traits`/`reverse_iterator`/插入与流迭代器/`distance`/`advance`）、`std::bitset` 继承、`allocator`/`uninitialized_*`、C++98 函数对象、异常基类 |
| **必须不提供** | C 类（§9）与 D 类（§10）全部接口 |
| **实现顺序** | ① 类型萃取（无依赖）→ ② 容器与迭代器 → ③ 智能指针 → ④ 时间 → ⑤ 并发（依赖平台层与原子后端）→ ⑥ 支撑层收尾 |

## 12 统计校验

| 项 | 结果 |
|---|---|
| 可模拟率（A+B） | 770 / 861 = **89.4%** |
| 不可诚实模拟（C） | 55 条，全部有明确理由（§9） |
| 明确不模拟（D） | 36 条，与差分清单 §10 一一对应 |
| 一致性 | 每条的判定可在差分清单中找到对应条目 |
