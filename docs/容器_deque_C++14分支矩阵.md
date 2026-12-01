# deque C++14 分支矩阵（GCC 6.4 → cxx14）

> 排版范围：手写代码；移植头保持 GCC 原文镜像（行号可按锚点 grep 复核）。
> 口径：按 `__cplusplus == 201402L` 求值每个 `#if/#elif` 选中分支；C++11 主分支/C++14 子分支保留并以 cxx14
> 设施落地；C++98-only 回退与 C++17+ 跳过；现版等价项标注“等价/保留”。
>
> - 生成日期：2026-11-27（Asia/Shanghai）
> - 依据源：`ref/gcc-6.4/bits/stl_deque.h`（2283 行）+ `ref/gcc-6.4/bits/deque.tcc`（1096 行），
>   来源为 GCC 6.4 libstdc++（`src/third_party/gcc-6.4/include/c++/6/bits/`）
> - 现版头：`src/include/cxx14/container/deque.hpp`（改造前 3286 行 → 本轮 3480 行）
> - 回归基线 commit：`52e9f44`（main；自测 54 TU 编译/运行 0 失败、负向 84/84、布局守卫通过；
>   23 个 move 测试警告与 diff 的 list.hpp 阻塞为已知他人基线问题，见 §2）
> - 本轮任务：task-3（`deque.hpp 按 C++14 口径统一`），分支 `feat/cxx14-deque`

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 0. 总览

统计命令（两个源文件逐字复核，行数/处数可复现）：

```bash
grep -c '__cplusplus' ref/gcc-6.4/bits/stl_deque.h    # 30
grep -c '__cplusplus' ref/gcc-6.4/bits/deque.tcc      # 13
grep -nE '^\s*#\s*elif' ref/gcc-6.4/bits/stl_deque.h ref/gcc-6.4/bits/deque.tcc   # 无输出
```

- 两个源文件的 `__cplusplus` 条件**全部是 `#if`，没有一处 `#elif`**；因此 “`#if/#elif` 总数 = 含
  `__cplusplus` 处数 = 43”，逐条矩阵共 **43 行**（stl_deque.h 30 + deque.tcc 13），与 grep 计数一致。
- 非 `__cplusplus` 的条件**不在**矩阵内，仅列在此处备查：`stl_deque.h` 的 `#ifndef _STL_DEQUE_H`（头保护）、
  `#ifndef _GLIBCXX_DEQUE_BUF_SIZE`（缓冲区大小宏开关，移植为常量 512）；`deque.tcc` 的
  `#ifndef _DEQUE_TCC`（头保护）。三者均无 C++14/17 分支语义。
- 处置分类定义（互斥、合计 43）：
  - **保留**：C++14 选中分支已由现版以 cxx14 设施实现（tag move / 定长 emplace / 支撑层 trait 等），
    本轮复核后**不改码**；
  - **改写**：本轮为实现 C++14 口径而**新增或调整**了落地实现（行号以本轮 HEAD 为准）；
  - **等价(未改码)**：现版取的是 C++98 `#else` 分支写法，但可观察语义与 C++14 选中分支等价
    （简化分配器契约/无元素移动/C++98 语法限制所致），标注**不改码**；
  - **跳过**：C++98-only 回退、C++17+、`initializer_list`（全库约定不实现）或依赖分配器传播/元素移动
    等 C++98 无法模拟的设施，不落地，写明理由。

| 源文件 | 总行数 | `#if/#elif` 总数 | 含 `__cplusplus` 处数 | 保留 | 改写 | 跳过 | 等价(未改码) |
|---|---|---|---|---|---|---|---|
| bits/stl_deque.h | 2283 | 30 | 30 | 13 | 8 | 4 | 5 |
| bits/deque.tcc | 1096 | 13 | 13 | 5 | 2 | 2 | 4 |
| **合计** | **3379** | **43** | **43** | **18** | **10** | **6** | **9** |

本轮 10 条“改写”对应的代码增量（按源分支归类）：

1. 构造族按 C++14 拆分：`deque(n,alloc)` 走新增 `_M_default_initialize()`（默认构造），
   `deque(n,value,alloc)` 走 `_M_fill_initialize`；新增 allocator 扩展拷贝构造。
2. `resize(n)` → 新增 `_M_default_append()`（尾部就地默认构造，零临时/零拷贝）。
3. `shrink_to_fit()` → 新增 `_M_shrink_to_fit()`（前/后容量判断 + `__shrink_to_fit_aux` 拷贝-交换）。
4. 计数/区间 `insert` 返回 `iterator` 并补 `const_iterator` 位置重载（C++14 签名）。
5. clang 兼容：`_M_destroy_data` 的 `__has_trivial_destructor` 按编译器分档（见 §2 第 1 条）。

## 1. 逐条矩阵

行区间为 1-based，覆盖 `#if` 到对应 `#endif` 整块；`C++14 求值`列为条件在 `__cplusplus == 201402L` 下的真假，
`选中分支`列为最终生效的分支（真→`#if` 分支，假→`#else` 分支）。“落地位置”给可 grep 的类/函数名 + 现版头行号。

| # | 源文件 | 行区间 | `#if/#elif` 条件原文 | C++14 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 1 | stl_deque.h | 62–64 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`#include <initializer_list>` | 跳过 | — | 只引入头文件、无运行语义；`initializer_list` 构造/赋值/插入按全库约定不实现（C++98 无法模拟），故该分支整体跳过 |
| 2 | stl_deque.h | 108–124 | `#if __cplusplus < 201103L`（else L114–123） | 假 | C++11 主分支：`pointer_traits` + `__ptr_to`/`__iter` 定义迭代器类型别名 | 等价(未改码) | deque.hpp:426–431 `_Deque_iterator`（`_Elt_pointer=_Tp*`、`_Map_pointer=_Tp**`）；1052–1061 类内 iterator/const_iterator 别名 | 简化分配器契约（支撑层 `allocator_traits` 不暴露 `pointer` 别名，`pointer` 恒为 `_Tp*`）下与 GCC 的 `__ptr_to<_Tp>` 等价 |
| 3 | stl_deque.h | 413–445 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：deque 迭代器专用 `move`/`move_backward` 重载的声明 + 内联定义 | 跳过 | —（见说明里的 C++98 等价物） | 服务于 C++11 的 `__uninitialized_move_*`/`move_iterator`；C++98 无元素移动，搬移统一走 `__deque_detail::__uninitialized_move_a`（deque.hpp:152–176，按 GCC 同名语义以拷贝实现、异常回滚），故不提供 deque 迭代器 `move` 重载 |
| 4 | stl_deque.h | 465–471 | `#if __cplusplus < 201103L`（else L469–470） | 假 | C++11 主分支：`_Ptr`/`_Ptr_const` 取分配器 `pointer`/`const_pointer` | 等价(未改码) | deque.hpp:430–431（`_Elt_pointer`/`_Map_pointer` 用 `_Tp*`/`_Tp**`）；1060–1061（`const_iterator` 的 `_Ptr` 为 `const _Tp*`） | 同 #2：简化契约下 `pointer ≡ _Tp*`、`const_pointer ≡ const _Tp*`，别名取值等价 |
| 5 | stl_deque.h | 504–537 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_Deque_base` 移动构造族（`false_type`/`true_type` 分派、`is_always_equal`、allocator 扩展） | 保留 | deque.hpp:1489–1493 `deque(const cxx14::tag<deque>&)`：`_Base(alloc,0)`（相当于 true_type 分支的 `_M_initialize_map(0)`）+ `_M_swap_data` O(1) 接管 | C++14 的 `deque(deque&&)` 以 tag 载体落地；allocator 扩展移动构造属已知缺口（见 #10 与 §2 第 4 条） |
| 6 | stl_deque.h | 565–572 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_Deque_impl(_Deque_impl&&) = default;` + `_Deque_impl(_Tp_alloc_type&&) noexcept` | 保留 | deque.hpp:793–816 `_Deque_impl` 的 C++98 构造 + `_M_swap_data` | tag 移动不移动 `_Deque_impl` 本身，而是交换 4 个指针；allocator 无状态（简化契约）下无 moved-from 状态需要构造，语义等价 |
| 7 | stl_deque.h | 633–654 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_Deque_base::_M_move_impl()`（复制/清空 allocator 后非抛出 swap） | 保留 | deque.hpp:1489–1493 tag 移动构造 | 简化契约下 allocator 拷贝无副作用、无 moved-from 状态，等价于“空 map + swap impl”，故不引入 `_M_move_impl` |
| 8 | stl_deque.h | 833–835 | `#if __cplusplus < 201103L` | 假 | 无（C++14 下 `#if` 假且无 `#else`，整块为空） | 跳过 | — | C++14 口径下该块不产生任何代码；C++98 的 SGI 概念检查宏也未移植，符合口径 |
| 9 | stl_deque.h | 894–934 | `#if __cplusplus >= 201103L`（else L920–934） | 真 | C++11 主分支：`explicit deque(size_type, const allocator_type& = …)`（`_M_default_initialize`）+ `deque(size_type, const value_type&, const allocator_type& = …)`（`_M_fill_initialize`） | **改写（本轮）** | deque.hpp:1109–1129 两个构造；2297 `_M_default_initialize()` 声明；2790–2814 定义（`__deque_detail::__uninitialized_default_a`，deque.hpp:196–213） | 现版此前取 C++98 `#else` 单构造 `deque(n, value=value_type(), alloc)`（1 次临时 + n 次拷贝）。本轮按 C++14 拆分：`deque(n)`/`deque(n,alloc)` 默认构造 n 次、零拷贝；`deque(n,v)` 保持填充。`deque(n,alloc)` 为新增接口 |
| 10 | stl_deque.h | 950–999 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：move ctor、copy+alloc ctor、move+alloc ctor、initializer_list ctor | **改写（本轮，部分跳过）** | deque.hpp:1489–1493 tag move ctor（既有）；1146–1151 新增 `deque(const deque&, const allocator_type&)`；initializer_list / allocator 扩展移动构造跳过 | move ctor→tag 载体；copy+alloc 按 GCC 实现新增（与 vector/list 一致）；`deque(deque&&, alloc)` 未实现（C++98 无右值引用 + 简化分配器契约，且 vector 亦无此重载），initializer_list 构造按约定不实现 |
| 11 | stl_deque.h | 1016–1033 | `#if __cplusplus >= 201103L`（else L1023–1033） | 真 | C++11 主分支：range ctor 加 `std::_RequireInputIter` 约束、内部 `__false_type()` 分派 | 等价(未改码) | deque.hpp:1170–1176 range ctor；2241–2255 `_M_initialize_dispatch`（整型/迭代器双分派） | C++98 不允许函数模板默认模板实参，`_RequireInputIter` 无法照搬；现版保留整型-迭代器 `is_integral` 分派，对合法实参的重载决议与结果与 C++14 一致（`deque(2,5)` 仍按填充） |
| 12 | stl_deque.h | 1053–1087 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：move assignment + initializer_list 赋值 | 保留 | deque.hpp:1495–1501 `operator=(const cxx14::tag<deque>&)`（`clear()+swap`）；2628–2649 copy `operator=` 主体 | tag 形态等价 `_M_move_assign1(true_type)` 的 swap+clear；`_M_move_assign1/2`、`_M_replace_map`（#30）在简化契约下不需要；initializer_list 赋值跳过 |
| 13 | stl_deque.h | 1115–1129 | `#if __cplusplus >= 201103L`（else L1121–1129） | 真 | C++11 主分支：`assign(range)` 加 `_RequireInputIter` 约束 | 等价(未改码) | deque.hpp:1223–1229 `assign(first,last)`；2309–2316 `_M_assign_dispatch` | 同 #11：`_Integral` 分派对合法实参等价 |
| 14 | stl_deque.h | 1131–1146 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`assign(initializer_list)` | 跳过 | — | `initializer_list` 不实现（全库约定）；迭代器区间 `assign` 已覆盖等价用途 |
| 15 | stl_deque.h | 1224–1259 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`cbegin/cend/crbegin/crend` | 保留 | deque.hpp:1507–1526 | 现版已实现 4 个接口（仅去 `noexcept`），本轮复核不改 |
| 16 | stl_deque.h | 1272–1336 | `#if __cplusplus >= 201103L`（else L1314–1336） | 真 | C++11 主分支：`resize(n)`（`_M_default_append`）+ `resize(n,x)` | **改写（本轮）** | deque.hpp:1332–1341 `resize(size_type)`；1337–1345 `resize(size_type, const value_type&)`；2816–2838 `_M_default_append` 定义；2541 声明 | 现版此前 `resize(n)` 先构造临时 `value_type()` 再走 fill 插入；本轮改为 GCC C++14 的 `_M_default_append`（尾部就地默认构造 + 异常销毁新节点），零临时/零拷贝，强保证不变 |
| 17 | stl_deque.h | 1338–1343 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`shrink_to_fit() noexcept { _M_shrink_to_fit(); }` | **改写（本轮）** | deque.hpp:1527–1530 `shrink_to_fit()`；2840–2856 `_M_shrink_to_fit` 定义；2544 声明 | 新增 GCC 同名 helper：前/后容量不足一个节点时返回 false（不缩），否则 `__shrink_to_fit_aux<deque>` 拷贝到恰好 size 再交换（deque.hpp:215–229）。非绑定请求语义，拷贝抛出时原容器不变 |
| 18 | stl_deque.h | 1497–1505 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`push_front(value_type&&)` + `emplace_front(_Args&&...)` 声明 | 保留 | deque.hpp:1577–1584 tag `push_front`；1603–1617 `emplace_front()`；1651–2044 `emplace_front` 1~8 元 | 0~8 元定长重载落地；快路径 `construct` 就地构造（与 GCC 位置/条件一致），慢路径“临时 + aux”差异见 §2 第 3 条 |
| 19 | stl_deque.h | 1530–1538 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`push_back(value_type&&)` + `emplace_back(_Args&&...)` 声明 | 保留 | deque.hpp:1581–1584 tag `push_back`；1586–1601 `emplace_back()`；1633–2044 `emplace_back` 1~8 元 | 同 #18 |
| 20 | stl_deque.h | 1584–1621 | `#if __cplusplus >= 201103L`（else L1609–1621） | 真 | C++11 主分支：`emplace(const_iterator, _Args&&...)` 声明 + `insert(const_iterator, const value_type&)` 声明 | 保留 | deque.hpp:1539–1541 `insert(const_iterator, const value_type&)`；1620–1628 `emplace(const_iterator)` 0 元；1669–2044 `emplace` 1~8 元；2126/2651 iterator 位置版（C++98 兼容） | 位置类型已按 C++14 补 `const_iterator`（内部 `_M_const_cast` 转 iterator）；`emplace` 0~8 元 |
| 21 | stl_deque.h | 1623–1649 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`insert(const_iterator, value_type&&)` + `insert(const_iterator, initializer_list)` | 保留（部分跳过） | deque.hpp:1532–1536 `insert(const_iterator, const tag<value_type>&)`；initializer_list 插入跳过 | rvalue 插入→tag 载体；initializer_list 插入按约定不实现 |
| 22 | stl_deque.h | 1651–1682 | `#if __cplusplus >= 201103L`（else L1669–1682） | 真 | C++11 主分支：`iterator insert(const_iterator, size_type, const value_type&)`（**返回 iterator**；C++98 `#else` 为 `void insert(iterator, …)`） | **改写（本轮）** | deque.hpp:1543–1550 新增 `insert(const_iterator, size_type, const value_type&)`；2138–2144 iterator 位置版改为返回 iterator | 现版此前取 C++98 `#else`（void + iterator 位置）；本轮按 C++14 语义：返回指向首个插入元素的迭代器（偏移量法），并补 const_iterator 位置重载 |
| 23 | stl_deque.h | 1684–1727 | `#if __cplusplus >= 201103L`（else L1707–1727） | 真 | C++11 主分支：`iterator insert(const_iterator, first, last)`（`_RequireInputIter` 约束，**返回 iterator**） | **改写（本轮）** | deque.hpp:1553–1565 新增 `insert(const_iterator, first, last)`；2157–2166 iterator 位置版改为返回 iterator | 同 #22；整型实参仍走 `_Integral` 分派（等价 C++14 约束效果），C++98 兼容的 iterator 位置重载保留 |
| 24 | stl_deque.h | 1743–1747 | `#if __cplusplus >= 201103L`（else L1745–1747） | 真 | C++11 主分支：`erase(const_iterator)` 的参数类型 | 保留 | deque.hpp:1567–1570 `erase(const_iterator)`；2181–2184 iterator 位置版 | 两形态并存，C++14 位置类型为 const_iterator，返回 iterator（GCC 语义） |
| 25 | stl_deque.h | 1767–1771 | `#if __cplusplus >= 201103L`（else L1769–1771） | 真 | C++11 主分支：`erase(const_iterator, const_iterator)` 的参数类型 | 保留 | deque.hpp:1572–1576；2201–2204 iterator 位置版 | 同 #24 |
| 26 | stl_deque.h | 1864–1868 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_M_default_initialize()` 声明（"called by deque(n)"） | **改写（本轮新增）** | deque.hpp:2297 声明；2790–2814 定义 | 配合 #9 的构造拆分新增；逐节点 `__uninitialized_default_a`，异常时 `_Destroy` 已构造区间并重抛（GCC tcc #1 逻辑） |
| 27 | stl_deque.h | 1936–1946 | `#if __cplusplus < 201103L`（else L1940–1946） | 假 | C++11 主分支：`_M_push_back_aux`/`_M_push_front_aux` 变参声明 | 保留（辅助函数部分等价） | deque.hpp:2366–2368 声明（`const value_type&` 单参）；2942–2962 / 2964–2984 定义；emplace 0~8 元快路径在 1586–2044 | 公开 emplace 的定长重载已落地；私有 aux 保留 C++98 单参形态（无转发设施），仅慢路径多一次构造/拷贝（与 GCC 差异见 §2 第 3 条，语义等价） |
| 28 | stl_deque.h | 1997–2004 | `#if __cplusplus < 201103L`（else L2000–2004） | 假 | C++11 主分支：`_M_insert_aux(iterator, _Args&&...)` 变参声明 | 等价(未改码) | deque.hpp:2420–2422 声明；3069–3071 定义 | GCC C++14 分支的函数体首行就是 `value_type __x_copy(std::forward<_Args>(__args)...)`（tcc #12），与现版单参 `_M_insert_aux(pos, const value_type&)` 的 `value_type __x_copy = __x` 逐句等价 |
| 29 | stl_deque.h | 2064–2071 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_M_default_append(size_type)` + `_M_shrink_to_fit()` 声明 | **改写（本轮新增）** | deque.hpp:2541 `_M_default_append` 声明；2544 `_M_shrink_to_fit` 声明；定义见 2816 / 2840 | 配合 #16/#17 新增两个 helper（GCC tcc #6 逻辑） |
| 30 | stl_deque.h | 2131–2204 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_M_move_assign1`（true/false_type）、`_M_replace_map`、`_M_move_assign2`（propagate true/false） | 保留（分配器传播部分跳过） | deque.hpp:1495–1501 tag `operator=`（`clear()+swap`） | 简化分配器契约（无状态、不传播/不交换）下 `clear()+swap` 即 C++14 `_M_move_assign1(true_type)` 的语义；`_M_move_assign2`/`_M_replace_map` 的“分配器不等”分支按契约不模拟（文档化 UB，与 C++98 `swap` 要求一致） |
| 31 | deque.tcc | 63–88 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_M_default_initialize()` 定义（`__uninitialized_default_a` + `_Destroy` 回滚） | **改写（本轮新增）** | deque.hpp:2790–2814（新定义）；辅助设施 `__deque_detail::__uninitialized_default_a` 在 196–213 | 逐节点默认构造；异常时销毁已构造区间再重抛，与 GCC 控制流一致 |
| 32 | deque.tcc | 97–113 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：copy assignment 内的 `_S_propagate_on_copy_assign()` 分配器传播块 | 跳过 | —（现版走 deque.hpp:2628–2649 `operator=` 主体） | 支撑层简化分配器契约：`propagate_on_container_*` 恒 false、不传播/不交换分配器；带状态且不相等分配器的赋值属文档化 UB，故该块不落地 |
| 33 | deque.tcc | 128–163 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`emplace_front`/`emplace_back` 变参定义 | 保留 | deque.hpp:1586–1617（0 元）、1633–2044（1~8 元） | 定长重载 + `allocator_traits::construct` 就地构造；快路径位置/条件与 GCC 一致 |
| 34 | deque.tcc | 165–188 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`emplace(const_iterator, _Args&&...)` 定义 | 保留 | deque.hpp:1620–1628（0 元）、1669–2044（1~8 元） | front/back/中间三路分派与 GCC 一致；中间路径经 `insert`→`_M_insert_aux`（GCC 本身也构造 `__x_copy`，见 #28） |
| 35 | deque.tcc | 193–197 | `#if __cplusplus >= 201103L`（else L195–197） | 真 | C++11 主分支：`insert(const_iterator, const value_type&)` 定义的参数类型 | 保留 | deque.hpp:1539–1541（const_iterator 版）；2651–2670 定义（iterator 版） | 同 stl #20 |
| 36 | deque.tcc | 328–370 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：`_M_default_append` + `_M_shrink_to_fit` 定义 | **改写（本轮新增）** | deque.hpp:2816–2856 | `_M_default_append`：`_M_reserve_elements_at_back` + `__uninitialized_default_a`，异常销毁新节点；`_M_shrink_to_fit`：容量判断 + `__shrink_to_fit_aux<deque>`（拷贝-交换） |
| 37 | deque.tcc | 408–412 | `#if __cplusplus >= 201103L`（else L410–412） | 真 | C++11 主分支：input range 初始化循环体用 `emplace_back(*__first)`（C++98 `#else` 为 `push_back`） | 等价(未改码) | deque.hpp:2886–2900（`_M_range_initialize(input_iterator_tag)`，其中 2893 行为 `push_back(*__first)`） | 对左值实参，`emplace_back(x)` 与 `push_back(x)` 都是一次拷贝构造，可观察行为一致；保留现写法（不制造无意义 diff） |
| 38 | deque.tcc | 459–468 | `#if __cplusplus >= 201103L`（else L464–468） | 真 | C++11 主分支：`_M_push_back_aux` 变参定义头 | 保留（辅助函数部分等价） | deque.hpp:2942–2962 `_M_push_back_aux(const value_type& __t)` | 同 stl #27：公开接口是定长 emplace，私有 aux 保留单参形态 |
| 39 | deque.tcc | 474–480 | `#if __cplusplus >= 201103L`（else L478–480） | 真 | C++11 主分支：`_Alloc_traits::construct(…, std::forward<_Args>(__args)...)` | 等价(未改码) | deque.hpp:2949–2950 `_Alloc_traits::construct(this->_M_impl, cur, __t)` | C++98 无转发，单参 `construct(alloc, ptr, const T&)` 与 GCC 单实参转发等价 |
| 40 | deque.tcc | 494–503 | `#if __cplusplus >= 201103L`（else L499–503） | 真 | C++11 主分支：`_M_push_front_aux` 变参定义头 | 保留（辅助函数部分等价） | deque.hpp:2964–2984 `_M_push_front_aux(const value_type& __t)` | 同 #38 |
| 41 | deque.tcc | 512–518 | `#if __cplusplus >= 201103L`（else L516–518） | 真 | C++11 主分支：`_Alloc_traits::construct(…, std::forward<_Args>(__args)...)` | 等价(未改码) | deque.hpp:2971–2974 `_Alloc_traits::construct(…, __t)` | 同 #39 |
| 42 | deque.tcc | 612–625 | `#if __cplusplus >= 201103L`（else L619–625） | 真 | C++11 主分支：`_M_insert_aux` 变参定义头 + `value_type __x_copy(std::forward<_Args>(__args)...)` | 等价(未改码) | deque.hpp:3069–3071 `_M_insert_aux(iterator, const value_type&)`（`value_type __x_copy = __x`） | 同 #28：C++14 分支本身也先构造 `__x_copy` 再走共享主体，单参形态逐句等价 |
| 43 | deque.tcc | 1029–1091 | `#if __cplusplus >= 201103L` | 真 | C++11 主分支：deque 迭代器专用 `move`/`move_backward` 定义（按缓冲区段搬移） | 跳过 | — | 同 stl #3：C++98 无 `move_iterator`/元素移动，搬移由拷贝型 `__uninitialized_move_a`（deque.hpp:152）承担 |

## 2. 未决 / 风险

1. **clang 废弃 builtin 已修（本轮）**：GCC 源 `_M_destroy_data` 用 `__has_trivial_destructor`（stl_deque.h
   L2030–2036）。clang++ 21 对它报 `-Wdeprecated-builtins`（probe_headers 里 92 条告警全部来自这一行、
   并连带 5 个包含 deque 的头 FAIL）。现改为编译器分档宏
   `CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR`（deque.hpp:103–112）：`__clang__` 用 `__is_trivially_destructible`，
   GCC 用 `__has_trivial_destructor`（GCC 4.4.7 只有后者，保持可编译）。自验：
   `probe_headers.py --repo . --cxx g++ --cxx clang++` → **88 项 FAIL 0**（原 FAIL 5）。
2. **测试自赋值 clang 告警已修（本轮）**：`container_deque_test.cpp` 有意测试 `y = y;`，clang 报
   `-Wself-assign-overloaded`。在测试函数内用 `#if defined(__clang__)` 的
   `#pragma clang diagnostic ignored "-Wself-assign-overloaded"` 局部抑制（保留自赋值语义），probe_modes
   clang++ 的 `container_deque_test.cpp` 已无该告警。
3. **已知语义差异（不改码，文档化）**：节点边界上的 `emplace_back/emplace_front` 慢路径是“先构造临时元素、
   再走 `_M_push_*_aux(const value_type&)`”（C++98 无变参转发），C++14 分支则是 `_M_push_*_aux(_Args...)`
   就地构造 → 多一次拷贝构造，异常路径的“构造失败节点回收”位置略有不同；两者都是强保证、可观察元素值一致。
   中间插入不受影响（GCC C++14 的 `_M_insert_aux` 本身也构造 `__x_copy`）。见 `docs/容器_deque_对齐.md` §8。
4. **仍缺的 C++14 接口（文档化边界，非本轮新增回归）**：`deque(deque&&, const allocator_type&)`
   （allocator 扩展移动构造）与 `initializer_list` 构造/赋值/插入未实现；前者与 vector 现状一致且依赖
   分配器传播语义（简化契约不模拟），后者 C++98 无法模拟。
5. **门禁阻塞项（最终树实测；均非 deque 责任）**：
   - **本机 gate（2 项）**：① 23 条 `-Wmismatched-new-delete` 警告全部落在 5 个 move 测试 TU
     （`move_bug_carrier_lifecycle_test` 等），归 platform 任务；deque 自测 TU 0 警告。
     ② C++14 差分 `container_deque_cxx14_diff` / `container_vector_array_diff` 均经 `container.hpp`
     引入 `list.hpp`，当前 `list.hpp` 的 `__cplusplus >= 201103L` 分支在 `-std=c++14` 下引用未定义符号
     （`__gnu_cxx::__aligned_membuf`、`cxx14::_RequireInputIter`、`initializer_list` 等），归 list 任务。
     **deque 自身差分已用“仅包含 `cxx14/container/deque.hpp`”的临时 harness 复跑：identical（0 diffs,
     58 observations）**；本机 gate 的自测/负向/布局均已全绿（vector 的 -O2 偶发 UB 在 rebase 后的
     main 上已由 vector 任务修复，最终树自测运行失败 0）。
   - **cxx-audit 的 asan-test/ubsan-test**：变体构建成功，但 `ctest` 在变体构建根目录找到 0 个用例
     （`build/audit-asan/src/CTestTestfile.cmake` 存在、根目录没有）→ 根因是 pad/main `4f2afb7` 的顶层
     `CMakeLists.txt` 未调用 `enable_testing()`（只有 `src/CMakeLists.txt` 里调了）。**建议 lead 在顶层
     `CMakeLists.txt` 的 `add_subdirectory(src)` 前补 `enable_testing()`**；与 deque 代码无关。
   - windows 全量构建 errors 1 / warnings 17：`diamond_resource_test.cpp: sys/socket.h` 与
     `functional_hash.hpp:60 -Wlong-long`（LLP64），属已知 platform 基线；deque 测试直跑 **PASS**。
   - `probe_modes` 在 clang++ 的 c++11/14/17 模式下“所有 TU rc=1”，根因同 list.hpp/vector.hpp 的
     `#if __cplusplus >= 201103L` 分支残留；deque.hpp / container_deque_test.cpp 自身 0 告警。

## 3. 复核命令与实测结果

> 最终验证树：`feat/cxx14-deque` rebase 到 pad/main `4f2afb7` 后的 HEAD。工具按 lead 统一口径使用
> `config/`（cxx_tools：`/home/yxl/桌面/cxx14-work/tools/cxx_tools`）。

```bash
# 依据源统计（43 处可复现；两文件无 #elif）
grep -c '__cplusplus' ref/gcc-6.4/bits/stl_deque.h   # 30
grep -c '__cplusplus' ref/gcc-6.4/bits/deque.tcc     # 13

# (a) 本机门禁（自测/负向/C++14 差分/布局）
cd /home/yxl/桌面/cxx14-work
bash scripts/gate-linux.sh --repo wt/deque --cxx g++ \
     --out logs/deque-dev/gate-final --jobs 4 --mode all --layout

# (b) deque 自测（0 警告口径；g++ 15.2 与 clang++ 21）
cd wt/deque
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic \
    -I src/include src/tests/container_deque_test.cpp -o /tmp/deque_test && /tmp/deque_test
clang++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic \
    -I src/include src/tests/container_deque_test.cpp -o /tmp/deque_test_clang && /tmp/deque_test_clang

# (c) C++14 差分（只用 cxx14/container/deque.hpp 的临时 harness，绕开 list.hpp 基线阻塞）
g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror \
    -I src/include src/tests/diff/container_deque_cxx14_diff.cpp -o /tmp/dq_diff && /tmp/dq_diff

# (d) probe 家族（deque 相关项）
cd wt/deque/src
python3.11 tools/probe/probe_headers.py --repo . --cxx g++ --cxx clang++
python3.11 tools/probe/probe_modes.py --repo . --cxx clang++

# (e) cxx_tools：ci -> standardize --check -> audit all（在仓库根执行）
cd wt/deque
export PYTHONPATH=/home/yxl/桌面/cxx14-work/tools/cxx_tools/src
python3.11 -m cxx_tools.ci -c config/ci.toml
python3.11 -m cxx_tools.standardize -c config/standardize.toml --check \
    src/include/cxx14/container/deque.hpp src/tests/container_deque_test.cpp
python3.11 -m cxx_tools.audit -c config/audit.toml all

# (f) el6 双编译器（g++ 4.4.7 与 g++ 9.1.1，python3.11 el6_ci.py）
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/deque/ el6:/tmp/cxx14-work-deque/
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-deque && \
  /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4 && \
  /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'

# (g) windows g++ 16.2（MSYS2 UCRT64）
bash scripts/win-sync.sh wt/deque deque-cxx14
ssh -F ~/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc \
     "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/deque-cxx14"'
```

### 3.1 实测结果（最终树，2026-11-27）

| 检查 | 结果 |
|---|---|
| 本机 `gate-linux.sh --mode all --layout` | 自测 54 TU **编译 0 失败 / 运行 0 失败**；`container_deque_test` **PASS、0 警告**；负向 **84/84**；布局 **PASS**；**GATE_RESULT: FAIL（2 项）**：①23 条 `-Wmismatched-new-delete` 在 5 个 move 测试 TU（platform 基线）；②差分 2/4（`container_deque_cxx14_diff`/`container_vector_array_diff` 均因 `list.hpp` 的 `__cplusplus >= 201103L` 分支在 C++14 下引用未定义符号而编译失败，list 基线） |
| `container_deque_test`（g++ 15.2 + clang++ 21，`-std=c++98 -O2 -Wall -Wextra -pedantic`） | **PASS（fails=0）**，0 警告 |
| C++14 差分（deque-only harness，g++ `-std=c++14 -Werror`） | **identical（0 diffs, 58 observations）** |
| probe_headers（g++ + clang++） | **88 项 FAIL 0**（修复前 FAIL 5、clang 92 条告警全部来自 deque.hpp 的废弃 builtin） |
| probe_modes（clang++） | `deque.hpp` / `container_deque_test.cpp` **0 告警**；clang++ c++98 模式 0 FAIL（c++11/14/17 的全 TU 失败根因是 list.hpp/vector.hpp 基线） |
| **cxx-ci**（`config/ci.toml`，clean→configure→build→test） | **PASS**：`100% tests passed, 0 tests failed out of 57`，build **0 警告** |
| **cxx-standardize --check**（我的 2 个文件，`config/standardize.toml`） | `processed: 2 / changed: 2 / failed: 0`；`changed` 是**整文件 clang-format 重排**（lead 全局收口项，本轮不 apply）；meta `report_only: []`、`failed: []`（无 tidy-only 失败项）；`deque.hpp` 单独 clang-tidy（`config/clang-tidy`）**0 命中** |
| **cxx-audit all**（`config/audit.toml`） | `asan`/`ubsan`/`debug` 三个构建变体 **BUILT 成功**；`cpd` 138 组（全仓基线，含 GCC 派生容器间共享片段）；`compat` 245 条（全仓基线，我的文件 3 条均为 `nested_class`：GCC 源结构 `_Deque_impl` 嵌套 + 测试 allocator 的 `rebind` 惯用法，C++98 合法）；`tidy` 55 文件 **0 错误**、7891 警告（全仓基线：既有 GCC 风格命名/测试源码风格；`deque.hpp` 头部命中 **0**，测试文件 685 条中 34 条落在我新增行，类别与既有测试完全同类：短标识符/魔法数/include-cleaner）；**`asan-test`/`ubsan-test` FAIL**：ctest 在变体构建根目录找到 0 个用例——根因是 pad/main `4f2afb7` 的顶层 `CMakeLists.txt` 只在 `src/CMakeLists.txt` 里调用 `enable_testing()`，变体根目录没有 `CTestTestfile.cmake`（在 `build/audit-asan/src/` 下 ctest 可列出 57 项）。**属 main 侧 CMake 入口缺口，需 lead 在顶层 `CMakeLists.txt` 补一行 `enable_testing()`**；与 deque 代码无关 |
| el6 g++ 4.4.7（`el6_ci.py --cxx g++`） | **PASS**：自测 **54/54**、**0 警告**、门禁全部通过（negative/layout/port_audit/gcc_tests） |
| el6 g++ 9.1.1（`el6_ci.py --cxx /usr/local/bin/g++-9`） | **PASS**：自测 **54/54**、**0 警告**、门禁全部通过 |
| windows g++ 16.2（全量 cmake/ctest） | CMake 配置成功；构建 errors 1 / warnings 17，**全部为已知 platform 基线**（1×`diamond_resource_test.cpp: sys/socket.h`、17×`functional_hash.hpp:60 -Wlong-long`），与 deque 无关；构建中断导致 ctest 未跑 |
| windows g++ 16.2（deque 测试直跑） | **PASS（fails=0）**，编译 0 error；唯一告警来自 `functional_hash.hpp`（platform 基线），`deque.hpp` 0 告警 |

> 附：本轮修复了 `container_deque_test.cpp` 的 clang 自赋值告警、`deque.hpp` 的 clang 废弃 builtin，
> 并登记 probe / cxx_tools 证据；证据目录：`/home/yxl/桌面/cxx14-work/logs/deque-dev/`。
