# 容器 list + forward_list（task-25）

> 定位：六个容器任务之一。按「直接拷贝 GCC 6.4 libstdc++ 源码改造」的约定，
> 把 `bits/stl_list.h` + `bits/list.tcc`、`bits/forward_list.h` +
> `bits/forward_list.tcc` 移植为 C++98 的 `cxx14::list` / `cxx14::forward_list`，
> namespace `std` → `cxx14`，保留 GCC 的类名/成员名/节点结构/控制流；C++11/14/17
> 设施按本库既有约定改写或明确跳过。本文记录映射矩阵、接口覆盖、复杂度、
> 测试覆盖、el6 双编译器验证数据与边界。

## 0. 交付清单

| 文件 | 行数 | 内容 |
|---|---|---|
| `src/include/cxx14/container/list.hpp` | 3284 | C++98 版 `std::list`（GCC 6.4 双头合并改造 + C++98 扩展区） |
| `src/include/cxx14/container/forward_list.hpp` | 1811 | C++98 版 `std::forward_list`（GCC 6.4 双头 C++11→C++98 整体改写） |
| `src/tests/container_list_test.cpp` | 781 | list 公开接口/迭代器稳定性/异常安全/分配计数/随机差分 |
| `src/tests/container_forward_list_test.cpp` | 814 | forward_list 同上（+ before_begin/splice_after 语义） |
| `src/tests/negative/neg_container_list_copy_moveonly.cpp` 等 4 个 | 90 | 负向门禁：move-only 不可拷贝、emplace 9 元、混用 std 迭代器 |
| `src/include/cxx14/container/container.hpp` | +5 行 | 追加 `list.hpp` / `forward_list.hpp` 的 include 与注释（六任务共用，仅追加自己的） |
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
| C++11 `move` 构造/赋值、`emplace` 可变参数、`initializer_list`、`uses_allocator`、`constexpr/noexcept` | **跳过/改写** | move → `tag<list>` 重载；emplace → 0~8 元定长；initializer_list 不实现；异常规格去掉 |
| `_GLIBCXX_*` 宏、`__glibcxx_class_requires` 概念检查、`#if _GLIBCXX_USE_CXX11_ABI` 段 | **改写/去除** | 生成时把宏展开为 C++98 语义文本（不再全局 #define 宏，避免污染系统头）；ABI 段置 0；概念检查删除 |

### 1.2 `forward_list.hpp` ← `forward_list.h`(1420) + `forward_list.tcc`(499)

GCC 6.4 的 `bits/forward_list.h` 是 **C++11 专用头**（没有 `#if __cplusplus < 201103L`
回退分支），因此本任务按「保留结构、改写设施」整体改造为 C++98：

| GCC 源内容 | 处理 | 说明 |
|---|---|---|
| `_Fwd_list_node_base`（`_M_next`、`_M_transfer_after`、`_M_reverse_after`） | **保留 + 改写** | `= default`/`nullptr` 改 C++98 构造函数；控制流逐行保留 |
| `_Fwd_list_node<_Tp>` | **改写** | `__gnu_cxx::__aligned_buffer` → `cxx14::aligned_storage`（本库对齐存储，支持对齐桶 1..128）；`= default` 改构造函数 |
| `_Fwd_list_iterator` / `_Fwd_list_const_iterator` | **保留** | 前向迭代器、`_M_next()`、const 转换构造；去 `noexcept` |
| `_Fwd_list_base` / `_Fwd_list_impl` / `_M_get_node` / `_M_put_node` | **保留 + 改写** | `__alloc_rebind` → 支撑层 `__alloc_rebind::type`；`allocator_traits` 走支撑层；`std::pointer_traits::pointer_to` 简化为原始 pointer（fancy pointer 不支持，见 §6） |
| `_M_create_node` / `_M_insert_after`（`_Args&&...` 可变参数） | **改写** | 0~8 元定长模板重载，逐个实参直接转发（无 `std::forward`） |
| 构造族：默认/alloc/copy/alloc+copy/n/n+value/range | **保留** | range 构造用 `__is_integer` 标签分派（C++11 用 `_RequireInputIter` SFINAE，C++98 无表达式 SFINAE） |
| move 构造/赋值、`operator=(initializer_list)`、`assign` 的 `is_assignable` 分派 | **改写/跳过** | move → `tag<forward_list>` 重载（O(1) 窃取节点）；initializer_list 不实现；assign 走 C++98 简化契约（假定可拷贝赋值，多余/不足再插入删除） |
| `before_begin`/`cbefore_begin`/`begin`/`end`/`cbegin`/`cend`/`empty`/`max_size`/`front` | **保留** | 单链表无 `size()`（与 std 一致）；`max_size` 走节点分配器 |
| `emplace_front` / `emplace_after`（可变参数） | **改写** | 0~8 元定长重载 |
| `push_front` / `insert_after` / `erase_after` / `pop_front` | **保留** | `insert_after` 的 n/区间重载：区间版走临时表 + `_M_splice_after`（GCC 控制流）；C++98 增加 `__is_integer` 分派区分 `(n, value)` 与 `(first, last)` |
| `splice_after` 三种形式 | **保留 + 防御** | 整表/单元素/区间控制流沿用；单元素 `i` 为末元素时 GCC 前置要求 `++i` 可解引用，本实现按 no-op 防御（避免误清空）；tag 版重载转发 |
| `remove`/`remove_if`/`unique`/`merge`/`sort`/`reverse` | **保留** | `sort` 是 GCC 的自底向上归并（`__insize` 倍增，重连节点）；`merge` 逐节点转移；`reverse` 调 `_M_reverse_after` |
| 比较运算 6 件套 + 自由 `swap` | **保留** | `operator==` 逐元素比较；`<` 走 `lexicographical_compare` |
| `initializer_list` 构造/赋值/insert_after、`_RequireInputIter`、`uses_allocator`、`noexcept/constexpr` | **跳过/改写** | 同 list；不实现 initializer_list |
| C++17 废弃接口 | **跳过** | 不实现（如 `allocator::construct/destroy/address` 等旧接口；本库 allocator 支撑层本就不提供） |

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

## 2. 接口覆盖矩阵

### 2.1 `cxx14::list`

| 接口组 | 接口 | 状态 |
|---|---|---|
| 类型 | `value_type/allocator_type/size_type/difference_type/reference/const_reference/pointer/const_pointer/iterator/const_iterator/reverse_iterator/const_reverse_iterator` | ✔ |
| 构造 | 默认 / `explicit list(const allocator_type&)` / `list(n, value=value_type(), alloc=…)` / range / copy / `copy+alloc` / **`tag<list>` 移动** | ✔（initializer_list 构造不实现） |
| 析构/赋值 | `~list` / `operator=(const list&)` / **`operator=(const tag<list>&)`** | ✔ |
| assign | `assign(n, value)` / `assign(first, last)` | ✔ |
| 访问 | `front/back`、`begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`empty/size/max_size` | ✔（`size()` 为 O(n)，C++98 ABI 不缓存） |
| 修改 | `insert(pos, const T&)`、`insert(pos, n, value)`、`insert(pos, first, last)`、**`insert(pos, tag<T>)`**、`emplace(pos, 0~8 args)`、`erase(pos)`、`erase(first,last)`、`push_back/push_front`（`const T&` 与 **`tag<T>`**）、`emplace_back/emplace_front`（0~8）、`pop_back/pop_front`、`resize(n)`、`resize(n, value)`、`clear` | ✔ |
| 链表操作 | `splice(pos, list&)`、`splice(pos, list&, i)`、`splice(pos, list&, first, last)`（含**自拼接**与区间边界）＋ tag 版重载；`remove/remove_if`、`unique/unique(pred)`、`merge(list&)/merge(list&, comp)` ＋ tag 版、`sort()/sort(comp)`、`reverse`、`swap` | ✔ |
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

### 4.1 `container_list_test.cpp`（781 行）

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

> 按用户流程约定：**honor 与开发机不再编译/运行**，全部编译、运行、测试在 el6
> 执行（g++ 4.4.7 默认、g++-9.1.1 `/usr/local/bin/g++-9`，无 CMake，统一用
> `src/tools/el6_ci.py` 做 ctest 等价门禁；g++-9 无 sanitizer 运行库，用
> valgrind-3.8.1 替代）。测试按 CMake INTERFACE 参数编译：
> `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include`（0 警告硬门禁）。
>
> 本轮基线：honor `main` = `0d1ca66`（已含 deque/vector/array 与容器支撑层；
> 此前 352f4aa 上 deque/vector 的 `_Destroy` ADL 歧义已在该 commit 修复）。
> 本分支 `feat/container-list` rebase 到该基线后提交，下列数字为
> 「基线 main + list/forward_list」的全量结果。

### 5.1 ctest 等价门禁（`el6_ci.py`，基线 44 自测 / 65 负向）

| 门禁 | g++ 4.4.7 | g++ 9.1.1 |
|---|---|---|
| 自测（`src/tests/*.cpp`，46 个） | **PASS 46/46，警告 0** | **PASS 46/46，警告 0** |
| negative_tests（69 项 = 基线 65 + 新增 4 个容器负向） | **PASS 69/69** | **PASS 69/69** |
| layout_guard（公开面布局） | **PASS**（布局合规） | **PASS** |
| port_audit（移植保真度） | **PASS**（审计通过） | **PASS** |
| gcc_tests（GCC 原生测试集重放，cxx98 profile） | **PASS：137 项中 PASS 72、FAIL-LIB 0**、SKIP-TESTCXX11 32、SKIP-HARD 33 | **PASS：137 项中 PASS 72、FAIL-LIB 0**、SKIP-TESTCXX11 32、SKIP-HARD 33 |
| 汇总 | **结论：PASS** | **结论：PASS** |

说明：el6 g++ 4.4.7 的 gcc_tests 重放需要 `run_gcc_tests.py` 自带
`-fno-diagnostics-color`（GCC 4.4 不识别该选项，属**既有工具限制**，与本任务无关）；
本轮用只过滤该选项的 argv 包装脚本（`/tmp/cxx44.sh`，仍调用 g++ 4.4.7）跑通
137 项 → **PASS 72、FAIL-LIB 0**；直接 `--cxx g++` 时以 `--skip-gcc-tests` 跑
前四项门禁，结果为 46/46、警告 0、负向 69/69、layout/audit 通过。

### 5.2 本任务测试的分档与消毒器替代

| 项 | 结果 |
|---|---|
| `container_list_test`（g++4.4.7 / g++-9.1.1，`-O2 -Wall -Wextra -pedantic`） | 编译 0 警告；运行 **all checks passed**（含 3000 步随机差分） |
| `container_forward_list_test`（同上） | 编译 0 警告；运行 **all checks passed**（含 3000 步随机差分） |
| valgrind-3.8.1（el6 无 ASAN/UBSAN 运行库）：两个容器测试 | **ERROR SUMMARY: 0 errors**；`All heap blocks were freed -- no leaks are possible` |

### 5.3 基线回归与增量

| 项 | 基线 main `0d1ca66` | 本分支（+ list/forward_list） |
|---|---|---|
| 自测 | 44/44 PASS、0 警告 | **46/46 PASS、0 警告** |
| 负向用例 | 65/65 PASS | **69/69 PASS** |
| layout_guard / port_audit / gcc_tests | 全绿 | **全绿**（gcc_tests：72 PASS / 0 FAIL-LIB，与基线一致） |
| 既有测试/负向 | 无回归 | 无回归（仅新增头文件与 2 个 include，不改旧文件） |

## 6. 边界与已知限制

1. **initializer_list 不实现**：C++98 无法模拟 `{...}` 列表初始化；多元素初始化用
   range 构造/assign 或 emplace 定长接口替代（与支撑层约定一致）。
2. **C++17 废弃接口不实现**：`allocator::construct/destroy/address/...` 等旧接口、
   以及不被容器使用的 C++17 新增/废弃接口一律不提供。
3. **分配器契约简化**（支撑层 task-22 约定）：不探测 `propagate_on_container_*` /
   `is_always_equal` / `select_on_container_copy_construction` 成员，恒按
   「不传播、copy 返回同值、swap 不触碰分配器」处理；分配器只需五件套
   `value_type/rebind/allocate/deallocate/max_size`。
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
