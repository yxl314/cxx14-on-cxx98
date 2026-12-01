# 容器 list + forward_list（task-25 / 本轮 C++14 口径统一）

> 定位：六个容器任务之一。按「直接拷贝 GCC 6.4 libstdc++ 源码改造」的约定，
> 把 `bits/stl_list.h` + `bits/list.tcc`、`bits/forward_list.h` +
> `bits/forward_list.tcc` 移植为 C++98 的 `cxx14::list` / `cxx14::forward_list`，
> namespace `std` → `cxx14`，保留 GCC 的类名/成员名/节点结构/控制流；C++11/14/17
> 设施按本库既有约定改写或明确跳过。本文记录映射矩阵、接口覆盖、复杂度、
> 测试覆盖、el6 双编译器验证数据与边界。
>
> **本轮（2026-11-27）变更**：按 `__cplusplus == 201402L` 口径重排 `list.hpp` 全部
> 44 处 `#if/#elif`（详见 [容器_list_C++14分支矩阵.md](容器_list_C++14分支矩阵.md)），
> `list.hpp` 3289 → 2961 行；`forward_list.hpp` 复核无 `__cplusplus` 分支（GCC 源
> 本身是 C++11-only 实现），无需改码。

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 0. 交付清单

| 文件 | 行数 | 内容 |
|---|---|---|
| `src/include/cxx14/container/list.hpp` | 2961 | C++98 版 `std::list`（GCC 6.4 双头合并改造 + C++14 口径统一 + C++98 扩展区） |
| `src/include/cxx14/container/forward_list.hpp` | 2446 | C++98 版 `std::forward_list`（**逐段拷贝 GCC 6.4 C++14 实现**后做设施替换，保留类名/成员/注释/控制流） |
| `src/tests/container_list_test.cpp` | 1008 | list 公开接口/迭代器稳定性/异常安全/分配计数/随机差分 + C++14 口径接口用例 |
| `src/tests/container_forward_list_test.cpp` | 845 | forward_list 同上（+ tag+allocator 构造、tag 版 splice_after/merge 等） |
| `src/tests/negative/neg_container_list_copy_moveonly.cpp` 等 4 个 | 90 | 负向门禁：move-only 不可拷贝、emplace 9 元、混用 std 迭代器 |
| `src/include/cxx14/container/container.hpp` | +5 行 | 追加 `list.hpp` / `forward_list.hpp` 的 include 与注释（六任务共用，仅追加自己的） |
| `docs/容器_list_C++14分支矩阵.md` | 新增 | 44 处 `__cplusplus` 条件逐条矩阵（源行区间/C++14 求值/处置/落地位置） |
| `docs/容器_list_对齐.md` | 本文件 | 说明与验证数据 |

未改动：支撑层 `detail/container/*`、其它容器头、CMake、README、伞头。

命名空间与依赖约定（沿用 task-22 支撑层）：

- 容器本身在 `cxx14` 顶层（`cxx14::list` / `cxx14::forward_list`）；
- 分配器、allocator_traits、构造/销毁、allocated_ptr 等支撑设施用
  `cxx14::detail::container::...` 限定名；
- 迭代器 tag、distance/advance、reverse_iterator、算法、pair、函数对象走支撑层
  公开设施（`cxx14::...` / `cxx14::detail::container::...`）；
- 移动语义用 `cxx14::tag<T>` / `cxx14::rvalue<T>`，emplace 用 0~8 元定长重载
  （底层 `cxx14::variadic::construct`，与支撑层 `allocator_traits::construct`
  的定长接口一致）。

## 1. GCC 6.4 源文件映射：保留 / 改写 / 跳过

参考源（只读）：`src/third_party/gcc-6.4/include/c++/6/bits/`。合计 **4465 行**。
注意参考树只收录 `include/`，libstdc++ 的 `src/c++98/list.cc`、`src/c++11/forward_list.cc`
（`_List_node_base` / `_Fwd_list_node_base` 的非模板成员定义）**不在参考树内**，本任务按
libstdc++ 控制流内联重写（见 §1.3）。

### 1.1 `list.hpp` ← `stl_list.h`(1964) + `list.tcc`(582)

| GCC 源内容 | 处理 | 说明 |
|---|---|---|
| `_List_node_base` 成员声明与控制流（transfer/hook/unhook/reverse/swap） | **保留** | 类与函数签名不变；非模板成员定义见 §1.3 |
| `_List_node<_Tp>`（C++98 分支 `_M_data` + `_M_valptr`） | **保留** | 关闭 `_GLIBCXX_USE_CXX11_ABI`（置 0），走 C++98 无 size 缓存布局 |
| `_List_iterator` / `_List_const_iterator` 全部运算 | **保留** | 去掉 `noexcept`；双向迭代器类别、const_cast 结构不变 |
| `_List_base` / `_List_impl` / `_M_get_node` / `_M_put_node` / `_M_clear` / `_M_init` | **保留 + 改写** | `__gnu_cxx::__alloc_traits` → 本地 `__list_alloc_traits`（支撑层 allocator_traits + GCC `rebind`/`select_on_copy`/`_S_on_swap` 兼容面）；`std::__addressof` → `cxx14::addressof` |
| `_M_create_node`（C++98 分支 `__alloc.construct`） | **改写** | C++17 已删除 allocator 成员 construct/destroy → `allocator_traits::construct` / 支撑层 `_Destroy` |
| 构造族：默认/alloc/n+value/range/copy/alloc+copy | **保留** | C++98 分支逐行沿用；`_S_select_on_copy` 走本地 traits 包装 |
| 赋值/assign（fill/range/tag dispatch） | **保留** | `_M_initialize_dispatch`/`_M_assign_dispatch` 的 `__is_integer` 标签由本地 `cxx14::__detail::__is_integer` 提供 |
| `insert`/`erase`/`emplace`（C++11 分支）/`push/pop`/`resize`/`clear` | **保留（C++98 分支）** | C++11 move/emplace/initializer_list 分支由 `__cplusplus` 屏蔽，注释保留 |
| `splice`（整表/单元素/区间） | **保留 + 边界补强** | 单元素/区间的自拼接边界检查沿用 GCC；整表自 splice 在 C++14 是合法的 no-op，GCC C++98 分支要求 `this != &x`，已补 `if (this == &__x) return;` |
| `remove`/`remove_if`/`unique`/`merge`/`sort`/`reverse`/`swap` | **保留** | 逐函数沿用 GCC 控制流；`merge`/`sort` 通过重连节点实现（元素值不移动，迭代器稳定） |
| 比较运算 6 件套 + 自由 `swap` | **保留** | `lexicographical_compare` 走支撑层 |
| C++11 `move` 构造/赋值、`emplace` 可变参数、`initializer_list`、`uses_allocator`、`constexpr/noexcept` | **本轮按 C++14 选中分支落地** | move → `tag<list>` 重载 + `_M_move_assign(true/false_type)` 分配器分派（对应 GCC `list(list&&)` / `operator=(list&&)`）；emplace → 0~8 元定长重载 + `const_iterator` 位置参数；`insert(n/range)` 返回 `iterator`、`erase/splice` 收 `const_iterator`；新增 `cbegin/cend/crbegin/crend`、`list(n)`/`resize(n)` 默认构造语义、`list(const list&, alloc)`/`list(tag<list>, alloc)`；initializer_list 不实现；异常规格去掉。逐条见分支矩阵。 |
| `_GLIBCXX_*` 宏、`__glibcxx_class_requires` 概念检查、`#if _GLIBCXX_USE_CXX11_ABI` 段 | **改写/去除** | 生成时把宏展开为 C++98 语义文本（不再全局 #define 宏，避免污染系统头）；ABI 段置 0；概念检查删除 |

### 1.2 `forward_list.hpp` ← `forward_list.h`(1420) + `forward_list.tcc`(499)

GCC 6.4 的 `bits/forward_list.h` 是 **C++14 专用实现**（没有 `#if __cplusplus < 201103L`
回退分支）。本任务按用户指示：**逐段拷贝 C++14 实现**后做设施替换，而不是另写
C++98 版本——保留 GCC 的类名/成员/注释/控制流，用库已有的移动语义与可变参数等效
能力（`cxx14::tag<T>` / `cxx14::rvalue<T>`、0~8 元定长 emplace）回填 C++11 设施。

行数统计（参考源 → 本文件）：

- 参考源合计 **1919 行**（forward_list.h 1420 + forward_list.tcc 499）；
- 本文件 **2446 行**（旧 C++98 手工重写版 1811 行 → 新 C++14 逐段拷贝版 2446 行，
  +635 行，主要是保留的 GCC 文件头/许可证与 Doxygen 注释：本文件 645 行注释、
  51 个 `@brief` 文档块，旧重写版没有这些）。
- 结构保留：`_Fwd_list_node_base` / `_Fwd_list_node` / `_Fwd_list_iterator` /
  `_Fwd_list_const_iterator` / `_Fwd_list_base` / `_Fwd_list_impl` / `forward_list`
  全部类/结构、成员名、函数顺序与 GCC C++14 实现一致；C++14 分支中的
  `_M_transfer_after` / `_M_reverse_after` / `_M_erase_after` / `_M_splice_after` /
  `_M_assign` / `_M_assign_n` / `_M_default_insert_after` 等控制流逐段保留。
- 参考树只含 `include/`，libstdc++ `src/c++11/forward_list.cc` 的
  `_Fwd_list_node_base` 非模板成员（`_M_transfer_after`/`_M_reverse_after`）
  按 libstdc++ 控制流内联重写（GCC C++14 头本身已内联这两个函数，此处保持原样）。

C++14 设施 → 本库 C++98 等效能力（逐项映射）：

| GCC C++14 设施 | 本文件处理 |
|---|---|
| `forward_list(forward_list&&)`、`operator=(forward_list&&)` | `cxx14::tag<forward_list>` 重载（O(1) 窃取节点，源置空） |
| `forward_list(forward_list&&, const _Alloc&)` | `tag<forward_list> + const _Alloc&` 重载：分配器相等 O(1) 窃取；不等按 GCC 语义逐元素 tag 移动后清空源表 |
| `push_front(_Tp&&)`、`insert_after(pos, _Tp&&)` | `const cxx14::tag<_Tp>&` 重载 |
| `splice_after(..., forward_list&& ...)` 三种 | `const cxx14::tag<forward_list>&` 重载；`forward_list&` 版本保留真实体（原 GCC 内联转发改直接实现） |
| `merge(forward_list&&)` / `merge(forward_list&&, _Comp)` | tag 重载 + lvalue 真实体 |
| `template<typename... _Args> emplace_front/emplace_after`、`_M_create_node(_Args&&...)`、`_M_insert_after(pos, _Args&&...)` | 0~8 元定长重载（底层 `cxx14::variadic::construct`，经 `allocator_traits::construct` 0~8 定长接口） |
| `std::move` / `std::forward` | `cxx14::move`；定长参数直接转发 |
| `noexcept` / `constexpr` / `= default` / `= nullptr` / `using` / `auto` / `decltype` | 清除或改写（C++98 等价写法；`nullptr`→0、`= default`→构造函数） |
| `std::initializer_list` 构造/赋值/insert_after | **不实现**（C++98 无法模拟；接口文档写明） |
| `_RequireInputIter` SFINAE、`is_assignable`/`is_copy_assignable` 分派 | 整数/迭代器标签分派（`__fwd_is_integer` + `_M_initialize_dispatch`/`_M_assign_dispatch`/`_M_insert_after_dispatch`），与 list.hpp 一致 |
| `__gnu_cxx::__alloc_traits`、`allocator_traits`、`__alloc_rebind`（C++11 alias） | 支撑层 `detail/container/` + 本地 `__fwd_list_alloc_traits` 包装（rebind/reference/`_S_select_on_copy`/`_S_on_swap` 等兼容面） |
| `__gnu_cxx::__aligned_buffer<_Tp>` | `cxx14::aligned_storage<sizeof(_Tp), alignment_of<_Tp>::value>` |
| `std::pointer_traits<_Ptr>::pointer_to` | 原始 pointer 直接转换（fancy pointer 不支持，见 §6） |
| `std::equal_to` / `std::less` | `cxx14::detail::container::equal_to` / `less` |

与旧 C++98 重写版的差异：

1. **来源与保真度**：旧版 1811 行是按 GCC 结构自行重写的 C++98 版本（无 GCC 注释）；
   新版 2446 行逐段拷贝 C++14 实现并替换设施，GCC 的 Doxygen 注释/文件头/函数顺序
   全部保留。
2. **实现细节更贴近 C++14**：move 构造/赋值、move+allocator 构造、`_M_assign(true_type)`
   路径、`_M_default_insert_after` 的 emplace 实现等按 C++14 分支改写；旧版部分
   控制流为等价重写。
3. **公开面与行为不变**：C++14 公开接口（before_begin/cbefore_begin、insert_after/
   emplace_after 0~8、erase_after、push_front/emplace_front/pop_front、assign/resize/
   clear、splice_after 三种、remove/remove_if/unique/merge/sort/reverse、六比较、
   swap、迭代器稳定性、异常安全）完全一致；既有 814 行测试不改即通过，并新增
   tag+allocator 构造、tag 版 splice_after/merge 用例（837 行）。

### 1.3 节点基类非模板成员（参考树未收录的 libstdc++ `src/*.cc` 部分）

`_List_node_base` 的 `swap/_M_transfer/_M_reverse/_M_hook/_M_unhook` 与
`_Fwd_list_node_base` 的 `_M_transfer_after/_M_reverse_after` 在 libstdc++ 中定义于
`src/c++98/list.cc`、`src/c++11/forward_list.cc`（参考树只收 `include/`，缺失）。
本任务按 libstdc++ 的控制流**内联重写**到头文件，保证头文件自足：

- `_M_transfer(first,last)`：6 条指针重连（取出 `first_prev`/`last_prev`/`this_prev`，
  先摘除再插到 `this` 之前），与 libstdc++ 语义一致；
- `_M_reverse()`：从 `this`（哨兵）开始沿环交换 `_M_next`/`_M_prev`，直到回到哨兵；
- `_M_hook(position)` / `_M_unhook()`：插入到 position 之前 / 从链表摘下；
- `_M_transfer_after(begin,end)`：把 `begin` 之后到 `end`（不含）的节点段移到本节点之后；
  `end == 0` 表示到表尾；
- `_M_reverse_after()`：仅用 `_M_next` 反转本节点之后的整段（与 GCC 头内实现一致，直接保留）。

### 1.4 本轮 C++14 口径统一（`list.hpp`，44 处 `__cplusplus` 条件）

**做法**：按 `__cplusplus == 201402L` 求值 GCC 6.4 `stl_list.h`(35 处) + `list.tcc`(9 处)
的每个 `#if/#elif`，把 C++14 选中的分支用本库 cxx14 载体写进单一 C++98 代码路径，删除
C++98-only 回退与 C++17+ 分支；`forward_list.h/tcc` 本身 0 处 `__cplusplus` 条件（C++11-only
实现，task-31 已按 C++14 逐段拷贝改造），本轮复核无需改码。

统计（详见 [容器_list_C++14分支矩阵.md](容器_list_C++14分支矩阵.md)）：

| 源文件 | 含 `__cplusplus` 处数 | 保留 | 改写 | 跳过 | 等价(未改码) |
|---|---|---|---|---|---|
| `bits/stl_list.h` | 35 | 2 | 21 | 3 | 9 |
| `bits/list.tcc` | 9 | 0 | 8 | 0 | 1 |
| `bits/forward_list.h` / `.tcc` | 0 | 0 | 0 | 0 | 0 |
| **合计** | **44** | **2** | **29** | **3** | **10** |

落地要点：

- 节点存储 `__gnu_cxx::__aligned_membuf<_Tp>` → `cxx14::aligned_storage`；
- move 构造/赋值 → `tag<list>` 载体 + `_M_move_assign(list&, true_type/false_type)`：
  判据同 GCC（`propagate_on_move_assign() || is_always_equal()`）→ O(1) 窃取，否则
  分配器相等退化窃取、不等逐元素 `cxx14::move_if_noexcept`（源表保留被移走元素）；
- 分配器扩展构造 `list(const list&, alloc)` / `list(tag<list>, alloc)`（相等窃取 / 不等逐元素）；
- `list(n)` 与 `resize(n)` 拆分：默认构造元素（`_M_default_initialize` / `_M_default_append`），
  不再拷贝 `value_type()` 临时对象；
- `insert`/`emplace`/`erase`/`splice` 全部 C++14 `const_iterator` 位置参数；`insert(n/range)`
  返回 `iterator`；`_RequireInputIter` SFINAE 用整数/迭代器标签分派（`_M_insert_dispatch`）等价实现；
- 新增 `cbegin/cend/crbegin/crend`；`destroy` 改走 `allocator_traits::destroy`；
- **修复跨任务门禁根因**：原 C++11 分支引用的 `__make_move_if_noexcept_iterator` /
  `__alloc_on_copy` / `__alloc_on_move` 未定义，导致 `-std=c++14` 差分门禁失败；重排后
  C++14 差分 4/4 通过，probe_modes（clang++）list/forward_list 相关项 0 错误 0 未登记告警；
- 跳过项：initializer_list（4 处）、`noexcept`/`constexpr`/`auto` 等纯语法、ABI size 缓存布局。

## 2. 接口覆盖矩阵

### 2.1 `cxx14::list`

| 接口组 | 接口 | 状态 |
|---|---|---|
| 类型 | `value_type/allocator_type/size_type/difference_type/reference/const_reference/pointer/const_pointer/iterator/const_iterator/reverse_iterator/const_reverse_iterator` | ✔ |
| 构造 | 默认 / `explicit list(const allocator_type&)` / **`explicit list(n, alloc=…)`（默认构造元素）** / `list(n, value, alloc=…)` / range / copy / **`list(const list&, alloc)`** / **`tag<list>` 移动** / **`list(tag<list>, alloc)`（相等窃取，不等逐元素移动）** | ✔（initializer_list 构造不实现） |
| 析构/赋值 | `~list` / `operator=(const list&)` / **`operator=(const tag<list>&)`**（按 propagate/always_equal 分派） | ✔ |
| assign | `assign(n, value)` / `assign(first, last)` | ✔ |
| 访问 | `front/back`、`begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`empty/size/max_size` | ✔（`size()` 为 O(n)，C++98 ABI 不缓存） |
| 修改 | `insert(const_iterator, const T&)`、`insert(const_iterator, n, value)->iterator`、`insert(const_iterator, first, last)->iterator`、**`insert(const_iterator, tag<T>)->iterator`**、`emplace(const_iterator, 0~8 args)`、`erase(const_iterator)`、`erase(const_iterator, const_iterator)`、`push_back/push_front`（`const T&` 与 **`tag<T>`**）、`emplace_back/emplace_front`（0~8）、`pop_back/pop_front`、`resize(n)`（默认构造）、`resize(n, value)`、`clear` | ✔（位置参数均为 C++14 的 `const_iterator`） |
| 链表操作 | `splice(const_iterator, list&)`、`splice(const_iterator, list&, const_iterator)`、`splice(const_iterator, list&, const_iterator, const_iterator)`（含**自拼接**与区间边界）＋ tag 版重载（承载 `list&&`）；`remove/remove_if`、`unique/unique(pred)`、`merge(list&)/merge(list&, comp)` ＋ tag 版、`sort()/sort(comp)`、`reverse`、`swap` | ✔ |
| 比较/交换 | `== != < > <= >=`、自由 `swap` | ✔ |
| 迭代器稳定性 | 插入/删除（除被删元素）/splice/sort/merge/reverse 后，指向元素的迭代器与引用保持有效 | ✔（测试验证） |
| 异常安全 | 元素构造/拷贝抛异常不改变原链表、已分配节点归还；分配失败无泄漏 | ✔（测试验证） |

### 2.2 `cxx14::forward_list`

| 接口组 | 接口 | 状态 |
|---|---|---|
| 类型 | `value_type/allocator_type/size_type/difference_type/reference/const_reference/pointer/const_pointer/iterator/const_iterator` | ✔ |
| 构造 | 默认 / `explicit forward_list(const allocator_type&)` / `forward_list(n)` / `forward_list(n, value, alloc=…)` / range / copy / `copy+alloc` / **`tag<forward_list>` 移动** | ✔（initializer_list 构造不实现） |
| 析构/赋值 | `~forward_list` / `operator=(const forward_list&)` / **`operator=(const tag<forward_list>&)`** | ✔ |
| assign | `assign(n, value)` / `assign(first, last)`（含整数分派） | ✔ |
| 访问 | `before_begin/cbefore_begin`、`begin/end/cbegin/cend`、`empty/max_size/front` | ✔（单链表无 `size()`，与 std 一致） |
| 修改 | `insert_after(pos, const T&)`、`insert_after(pos, n, value)`、`insert_after(pos, first, last)`、**`insert_after(pos, tag<T>)`**、`emplace_after(pos, 0~8)`、`erase_after(pos)`/`erase_after(pos,last)`、`push_front`（`const T&` 与 **`tag<T>`**）、`emplace_front`（0~8）、`pop_front`、`resize(n)/resize(n,value)`、`clear` | ✔ |
| 链表操作 | `splice_after(pos, x)`、`splice_after(pos, x, i)`、`splice_after(pos, x, before, last)`（含自拼接/边界）＋ tag 版；`remove/remove_if`、`unique/unique(pred)`、`merge(x)/merge(x, comp)` ＋ tag 版、`sort()/sort(comp)`、`reverse`、`swap` | ✔ |
| 比较/交换 | `== != < > <= >=`、自由 `swap` | ✔ |
| 迭代器稳定性 | 插入/删除（除被删元素）/splice_after/sort/merge/reverse 后有效 | ✔（测试验证） |
| 异常安全 | 元素构造/拷贝抛异常不改变原链表、节点归还；分配失败无泄漏 | ✔（测试验证） |

## 3. 复杂度

| 操作 | list | forward_list |
|---|---|---|
| `size()` | O(n)（C++98 ABI 布局不缓存 size；C++11 ABI 才是 O(1)） | 不提供（O(n) 计数） |
| `front/back` | O(1) | O(1)（front） |
| 迭代器递增/递减 | O(1) | O(1)（仅递增） |
| `insert`/`erase`（已知位置） | O(1) | `insert_after`/`erase_after` O(1) |
| `push_front/push_back/pop_front/pop_back` | O(1) | `push_front/pop_front` O(1) |
| `splice` 整表/单元素 | O(1) | O(1) |
| `splice` 区间 | O(n)（C++98 无 size 缓存，需走区间计节点以更新 size） | O(n)（需走到区间终点） |
| 查找/按值删除 | O(n) | O(n) |
| `remove/remove_if/unique` | O(n) | O(n) |
| `merge` | O(n+m) | O(n+m) |
| `sort` | O(n log n)（链表归并） | O(n log n)（自底向上归并，重连节点） |
| `reverse` | O(n) | O(n) |
| `swap` | O(1) | O(1) |

## 4. 测试覆盖

### 4.1 `container_list_test.cpp`（1008 行）

1. **公开接口逐项断言**：构造族（默认/alloc/count/count+value/range/copy/tag move）、
   赋值（copy/tag）、assign、front/back、插入/删除、emplace 0~8、tag push/insert、
   resize/clear、remove/remove_if/unique、sort（含比较器）、reverse、merge（含比较器/
   tag）、splice 三种形式（含自拼接与边界）、swap、比较运算、双向与反向迭代。
2. **迭代器稳定性**：保存 10 个迭代器及元素地址，执行插入/删除/整表 splice/
   sort/merge/reverse 后逐项验证地址与值不变；删除某元素后其余迭代器仍有效。
3. **异常安全**：元素拷贝构造抛异常（push_back/区间 insert/resize）后链表大小不变、
   节点分配/释放配平、无泄漏；计数分配器验证 allocate/deallocate 平衡。
4. **move-only 元素**：私有拷贝 + tag 构造 + 多参构造类型，验证 emplace 0~8、
   tag push/insert、tag move 构造/赋值（O(1) 窃取）、splice/merge/sort/reverse/
   unique/remove 在 move-only 下可用。
5. **随机差分**：3000 步随机操作（push/pop/insert/erase/remove/unique/reverse/
   sort/resize/assign/splice 整表+单元素+区间、sorted merge、swap、clear、
   copy 构造）与 `std::list<int>` 逐项对照可观察行为（每步比较序列与大小）。
6. **C++14 口径接口（本轮新增）**：`cbegin/cend/crbegin/crend`；`insert`/`emplace`/
   `erase`/`splice` 的 `const_iterator` 位置参数与 `iterator` 返回值（含整数实参
   `insert(pos, 3, 77)` 仍走 n/value 语义）；`list(n)`/`resize(n)` 默认构造
   （`DefaultOnly` 只可默认构造、不可拷贝）；`list(const list&, alloc)`、
   `list(tag<list>, alloc)`（分配器相等 O(1) 窃取，`alloc_count` 不增长）；
   有状态分配器 `StatefulAlloc`（非 empty ⇒ `is_always_equal=false`）下
   tag+alloc 构造与 `operator=(tag<list>)` 的逐元素移动/赋值路径。

### 4.2 `container_forward_list_test.cpp`（814 行）

1. **公开接口逐项断言**：before_begin/cbefore_begin、insert_after/emplace_after 0~8、
   erase_after、push_front/emplace_front/pop_front、assign（含整数分派）/resize/clear、
   splice_after 三种形式（含自拼接与边界）、remove/remove_if/unique/merge/sort/
   reverse、比较运算、tag 入口。
2. **迭代器稳定性**：保存 10 个迭代器与地址，执行头部/尾部插入、insert_after、
   erase_after、splice_after、sort/merge/reverse 后逐项验证。
3. **异常安全**：push_front 拷贝抛异常/区间 insert_after 抛异常/resize 抛异常后
   无泄漏、计数分配器平衡。
4. **move-only 元素**：emplace_front/emplace_after 0~8、tag push/insert、
   tag move 构造/赋值、splice_after/sort/merge/reverse/unique/remove。
5. **随机差分**：3000 步随机操作（push/pop/insert_after/erase_after/remove/
   unique/reverse/sort/resize/assign/splice_after 整表+单元素+区间、sorted merge、
   clear、copy 构造）与 `std::list<int>` 模型逐项对照。

### 4.3 负向门禁（4 个，`src/tests/negative/`）

| 用例 | 规格 | 期望诊断 |
|---|---|---|
| `neg_container_list_copy_moveonly.cpp` | `list<M>` 拷贝构造要求元素可拷贝（M 拷贝构造私有） | `is private`（GCC4.4 落在声明处，NEG-LINE 指向私有声明） |
| `neg_container_list_emplace9.cpp` | emplace 仅 0~8 元定长重载；9 元必须无匹配 | `no matching function` |
| `neg_container_forward_list_emplace9.cpp` | forward_list 同上（emplace_after 9 元） | `no matching function` |
| `neg_container_list_insert_std_iterator.cpp` | 不能混用 `std::list` 迭代器 | `no matching function` |

## 5. el6 双编译器验证数据

> 按当时流程约定（历史）：**pad 与开发机不编译/运行**，全部编译、运行、测试在 el6
> 执行（g++ 4.4.7 默认、GCC 9.1.1 `/usr/local/bin/g++-9`，无 CMake，统一用
> `src/tools/el6_ci.py` 做 ctest 等价门禁；g++-9 无 sanitizer 运行库，用
> valgrind-3.8.1 替代）。测试按 CMake INTERFACE 参数编译：
> `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include`（0 警告硬门禁）。
>
> 本轮基线：pad `main` = `fd0fdc4`（已含 list/deque/vector/array/关联容器/
> adaptor 等）。本分支 `feat/container-forward-list-cxx14` 基于该基线提交，
> 只替换 `forward_list.hpp`、扩充 `container_forward_list_test.cpp`、更新本文档。

### 5.1 ctest 等价门禁（`el6_ci.py`，基线 51 自测 / 79 负向）

| 门禁 | g++ 4.4.7 | g++ 9.1.1 |
|---|---|---|
| 自测（`src/tests/*.cpp`，51 个） | **PASS 51/51，警告 0** | **PASS 51/51，警告 0** |
| negative_tests（79 项） | **PASS 79/79** | **PASS 79/79** |
| layout_guard（公开面布局） | **PASS**（布局合规） | **PASS** |
| port_audit（移植保真度） | **PASS**（审计通过） | **PASS** |
| gcc_tests（GCC 原生测试集重放，cxx98 profile） | **PASS：137 项中 PASS 72、FAIL-LIB 0**、SKIP-TESTCXX11 32、SKIP-HARD 33 | **PASS：137 项中 PASS 72、FAIL-LIB 0**、SKIP-TESTCXX11 32、SKIP-HARD 33 |
| 汇总 | **结论：PASS** | **结论：PASS** |

说明：el6 g++ 4.4.7 的 gcc_tests 重放需要 `run_gcc_tests.py` 自带
`-fno-diagnostics-color`（GCC 4.4 不识别该选项，属**既有工具限制**，与本任务无关）；
本轮用只过滤该选项的 argv 包装脚本（`/tmp/cxx44.sh`，仍调用 g++ 4.4.7）跑通
137 项 → **PASS 72、FAIL-LIB 0**；直接 `--cxx g++` 时以 `--skip-gcc-tests` 跑
前四项门禁（历史快照：当时 51 自测 / 79 负向），结果为 51/51、警告 0、负向 79/79、layout/audit 通过；最终为 54 自测 / 84 负向。

### 5.2 本任务测试的分档与消毒器替代

| 项 | 结果 |
|---|---|
| `container_forward_list_test`（g++4.4.7 / GCC 9.1.1，`-O2 -Wall -Wextra -pedantic`） | 编译 **0 警告**；运行 **all checks passed**（含 3000 步随机差分、tag+allocator 构造、tag 版 splice_after/merge） |
| `container_forward_list_test` 行数 | 814 → **837 行**（新增 tag+allocator 构造与 tag 版 splice/merge 用例） |
| valgrind-3.8.1（el6 无 ASAN/UBSAN 运行库） | **ERROR SUMMARY: 0 errors**；`All heap blocks were freed -- no leaks are possible` |

### 5.3 基线与新旧实现对照

| 项 | 基线 main `fd0fdc4` | 本分支（forward_list 改 C++14 逐段拷贝） |
|---|---|---|
| 自测 | 51/51 PASS、0 警告 | **51/51 PASS、0 警告**（同一测试文件扩充后仍全绿） |
| 负向用例 | 79/79 PASS | **79/79 PASS** |
| layout_guard / port_audit / gcc_tests | 全绿 | **全绿**（gcc_tests：72 PASS / 0 FAIL-LIB，与基线一致） |
| `forward_list.hpp` | 1811 行（手工 C++98 重写版） | **2446 行（C++14 逐段拷贝改造版）** |
| 既有行为 | — | 公开接口/语义/异常安全/迭代器稳定性不变；list.hpp 与其它容器未动 |

### 5.4 本轮 C++14 口径统一的三端/工具证据（2026-11-27）

| 门禁 | 结果 |
|---|---|
| 本机 g++15.2，`gate-linux.sh --mode all --layout` | 自测 54/54（0 编译失败/0 运行失败）、负向 84/84、**C++14 差分 4/4**、布局通过；仅剩 23 处预存 move 测试告警（platform 基线） |
| el6 g++ 4.4.7（权威），self + neg | **自测 54/54 PASS、0 警告；负向（当时快照）84/84 PASS** → `GATE_RESULT: PASS` |
| el6 GCC 9.1.1，self + C++14 diff | **自测 54/54 PASS、0 警告；差分 4/4 PASS** |
| windows g++ 16.2（CMake Release） | `container_list_test` / `container_forward_list_test` 编译 **0 error 0 warning**；整体 build 失败仅因 platform 基线（`diamond_resource_test.cpp` 缺 `sys/socket.h`、`functional_hash.hpp` 17 处 `-Wlong-long`），与本任务无关 |
| probe_modes（clang++，C++98/11/14/17） | `list.hpp`/`forward_list.hpp` 0 错误 0 未登记告警（原 `list.hpp:1084 -Wc++20-extensions` 已消） |
| probe_headers / probe_include_order | `cxx14/container/list.hpp`、`forward_list.hpp` 均 PASS；include_order 的 52 FAIL 全部为 smart_ptr/ext_shim（他人模块） |
| C++14 差分根因 | 原 C++11 分支引用 `__make_move_if_noexcept_iterator`/`__alloc_on_copy`/`__alloc_on_move` 未定义 → 已由 `cxx14::move_if_noexcept` + `_M_move_assign` + 分配器契约落地，差分 2/4 → 4/4 |
| el6 双编译器 `el6_ci.py`（g++4.4.7 / GCC 9.1.1） | 两者均 **自测 54/54、警告 0、门禁全部通过、结论 PASS** |
| ASan / UBSan（g++15 手工） | `container_list_test`、`container_forward_list_test` 均 all checks passed、0 报告 |
| valgrind（本机 3.26） | 两测试 ERROR SUMMARY: 0 errors、无泄漏 |
| cxx-ci（main `e65f84b`） | **57/57 PASS**、build 0 警告（期间偶发失败为 vector `-O2` UB，归 vector 任务） |
| cxx-standardize `--check`（范围收窄后） | 2 个测试文件 changed 2 / failed 0（移植头不再纳入，按 lead 策略由其统一 apply） |
| cxx-audit all | compat 218 / cpd 139 为全仓基线口径（list.hpp 无新增命中）；tidy/asan/ubsan/debug 因 audit 的 cmake 源目录配置问题失败（工具/config 层，已以手工 sanitizer 补证） |

## 6. 边界与已知限制

1. **initializer_list 不实现**：C++98 无法模拟 `{...}` 列表初始化；多元素初始化用
   range 构造/assign 或 emplace 定长接口替代（与支撑层约定一致）。
2. **C++17 废弃接口不实现**：`allocator::construct/destroy/address/...` 等旧接口、
   以及不被容器使用的 C++17 新增/废弃接口一律不提供。
3. **分配器契约简化**（支撑层 task-22 约定）：不探测 `propagate_on_container_*` /
   `is_always_equal` / `select_on_container_copy_construction` 成员，恒按
   「不传播、copy 返回同值、swap 不触碰分配器」处理；分配器只需五件套
   `value_type/rebind/allocate/deallocate/max_size`。本轮为 `list.hpp` 的
   `__list_alloc_traits` 补齐了 GCC 风格的 `_S_propagate_on_copy_assign()` /
   `_S_propagate_on_move_assign()` / `_S_always_equal()` 只读访问面（取值即上面
   简化契约：propagate 恒 false、always_equal≈`is_empty`），供 `_M_move_assign`
   按 GCC C++14 判据分派；有状态分配器（非 empty）的不等路径已用 `StatefulAlloc` 实测。
4. **分配器相等检查**：`list` 的 splice/merge 走 GCC 的 `_M_check_equal_allocators`
   （不等则 abort，与 GCC C++98 行为一致）；`forward_list` 的 splice_after/merge
   按 GCC 6.4 源码不检查分配器相等（参考源同样不检查）。
5. **不支持 fancy pointer**：节点访问假定分配器 `pointer` 可隐式转换为节点指针
   （默认 `cxx14::detail::container::allocator` 及常规计数分配器均满足）；`pointer_traits`
   的 fancy pointer 路径未移植。
6. **`splice_after(pos, x, i)` 末元素防御**：std 前置条件要求 `++i` 可解引用；
   本实现对 `i` 为末元素（`++i == end()`）按 no-op 处理，避免误清空目标表（比
   GCC 6.4 源码更防御，不改变合法输入的语义）。
7. **`list::size()` 为 O(n)**：C++98 ABI 布局不缓存 size（`_GLIBCXX_USE_CXX11_ABI=0`），
   与 GCC 6.4 在 `-std=c++98` 下的行为一致；依赖 O(1) size 的代码需注意。
8. **allocator-aware 构造**（`uses_allocator`/`scoped_allocator_adaptor`）不实现。
9. **迭代器/引用稳定性**：除被删除元素外，list 的插入（不删除）与 forward_list 的
   insert_after/erase_after 均不使其它迭代器失效；sort/merge/reverse 只重连节点，
   元素地址与引用不变（测试验证）。
10. **C++11 `_GLIBCXX_USE_CXX11_ABI`、constexpr/noexcept/=delete/auto/decltype/
    using/range-for/`std::forward`**：按本库 C++98 约定改写或跳过（详见 §1）。
