# list/forward_list C++14 分支矩阵（GCC 6.4 → cxx14）

> 排版范围：手写代码；移植头保持 GCC 原文镜像（行号可按锚点 grep 复核）。
> 口径：按 `__cplusplus == 201402L` 求值每个 `#if/#elif` 选中分支；C++11 主分支/C++14 子分支保留并以
> cxx14 设施落地；C++98-only 回退与 C++17+ 跳过；现版等价项标注“等价/保留”。
- 生成日期：2026-11-27
- 依据源（只读，`ref/gcc-6.4/bits/`）：
  - `stl_list.h`（1964 行）、`list.tcc`（582 行）
  - `forward_list.h`（1420 行）、`forward_list.tcc`（499 行）
- 现版头（改造前）：`src/include/cxx14/container/list.hpp` 3289 行、`forward_list.hpp` 2446 行
- 回归基线 commit：`52e9f44`
- 统计命令与源文件计数一致：

```bash
cd ref/gcc-6.4/bits
grep -c '__cplusplus' stl_list.h list.tcc forward_list.h forward_list.tcc
# stl_list.h:35  list.tcc:9  forward_list.h:0  forward_list.tcc:0   （合计 44）
# “#if/#elif 总数”按 ^\s*#\s*(if|elif)\b 统计：
# stl_list.h:39  list.tcc:10  forward_list.h:0  forward_list.tcc:0
```

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 0. 总览

| 源文件 | 总行数 | #if/#elif 总数 | 含 __cplusplus 处数 | 保留 | 改写 | 跳过 | 等价(未改码) |
|---|---|---|---|---|---|---|---|
| `bits/stl_list.h` | 1964 | 39 | 35 | 2 | 21 | 3 | 9 |
| `bits/list.tcc` | 582 | 10 | 9 | 0 | 8 | 0 | 1 |
| `bits/forward_list.h` | 1420 | 0 | 0 | 0 | 0 | 0 | 0 |
| `bits/forward_list.tcc` | 499 | 0 | 0 | 0 | 0 | 0 | 0 |
| **合计** | **4465** | **49** | **44** | **2** | **29** | **3** | **10** |

- `list.hpp` 的 44 处 `__cplusplus` 条件已全部按 C++14 选中分支重排为单一代码路径：改造后
  `grep -c '#if __cplusplus' list.hpp` = 0（文件内仅剩 3 处解释性注释提及 `__cplusplus`），
  行数 3289 → 2961。
- **`forward_list.h/tcc` 是 C++11-only 实现**：GCC 6.4 的 forward_list 头没有任何
  `#if __cplusplus` 条件（其 C++98 保护写成顶层 `<forward_list>` 的 `c++0x_warning.h`，
  不在 `bits/` 内）。本项目已在 task-31 按“逐段拷贝 C++14 实现 + 设施替换”重做
  `forward_list.hpp`（tag move、0~8 元定长 emplace、aligned_storage、整数/迭代器分派），
  因此矩阵 2 行为空；本轮复核结论见 §2.3。
- 本轮直接修复的跨任务门禁项（lead 实跑发现的 probe/diff 根因，均落在 `list.hpp`）：
  1. **C++14 差分门禁 2/4 → 4/4**：原 `#if __cplusplus >= 201103L` 分支在 `-std=c++14` 下被选中，
     却引用未定义的 `cxx14::__make_move_if_noexcept_iterator` / `__alloc_on_copy` /
     `__alloc_on_move`；重排后这些设施分别由 `cxx14::move_if_noexcept` +
     `_M_move_assign(false_type)` 与分配器简化契约落地，`-std=c++11/14/17` 全部编译通过。
  2. **probe_modes（clang++）** 原 `list.hpp:1084` 的
     `[-Wc++20-extensions] use of function template name with no prior declaration ...`
     （未定义的 `__bool_constant<...>()`）随该分支删除而消失。

## 1. 逐条矩阵

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 1 | stl_list.h | 61-65 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支（`<initializer_list>`/`<bits/allocated_ptr.h>`/`<ext/aligned_buffer.h>`） | 跳过 | `list.hpp:178`（说明注释） | 不实现 initializer_list；allocated_ptr 的“构造失败回滚”由 `_M_create_node` 的 `__try/__catch` + variadic::construct 等价；aligned_buffer 由 `cxx14::aligned_storage` 替代。 |
| 2 | stl_list.h | 111-119 | `#if __cplusplus >= 201103L` | 真 | C++11 `_M_storage`（`__gnu_cxx::__aligned_membuf`） | 改写 | `list.hpp:239-249`（`_List_node`） | `__aligned_membuf<_Tp>` → `cxx14::aligned_storage<sizeof(_Tp), alignment_of<_Tp>::value>`，`_M_valptr` 用 reinterpret_cast（与 forward_list.hpp 的替换一致，矩阵 #2）。 |
| 3 | stl_list.h | 340-344 | `#if __cplusplus >= 201103L` | 真 | C++11 `_List_impl(_Node_alloc_type&&) noexcept` | 等价/保留 | `list.hpp:466`（`_List_impl(const _Node_alloc_type&)`） | 本库分配器简化契约：移动分配器 == 拷贝分配器，`const&` 重载等价；重复定义 `&&` 重载只会在 `-std=c++11+` 下二义。 |
| 4 | stl_list.h | 408-438 | `#if __cplusplus >= 201103L` | 真 | C++11 `_List_base(_List_base&&)`、`(_List_base&&, _Node_alloc_type&&)`、`_M_move_nodes` | 改写 | `list.hpp:1078`（`list(const tag<list>&)`）、`list.hpp:877`（`_M_steal_nodes`） | 节点窃取语义由 list 层 tag 移动构造 + `_M_steal_nodes` 落地（O(1) 接管、源表 `_M_init()` 置空、分配器随源表拷贝）；alloc-extended 版本见 #8。 |
| 5 | stl_list.h | 546-576 | `#if __cplusplus < 201103L` | 假（取 `#else`） | C++11 变参 `_M_create_node(_Args&&...)` | 改写 | `list.hpp:653`（1 元 `const value_type&`）、`list.hpp:674`+690+（0 元/tag/1~8 元定长重载） | 变参 → 0~8 元定长重载（allocator_traits::construct，异常即回收节点并重抛）；C++14 变参的 1 元实例化与保留的 `const value_type&` 重载等价。 |
| 6 | stl_list.h | 586-588 | `#if __cplusplus >= 201103L` | 真（仅异常规格） | `noexcept(is_nothrow_default_constructible<...>)` | 跳过 | `list.hpp:899`（`list()`） | 纯语法差异：C++98 无 noexcept，不模拟异常规格（不改变可观察行为）。 |
| 7 | stl_list.h | 599-639 | `#if __cplusplus >= 201103L` | 真 | C++11 `list(size_type, alloc)` 默认构造 + `list(size_type, const value_type&, alloc)` | 改写 | `list.hpp:926`、`list.hpp:938` | 拆成两个构造函数（C++98 回退的 `list(n, const value_type& = value_type())` 已删除）：`list(n)` 走 `_M_default_initialize`（只要求 DefaultConstructible，不再拷贝 `value_type()` 临时对象）。 |
| 8 | stl_list.h | 653-690 | `#if __cplusplus >= 201103L` | 真 | C++11 move ctor / initializer_list ctor / `list(const list&, alloc)` / `list(list&&, alloc)` | 改写 | move→`list.hpp:1078`（tag 载体）；`list.hpp:962`（copy+alloc）；`list.hpp:969`（tag+alloc）；initializer_list→跳过 | `list(list&&, const alloc&)`：分配器相等 O(1) 窃取，否则逐元素 `move_if_noexcept`（源表保留元素，GCC 语义）；initializer_list 构造无法在 C++98 模拟。 |
| 9 | stl_list.h | 702-719 | `#if __cplusplus >= 201103L` | 真 | C++11 区间构造（`_RequireInputIter` SFINAE） | 等价/保留 | `list.hpp:992` | C++98 无 SFINAE，用整数/迭代器标签分派（`__is_integer` + `_M_initialize_dispatch`）实现同一可观察语义：整数实参走 fill、迭代器走 range。 |
| 10 | stl_list.h | 739-771 | `#if __cplusplus >= 201103L` | 真 | C++11 `operator=(list&&)` + `operator=(initializer_list)` | 改写 | `list.hpp:1083`（`operator=(const tag<list>&)`）、`list.hpp:2187/2194`（`_M_move_assign` 双标签重载）；initializer_list→跳过 | 判据同 GCC：`propagate_on_move_assign() \|\| is_always_equal()` 走 O(1) 窃取，否则分配器相等退化为窃取、不等走逐元素 `move_if_noexcept` 赋值；分配器 propagate 面由 `__list_alloc_traits` 补齐。 |
| 11 | stl_list.h | 799-814 | `#if __cplusplus >= 201103L` | 真 | C++11 `assign(first, last)`（`_RequireInputIter`） | 等价/保留 | `list.hpp:1057` | 同 #9：整数/迭代器标签分派等价。 |
| 12 | stl_list.h | 816-827 | `#if __cplusplus >= 201103L` | 真 | C++11 `assign(initializer_list)` | 跳过 | `list.hpp:1066`（说明注释） | initializer_list 不实现（C++98 无法模拟），已在《容器_list_对齐.md》接口边界写明。 |
| 13 | stl_list.h | 906-942 | `#if __cplusplus >= 201103L` | 真 | C++11 `cbegin/cend/crbegin/crend` | 保留 | `list.hpp:1481/1490/1499/1508` | 四个函数逐行保留（Arduino/gcc4.4 可编译）；仅去掉 `noexcept` 纯语法。此前 list 缺失，与 vector/deque/forward_list 的 C++14 公开面不一致，本轮补齐。 |
| 14 | stl_list.h | 963-1001 | `#if __cplusplus >= 201103L` | 真 | C++11 `resize(n)` + `resize(n, const value_type&)` | 改写 | `list.hpp:1525/1544`（声明）、`list.hpp:2545/2557`（定义）、`list.hpp:2526`（`_M_default_append`） | 拆成两个重载：`resize(n)` 默认构造新增元素（`emplace_back()`，只要求 DefaultInsertable），`resize(n, x)` 拷贝；C++98 回退的 `resize(n, value_type = value_type())` 已删除。 |
| 15 | stl_list.h | 1059-1068 | `#if __cplusplus >= 201103L` | 真 | C++11 `push_front(value_type&&)` + 变参 `emplace_front` | 等价/保留 | `list.hpp:1108`（`push_front(const tag<value_type>&)`）、`list.hpp:1126+`（0~8 元 `emplace_front`） | 现版 C++98 扩展区已按 tag/定长重载落地，语义等价（tag 构造节点，不复制）。 |
| 16 | stl_list.h | 1100-1109 | `#if __cplusplus >= 201103L` | 真 | C++11 `push_back(value_type&&)` + 变参 `emplace_back` | 等价/保留 | `list.hpp:1100`（`push_back(const tag<value_type>&)`）、`list.hpp:1126+`（0~8 元 `emplace_back`） | 同 #15。 |
| 17 | stl_list.h | 1126-1170 | `#if __cplusplus >= 201103L` | 真 | C++11 变参 `emplace(const_iterator, ...)` + `insert(const_iterator, const value_type&)` | 改写 | `list.hpp:1685`（声明）、`list.hpp:2428`（定义）、`list.hpp:1126+`（定长 emplace） | 位置参数统一为 C++14 的 `const_iterator`（`_M_const_cast()` 取可写节点）；变参 emplace → 0~8 元定长重载。 |
| 18 | stl_list.h | 1172-1206 | `#if __cplusplus >= 201103L` | 真 | C++11 `insert(const_iterator, value_type&&)` + `insert(const_iterator, initializer_list)` | 改写 | rvalue→`list.hpp:1116`（`insert(const_iterator, const tag<value_type>&)`）；initializer_list→跳过 | tag 载体即 C++14 `T&&` 的 C++98 形态；initializer_list 版本跳过。 |
| 19 | stl_list.h | 1208-1244 | `#if __cplusplus >= 201103L` | 真 | C++11 `iterator insert(const_iterator, size_type, const value_type&)` | 改写 | `list.hpp:1708`（声明）、`list.hpp:2443`（定义） | 返回类型由 C++98 的 `void` 改为 C++14 的 `iterator`（返回首个插入元素，n==0 时返回 position 的 iterator）。 |
| 20 | stl_list.h | 1246-1289 | `#if __cplusplus >= 201103L` | 真 | C++11 `iterator insert(const_iterator, _InputIterator, _InputIterator)` | 改写 | `list.hpp:1729/1731`（声明）、`list.hpp:2456/2459`（定义）、`list.hpp:2110/2119`（`_M_insert_dispatch`） | 返回 iterator（空区间返回 position）；`_RequireInputIter` 约束用整数/迭代器标签分派替代，`insert(pos, 3, 5)` 仍走 n/value 语义。 |
| 21 | stl_list.h | 1307-1311 | `#if __cplusplus >= 201103L` | 真 | C++11 `erase(const_iterator)` | 改写 | `list.hpp:1751`（声明）、`list.hpp:2469`（定义） | 位置参数改为 `const_iterator`；返回“下一个元素”的 iterator。 |
| 22 | stl_list.h | 1332-1336 | `#if __cplusplus >= 201103L` | 真 | C++11 `erase(const_iterator, const_iterator)` | 改写 | `list.hpp:1772` | 同上（`erase` 循环 + `_M_const_cast`）。 |
| 23 | stl_list.h | 1392-1396 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&&)` | 改写 | `list.hpp:1831`（lvalue 真实体）、`list.hpp:1384`（tag<list> 载体） | 真实体参数改为 `const_iterator`；`list&&` 由 `tag<list>` 重载承载（节点重连，O(1)）；保留 C++14 允许的整表自 splice no-op 守卫。 |
| 24 | stl_list.h | 1410-1414 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&)` 转发 list&& | 等价/保留 | `list.hpp:1384` | lvalue 形态直接以真实体实现（原 GCC 的转发写法在 C++98 无 move），可观察语义一致。 |
| 25 | stl_list.h | 1416-1441 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&&, const_iterator)` | 改写 | `list.hpp:1863`、`list.hpp:1387`（tag 载体） | 单元素 splice：位置/迭代器均改 `const_iterator`；自拼接边界（pos==i / pos==++i）沿用 GCC。 |
| 26 | stl_list.h | 1458-1472 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&, const_iterator)` 转发 | 等价/保留 | `list.hpp:1387` | 同 #24。 |
| 27 | stl_list.h | 1474-1507 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&&, const_iterator, const_iterator)` | 改写 | `list.hpp:1897`、`list.hpp:1390`（tag 载体） | 区间 splice：参数改 `const_iterator`；`_M_distance`/size 保持 C++98 无 size 缓存布局的现实现。 |
| 28 | stl_list.h | 1524-1542 | `#if __cplusplus >= 201103L` | 真 | C++11 `splice(const_iterator, list&, const_iterator, const_iterator)` 转发 | 等价/保留 | `list.hpp:1390` | 同 #24。 |
| 29 | stl_list.h | 1611-1621 | `#if __cplusplus >= 201103L` | 真 | C++11 `merge(list&&)` + `merge(list&)` 转发 | 改写 | `list.hpp:1988`（lvalue 声明）、`list.hpp:1394`（tag 载体） | lvalue 真实体按 GCC 控制流保留（`_M_check_equal_allocators`、异常时 size 回滚）；`merge(list&&)` 由 tag 重载承载。 |
| 30 | stl_list.h | 1636-1649 | `#if __cplusplus >= 201103L` | 真 | C++11 `merge(list&&, comp)` + `merge(list&, comp)` 转发 | 改写 | `list.hpp:2007`、`list.hpp:1398`（tag 载体） | 同 #29。 |
| 31 | stl_list.h | 1698-1702 | `#if __cplusplus >= 201103L` | 真 | C++11 `_M_initialize_dispatch` 内 `emplace_back(*__first)` | 改写 | `list.hpp:2059` | 按选中分支改为 `emplace_back(*__first)`；`*__first` 为左值时经 const& 构造，与 `push_back(*__first)` 语义等价。 |
| 32 | stl_list.h | 1714-1726 | `#if __cplusplus >= 201103L` | 真 | C++11 `_M_default_initialize` + `_M_default_append` 声明 | 保留 | `list.hpp:2074`、`list.hpp:2082` | 内容逐行保留为实际编译代码（此前被 `__cplusplus` 屏蔽，C++98 只走 fill 路径），供 #7/#14 新语义使用。 |
| 33 | stl_list.h | 1757-1774 | `#if __cplusplus < 201103L` | 假（取 `#else`） | C++11 变参 `_M_insert(iterator, _Args&&...)` | 等价/保留 | `list.hpp:2145` | 内部助手只用于 `push_*` 左值路径；C++14 变参的 1 元实例化即此 `const value_type&` 重载。多元素 emplace 走 0~8 元 `_M_create_node` + 直接 hook，不经过 `_M_insert`。 |
| 34 | stl_list.h | 1783-1787 | `#if __cplusplus >= 201103L` | 真 | C++11 `_Node_alloc_traits::destroy(alloc, ptr)` | 改写 | `list.hpp:2161`（`_M_erase`） | destroy 改走 allocator_traits（自定义分配器 destroy 钩子生效）；C++98 回退的 `_Destroy` 直接 `~T()` 已删除。 |
| 35 | stl_list.h | 1805-1837 | `#if __cplusplus >= 201103L` | 真 | C++11 `_M_move_assign(list&&, true_type/false_type)` | 改写 | `list.hpp:2187/2194` | `true_type`：清空后 `_M_steal_nodes` O(1) 接管（`__alloc_on_move` 在 propagate=false 契约下为 no-op）；`false_type`：分配器相等退化窃取，不等逐元素 `move_if_noexcept` 赋值（源表保留元素）。 |
| 36 | list.tcc | 75-79 | `#if __cplusplus >= 201103L` | 真 | C++11 `_Node_alloc_traits::destroy(alloc, val)` | 改写 | `list.hpp:2417`（`_M_clear`） | 同 #34。 |
| 37 | list.tcc | 84-96 | `#if __cplusplus >= 201103L` | 真 | C++11 变参 `emplace(const_iterator, _Args&&...)` 的 out-of-line 定义 | 改写 | `list.hpp:1126+`（类内 0~8 元定长 emplace） | 变参定义删除，语义由类内定长重载落地（位置参数 const_iterator）。 |
| 38 | list.tcc | 101-105 | `#if __cplusplus >= 201103L` | 真 | C++11 `insert(const_iterator, const value_type&)` 定义签名 | 改写 | `list.hpp:2428` | out-of-line 定义签名统一为 `const_iterator`。 |
| 39 | list.tcc | 113-145 | `#if __cplusplus >= 201103L` | 真 | C++11 `insert(const_iterator, n, value)` + `insert(const_iterator, first, last)` out-of-line 定义 | 改写 | `list.hpp:2443`、`list.hpp:2456/2463` | 两者均返回 iterator；区间版走 `_M_insert_dispatch` 整数/迭代器分派。 |
| 40 | list.tcc | 150-154 | `#if __cplusplus >= 201103L` | 真 | C++11 `erase(const_iterator) noexcept` 定义签名 | 改写 | `list.hpp:2469` | 签名改 `const_iterator`，去掉 noexcept 纯语法。 |
| 41 | list.tcc | 207-262 | `#if __cplusplus >= 201103L` | 真 | C++11 `_M_default_append` + `resize(n)` + `resize(n, x)` 定义 | 改写 | `list.hpp:2526`、`list.hpp:2545`、`list.hpp:2557` | `_M_default_append` 逐行保留（emplace_back + 异常回滚 pop_back）；C++98 回退的单 `resize(n, value_type)` 定义已删除。 |
| 42 | list.tcc | 271-284 | `#if __cplusplus >= 201103L` | 真 | C++11 拷贝赋值分配器传播（`_S_propagate_on_copy_assign` + `__alloc_on_copy`） | 等价/保留 | `list.hpp:2569`（`operator=(const list&)` 注释说明） | 本库分配器简化契约：`propagate_on_container_copy_assignment` 恒 false ⇒ C++14 选中分支恒为 no-op；现版直接 `_M_assign_dispatch` 与 C++14 语义一致（等价/保留，避免引用不存在的 `__alloc_on_copy`）。 |
| 43 | list.tcc | 373-377 | `#if __cplusplus >= 201103L` | 真 | C++11 `merge(list&&)` 定义签名 | 改写 | `list.hpp:2665`（`merge(list&)` 真实体）+ `list.hpp:1394`（tag 载体） | out-of-line 定义签名改为 lvalue 真实体，语义与 C++14 `merge(list&&)` 一致（节点重连，源表清空）。 |
| 44 | list.tcc | 420-424 | `#if __cplusplus >= 201103L` | 真 | C++11 `merge(list&&, comp)` 定义签名 | 改写 | `list.hpp:2708` + `list.hpp:1398`（tag 载体） | 同 #43。 |

> 说明：`stl_list.h` 另有 4 个 `#if _GLIBCXX_USE_CXX11_ABI` 条件块（`_M_inc_size/_M_dec_size/_M_get_size/
> _M_set_size` 的 size 缓存布局）与 `list.tcc` 的 1 个同类块；它们不含 `__cplusplus`，按本轮口径
> “C++17+/ABI 相关 → 跳过”，现版继续使用 `_GLIBCXX_USE_CXX11_ABI=0`（无 size 缓存，`size()` 为
> O(n)）布局，`#if 0` 注释保留以便追溯。这些不计入上表 44 处。

## 2. 未决/风险

### 2.1 已消解

1. **C++14 差分门禁（原 2/4 失败）**：`list.hpp` 的 C++11 分支引用
   `__make_move_if_noexcept_iterator` / `__alloc_on_copy` / `__alloc_on_move` 未定义，`-std=c++14`
   选中即编译失败。重排后 4/4 通过（`container_deque_cxx14_diff`、
   `container_vector_array_diff` 等经 `container.hpp` 间接包含 list 头，此前被同一根因带崩）。
2. **probe_modes（clang++）list 相关告警**：原 `list.hpp:1084`
   `[-Wc++20-extensions]`（未定义 `__bool_constant<...>()`）消失；改造后
   `probe_modes.py --cxx clang++` 输出中 `container/list.hpp`、`forward_list.hpp` 0 错误
   0 未登记告警（C++98/11/14/17 × 伞头 + 54 自测）。
3. **clang++ `-std=c++98` 测试告警**：`container_list_test.cpp` / `container_forward_list_test.cpp`
   的 `-Wbind-to-temporary-copy`（`MoveOnly(-1)` 临时绑定 const&）用
   `#if defined(__clang__) #pragma clang diagnostic ignored` 局部抑制并注释理由，未弱化断言。

### 2.2 明确跳过（能力边界）

1. `initializer_list` 相关 4 处（矩阵 #1/#8/#12/#18）：C++98 无法模拟，接口文档写明边界。
2. `noexcept` / `constexpr` / `auto` / `decltype` / `= default` 等纯语法（#6 及残余分支内写法）：
   不模拟，不改变可观察行为。
3. **分配器简化契约**（沿用支撑层，见 `detail/container/allocator.hpp`）：`propagate_on_container_*`
   恒 false、`is_always_equal` 用 `is_empty` 近似 ⇒ 有状态分配器的“传播”分派在 C++14 与现版一致；
   有状态且不相等时的逐元素移动路径已实现并用 `StatefulAlloc` 实测（`test_cxx14_interfaces`）。
4. 节点 size 缓存（`_GLIBCXX_USE_CXX11_ABI=1` 布局）跳过：`size()` 保持 O(n)，与现版基线一致。

### 2.3 forward_list 复核结论（本轮无需改码）

- 源 `forward_list.h`(1420)/`forward_list.tcc`(499) **0 处 `__cplusplus` 条件**：GCC 6.4 的
  forward_list 是 C++11-only 实现；本项目 task-31 已按“逐段拷贝 C++14 源 + 设施替换”重做
  （tag move/splice_after/merge、0~8 元定长 emplace_after/emplace_front、`aligned_storage`、
  `pointer_traits` 简化、整数/迭代器分派替代 `_RequireInputIter`），故 C++14 口径已天然满足。
- 本轮复核动作：`grep -c '__cplusplus' forward_list.hpp` = 1（仅文件头注释）；`-std=c++98/11/14/17`
  × clang++/g++ 编译无错误、无本文件告警；probe_modes 报告中 `forward_list.hpp` 相关项 0 错误
  0 未登记告警；`container_forward_list_test` 全绿。
- 唯一改动：`container_forward_list_test.cpp` 增加 clang++ C++98 的 `-Wbind-to-temporary-copy`
  局部抑制（见 §2.1.3）。

### 2.4 三端/probe 门禁现状（2026-11-27 实跑）

| 门禁 | 结果 |
|---|---|
| 本机 g++15 `gate-linux.sh --mode all --layout` | 自测 54/54 编译+运行通过、负向 84/84、**C++14 差分 4/4**（改造前 2/4）、布局通过；仅剩 23 处预存 `-Wmismatched-new-delete`（5 个 move 测试，platform 任务基线） |
| el6 g++ 4.4.7（权威老编译器，`gate-linux.sh`） | 自测 **54/54 PASS，0 警告**；负向（当时快照）84/84 PASS** → `GATE_RESULT: PASS` |
| el6 GCC 9.1.1 | 自测 **54/54 PASS，0 警告**；**C++14 差分 4/4 PASS**（`--cxx g++-9 --mode diff`） |
| windows g++ 16.2（CMake Release） | `container_list_test` / `container_forward_list_test` **编译 0 error 0 warning**；整体 BUILD_RC=1 仅来自 platform 基线：`diamond_resource_test.cpp: sys/socket.h` 缺失（1 fatal error）与 `functional_hash.hpp` 17 处 `-Wlong-long`，均非本任务文件；platform 修复后方可跑 ctest |
| probe_modes（clang++，C++98/11/14/17 × 伞头 + 54 自测） | `container/list.hpp`、`forward_list.hpp` **0 错误 0 未登记告警**；仓库级剩余 26 FAIL 全部来自 `deque.hpp:2338`（deque 任务）等他人文件 |
| probe_headers（88 项） | `cxx14/container/list.hpp`、`cxx14/container/forward_list.hpp` 均 **PASS**；全仓 5 FAIL 与 list 无关 |
| probe_include_order（3919 项） | 52 FAIL 全部为 smart_ptr/ext_shim 混合包含（他人模块），**无 list/forward_list 项** |
| C++14 差分（根因修复验证） | 4/4 通过；原 `__make_move_if_noexcept_iterator`/`__alloc_on_copy`/`__alloc_on_move` 未定义引用已消除 |
| ASan / UBSan（g++15 手工，`-fsanitize=address` / `undefined`，`-O1 -g`） | `container_list_test`、`container_forward_list_test` 均 **all checks passed，0 报告** |
| valgrind（本机 3.26，`--leak-check=full`） | 两个测试 **ERROR SUMMARY: 0 errors、All heap blocks were freed** |

### 2.5 工具链门禁（cxx_tools，pad main 7276790 起提供 config/）

| 工具 | 结果 | 说明 |
|---|---|---|
| `cxx_tools.ci -c config/ci.toml`（main `e65f84b` 上终跑） | **57/57 PASS**，build 0 警告 | 期间偶发 `container_vector_test` 失败（已知 vector `-O2` UB，归 vector 任务，修复未在 pad/main），重跑即绿；非本任务回归 |
| `cxx_tools.standardize -c config/standardize.toml --check`（main `e65f84b` 收窄范围后） | 我改动的 2 个测试文件 processed 2 / changed 2 / **failed 0**；diff 在 `build/standardize/standardize.diff` | 新范围 `paths=["src/src","src/tests","example"]`：`src/include/cxx14/**` 移植头保持 GCC 原文排版不再纳入；测试文件的排版差异按 lead 策略只 `--check`，全局由其统一 `--apply` |
| `cxx_tools.audit -c config/audit.toml all`（main `4f2afb7` 修复后重跑） | **compat 218 条**、**tidy 7910 警告 / 0 error（55 文件）**、**cpd 139 组**（三项全仓基线）；asan/ubsan/debug **构建成功**；asan-test 57/57 PASS；ubsan-test 56/57（失败 1 = `container_set_test.cpp:219` reference binding to null pointer，属 set 任务） | ① compat：`list.hpp` 仅 3 条 `nested_class`（既有 GCC 结构，非本轮新增）；② tidy：`list.hpp` / `forward_list.hpp` **本身 0 条 warning**（仅他人告警中的 note 帧引用）；③ cpd：`list.hpp` 属全仓 139 组/50 文件基线；④ asan/ubsan/debug 构建成功（`src/smoke`）；工具报 asan-test/ubsan-test “ctest 0 用例”是顶层 `CMakeLists.txt` 缺 `enable_testing()`（用例注册在 `build/<variant>/src/CTestTestfile.cmake`），已改为在 `build/audit-{asan,ubsan}/src` 直接跑 ctest：**ASan 57/57 PASS**；UBSan 唯一失败为 set 任务用例 |

## 3. 复核命令

```bash
# 依据源统计（44 处）
cd ref/gcc-6.4/bits && grep -c '__cplusplus' stl_list.h list.tcc forward_list.h forward_list.tcc

# 现版头确认 0 个 __cplusplus 条件分支（仅注释提及）
grep -c '#if __cplusplus' wt/list/src/include/cxx14/container/list.hpp   # 0
grep -c '__cplusplus'     wt/list/src/include/cxx14/container/list.hpp   # 3（注释）

# (a) 本机门禁（自测 + 负向 + C++14 差分 + 布局）
bash scripts/gate-linux.sh --repo wt/list --cxx g++ --out logs/list-dev/gate-final --jobs 4 --mode all --layout
# 结果：自测 54 TU 全部编译/运行通过；负向（当时快照）84/84；差分 4/4；布局通过；
#       唯一未过项 = 预存 23 处 move 测试告警（platform 任务基线）

# (b) probe 家族（list/forward_list 相关项 0 错误 0 未登记告警）
cd wt/list/src
python3.11 tools/probe/probe_modes.py --repo . --cxx clang++ --jobs 4
python3.11 tools/probe/probe_include_order.py --repo . --cxx g++ --cxx clang++
python3.11 tools/probe/probe_headers.py --repo .

# (c) el6 g++ 4.4.7 权威门禁（实跑结果：self 54/54 0 警告 PASS；neg 84/84 PASS）
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/list/src/ el6:/tmp/cxx14-work-list/src/
scp -F $HOME/.ssh/config scripts/gate-linux.sh el6:/tmp/gate-linux.sh
ssh -F $HOME/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-list --cxx g++ --out /tmp/gate-list-dev --jobs 4 --mode self'
ssh -F $HOME/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-list --cxx g++ --out /tmp/gate-list-dev-neg --jobs 4 --mode neg'
# el6 新增 GCC 9.1.1：自测 54/54 0 警告 PASS；C++14 差分 4/4 PASS
ssh -F $HOME/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-list --cxx g++-9 --out /tmp/gate-list-dev-g9diff --jobs 4 --mode diff'
# el6 双编译器 el6_ci.py 全量门禁（lead 要求）
ssh -F $HOME/.ssh/config el6 'cd /tmp/cxx14-work-list && /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4'
ssh -F $HOME/.ssh/config el6 'cd /tmp/cxx14-work-list && /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'

# (d) windows g++ 16.2（实跑：list/forward_list TU 0 error 0 warning；失败项为 platform 基线）
bash scripts/win-sync.sh wt/list list-feat-cxx14-list
ssh -F $HOME/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/list-feat-cxx14-list"'

# (e) 工具链门禁（pad main 7276790 起提供 config/）
PYTHONPATH=/home/yxl/桌面/cxx14-work/tools/cxx_tools/src python3.11 -m cxx_tools.ci -c config/ci.toml
PYTHONPATH=/home/yxl/桌面/cxx14-work/tools/cxx_tools/src python3.11 -m cxx_tools.audit -c config/audit.toml all
PYTHONPATH=/home/yxl/桌面/cxx14-work/tools/cxx_tools/src python3.11 -m cxx_tools.standardize -c config/standardize.toml --check \
  src/include/cxx14/container/list.hpp src/include/cxx14/container/forward_list.hpp \
  src/tests/container_list_test.cpp src/tests/container_forward_list_test.cpp
```

> 三端与工具结果见 §2.4 与 `logs/list-dev/`（gate-baseline/gate-1/gate-2、probe-*.log、
> win-build.log、el6 输出）。
