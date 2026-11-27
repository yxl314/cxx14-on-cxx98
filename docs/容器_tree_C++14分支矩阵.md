# tree C++14 分支矩阵（GCC 6.4 → cxx14）

> 口径：按 `__cplusplus == 201402L` 求值每个 `#if/#elif` 选中分支；C++11 主分支 /
> C++14 子分支保留并以 cxx14 设施落地；C++98-only 回退与 C++17+ 跳过；现版等价项
> 标注“等价/保留”（本轮未改码，附等价论证与现版行号）。
>
> - 生成日期：2026-11-27
> - 依据源：`src/third_party/gcc-6.4/include/c++/6/bits/stl_tree.h`（2396 行，与
>   `/home/yxl/桌面/cxx14-work/ref/gcc-6.4/bits/stl_tree.h` 逐字节一致）
> - 现版头：`src/include/cxx14/detail/container/tree.hpp`（**2844 行**；改造前 2222 行）
> - 回归基线 commit：`52e9f44`（本轮工作分支 `feat/cxx14-tree` 的起点）
> - 命名空间：`cxx14::detail::container`；类名/成员名/算法保留 GCC 原名

## 0. 总览

| 源文件 | 总行数 | #if/#elif 总数 | 含 __cplusplus 处数 | 保留 | 改写 | 跳过 | 等价(未改码) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `bits/stl_tree.h` | 2396 | 33 | 33 | 0 | 12 | 4 | 17 |

合计 33 处（统计命令，均在仓库根执行）：

```bash
grep -c '__cplusplus' src/third_party/gcc-6.4/include/c++/6/bits/stl_tree.h
# 33
grep -cE '^[[:space:]]*#[[:space:]]*(if|elif)\b' src/third_party/gcc-6.4/include/c++/6/bits/stl_tree.h
# 33（本文件 33 个 #if/#elif 全部含 __cplusplus，且均为顶层、互不嵌套）
```

口径说明（计数定义）：

- **保留**：选中分支的代码已原样存在于现版、本轮零改动。此项为 0 —— 现版 tree.hpp
  原本取的是 `#if __cplusplus < 201103L` 的 C++98 回退路径，C++11/C++14 分支代码在
  现版中不存在，故要么改写落地、要么以等价形态存在（后者计入“等价(未改码)”）。
- **改写**：本轮实际改码，按 C++14 选中分支语义用 cxx14 设施落地。
- **跳过**：C++98-only 回退路径、纯 C++11 语法糖的无效分支、以及项目已知边界
  （透明查找），在 §2 写明理由与风险。
- **等价(未改码)**：现版取的不是字面上的选中分支，但逐条论证语义等价，本轮不为
  形式重写制造回归。

## 1. 逐条矩阵

行区间为 1-based，覆盖 `#if` → `#endif`；落地位置给可 grep 的锚点（函数/类名 +
行号）。`cxx14` 头行号均指改造后的 `src/include/cxx14/detail/container/tree.hpp`。

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | bits/stl_tree.h | 68-70 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`#include <ext/aligned_buffer.h>`） | 跳过 | — | 该头只供 `__gnu_cxx::__aligned_membuf` 使用；C++98 无此 ext 头。节点值存储的等价落地见 #3。 |
| 2 | bits/stl_tree.h | 76-78 | `#if __cplusplus > 201103L` | 真 | #if：C++14 子分支（定义 `__cpp_lib_generic_associative_lookup`） | 跳过 | — | 透明查找（N3657）的 feature-test 宏，与 #4/#15 同一子分支；属项目已知边界，见 §2.1。 |
| 3 | bits/stl_tree.h | 142-162 | `#if __cplusplus < 201103L` | 假 → 取 #else | #else：C++11 主分支（`__gnu_cxx::__aligned_membuf<_Val> _M_storage`） | 等价(未改码) | tree.hpp:481-500（`struct _Rb_tree_node` / `_Val _M_value_field` / `_M_valptr()`；等价论证注释 485-490） | 现版保留 C++98 分支的 `_Val _M_value_field` + `cxx14::addressof`。C++98 无 aligned_storage/alignof；节点由分配器原始内存 + 值字段 placement new 使用，对齐由成员类型自身保证，节点整体从不构造/析构 —— 与 aligned_membuf 可观察行为等价（详见 §2.2）。 |
| 4 | bits/stl_tree.h | 348-357 | `#if __cplusplus > 201103L` | 真 | #if：C++14 子分支（`__has_is_transparent` trait） | 跳过 | — | 透明查找的 SFINAE 探测设施，与 #15 配套；见 §2.1。 |
| 5 | bits/stl_tree.h | 393-395 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_Reuse_or_alloc_node` 复制构造 `= delete`） | 改写 | tree.hpp:1128-1136 | C++98 等价：private 声明、不定义（复制/赋值即链接错误），语义等价（节点池句柄不可复制）。 |
| 6 | bits/stl_tree.h | 402-406 | `#if __cplusplus < 201103L` | 假 → 取 #else | #else：C++11 主分支（`operator()(_Arg&& __arg)` + `_GLIBCXX_FORWARD`） | 等价(未改码) | tree.hpp:1152-1163（`_Reuse_or_alloc_node::operator()`；说明注释 1156-1158） | 现版 `operator()(const _Arg&)`：该 functor 在本库只被复制/插入路径以左值调用，等价于 C++14 `_Arg&&` 在左值实参下的实例化；tag/rvalue 语义由公共容器层 tag 入口承担。 |
| 7 | bits/stl_tree.h | 468-472 | `#if __cplusplus < 201103L` | 假 → 取 #else | #else：C++11 主分支（`_Alloc_node::operator()(_Arg&&)`） | 等价(未改码) | tree.hpp:1216-1225（`_Alloc_node::operator()`；说明注释 1218-1219） | 同 #6（`_Alloc_node` 只用于复制构造/拷贝赋值路径，全部以左值调用）。 |
| 8 | bits/stl_tree.h | 511-570 | `#if __cplusplus < 201103L` | 假 → 取 #else | #else：C++11 主分支（variadic `_M_construct_node`/`_M_create_node` + 显式节点析构） | 改写 | tree.hpp:52-100（宏 `CXX14_TREE_NODE_CTOR_0..8`）、1260-1284（展开处）、1280-1284（`_M_destroy_node`） | 落地 0~8 元定长重载：节点内就地构造 value_type（emplace 不再产生临时对象再拷贝），异常时释放节点后重抛。两处等价差异：C++14 的 `::new(__node) _Rb_tree_node<_Val>`（启动 aligned_membuf 生命周期）省去；`_M_destroy_node` 只销毁 value（C++98 布局下节点析构会二次析构 value 成员，C++14 里节点析构对 aligned_membuf 是平凡空操作）。 |
| 9 | bits/stl_tree.h | 610-615 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_Rb_tree_impl(comp, _Node_allocator&&)`） | 改写 | tree.hpp:1324-1333 | 落地 `_Rb_tree_impl(const _Key_compare&, const cxx14::tag<_Node_allocator>&)`；本库分配器为 C++98 简化契约的无状态五件套，“移动分配器”等价为拷贝构造。 |
| 10 | bits/stl_tree.h | 753-787 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_(_Arg&&)`、`_M_insert_node`、`_M_insert_lower(_Arg&&)`、`_M_insert_equal_lower(_Arg&&)`、`_M_insert_lower_node`、`_M_insert_equal_lower_node` 声明） | 改写 | tree.hpp:1466-1522（声明与 node 直插三助手定义） | 新增 `_M_insert_node`/`_M_insert_lower_node`/`_M_insert_equal_lower_node`（emplace 直构路径）；`_Arg&&` 形参坍缩为 `const value_type&`（等价，理由见 #6/#20）。 |
| 11 | bits/stl_tree.h | 840-870 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（allocator-extended ctor ×2 + move ctor ×3） | 改写 | tree.hpp:1651-1704 | 落地 5 个构造：`_Rb_tree(const allocator_type&)`、`_Rb_tree(const _Rb_tree&, const allocator_type&)`、`_Rb_tree(const cxx14::tag<_Rb_tree>&)`、`(tag<_Rb_tree>, const allocator_type&)`、`(tag<_Rb_tree>, tag<_Node_allocator>)`。移动实现见 #16/#17。 |
| 12 | bits/stl_tree.h | 932-1009 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_unique/_M_insert_equal/_M_insert_unique_/_M_insert_equal_` 的 `_Arg&&` 声明 + emplace variadic ×4） | 改写 | tree.hpp:1758-1790（insert 声明）、268-418（emplace 宏定义）、1800-1816（展开处） | `_Arg&&` → `const value_type&`（等价）；emplace variadic → 0~8 元定长重载（唯一/重复 × 普通/hint 四形态）。 |
| 13 | bits/stl_tree.h | 1027-1058 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（erase 返回 iterator，DR 130 / LWG 2059） | 改写 | tree.hpp:1824-1848 | `iterator erase(iterator)` / `iterator erase(const_iterator)` 返回被删元素的后继；`_GLIBCXX_ABI_TAG_CXX11` 去掉。 |
| 14 | bits/stl_tree.h | 1062-1080 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（区间 erase 返回 iterator） | 改写 | tree.hpp:1849-1856 | 按 C++14 分支只保留 `const_iterator` 形参（iterator 经 `_Rb_tree_const_iterator` 隐式转换进入），返回 `__last`。 |
| 15 | bits/stl_tree.h | 1123-1238 | `#if __cplusplus > 201103L` | 真 | #if：C++14 子分支（透明查找 `_M_find_tr/_M_count_tr/_M_lower_bound_tr/_M_upper_bound_tr/_M_equal_range_tr`） | 跳过 | — | 需要公共 map/set 暴露异质查找重载 + 透明比较器；项目既有结论：functional 层不提供透明仿函数、map/set 头明确不实现（`docs/容器_set_对齐.md` §2.9、`docs/容器_map_对齐.md` §2、`docs/待办事项.md` §2 已知边界）。见 §2.1。 |
| 16 | bits/stl_tree.h | 1244-1276 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`operator=(_Rb_tree&&)`、`_M_assign_unique/_M_assign_equal`、`_M_move_data/_M_move_assign` 声明） | 改写 | tree.hpp:1898-1932 | 落地 `operator=(const cxx14::tag<_Rb_tree>&)` + 2 个元素级重建助手 + 4 个移动数据/赋值助手声明；编译期策略常量 `_Move_storage` 见 tree.hpp:1112-1116。 |
| 17 | bits/stl_tree.h | 1334-1472 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（上述声明的定义） | 改写 | tree.hpp:2026-2145（`_M_move_data` ×2、`_M_move_assign` ×2、`_M_assign_unique/_M_assign_equal`、`operator=(tag)`） | C++98 落地：lambda → `_Alloc_node`/`_Reuse_or_alloc_node`；`std::move_if_noexcept` → 复制；`std::true_type/false_type` → `cxx14::`；`std::__alloc_on_move` 省略（本库分配器不传播 = 等价死代码）；`is_always_equal` 用 `cxx14::bool_constant` 编译期分派。自移动赋值 C++14 为未指定行为，本库落地为幂等 no-op（防御性补强，公共容器层已先自检）。 |
| 18 | bits/stl_tree.h | 1483-1497 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（copy assignment 的 allocator 传播分支：`_S_propagate_on_copy_assign`/`__alloc_on_copy`） | 改写（等价化简） | tree.hpp:2005-2009（等价省略说明注释） | 本库 `allocator_traits` 采用 C++98 简化契约：`propagate_on_container_copy_assignment` 恒 `false_type`、无 `__alloc_on_copy`，该分支恒不执行 → 等价省略（若将来支持 allocator 传播需同步恢复）。 |
| 19 | bits/stl_tree.h | 1516-1520 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_` 的 `template<typename _Arg, typename _NodeGen>` 行） | 等价(未改码) | tree.hpp:2149-2155（`_M_insert_` 定义） | `_Arg` 模板参数坍缩为 `const value_type&`：本库插入入口一律以左值调用（见 #20）。 |
| 20 | bits/stl_tree.h | 1524-1528 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_` 形参 `_Arg&& __v`） | 等价(未改码) | tree.hpp:2152-2156 | 现版 `const _Val& __v` 与 C++14 分支在左值实参下的实例化一致；右值/tag 插入在公共容器层以 tag 入口落地为拷贝（map/set 头文档化）。 |
| 21 | bits/stl_tree.h | 1545-1547 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_lower` 的 `template<typename _Arg>` 行） | 等价(未改码) | tree.hpp:2169-2176 | 同 #19。 |
| 22 | bits/stl_tree.h | 1550-1554 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_lower(_Arg&&)` 形参） | 等价(未改码) | tree.hpp:2172 | 同 #20。 |
| 23 | bits/stl_tree.h | 1570-1572 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_equal_lower` 的 `template<typename _Arg>` 行） | 等价(未改码) | tree.hpp:2187-2194 | 同 #19。 |
| 24 | bits/stl_tree.h | 1575-1579 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_equal_lower(_Arg&&)` 形参） | 等价(未改码) | tree.hpp:2190 | 同 #20。 |
| 25 | bits/stl_tree.h | 1875-1877 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_unique` 的 `template<typename _Arg>` 行） | 等价(未改码) | tree.hpp:2485-2492 | 同 #19。 |
| 26 | bits/stl_tree.h | 1881-1885 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_unique(_Arg&&)` 形参） | 等价(未改码) | tree.hpp:2488 | 同 #20。 |
| 27 | bits/stl_tree.h | 1904-1906 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_equal` 的 `template<typename _Arg>` 行） | 等价(未改码) | tree.hpp:2506-2513 | 同 #19。 |
| 28 | bits/stl_tree.h | 1909-1913 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_equal(_Arg&&)` 形参） | 等价(未改码) | tree.hpp:2509 | 同 #20。 |
| 29 | bits/stl_tree.h | 1983-1987 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_unique_(hint, ...)` 的 template 头） | 等价(未改码) | tree.hpp:2579-2585 | 同 #19。 |
| 30 | bits/stl_tree.h | 1991-1995 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（其形参 `_Arg&& __v`） | 等价(未改码) | tree.hpp:2582 | 同 #20。 |
| 31 | bits/stl_tree.h | 2065-2069 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（`_M_insert_equal_(hint, ...)` 的 template 头） | 等价(未改码) | tree.hpp:2653-2659 | 同 #19。 |
| 32 | bits/stl_tree.h | 2073-2077 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（其形参 `_Arg&& __v`） | 等价(未改码) | tree.hpp:2656 | 同 #20。 |
| 33 | bits/stl_tree.h | 2091-2239 | `#if __cplusplus >= 201103L` | 真 | #if：C++11 主分支（node 直插三助手定义 + `_M_emplace_{unique,equal,hint_unique,hint_equal}` variadic 定义） | 改写 | tree.hpp:1472-1522（三助手）、1525-1600（四条共用插入路径 `_M_emplace_*_node`）、1800-1816（0~8 入口展开） | 四个 emplace 路径先在节点内就地构造 value_type，再按唯一/重复 × 普通/hint 定位插入；判重命中或定位抛异常时回收节点，控制流与 C++14 源逐行一致。C++14 的类外 variadic 定义落地为类内 0~8 定长 inline（宏生成，类外定义的样板由宏 `CXX14_TREE_EMPLACE_n` 承担）。 |

## 2. 未决 / 风险

### 2.1 跳过项：C++14 透明查找（#2/#4/#15）

- **理由（引用既有结论）**：透明查找依赖 ① C++14 透明比较器（`less<>` / `is_transparent`）——
  本库 functional 层明确不提供透明仿函数（`docs/容器基础设施.md` §6 相关约束；`docs/容器_set_对齐.md`
  §2.9 原文：“它依赖 C++14 透明比较器（`less<>`）与 tree/hashtable 的 `_M_*_tr` 内部，本库
  functional 层明确不提供透明仿函数”）；② 公共 `map/set/multimap/multiset` 需暴露
  `find/lower_bound/upper_bound/equal_range/count(const _Kt&)` 重载——这些头不在本任务写范围内，
  且 `docs/容器_map_对齐.md` §2 / `docs/容器_set_对齐.md` §2.9 已把
  “C++14 透明查找”固化为**有意的子集边界**（`docs/待办事项.md` §2 的已知边界清单亦列入
  “透明查找”）。tree 单方面实现 `_M_*_tr` 是死代码，且会引入 `__void_t`/`is_transparent`
  探测设施（C++98 无表达式 SFINAE 探测，支撑层未提供）。
- **风险**：C++14 用户写 `set<int, less<>>::find(long)` / `map<string, int, less<>>::find(const char*)`
  会编译失败（项目有意边界，公开容器层同样不提供）。**不影响 C++14 常规公开面**；现有 54 个
  自测、负向、差分用例均不依赖该子分支。判定“跳过”不会引入运行时回归。
- **复核锚点**：tree.hpp 中无 `_M_find_tr`/`_M_lower_bound_tr`/`__has_is_transparent`/
  `__cpp_lib_generic_associative_lookup` 字样。

### 2.2 等价项：节点值存储（#3，C++14 用 `__aligned_membuf`）

- C++98 无 `alignof`/`aligned_storage`，也不应包含 `ext/aligned_buffer.h`（#1 跳过）。
  现版落地为节点内嵌 `_Val _M_value_field` + 分配器原始内存 + placement new：
  - 对齐：由 `_Val` 成员自身对齐保证（对 over-aligned 用户类型同样成立）；
  - 生命周期：节点对象本身从不构造/析构，只对值字段 placement new / 显式 destroy；
    C++14 aligned_membuf 的“节点壳构造/析构”在本布局下是平凡空操作，故省去（#8）；
  - 与同库其它节点容器（`list.hpp` 的 `_Tp _M_data`、`hashtable_policy.hpp` 的
    `_Value _M_value_field`）口径一致。
- **风险**：严格按 C++ 对象模型，对“节点壳未构造就写 `_M_parent/_M_left/_M_right`”属
  C++98 分支既有的实现手法（GCC 自己的 C++98 分支同样如此），不是本轮新引入；三端编译器
  （g++ 4.4.7 / 15.2 / 16.2、clang++）+ valgrind 实测无异常。若未来引入
  `alignof(_Val) > alignof(max_align_t)` 且编译器不给成员自然对齐的类型，需改回对齐缓冲方案。

### 2.3 等价项：插入入口 `_Arg&&` → `const value_type&`（#6/#7/#19-32）

- C++14 分支的 `_Arg&&` + `std::forward` 承担“左值拷贝 / 右值移动”双形态；本库 C++98
  无右值引用，tag 移动只在**容器级**（`tag<map>` / `tag<list>` …）与**元素级 tag 构造**处
  落地。tree 的插入入口在本库只被公共容器以左值调用（`insert(const value_type&)`、
  `insert(tag<value_type>)` 内部 `tag.get()` 取左值），故 `const value_type&` 与 C++14 分支
  左值实例化等价。
- **风险 / 已知边界**：① 不支持真正的右值元素插入（`insert(value_type&&)` 在本库=拷贝，
  map/set 头已文档化）；② 依赖“元素可拷贝”的 insert 路径对 move-only 元素类型不可用
  （C++98 语义限制；容器级 tag 移动 O(1) 不受影响）；③ emplace 0~8 元上限
  （`CXX14_TREE_EMPLACE_0..8`），>8 元 emplace 无重载——沿用全库既有约定。

### 2.4 其它落地差异（均已在代码注释标注）

1. `std::__alloc_on_move` / `std::__alloc_on_copy` 与 allocator 传播 traits：本库支撑层
   `allocator_traits` 的 C++98 简化契约固定“不传播”，相关分支为死代码 → 等价省略（#18）；
   若未来支持传播，需在 tree.hpp 同步恢复。
2. 自移动赋值（`_Rb_tree& = cxx14::move(self)`）：C++14 为未指定行为；本库落地为幂等
   no-op（防御性补强），公共容器层的 tag 赋值已先做自检，可观察语义不变（#17）。
3. `_GLIBCXX_ABI_TAG_CXX11`、`constexpr`、`noexcept` 条件表达式、`=delete`、`nullptr`、
   `using` 别名：按 C++98 语法改写（`throw()` / private 声明不定义 / `0`）。
4. C++17 node handle/take/merge/insert_return_type、C++20 contains：不在本文件源分支内，
   按要求继续不实现（公共容器层文档化）。

## 3. 复核命令与回归证据

> 本节记录本轮（`feat/cxx14-tree`，已 rebase 到 `pad/main = 4f2afb7`）实际执行的
> 三端门禁、cxx_tools（ci/audit/standardize）、probe 家族与 valgrind 证据；命令均可
> 复现。基线噪声（与本改动无关的既有失败）单列在 §3.6。

### 3.1 三端门禁（命令 + 结果）

```bash
# (a) 本机 g++ 15.2：自测 + 负向 + C++14 差分 + 布局
cd /home/yxl/桌面/cxx14-work
bash scripts/gate-linux.sh --repo wt/tree --cxx g++ --out logs/tree-dev/gate-local-3 \
     --jobs 4 --mode all --layout
# 结果：自测 54/54 运行通过（0 编译失败）；container_tree_test 0 警告 RUN_OK；
#       负向 84/84；布局 PASS。整体 GATE_RESULT: FAIL(2) —— 两项均为基线噪声（§3.6）：
#       23 处 move_* 警告（platform 任务）+ 2/4 C++14 diff 失败（list.hpp 的 C++14
#       分支引用 __gnu_cxx::__aligned_membuf 等未定义符号，list 任务）。

# (b) el6 g++ 4.4.7：self + neg（bash 门禁）
rsync -az --delete -e "ssh -F ~/.ssh/config" wt/tree/src/ el6:/tmp/cxx14-work-tree-dev/src/
scp -F ~/.ssh/config scripts/gate-linux.sh el6:/tmp/gate-linux.sh
ssh -F ~/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-tree-dev --cxx g++ --out /tmp/gate-tree-dev --jobs 4 --mode self'
ssh -F ~/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-tree-dev --cxx g++ --out /tmp/gate-tree-dev-neg --jobs 4 --mode neg'
# 结果：自测 54/54、0 警告、GATE_RESULT: PASS；负向 84/84、GATE_RESULT: PASS。

# (c) el6 双编译器权威门禁：el6_ci.py（g++ 4.4.7 + g++-9.1.1）
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-tree-dev && /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4'
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-tree-dev && /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'
# 结果：g++ 4.4.7：自测 54/54、警告 0、门禁全部通过（PASS）；
#       g++ 9.1.1 ：自测 54/54、警告 0、门禁全部通过（PASS）。

# (d) windows g++ 16.2（CMake Release + warning 口径）
bash scripts/win-sync.sh wt/tree tree-dev-feat
ssh -F ~/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/tree-dev-feat"'
# 结果：errors 1 / warnings 17 —— 与 main 基线逐条一致（diamond_resource_test.cpp
# 的 sys/socket.h 致命错误 + functional_hash.hpp 的 17 处 -Wlong-long），
# 均为 platform 任务已知基线；tree 相关 TU 0 error。
```

### 3.2 cxx_tools（提交前要求：ci 必过、audit 全量如实、standardize 只 --check）

```bash
cd wt/tree
CXXTOOLS=/home/yxl/桌面/cxx14-work/tools/cxx_tools
PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.ci -c config/ci.toml
PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.audit -c config/audit.toml all
PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.standardize -c config/standardize.toml --check \
    src/include/cxx14/detail/container/tree.hpp src/tests/container_tree_test.cpp
```

| 工具 | 结果 |
| --- | --- |
| `cxx-ci`（clean→configure→build→test，57 项 ctest） | **57/57 通过（PASS）**；另有一次复跑命中 `container_vector_test` 的 `vector<bool>(n)` 未清零**既有基线 bug**（§3.5，vector 任务范围，时好时坏），非 tree 回归 |
| `cxx-audit all`（全量 8 项） | 整体 FAIL，明细见下；**tree 无自身新增项** |
| `cxx-standardize --check`（2 个改动文件） | `processed: 2, failed: 0`（tidy 无失败）；`changed: 2` 为 clang-format 差异（按 lead 统一策略本轮不 `--apply`，全局排版由 lead 合并后一次性执行） |

cxx-audit 全量明细（如实记录）：

| 检查 | 结果 | 说明 |
| --- | --- | --- |
| compat | FAIL：246 条命中 | **全仓既有基线**：规则集合（nested_class/cxx11/variadic_template 等）对移植代码的 GCC 结构普遍命中；tree.hpp 仅 3 条 `nested_class`（`_Reuse_or_alloc_node`/`_Alloc_node`/`_Rb_tree_impl`，C++98 合法且为保留 GCC 结构所必需） |
| tidy | FAIL：55 文件、**0 个错误**、6974 个警告、3 条命令失败 | 全仓既有基线。tree.hpp 自身 **0 条直接 warning**（19 处出现均为其它测试 `bugprone-exception-escape` 的 `note:` 调用链）；container_tree_test.cpp 有 2 条 style 级建议，均为**原有代码**（`misc-include-cleaner` 直接包含、`readability-container-size-empty`）。3 条命令失败是 **clang-tidy-22 自身崩溃**（SIGBUS/SIGSEGV，NoLintDirectiveHandler/RenamerClangTidyCheck 栈），非代码错误 |
| cpd | FAIL：135 组重复，最大 526 tokens / 83 行，涉及 49 文件 | 全仓既有基线（同一 GCC 源码族的模板结构必然相似）；tree.hpp 被计入多组（如 `_M_insert_*`、迭代器 operator++ 等 GCC 同构代码），属设计保留的预期结果 |
| asan / ubsan / debug | **BUILT** | 三个变体均构建成功（产物 `build/audit-*/src/smoke`） |
| asan-test / ubsan-test | FAIL：`ctest 没有找到任何测试（0 个用例）` | **基础设施问题**（非代码失败）：顶层 `CMakeLists.txt` 未调用 `enable_testing()`，`ctest` 在 build 根目录找不到 `src/` 子目录注册的用例；直接进入 `build/audit-asan/src`、`build/audit-ubsan/src` 运行 ctest 见 §3.3。建议 main 的顶层 CMakeLists 增加 `enable_testing()`（已报 lead） |

### 3.3 sanitizer 测试（绕开上述 ctest 工作目录问题，直接执行）

```bash
cd wt/tree/build/audit-asan/src && ctest --output-on-failure
# 57/57 通过（100%），含 container_tree_test（emplace 直构/移动/erase 返回值新路径）

cd wt/tree/build/audit-ubsan/src && ctest --output-on-failure
# 55/57 通过；2 项失败均为既有基线（§3.6）：
#   container_set_test:219 —— 测试代码故意 `*reinterpret_cast<int*>(0)` 绑引用
#     （类型别名检查），main 基线同样报同一 UBSan 错误；
#   container_vector_test —— vector<bool>(n) 未清零的既有 bug（§3.5），非 UBSan 报错。
```

结论：ASan 下全部自测 57/57 干净；UBSan 下 tree 相关用例（container_tree_test、
map/multimap/set/multiset）全部通过，无 tree 代码的 UBSan 报告。

### 3.4 probe 家族（只验 tree 及下游）

```bash
cd wt/tree/src
python3.11 tools/probe/probe_headers.py --repo . --cxx g++ --cxx clang++
# tree.hpp PASS；map/multimap/set/multiset/unordered_* PASS；88 项中 FAIL 5 项
# 全部为 deque.hpp builtin 告警基线（deque 任务），无一项与 tree 相关
python3.11 tools/probe/probe_include_order.py --repo . --cxx g++ --cxx clang++
# 3919 项中 FAIL 52 项，全部为 vector.hpp/array.hpp 缺 <stdexcept>（length_error）
# 等既有基线，无一项与 tree 相关
python3.11 tools/probe/probe_modes.py --repo . --cxx clang++
# 220 项中 FAIL 104 项，告警全部来自 deque.hpp:2338 的
# __has_trivial_destructor deprecated（clang++ 21/22，既有基线）；tree.hpp 自身 0 告警
```

### 3.5 基线 bug 证据：`vector<bool>(n)` 未清零（与 tree 无关）

症状：`container_vector_test:973  CHECK(h.size() == 8 && !h[0])` 偶发/时好时坏。
最小复现（只包含 `cxx14/container/vector.hpp`，不含 tree 相关头）：

```cpp
cxx14::vector<bool> h(8);      // 标准语义：8 个 false
// 实测（同一二进制多次运行）：h[0]=0, h[1]=1, h[7]=1 —— 分配的字未清零
```

根因（vector 任务范围）：`vector.hpp:2172` 的 `explicit vector(size_type __n)` 只调用
`_M_initialize(__n)`（vector.hpp:2533，仅分配字、不填充），而 GCC 6.4 C++14 分支的
同名构造是委托给 `vector(__n, false, __a)`（`stl_bvector.h:586-589`），由值构造清零。
main 基线与本分支上该复现**完全相同**（`logs/tree-dev/vector_bool_bug_evidence.log`），
已确认是 vector 的既存缺陷（lead 已指派 vector-dev，`fe69a3f` 待入 main），
不是 tree.hpp 改造引入。tree.hpp 与该测试 TU 唯一交集是 `container.hpp` 聚合包含，
未实例化任何 `_Rb_tree` 代码，无运行时影响。

### 3.6 基线噪声清单（均有 main 对照证据，非 tree 回归）

| # | 现象 | 归属 |
| --- | --- | --- |
| 1 | 23 处 `-Wmismatched-new-delete`（move_* 5 个测试） | platform 任务（`move.hpp`） |
| 2 | 2/4 C++14 diff 失败（deque/vector_array diff TU 编译失败于 `list.hpp` C++14 分支的 `__gnu_cxx::__aligned_membuf` 等未定义符号） | list 任务 |
| 3 | windows：1 fatal（`sys/socket.h`）+ 17×`-Wlong-long` | platform 任务 |
| 4 | `container_vector_test` 时好时坏（`vector<bool>` 未清零） | vector 任务（§3.5，待 `fe69a3f`） |
| 5 | `container_set_test:219` UBSan null reference（测试自身故意构造） | 测试/负向基线（main 同） |
| 6 | cxx-audit：compat 246 / tidy 6974 警告 + 3 条 clang-tidy-22 崩溃 / cpd 135 组 | 全仓既有基线（工具首次接入项目，待统一收敛） |
| 7 | cxx-audit asan-test/ubsan-test 报 0 用例 | 顶层 CMakeLists 缺 `enable_testing()`（基础设施，已报 lead） |

### 3.7 tree 测试计数变化

本轮在**不删现有用例**的前提下给 `src/tests/container_tree_test.cpp` 增补 4 组断言
（文件 250 → 423 行；同一 TU，自测用例总数仍 54、ctest 57 项不变）：
① erase 返回 iterator（位置/区间/const_iterator）；
② tag 移动构造/移动赋值（O(1) 接管、源置空、自移动幂等）+ 分配器扩展构造；
③ 有状态分配器（`is_always_equal=false`）覆盖移动的 false_type 分支；
④ emplace 就地构造计数（构造 1 次/拷贝 0 次、唯一键重复回收节点、emplace 构造抛异常不泄漏）。
改造前 emplace 走"构造临时 `value_type` 再拷贝插入"（拷贝 ≥1），④ 是该口径变化的直接回归。

### 3.8 valgrind

```bash
valgrind --error-exitcode=9 --leak-check=full -q /tmp/tree_test   # container_tree_test（-O2）
# 0 error / 0 leak（含新增 emplace 直构、移动构造/赋值、异常路径）
```
