# C++14 差分 API 模拟分析（逐项判定）

> 本文档对 [`cxx14与cxx98差分API清单.md`](cxx14与cxx98差分API清单.md) 中的每一个编号
> 逐项判定「能否模拟」。
>
> **模拟的定义**：**运行时、使用时效果一致**；**不追求编译期一致**
> （不要求 `constexpr` 求值、不要求 `noexcept` 运算符、不要求 SFINAE 诊断文本、
> 不要求重载解析结果与 C++14 完全相同——但**不得让使用者误以为语义已兑现**）。
>
> 判定四级：
> - **A 可模拟**：能提供同名接口，运行时行为与 C++14 一致；
> - **B 有边界可模拟**：能提供接口且运行时一致，但存在**必须文档化的使用限制**
>   （参数上限、需显式写法、平台前提、性能差异、无法隐式触发）；
> - **C 不可诚实模拟**：语义无法在 C++98 兑现（语法不可能 / 类型不存在 / 运行时语义不可保证）
>   → **不提供接口**（等价写法可以存在，但不能假装是该接口）；
> - **D 明确不模拟**：该接口在 **C++11 / C++14 / C++17 / C++20** 被**废弃或移除**
>   → **不实现、不转发、不提供**（详见 §0.1 与 §9.1）。
>
> 与 [`cxx14兼容说明.md`](cxx14兼容说明.md) 的写法规范配套使用。

---

## 0. 判定方法

对每个接口依次问三个问题：

1. **能否提供这个接口名/类型/语法？**
   —— 不能（如 `initializer_list` 实参、`_t` 别名模板、UDL）→ 直接 **C**。
2. **接口能提供时，运行时语义能否用 C++98 兑现？**
   —— 能（纯模板、平台 API、编译器内建、自研容器）→ **A/B**。
3. **兑现是否存在无法消除的误导？**
   —— 存在（如泛型 `atomic<T>` 的锁路 CAS 对 padding 对象会给出错误结果、
   `steady_clock` 在墙钟上声称单调、弱内存序在老编译器上不成立）→ **C**。

**B 与 C 的界线**：B 的限制是「使用者能感知并规避」的（上限 8 元、需 `cxx14::move`、
需平台支持）；C 的限制是「使用者以为能用、实际语义错误」的（这才是必须拒绝的）。

---

## 0.1 废弃 / 移除接口的处置规则（硬规则）

**凡在 C++14 及其之后（C++14 / C++17 / C++20）被废弃或被移除的接口，一律「不提供」——
不实现、不转发、不放进 `cxx14` 命名空间的承诺面，也不做任何模拟。**

理由：

1. 这些接口的未来是"消失"，为它们写实现/转发只增加维护面与误导面；
2. 使用者看到 `cxx14::X` 可用，会以为是本库的稳定承诺，而标准已经判了它死刑；
3. 本库的目标是"补齐 C++14 缺少的东西"，**不是**"把 C++14 里被废弃的东西也搬过来"。

**边界说明（唯一例外情形）**：当本库**直接复用 C++98 标准库类型**（如
`using ::std::allocator;`）时，该类型在 C++98 标准里本来就有、并且后来在 C++17 被
废弃的成员（如 `allocator<T>::address/construct/destroy/max_size`）会"天然携带"。
这**不是本库在模拟**，而是复用基座的既有成员；本库**不新增、不承诺、不文档化**，
需要时请按 C++98 标准库语义理解。

对应到判定表：**废弃/移除项一律记 `D`（明确不模拟）**，统一列在 §9.1。

---

## 1. 总览统计

下表按本文档**判定行**统计（一行可能覆盖清单里的多个编号；清单共 173 个编号条目）：

| 域 | A 可模拟 | B 有边界 | C 不可诚实模拟 | D 明确不模拟（废弃/移除） | 其它（复用 std / 超范围） | 小计 |
|---|---:|---:|---:|---:|---:|---:|
| 类型萃取 `<type_traits>` | 19 | 11 | 4 | 3 | 1 | 38 |
| 容器 | 12 | 3 | 2 | — | — | 17 |
| 迭代器 | 4 | 2 | — | 1 | 1 | 8 |
| 算法 | 3 | 1 | 1 | 1 | — | 6 |
| 内存/智能指针 | 12 | 4 | — | 6 | — | 22 |
| 并发 | 22 | 6 | 7 | 3 | — | 38 |
| 时间 | 7 | 1 | 2 | — | — | 10 |
| **合计** | **79** | **28** | **16** | **14** | **2** | **139** |

> - **D 列（14 行）** = 在 C++11/14/17/20 被废弃或移除的接口，按 §0.1 硬规则**一致不模拟**；
>   这 14 行对应 §9.1 的 20 个废弃条目（一个判定行可覆盖多个条目）；
>   另有支撑层废弃项（`bind1st/bind2nd` 等 7 项）只在 §9.1 列出，不占五域表行数。
> - 清单共 173 个编号条目；本表 139 行判定（一行可覆盖多个编号）。

**结论**：五域中**绝大多数接口可模拟（A+B 共 107 行，占 77.0%）**；
**不可诚实模拟（C）16 行**：① 语法层不可能（`initializer_list`/`_t` 别名/UDL/`constexpr` 求值）；
② C++98 无该类型/机制（`nullptr_t`/`char16_t`/C++98 外整型别名/`is_final`）；
③ 无法诚实兑现的运行时语义（弱内存序/`_explicit`/fence/泛型 `atomic`/`*_at_thread_exit`/
无单调时钟的 `steady_clock`）；
**明确不模拟（D）14 行**：C++11/14/17/20 被废弃/移除的接口（C++11 的 `auto_ptr`/`bind1st` 等，
C++14 的 `random_shuffle`，C++17 的 `result_of`/`is_pod`/`get_temporary_buffer`/`allocator<void>`
等，C++20 的 `is_pod`/`rel_ops`/`atomic_init`/`ATOMIC_*_INIT` 等），统一见 §9.1。

---

## 2. 类型萃取 `<type_traits>`

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| TR-01 `is_void` | **A** | 纯模板特化 | 完全一致 |
| TR-02 `is_integral` | **A** | 枚举全部整型 | C++98 无 `char16_t`/`char32_t`/`long long` 的标准地位；`long long` 作编译器扩展可选支持 |
| TR-03 `is_floating_point` | **A** | 模板特化 | 一致 |
| TR-04 `is_array` | **A** | 偏特化 `T[]`/`T[N]` | 一致 |
| TR-05 `is_pointer` | **A** | 偏特化 `T*` | 一致（不含成员指针） |
| TR-06 `is_lvalue_reference`/`is_rvalue_reference` | **A/B** | `T&` 可特化；`T&&` 不存在 | `is_lvalue_reference` 一致；`is_rvalue_reference` 恒 false（C++98 无 rvalue 引用，**这是正确结果**） |
| TR-07 成员指针 traits | **A** | 偏特化 `T C::*` / `R (C::*)(...)` | 一致（定长参数版本） |
| TR-08 `is_enum` | **A** | `__is_enum` 内建或 SFINAE 技巧 | 老编译器无内建时用「不能从 int 构造」技巧，可靠 |
| TR-09 `is_union` | **B** | 编译器内建 `__is_union` | 无内建时无法可靠判定 → 近似（文档化） |
| TR-10 `is_class` | **A** | `__is_class` 内建或技巧 | 一致 |
| TR-11 `is_function` | **A** | 偏特化函数类型 | 一致 |
| TR-12 `is_null_pointer` | **C** | — | C++98 无 `nullptr_t`；恒 false 会让 `is_null_pointer<decltype(nullptr)>` 这类 C++14 代码误判，**不提供** |
| TR-13/TR-14 复合类别 | **A** | 组合已有 trait | 一致 |
| TR-15 `is_const`/`is_volatile` | **A** | cv 偏特化 | 一致 |
| TR-16 `is_trivial`/`is_trivially_copyable`/`is_standard_layout` | **B** | 编译器内建 `__is_trivial` 等（GCC 5+/Clang 3+）；老编译器无内建 → 近似 | 内建可用时完全一致；无内建时近似可能误判（文档化）。C++98 无 `=default`，trivial 判定依赖内建 |
| TR-17 `is_pod` | **D** | — | **C++20 废弃 → 不提供**（需要时用户可自行组合 `is_trivial && is_standard_layout`，但那不是本库接口） |
| TR-18 `is_literal_type` | **D** | — | C++98 无 `constexpr`，「字面量类型」概念不存在，无法判定 → 不提供 |
| TR-19 `is_empty`/`is_polymorphic`/`is_abstract` | **B/A** | `is_empty` 可技巧；`is_polymorphic` 需内建（老编译器不可靠）；`is_abstract` 有可靠技巧 | `is_polymorphic` 无内建时不可靠 → 文档化 |
| TR-20 `is_final` | **C** | — | C++98 无任何手段判定「类不可继承」→ 恒 false 属**误导**，不提供 |
| TR-21 `is_signed`/`is_unsigned` | **A** | `T(-1) < T(0)` 技巧 | 一致 |
| TR-22 `is_constructible` 族 | **B** | SFINAE + `declval` 技巧 | 运行时一致；C++98 下「可构造性」判定对引用/数组等边角不如 C++14 精确（文档化） |
| TR-23 构造/拷贝/移动构造 traits | **B** | 同上；移动构造 → C++98 无 rvalue 引用，`is_move_constructible` 语义应为「可用 `tag` 构造或可拷贝」 | **语义改写**：C++98 下「可移动」= 可用 `tag<T>` 构造（文档化） |
| TR-24/TR-25 赋值 traits | **B** | 同上 | 同上 |
| TR-26 `is_destructible` 族 | **B** | SFINAE 技巧 | 一致度较高 |
| TR-27 `has_virtual_destructor` | **B** | 内建 `__has_virtual_destructor`（GCC 4.6+） | 无内建时不可靠 |
| TR-28 `alignment_of`/`rank`/`extent` | **A** | `__alignof__` 内建 + 模板递归 | 一致 |
| TR-29 `is_same`/`is_base_of`/`is_convertible` | **A** | 经典 C++98 技巧 | 一致 |
| TR-30~TR-34 变换 traits | **A** | 纯模板 | 一致 |
| TR-35 `aligned_storage`/`aligned_union` | **B** | `__attribute__((aligned))` 内建 | 依赖编译器内建；MSVC 用 `__declspec(align)`（平台层封装） |
| TR-36 `decay` | **A** | 组合变换 | 一致 |
| TR-37 `enable_if`/`conditional` | **A** | 纯模板 | 一致 |
| TR-38 `common_type` | **B** | 条件表达式推导 | C++11 的 `common_type` 依赖 `decltype` 与 `decay`；C++98 用 `?:` 推导，绝大多数场景一致（对用户自定义类型特化可用，但隐式推导不如 C++14 精确） |
| TR-39 `underlying_type` | **B** | 内建 `__underlying_type`（GCC 4.7+） | 无内建时不可靠（且 C++98 enum 底层类型本身不可指定） |
| TR-40 `result_of` | **D** | — | **C++17 废弃 / C++20 移除 → 不提供公开接口**（内部 `detail` 可有自己的结果推导辅助，但不以 `cxx14::result_of` 承诺） |
| TR-41 `integral_constant`/`true_type`/`false_type` | **A** | 纯模板 | 一致 |
| TR-42 `bool_constant` | 超范围（C++17） | — | 不实现 |
| TR-43 `*_t` 别名模板 | **C** | — | C++98 无 alias template，**无法提供 `decay_t` 等名字**；等价写法 `typename decay<T>::type` 存在但**不是同一个接口** |
| TR-44 `*_v` 变量模板 | **C**（超范围） | — | C++17 特性，不实现 |

---

## 3. 容器

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| CT-01 `array` | **A** | 自研（聚合 + 定长存储） | 完全可模拟；C++98 无 `constexpr`，`array::size()` 用 `enum`/静态常量 |
| CT-02 `forward_list` | **A** | 自研 | 完全可模拟 |
| CT-03 `unordered_*` | **A** | 自研（开放寻址/链地址哈希表） | 完全可模拟；需 `hash` 主模板 + 自定义哈希 |
| CT-04 `emplace` 族 | **A** | **自研容器**（原地构造） | **关键结论**：`emplace` 需要访问容器内部存储，**std 容器基座无法注入** → 必须自研容器。语义（原地构造、无拷贝、支持 move-only）可完全兑现 |
| CT-05 右值重载 `push_back(T&&)` 等 | **B** | 自研容器 + `tag<T>` 重载 | 运行时一致（真正移动）；**调用点必须写 `cxx14::move(x)`**，无法隐式触发（文档化） |
| CT-06 `initializer_list` 构造/插入 | **C** | — | C++98 无法让 `{1,2,3}` 成为实参 → **不提供该重载**；替代：默认构造 + 逐个 `push_back`，或数组 + 迭代器区间 |
| CT-07 allocator-aware 构造 | **B** | 自研 `allocator_traits` + 构造分派 | 运行时一致；`uses_allocator` 分派可模拟（C++14 语义），但 C++98 无 `allocator_arg` 依赖（本库自带） |
| CT-08 移动构造/赋值 | **B** | `tag` 重载（见兼容说明 §4） | 运行时一致；**std 容器基座无法注入** → 自研容器 |
| CT-09 `cbegin`/`cend` | **A** | 成员函数 | 一致 |
| CT-10 `crbegin`/`crend` | **A** | 成员函数 | 一致 |
| CT-11 `data()` | **A** | `&(*this)[0]` 或内部指针 | 一致（空容器返回什么需文档化，C++11 也未定义除 vector 外） |
| CT-12 `shrink_to_fit()` | **A** | 真实缩容（自研容器可做） | 一致 |
| CT-13 `map::at` | **A** | 自研关联容器可直接访问节点 | 一致（`out_of_range`） |
| CT-14 `array` 成员 | **A** | 自研 `array` | 一致 |
| CT-15 透明比较器查找（C++14） | **A** | 模板成员函数 + `is_transparent` 检测 | 一致（C++98 可写模板成员） |
| CT-16 `bitset::to_ullong` | **A** | `class bitset : public ::std::bitset<N>` 追加成员 | **B 态复用的典型**：C++98 已有 `std::bitset` 全部功能，只需继承 + 补 `to_ullong`（溢出 `overflow_error`）；`to_string`/`to_ulong`/位运算/流运算直接复用 |
| CT-17 容器 `constexpr` | **C** | — | 不承诺编译期；运行时行为一致（普通成员函数） |

---

## 4. 迭代器

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| IT-01 `begin`/`end` | **A** | 自由函数模板 | 一致 |
| IT-02 `next`/`prev` | **A** | 基于 `advance` | 一致 |
| IT-03 `move_iterator`/`make_move_iterator` | **B** | 自研；`operator*` 返回 `tag<value_type>` | 运行时一致（真正移动）；**与 std 算法/容器组合时受限**（它们不认 `tag`）→ 文档化 |
| IT-04 `cbegin/cend/rbegin/rend/crbegin/crend` | **A** | 自由函数模板 | 一致 |
| IT-05 `make_reverse_iterator` | **A** | `reverse_iterator` 工厂 | 一致 |
| IT-06 `size`/`empty`/`data` | 超范围（C++17） | — | 不实现 |
| IT-07 插入迭代器右值 `operator=` | **B** | `tag` 重载 | 运行时一致；需显式 `cxx14::move` |
| IT-08 `std::iterator` 基类 | **D** | — | **C++17 废弃 → 不提供、不转发**（C++98 `::std::iterator` 仍可用，但本库不把它纳入 `cxx14` 承诺面） |

> C++98 已有的迭代器设施（tags/`iterator_traits`/`reverse_iterator`/insert 迭代器/
> 流迭代器/`distance`/`advance`）→ **B 态复用**（`using ::std::…`）。

---

## 5. 算法

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| AL-01~AL-06、AL-08~AL-10 | **A** | 自研（纯算法，C++98 可实现） | 完全一致 |
| AL-03 `move`/`move_backward`（算法） | **B** | 用 `tag<value_type>` 搬运 | 运行时一致（真正移动）；与 std 容器/算法混用受限 |
| AL-07 `is_permutation`（3 迭代器版） | **A** | 自研 | 一致 |
| AL-11~AL-13 C++14 四迭代器重载 | **A** | 自研 | 一致（`equal`/`mismatch`/`is_permutation` 补 4 参版本） |
| AL-14 算法 `constexpr` | **C**（编译期） | — | 不承诺编译期求值；运行时一致 |
| AL-15 `random_shuffle` | **D** | — | **C++14 废弃 / C++17 移除 → 不提供、不转发**（需要者直接用 `::std::random_shuffle`） |

> C++98 已有的 44 个算法 → **B 态复用**（`using` 转发或薄包装），不重复实现。

---

## 6. 智能指针与 `<memory>`

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| MP-01 `unique_ptr`/`default_delete` | **B** | 自研（GCC 6.4 源改造） | 运行时一致（独占所有权/删除器/数组/引用删除器）；**移动需 `tag` 重载**（`cxx14::move`），无法隐式触发 |
| MP-02 `shared_ptr`/`weak_ptr`/`bad_weak_ptr` | **B** | 自研；引用计数用原子（seq_cst）或锁 | 运行时一致（共享所有权/弱引用/循环引用解除）；原子引用计数用编译器内建 seq_cst |
| MP-03 `enable_shared_from_this` | **A** | 自研 | 一致 |
| MP-04 `make_shared`/`allocate_shared` | **B** | 自研；变参 0~8 元 | 运行时一致；**变参上限 8** |
| MP-05 `owner_less` | **A** | 自研 | 一致 |
| MP-06 `get_deleter`/别名构造/比较运算符 | **A** | 自研 | 一致 |
| MP-07 shared_ptr 原子自由函数 | **A** | 自研（基于本库 atomic/mutex） | 运行时一致；`_explicit` 变体随「弱序不提供」政策删除（本库单 seq_cst） |
| MP-08 `addressof` | **A** | 自研（`reinterpret_cast` 技巧） | 一致（绕过重载 `operator&`） |
| MP-09 `align` | **A** | 自研 | 一致 |
| MP-10 `allocator_traits` | **A** | 自研（C++14 接口） | 一致（C++98 allocator 已具备所需成员，可默认推导） |
| MP-11 `allocator_arg_t`/`allocator_arg`/`uses_allocator` | **A** | 自研 | 一致 |
| MP-12 `pointer_traits` | **A** | 自研 | 一致（严格 C++14 中 `pointer_traits` 对非指针类型依赖 `element_type`，可模拟） |
| MP-13 `destroy`/`destroy_n` | **A** | 自研 | 一致 |
| MP-14 `allocated_ptr` | **A** | 自研（内部） | 一致 |
| MP-15 `make_unique` | **B** | 自研；变参 0~8 元 | 运行时一致；上限 8 |
| MP-16 `allocator` 接口变更 | **A**（基座复用） | `using ::std::allocator;` | C++98 `std::allocator` 已提供 `allocate/deallocate/construct/destroy/address/max_size/rebind` → **直接复用**（不重写）。其中 `construct/destroy/address/pointer/max_size/rebind` 在 C++17 起废弃、C++20 移除 → 本库**不新增、不承诺、不复刻**（复用基座天然携带，非本库模拟，见 §0.1） |
| MP-17 `allocator<void>` | **D** | — | **C++17 废弃 / C++20 移除 → 不提供、不转发** |
| MP-18 `auto_ptr` | **D** | — | **C++11 废弃 / C++17 移除 → 不提供**（需要者用 `::std::auto_ptr` 或本库 `unique_ptr`） |
| MP-19 `get_temporary_buffer` / `return_temporary_buffer` | **D** | — | **C++17 废弃 → 不提供、不转发**（C++98 std 里仍可用，但本库不纳入承诺面） |
| MP-20 `raw_storage_iterator` | **D** | — | **C++17 废弃 → 不提供、不转发** |
| MP-21 `shared_ptr::unique()` | **D** | — | **C++17 废弃 / C++20 移除 → 不提供**（用 `use_count()==1` 替代） |
| MP-22 shared_ptr 原子函数的 `volatile` 重载 | **D** | — | C++20 废弃；且原子层已去 volatile（本库单 seq_cst、零 volatile） |

---

## 7. 并发套件

> 前提：C++98 标准库**没有**并发设施；所有并发接口都必须建立在**平台 API** 上
> （POSIX threads / Win32 / 编译器原子内建）。这**不违反**「不依赖 glibc」——
> POSIX 是开放标准，glibc/musl/BSD/macOS/winpthreads 均可用；glibc **专有**设施
> （`__gthread_*`、`_GLIBCXX_*`、`<bits/atomicity.h>`）一律禁止。

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| CC-01 `thread`/`thread::id` | **A** | 平台层（pthread/Win32） | 运行时一致（创建/join/detach/id） |
| CC-02 `this_thread::get_id/yield/sleep_for/sleep_until` | **A** | 平台层 | 一致（`sleep_for` 用 `nanosleep`/`Sleep`，不忙等） |
| CC-03 `join/detach/joinable/hardware_concurrency` | **B/A** | 平台层 | `hardware_concurrency` 依赖平台查询（`sysconf`/`GetSystemInfo`），无法查询时返回 0（与 std 允许一致） |
| CC-04 `thread::id` 比较与 `hash` | **A** | 自研 | 一致 |
| CC-05 mutex 四族 | **A** | 平台层（pthread mutex/Win32 SRWLOCK） | 一致（含递归、定时） |
| CC-06 `lock_guard`/`unique_lock` | **A/B** | 自研 RAII；移动用 `tag` | 运行时一致；`unique_lock` 移动需 `cxx14::move` |
| CC-07 `once_flag`/`call_once` | **B** | 自研状态机（mutex + cv + 状态标志） | 运行时一致；**必须保证「异常后未完成、可重试」语义**（C++11 要求）→ 不能用 `pthread_once` 直接糊（其异常语义依赖实现） |
| CC-08 `lock`/`try_lock` | **B** | 自研；变参 0~8 元 | 运行时一致（死锁避免算法 + 0~8 元上限） |
| CC-09 锁标签 | **A** | `struct` + 枚举模拟 | 一致（`defer_lock_t` 等） |
| CC-10 `condition_variable` | **A** | 平台层（pthread cond/Win32 CONDITION_VARIABLE） | 一致；带超时版本需要单调时钟（见 TM-07 边界） |
| CC-11 `condition_variable_any` | **A** | 自研（shared_ptr 辅助锁 + RAII 解锁） | 一致 |
| CC-12 `notify_all_at_thread_exit` | **B** | pthread key 析构器 | 运行时近似一致；**边界**：主线程退出、进程退出时不保证（POSIX 只规定非主线程）；单线程后端无线程退出概念 → 不提供（C） |
| CC-13 `cv_status` | **A** | `struct` + 枚举 | 一致 |
| CC-14 `future`/`shared_future` | **A** | 自研（共享状态 + 原子/条件变量） | 运行时一致 |
| CC-15 `promise`（`set_value`/`set_exception`/`get_future`） | **A** | 自研 | 一致（含 broken_promise 语义） |
| CC-15b `promise::set_value_at_thread_exit` / `set_exception_at_thread_exit` | **C** | — | C++98 无「线程退出时执行」的标准设施（TLS 析构注册不可移植）；退化为「立即就绪」= **语义谎言** → 不提供 |
| CC-16 `packaged_task` | **A** | 自研；变参 0~8 元 | 运行时一致 |
| CC-16b `packaged_task::make_ready_at_thread_exit` | **C** | — | 同 CC-15b |
| CC-17 `async`/`launch` | **A/B** | 自研（线程池/新线程）；`launch` 用 struct+枚举 | 运行时一致；`launch::deferred` 可模拟（惰性求值）；线程创建失败必须抛 `system_error`（不能静默同步执行） |
| CC-18 `future_status` | **A** | `struct` + 枚举 | 一致 |
| CC-19 `future_error`/`future_errc` | **A** | 自研（`error_code` 设施） | 一致 |
| CC-20a `atomic<整型>/<指针>/<bool>` | **A** | 编译器内建 `__atomic_*`/`__sync_*` | 运行时一致（seq_cst） |
| CC-20b 泛型 `atomic<T>`（任意 trivially-copyable） | **C** | — | C++98 **无法判定** trivially-copyable；用对象表示做锁路 CAS/memcpy 对含 padding/浮点/聚合类型语义错误（历史已出缺陷）→ **不提供**；需要时用 mutex |
| CC-21 `atomic_flag` | **A** | 编译器内建（`__atomic_test_and_set`/`__sync_lock_test_and_set`） | 一致；**必须恒 lock-free**（不得退化为锁） |
| CC-22 `atomic_*` 类型别名 | **B** | 自研 typedef | C++98 已有类型（bool/char/short/int/long/wchar_t/指针）→ A；**C++98 不存在的类型**（`char16_t`/`char32_t`/`long long`/`intmax_t`/`intptr_t`/`int_least*`/`int_fast*`）→ **C，不提供** |
| CC-23 `memory_order` 与弱序 | **C** | — | 弱内存序无法在「GCC 4.4（只有 `__sync`）+ 多平台」上诚实兑现（老编译器只有全屏障；跨平台无法保证）→ **不提供 `memory_order` 类型**，所有原子操作**只提供 seq_cst**（`CXX14_ATOMIC_SEQ_CST_ONLY`） |
| CC-24 `atomic_is_lock_free` | **A** | 内建/尺寸查表 | 一致（返回真实值） |
| CC-24b `atomic_init` | **D** | — | **C++20 废弃 → 不提供**（用构造/赋值替代） |
| CC-25/CC-26 原子自由函数（非 explicit） | **A** | 转调成员 | 一致（全 seq_cst） |
| CC-25b/CC-26b `_explicit` 变体 | **C** | — | 依赖 `memory_order` → 随 CC-23 删除 |
| CC-27 `atomic_thread_fence`/`atomic_signal_fence` | **C** | — | 与弱序配套才有意义；单 seq_cst 下所有原子操作已含全屏障，公开 fence 是「可用但无意义」的误导接口 → 不提供 |
| CC-28 `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | **D** | — | **C++20 废弃 → 不提供**；`atomic_flag` 默认构造即清零（C++20 语义，强于 C++14 的未指定状态），静态初始化改用构造/赋值 |
| CC-28b `ATOMIC_*_LOCK_FREE` | **B** | 编译器 `__GCC_ATOMIC_*_LOCK_FREE` 或后端保守值 | 老编译器无真值时给保守值；**必须与当前后端一致**（不能用锁后端却声称恒无锁） |
| CC-29 `kill_dependency` | **C** | — | 仅配合 `memory_order_consume` 有意义；consume 不提供 → 不提供 |
| CC-30 `shared_mutex` | **A** | 平台 rwlock 或自研（mutex + cv + 计数） | 运行时一致（C++14 新增，可模拟） |
| CC-31 `shared_timed_mutex` | **A** | 同上 + 单调时钟 | 运行时一致；无单调时钟平台不可诚实提供（门控） |
| CC-32 `shared_lock` | **A/B** | 自研 RAII；移动用 `tag` | 运行时一致 |
| CC-33~CC-36 废弃项 | **D** | — | **C++20 废弃 → 不提供**：`memory_order_consume`、volatile 原子操作、`atomic_init`、`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT` |

---

## 8. 时间

| 编号 | 判定 | 手段 | 说明 / 边界 |
|---|---|---|---|
| TM-01~TM-04 `ratio` 族 | **A** | 纯模板（编译期分数运算） | 完全一致（用枚举做编译期常量） |
| TM-05 `duration`/`duration_cast`/`duration_values`/`treat_as_floating_point` | **A** | 纯模板 | 一致（运行时） |
| TM-06 `time_point`/`time_point_cast` | **A** | 纯模板 | 一致 |
| TM-07a `system_clock` | **A** | 平台（`gettimeofday`/`GetSystemTimeAsFileTime`） | 一致 |
| TM-07b `high_resolution_clock` | **A** | 别名 | 一致 |
| TM-07c `steady_clock` | **B/C** | 平台 `CLOCK_MONOTONIC`/`QueryPerformanceCounter` | 有单调时钟源 → **A**；无（如无 POSIX 裸平台）→ **C**：不能拿墙钟假装单调（`is_steady=true` 是谎言）→ 平台门控下不提供 |
| TM-08 duration 别名 | **A** | typedef | 一致 |
| TM-09 `common_type` 特化 | **A** | 模板特化 | 一致（`common_type` 本身按 TR-38 处理） |
| TM-10 `chrono_literals` | **C** | — | C++98 无用户定义字面量 → 编译期语法不可模拟；替代写法 `seconds(1)` |
| TM-11 `constexpr` 增强 | **C**（编译期） | — | 不承诺编译期求值 |

---

## 9.1 D 类：明确不模拟（C++11/14/17/20 废弃 / 移除接口）

按 §0.1 硬规则判为 **D 类**，**本库不模拟、不转发、不提供**：

| 编号 | 接口 | 废弃 | 移除 | 本库处置（D 类：不模拟） |
|---|---|---|---|---|
| DP-01 | `auto_ptr` | C++11 | C++17 | 不提供（需要者用 `::std::auto_ptr` 或本库 `unique_ptr`） |
| DP-02 | `get_temporary_buffer` / `return_temporary_buffer` | C++17 | — | 不提供、不转发 |
| DP-03 | `raw_storage_iterator` | C++17 | — | 不提供、不转发 |
| DP-04 | `std::iterator` 基类 | C++17 | — | 不提供、不转发 |
| DP-05 | `bind1st` / `bind2nd` | C++11 | C++17 | 不提供（用本库 `bind`） |
| DP-06 | `ptr_fun` | C++11 | C++17 | 不提供 |
| DP-07 | `mem_fun` / `mem_fun_ref` | C++11 | C++17 | 不提供（用本库 `mem_fn`） |
| DP-08 | `not1` / `not2` | C++11 | C++17 | 不提供 |
| DP-09 | `unary_function` / `binary_function` | C++11 | C++17 | 不提供、不继承 |
| DP-10 | `random_shuffle` | C++14 | C++17 | 不提供、不转发 |
| DP-11 | `uncaught_exception()` | C++17 | C++20 | 不提供 |
| DP-12 | `unexpected` / `unexpected_handler` / `set_unexpected` | C++11 | C++17 | 不提供 |
| DP-13 | `allocator<T>::address/construct/destroy/pointer/max_size/rebind` | C++17 | C++20 | 不新增、不承诺（复用 `::std::allocator` 时天然携带，见 §0.1） |
| DP-14 | `allocator<void>` | C++17 | C++20 | 不提供、不转发 |
| DP-15 | `shared_ptr::unique()` | C++17 | C++20 | 不提供（用 `use_count()==1`） |
| DP-16 | `is_literal_type` | C++17 | C++20 | 不提供 |
| DP-17 | `is_pod` | C++20 | — | 不提供 |
| DP-18 | `rel_ops` | C++20 | — | 不提供 |
| DP-19 | `memory_order_consume` | C++20 | — | 不提供（随弱内存序政策，见 CC-23） |
| DP-20 | `atomic` volatile 操作 / `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | C++20 | — | 不提供（见 CC-24b / CC-28 / CC-34） |

---

## 9.2 不可模拟清单（红线汇总）

以下接口**不提供**（提供即为误导），对应 [`cxx14兼容说明.md`](cxx14兼容说明.md) §12：

| 类 | 项 | 原因 |
|---|---|---|
| 语法层不可能 | `initializer_list` 及其全部重载（CT-06）、`_t` 别名模板（TR-43）、`*_v` 变量模板（TR-44）、UDL/`chrono_literals`（TM-10）、`char16_t`/`char32_t` 及相关字符串、C++17 全部新增（含迭代器 `size/empty/data`） | C++98 语法/类型系统无法表达 |
| 类型不存在 | `nullptr_t`/`is_null_pointer`（TR-12）、`char16_t`/`char32_t` 原子别名、C++98 不存在的整型原子别名（CC-22） | 无对应类型，伪造会破坏重载解析/类型安全 |
| 无法诚实兑现 | 弱内存序/`memory_order`/`*_explicit`/公开 fence（CC-23/25b/26b/27）、`kill_dependency`（CC-29）、泛型 `atomic<T>`（CC-20b）、`*_at_thread_exit`（CC-15b/16b）、无单调时钟平台的 `steady_clock`（TM-07c）、`is_final`（TR-20）、`is_literal_type`（TR-18） | 运行时语义无法保证，近似实现会误导 |

---

> 注：**废弃 / 移除接口**（C++11/14/17/20）单独列为 **D 类**，见 §9.1；本节只列 C 类（语义不可兑现）。

## 10. 结论：本库应实现什么

### 10.1 必须自研（C++98 无基座 + 不可复用）

| 域 | 内容 | 理由 |
|---|---|---|
| 类型萃取 | 全部 traits（有内建时用内建，否则模板技巧） | C++98 无 `<type_traits>` |
| 容器 | `array`/`forward_list`/`unordered_*` + 已有容器的 `emplace`/move/allocator-aware | 不可复用判定第 1/2/3 条 |
| 迭代器 | `move_iterator` 族、range access（`begin/end/cbegin/…`） | 移动语义 + C++98 无 |
| 算法 | 17 个 C++11/14 增量 + 3 组四迭代器重载 | C++98 无 |
| 智能指针 | `unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_shared`/`make_unique`/原子自由函数 | C++11 新增；移动需 `tag` |
| 并发 | `thread`/`mutex`/`condition_variable`/`future`/`atomic`（整型/指针/bool/flag）/`shared_mutex` 族 | C++98 无任何并发设施 |
| 时间 | `ratio`/`chrono` 全族 | C++11 新增 |

### 10.2 必须复用（B 态）

| 域 | 内容 | 方式 |
|---|---|---|
| 算法 | 44 个 C++98 算法、`accumulate` 等 | `using ::std::`（**不含** `random_shuffle`——C++14 废弃，见 §9.1） |
| 迭代器 | tags / `iterator_traits` / `reverse_iterator` / insert 迭代器 / 流迭代器 / `distance` / `advance` | `using ::std::`（**不含** `std::iterator` 基类——C++17 废弃，见 §9.1） |
| 容器 | `std::bitset`（继承 + 补 `to_ullong`） | 继承 |
| 智能指针 | `allocator`（C++98 形态）/ `uninitialized_copy` / `uninitialized_fill` / `uninitialized_fill_n` | `using ::std::`（**不含** `get_temporary_buffer` / `raw_storage_iterator`——C++17 废弃，见 §9.1） |
| 函数对象 | C++98 函数对象（less/greater/plus/…） | `using` 或继承追加透明特化 |
| 异常 | `exception`/`bad_exception`/`terminate` 等 | `using ::std::`（已完成） |

### 10.3 必须不提供（C + D 态）

见 §9.1（D 类废弃项）/ §9.2（C 类不可模拟项）清单。

### 10.4 实现顺序建议

1. **A 类清理**（已开始）：原子单序/去 volatile/explicit/fence、`*_at_thread_exit`、
   泛型 `atomic<T>`、C++98 不存在原子别名、`nullptr` 对象、`is_final`/`is_null_pointer`/
   `is_literal_type` 从「近似可用」改为「不提供」或明确标注；
2. **B 态复用**：algorithm/iterator/bitset/pair/函数对象/异常类/memory 基座；
3. **C 增量补齐**：`shared_mutex` 族、C++14 四迭代器重载、`pair::get<T>`、
   `make_reverse_iterator`、`map::at`、容器 `data/shrink_to_fit` 等；
4. **门禁**：负向测试覆盖全部 C 态项（必须编译失败）+ 逐头自足 + el6/Windows/libc++ 三端。
