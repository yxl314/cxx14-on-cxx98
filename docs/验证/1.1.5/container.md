# 1.1.5 container：noexcept / throw / 异常规范审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.5 第一轮（noexcept、noexcept(expr)、throw()、析构/move、is_nothrow_* 一致性） |
| 模块 | container（公开头 17 个：聚合头 `container.hpp` + 14 容器 + 3 适配器；另审 `detail/container/**`） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/container` / `ver115/container`（基于 1.1.4 集成 `84acc17ae` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++（`third_party/gcc-6.4/include/c++/6/` 的 C++11+ 分支：`stl_array.h`、`stl_vector.h`、`stl_bvector.h`、`stl_deque.h`、`stl_list.h`、`forward_list.h`、`stl_tree.h`、`stl_map.h`/`stl_set.h`、`hashtable.h`/`hashtable_policy.h`/`unordered_map.h`/`unordered_set.h`、`stl_stack.h`/`stl_queue.h`、`bits/allocated_ptr.h`、`bits/allocator.h`）；C++14 标准；本机 libstdc++ 13（g++ 13.3）作 C++14 `noexcept` 对拍 oracle |
| 审计维度 | `throw()`（无条件 noexcept）对拍；条件 noexcept（`noexcept(expr)`/`_GLIBCXX_NOEXCEPT_IF`）登记；`throw()` 内可抛操作（用户 T 拷贝/移动/构造、分配器、比较器/hash/谓词、`swap` 用户 swap）；trait/is_nothrow 与容器操作一致性；`move_if_noexcept`/强保证路径 |
| 结论 | **P0 = 7 类 / 243 处声明（15 文件，已修复）**：公开面无条件 noexcept 面（`array`、`vector`/`vector<bool>`、`deque`、`list`、`forward_list`、`map`/`multimap`/`set`/`multiset`、4 个 `unordered_*`）补 `throw()`；`deque::shrink_to_fit` 补异常吞吐语义；`list`/`forward_list` 分配器构造与 tag 移动构造补 `throw()`；4 个 `unordered_*` 的 tag 移动构造改 O(1) 窃取并标 `throw()`（新增 `_Hashtable` tag 移动构造）；跨模块 `detail/container/allocated_ptr.hpp` 的 raw/takeover 构造补 `throw()`。修复后 C++14 `noexcept` 对拍矩阵 357 case 仅余 **12 项 DIFF（全部为 GCC 6.4 条件 noexcept 的 `swap`，B 类）**；构造/trait 矩阵 222 case 由 94→**88 项 DIFF**（全部为 tag 移动模型 trait 假阴性或条件构造，B 类，§5） |
| 源码改动 | 15 个头：`container/array.hpp`、`vector.hpp`、`deque.hpp`、`list.hpp`、`forward_list.hpp`、`map.hpp`、`multimap.hpp`、`set.hpp`、`multiset.hpp`、`unordered_map.hpp`、`unordered_multimap.hpp`、`unordered_set.hpp`、`unordered_multiset.hpp`、`detail/container/allocated_ptr.hpp`、`detail/container/hashtable.hpp`（未改 `pair.hpp`/`allocator.hpp`/`functional_hash.hpp`） |
| 测试 | 新增 `tests/unit/container/container_noexcept_cxx14_a_review_test.cpp`（C++98，13 TEST / 100 EXPECT，正/负向 + 运行期异常传播）；新增 `tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp`（C++14 模式，156 `static_assert` + 4 TEST；R14 整改删 3 条内部实现断言，§10.8）；负向编译用例 0 新增（载体原因，§6.2）；探针 4 个（不入库） |
| 结果 | container 相关 ctest **52/52 PASS**（36 unit + 15 regression + 1 cxx14）；container 负向 **37/37 PASS**；purity 8/8、契约 6/6、include 粒度/license/layer/layout 全绿；17 头在 g++13 / clang18 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 与 `-std=c++14 -Wall -Wextra -Werror` 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：① GCC 6.4 / C++14 为**无条件 noexcept** 的公开 API 在 cxx14 未标 `throw()`，导致 `noexcept(cxx14::expr)` 与 `is_nothrow_*` 可观察差异，或 `throw()` 内实际调用可抛操作（terminate 风险）；② `throw()` 声明与函数体可抛性矛盾；③ trait 声称 nothrow 但容器操作实际可抛；④ 条件 noexcept 被误写成无条件 `throw()`。P0 修复要求最小、跨平台、C++98 严格档 0 新告警。
  - **P1/B**：C++98 语言载体边界（无 `noexcept(expr)`、无右值引用、无语言级 move ctor/assign、无 `is_nothrow_*` 内建语义）导致的形态差异；已有移植写法（tag 移动入口 + `is_nothrow_constructible<C, tag<C>>`）；登记不改（§5）。
  - **P2**：文档化边界、测试/契约缺口、参考侧观察（§6）。
  - **A / B / C / N/A**：A = 与 GCC 6.4/C++14 一致；B = C++98 载体边界或 GCC 6.4 条件 noexcept 的登记项；C = 既有 C 类不提供（initializer_list 等，沿用 1.1.4）；N/A = 本模块无此属性。
- **对照方式（四轨）**
  1. **`noexcept(expr)` 对拍矩阵**（`noexcept_matrix.cpp`，C++14 语言模式，g++13）：357 case，`std::` 为 oracle、`cxx14::` 为被测；覆盖 17 公开头全部 API 的 `noexcept(cxx14::expr)`（含 const 重载、tag 移动/赋值入口、`swap`、适配器）。
  2. **构造/赋值/trait 矩阵**（`ctor_traits.cpp`，C++14 模式）：222 case，比较 `noexcept`、`is_nothrow_default_constructible`、`is_nothrow_move_constructible`、`is_nothrow_move_assignable`、`is_nothrow_constructible<S,S&&>`、`is_nothrow_assignable<S&,S&&>`；cxx14 侧 tag 移动以 `is_nothrow_constructible<X, tag<X>>` / `is_nothrow_assignable<X&, const tag<X>&>` 为真实判定。
  3. **逐 API 源码核对**：`_GLIBCXX_NOEXCEPT` / 裸 `noexcept` / `_GLIBCXX_NOEXCEPT_IF(...)` / 无标注 vs cxx14 `throw()` / 无标注 / 条件 `noexcept` 三元映射；对既有 `throw()` 逐处核对函数体：`vector.hpp` 73 处、`tree.hpp` 65 处、`hashtable_policy.hpp` 31 处（另 1 处为注释）、`hashtable.hpp` 2 处既有 + 1 处新增，以及 `deque.hpp`/`list.hpp`/`forward_list.hpp`/`array.hpp` 等的既有与新增点。
  4. **正/负向测试**：C++98 单测用成员指针 `ret (C::*)(...) throw()` 做正向编译期锁定（跨 g++/clang 一致）+ 运行期异常传播负向（用户比较器/hash/元素 swap/拷贝抛异常必须传播、不得 terminate）；C++14 单测用 `static_assert` 锁定全部修复面与 12 项 B 类 `swap` 的 `false` 形态。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/honor/桌面/tmp/cxx14-115-probes/container/`
    - `noexcept_matrix.cpp` / `noexcept_matrix_new`（357 case；修复前后结果 `matrix_old.out` 191 DIFF、`matrix_new.out` 12 DIFF）
    - `ctor_traits.cpp` / `ctor_traits_new`（222 case；修复前 94 DIFF、修复后 88 DIFF）
    - `alloc_ptr_probe`（`__allocated_ptr` 三构造 noexcept/`is_nothrow_constructible` 探针）
    - `mptr_probe.cpp`、`mptr_neg*.cpp`（成员指针异常规范转换行为：g++ 宽松、clang 严格 → 不用于负向编译断言）
    - `gen.py` / `gen2.py`（矩阵生成）、`build_container*.log`、`ctest_container.log`、`negative_container.log`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **7 类 / 243 处声明（15 文件，已修复）** | ① `array` 无条件 noexcept 面；② `vector`/`vector<bool>` `cbegin/cend/crbegin/crend`；③ `deque` 无条件 noexcept 面 + `shrink_to_fit` 异常吞吐；④ `list`/`forward_list` 无条件 noexcept 面（含分配器构造、tag 移动构造、`splice` 族）；⑤ `map`/`multimap`/`set`/`multiset` 无条件 noexcept 面；⑥ 4 个 `unordered_*` 无条件 noexcept 面 + tag 移动构造改 O(1) 窃取（新增 `_Hashtable` tag 移动构造）；⑦ `allocated_ptr` raw/takeover 构造（跨模块 memory 修复请求，§4.8）（§4） |
| P1 | 0 | 本轮无「可修属性缺失」；剩余差异均为 B 类（GCC 6.4 条件 noexcept 或 C++98 移动模型载体边界，§5） |
| P2 | 2 | ① noexcept/trait 专项测试缺口 → **本轮补 2 个 TU**；② 1.1.4 报告未覆盖的 `vector<bool>` `get_allocator`/`operator[]` 口径 → `operator[]` 标准未强制、与参考一致（A）；`get_allocator()` 标准 [vector.bool] 要求 `noexcept` 而参考实现与本库均未标 → 既有实现缺陷登记（§3.3/§5.9），非 1.1.5 引入 |
| B 边界（保持） | 7 类 + 既有缺陷 1 项 | ① 12 个 `swap` 的 GCC 6.4 条件 noexcept（§5.1）；② tag 移动模型下 `is_nothrow_move_constructible`/`is_nothrow_move_assignable`/`is_nothrow_default_constructible`/`is_nothrow_constructible<S,S&&>` 的 C++14 语言操作假阴性（§5.2）；③ 条件构造/赋值保持无标注（vector 默认/move assign、vbool move assign、deque move assign、map/set/4×unordered 移动 ctor、list/fwd/unordered 默认 ctor、priority_queue 移动 ctor/assign、stack/queue/priority_queue swap，§5.3）；④ `allocated_ptr::operator=(nullptr_t)` 无对应重载（§5.4）；⑤ 非缓存 hash 的 detail `_Hash_code_base<false>::_M_bucket_index` 仍调用户 hash 且标 `throw()`（公开面固定缓存 hash 模式，不触发，§5.5）；⑥ `tag<T>`/`cxx14::move()` 非 noexcept 导致用户表达式 `noexcept(T(cxx14::move(x)))` 为 false（跨模块 move 观察，§5.6）；⑦ `~forward_list()` 未显式 `throw()`（C++14 隐式 noexcept 与 GCC 6.4 无对拍差异，§5.7）；另有既有实现缺陷 1 项：`vector<bool>::get_allocator()` 未按 C++14 [vector.bool] 标 `noexcept`（与 GCC 6.4/本机 std 同为 0，§3.3/§5.9） |
| C 边界（既有） | 沿用 | initializer_list 不提供等（沿用 1.1.4，本轮无变化） |
| N/A | — | 容器无虚函数/动态异常规范；无 `noexcept(false)` 显式声明；C++14 已移除动态异常规范（`throw(int)` 等），cxx14 亦未使用 |

## 3. 审计矩阵

> 等级：**A** = 与 GCC 6.4/C++14 一致；**P0** = 本轮修复；**B** = C++98 载体边界 / 条件 noexcept 登记；**N/A** = 无此属性。

### 3.1 无条件 noexcept 对拍（GCC 6.4 `_GLIBCXX_NOEXCEPT`/裸 `noexcept` → cxx14 `throw()`）

| 头文件 / 区域 | GCC 6.4 参考行 | cxx14 修复前面 | 修复后 | 等级 |
|---|---|---|---|---|
| `array.hpp` 观察器 + 元素访问 | `stl_array.h:122-200`（`begin/end/rbegin/rend` + const、`cbegin/cend/crbegin/crend`、`size/max_size/empty/front/back/data`、`operator[]` 及 const） | 未标 → `noexcept` 全 0 | 全部 `throw()`（23 处，hunks 156–306） | **P0-1** |
| `vector.hpp` 迭代器 c 族 | `stl_vector.h:621-648`（`cbegin/cend/crbegin/crend` 裸 `noexcept`） | 缺失（`begin/end/rbegin/rend` 已有 `throw()`） | 补 `throw()`（4 处：1815/1824/1833/1842） | **P0-2** |
| `vector<bool>` 迭代器 c 族 | `stl_bvector.h:812-824` | 缺失 | 补 `throw()`（4 处：3247/3251/3255/3259） | **P0-2** |
| `deque.hpp` 无条件面 | `stl_deque.h:482, 550, 1150-1800`（`get_allocator/begin..crend/size/max_size/empty/clear/pop_front/pop_back/front/back/operator[]` 及 const、`shrink_to_fit/swap`） | 仅部分（`size/empty/max_size/begin/end/rbegin/rend` 已有） | 补 `throw()`（观察器/访问器 1395–1620、`pop_front/pop_back/swap/clear` 2547–2613、`shrink_to_fit` 1623）+ `__shrink_to_fit_aux` `throw()` 与 `try/catch`（528–545）；`_M_shrink_to_fit` 未改 | **P0-3** |
| `deque.hpp` `shrink_to_fit` 异常语义 | `stl_deque.h:1341` 无条件 noexcept；`bits/allocator.h:218-250` `__shrink_to_fit_aux::_S_do_it(...) noexcept` 以 `try/catch(...) { return false; }` 吞异常 | `shrink_to_fit` 未标；`__shrink_to_fit_aux` 无 catch（搬移抛出会外泄/terminate 不一致） | `shrink_to_fit() throw()`；`__shrink_to_fit_aux::_S_do_it` 加 `throw()` 与 `try/catch(...)` 返回 false，与 GCC 6.4 语义一致 | **P0-3** |
| `list.hpp` 无条件面 | `stl_list.h:831-960, 1009-1037, 1083, 1123, 1353, 1373, 1393-1539, 1657`（`get_allocator/begin..crend/empty/size/max_size/front/back/pop_front/pop_back/swap/clear/splice` 全族/`reverse`）；构造：`:596` `list(const allocator_type&) _GLIBCXX_NOEXCEPT`、`:661` `list(list&&) noexcept`；默认构造 `:585-587` 为条件 noexcept | 缺 observers、`get_allocator`、`clear`、`pop`、`splice`、`reverse`、`swap`；`list(const allocator_type&)` 与 tag 移动构造无标注（默认构造按 GCC 保持无标注） | 补 `throw()`（33 处，hunks 935–1598）；`list(const allocator_type&)`（935）、`get_allocator`（1014）、`list(const tag<list>&)`（1018）标 `throw()`；默认构造保持无标注（GCC 6.4 `stl_list.h:585-587` 条件 noexcept，B-3） | **P0-4** |
| `forward_list.hpp` 无条件面 | `forward_list.h:659-755, 996, 1042, 1059-1108, 1235`（`get_allocator/before_begin/begin/end/cbegin/cbefore_begin/cend/empty/max_size/swap/clear/splice_after` 全族/`reverse`）；构造/析构：`:449` `forward_list(const _Alloc&) noexcept`、`:542` `forward_list(forward_list&&) noexcept`、`:561` `~forward_list() noexcept`；默认构造 `:439-441` 为条件 noexcept | 同 list（缺 observers、`get_allocator`、`clear`、`swap`、`splice_after`、`reverse`；默认/分配器/tag 构造未标；析构 `~forward_list()` 无 `throw()`） | 补 `throw()`（24 处，hunks 954–2314）；`forward_list(const _Alloc&)`、`forward_list(const tag<forward_list>&)` 标 `throw()`（954/1055 区域）；默认构造保持无标注（GCC 6.4 条件 noexcept，B-3）；析构见 §5.8 | **P0-4** |
| `map.hpp` 无条件面 | `stl_map.h:328-457, 1043` | 缺 observers、`get_allocator`、`clear` | 补 `throw()`（17 处，hunks 311–986） | **P0-5** |
| `multimap.hpp` | `stl_multimap.h:328-457, 1043` 同构 | 同上 | 补 `throw()`（17 处） | **P0-5** |
| `set.hpp` 无条件面 | `stl_set.h:308-397, 650` | 缺 observers、`get_allocator`、`clear` | 补 `throw()`（13 处） | **P0-5** |
| `multiset.hpp` | `stl_multiset.h:308-397, 650` 同构 | 同上 | 补 `throw()`（13 处） | **P0-5** |
| `unordered_map.hpp` 无条件面 | `hashtable.h:483-520` + `unordered_map.h:289-351, 803, 932-1020`（`get_allocator/empty/size/max_size/begin/end/cbegin/cend/clear/bucket_count/max_bucket_count/load_factor/max_load_factor`） | 缺 observers、`clear`、`get_allocator`、桶/负载观察器；tag 移动构造用 `_M_h(0,hash,key_eq,alloc)+swap`（可分配、非 O(1)） | 补 `throw()`（16 处，含 tag 移动构造）；tag 移动构造改 `_M_h(cxx14::move(__m._M_h))` 并 `throw()`；tag 移动赋值保持无标注（GCC 6.4 条件 noexcept，B-3） | **P0-6** |
| `unordered_multimap.hpp` / `unordered_set.hpp` / `unordered_multiset.hpp` | 同上（`unordered_multimap.h:1164-`、`unordered_set.h:289-`、`unordered_multiset.h` 同构） | 同上 | 各 16 处 `throw()`；tag 移动构造同改为 `_M_h(cxx14::move(...))` + `throw()` | **P0-6** |
| `detail/container/hashtable.hpp` | `hashtable.h:1118` `_Hashtable(_Hashtable&&) noexcept`（move ctor 无条件 noexcept）；`hashtable.h:1309-1320` `_M_move_assign`（含 `__alloc_traits::_S_nothrow_move()` 分支） | 无 tag 移动构造（仅拷贝构造与 `operator=(const tag<_Hashtable>&)`）；4 个容器 tag 移动构造退回「新建空表 + swap」 | 新增 `_Hashtable(const cxx14::tag<_Hashtable>&) throw()`（449 起）：窃取 buckets/single bucket/size/hash/equal/alloc，`__ht._M_reset()` 归还单桶；修复后 4 容器 tag 移动为 O(1) 且 `noexcept` | **P0-6** |
| `detail/container/allocated_ptr.hpp` | `bits/allocated_ptr.h:52` raw ctor `noexcept`；`:65` move/takeover ctor `noexcept`；`:78` `operator=(nullptr_t) noexcept`；`:45` 模板 `_Ptr` ctor 无标注 | raw ctor 与 takeover copy ctor 无 `throw()`（`operator=(nullptr_t)` 无重载） | raw ctor（82）与 takeover copy ctor（100）补 `throw()`；模板 ctor 保持无标注；`operator=(nullptr_t)` 记 B（§5.4） | **P0-7**（跨模块 memory 修复请求，已同步 lead） |
| `vector<bool>` `operator[]` | `stl_bvector.h:854/:861` 非 noexcept；C++14 [vector.bool] 概要未要求 `noexcept` | 无标 | 无标（GCC 6.4、本机 std 13 实测与 cxx14 均一致） | **A**（非缺口） |
| `vector<bool>` `get_allocator` | C++14 [vector.bool] 概要：`allocator_type get_allocator() const noexcept;`；GCC 6.4 `stl_bvector.h:565` 公开包装未标、`:462` `_Bvector_base::get_allocator` 无条件 noexcept；本机 std 13 实测 0（`std::vector<int>` 为 1） | 无标 | 无标（与 GCC 6.4/本机 std 一致，但偏离 C++14 标准文本） | **B / 既有实现缺陷**（§3.3、§5.9） |
| `map`/`set`/`unordered_*` `at` / `key_comp` / `value_comp` / `hash_function` / `key_eq` | `stl_map.h` `at` 无 noexcept（抛 `out_of_range`）；比较器访问器见 `stl_map.h:1091-1097`（`_GLIBCXX_NOEXCEPT` 已有） | 已有 `throw()`/无标（与 GCC 一致） | 未改 | A |
| `vector`/`deque`/`list`/`fwd`/`unordered_*` `at` | 抛 `out_of_range`，GCC 6.4 无 noexcept | 无标 | 未改（负向 assert 锁定非 noexcept） | A |

- **矩阵结果**：`noexcept_matrix_new` 357 case：修复前 **191 DIFF** → 修复后 **12 DIFF**（全部为 §5.1 的 `swap` 族）。其余 345 项 SAME。
- **`throw()` 内可抛操作逐处核对**（全部 P0 新增点）：
  - 观察器/元素访问/`get_allocator`/`clear`/`pop`/`reverse`/`splice`/`swap`：函数体为指针/迭代器/大小读取、链表指针改接、节点/桶指针交换、`_M_erase` 不抛析构；无用户 T 拷贝/移动/构造，无分配器 `allocate`（`deallocate` 不抛），无比较器/hash 调用。
  - `map`/`set` 的 `clear` 只做节点摘除与 `deallocate`（析构不抛按 C++ 契约）；`swap` 为指针/比较器拷贝——但 `swap` 依据 GCC 6.4 为条件 noexcept，本次**未**加 `throw()`（§5.1）。
  - `deque::shrink_to_fit` 的搬移可抛（用户 T 拷贝/移动 + 分配），以 `__shrink_to_fit_aux` 的 `try/catch(...)` 吞掉并返回 false（GCC 6.4 `_S_do_it` 同语义）；已被 `DequeShrinkToFitSwallowsThrowingCopy` 覆盖。
  - `list`/`forward_list`/`unordered_*` 的 tag 移动构造：窃取指针/桶，`__ht._M_reset()` 仅置空指针；分配器拷贝（`_Node_alloc_type`/`_Hashtable` 以 `_M_move` 移动）与 GCC 6.4 的 `noexcept` 契约一致（若 allocator 拷贝抛则 terminate，与 GCC 同）。
  - `hashtable_policy.hpp` 的 31 处 `throw()`（行 202–486：节点/迭代器/`_Local_iterator_base` 构造与加减、`_Rehash_base::_M_reset`）与 `hashtable.hpp` 既有 2 处 `throw()`（`max_load_factor() const` 读字段、`_M_bucket_index(__node_type*)` 转调）：节点/迭代器面均为指针/字段操作，不触用户代码；`_M_bucket_index` 的安全前提见 §5.5（公开 `unordered_*` 固定 `_Hashtable_traits<true, ...>` 缓存模式，`_M_h2()(cached, bkt)` 为 `_Mod_range_hashing`，不调用户 hash；`_M_bucket_index(const _Key&, __hash_code, n)` 亦走 `_M_h2`）。无用户可抛调用。
  - `move_if_noexcept` / 强保证路径：`cxx14::move_if_noexcept` 基于 `move_traits<T>::nothrow_move = has_tag_ctor<T>::value`（1.1.4 契约 B12，非 `noexcept` 探测），故本轮为 tag 移动构造补 `throw()` **不改变**容器搬移选路；嵌套容器在契约中按 nothrow 处理；`vector`/`deque`/`list`/`fwd`/`unordered_*` 的 `move_if_noexcept` 路径无新增 terminate 面（`throw()` 仅加在 GCC 6.4 亦为无条件的 API 上）。
  - `hashtable_policy.hpp` 31 处、`hashtable.hpp` 既有 2 处与 `tree.hpp` 65 处既有 `throw()` 复核：函数体均为字段读取/指针操作/不抛比较（用户 equal 调用点 `_M_equals` 无 `throw()`，异常正常传播；非缓存 hash 的 detail 注记见 §5.5）；未发现「`throw()` 内可抛」既有缺陷。
- **修复前后数值**：`noexcept_matrix` 191→12 DIFF（357 case）；`ctor_traits` 94→88 DIFF（222 case）。`ctor_traits` 剩余 88 项分类：tag 移动模型 trait 假阴性（`is_nothrow_move_constructible` / `is_nothrow_move_assignable` / `is_nothrow_default_constructible` / `is_nothrow_constructible<S,S&&>` 在 C++14 语言模式测 `T(T&&)` / `T::operator=(T&&)` / `T()`，cxx14 无语言级 move 载体）占 72 项；GCC 6.4 条件构造（`vector`/`vector<bool>` 默认构造与 move assign、`deque` move assign、`map`/`set`/`unordered_*` 移动 ctor、`list`/`fwd`/`unordered_*` 默认 ctor、`priority_queue` 移动 ctor/assign）占 15 项；`array::is_nothrow_constructible<S,S&&>` 1 项（`array` 无 tag 移动构造载体，1.1.4 已登记）。逐容器明细见 `traits_new.out`。

### 3.2 条件 noexcept 登记（GCC 6.4 为条件 `noexcept(expr)`/`_GLIBCXX_NOEXCEPT_IF` 或工厂函数无标注 → 保持无标注）

| API / 容器 | GCC 6.4 参考 | 依据 | 处理 | 等级 |
|---|---|---|---|---|
| `swap`：`array` / `map` / `multimap` / `set` / `multiset` / 4×`unordered_*` / `stack` / `queue` / `priority_queue`（12 个） | `stl_array.h:117` `noexcept(__is_nothrow_swappable<_Tp>::value)`；`stl_map.h:1032`、`stl_set.h:412`、`stl_multimap.h:706`、`stl_multiset.h:408` `_GLIBCXX_NOEXCEPT_IF(__is_nothrow_swappable<_Compare>::value)`；`unordered_map.h:817` 等 `noexcept(noexcept(_M_h.swap(__x._M_h)))`；`stl_stack.h:158` `noexcept(noexcept(__x.swap(__y)))`；`stl_queue.h:243`；`stl_queue.h:541` `noexcept(noexcept(swap(__q.c, __q.comp)))` | C++98 无 `noexcept(expr)`、无 `is_nothrow_swappable`/`noexcept(noexcept(...))` 的 SFINAE/常量表达式探测；条件语义不可表达。加无条件 `throw()` 会把「用户比较器/元素 swap 可抛」误承诺为不 terminate，与 GCC 6.4 条件语义相反 | 保持无标注；矩阵中 12 项 DIFF 为 B 类；C++14 测试负向锁定 `!noexcept(C::swap)` 形态 | **B-1** |
| `vector` 默认构造、`vector` move assign；`vector<bool>` move assign | `stl_vector.h:286-298` `noexcept(is_nothrow_default_constructible<_Alloc>::value)`；`:371` `noexcept(_Alloc_traits::_S_nothrow_move())`；`stl_bvector.h:166`、`:205` 同构 | 条件依赖 allocator trait | 保持无标注（默认构造与 move assign 在 cxx14 为 tag 形态/新分配路径）；`vector` move ctor 在 GCC 6.4 无条件——cxx14 语言级 `vector(vector&&)` 不存在，tag 移动构造 `vector(const tag<vector>&)` 已在 1.1.4 标 `throw()` | **B-2/B-3** |
| `deque` move assign | `stl_deque.h:531` `noexcept(_Alloc_traits::_S_always_equal())` | 条件依赖 allocator `is_always_equal`（C++11 trait；C++98 无） | 保持无标注；`deque` move ctor GCC 6.4 无标注（本机 std 13 实测 `deque(deque&&)` 也非 noexcept，B） | **B-3** |
| `map`/`multimap`/`set`/`multiset` move ctor | `stl_map.h:197`、`stl_set.h:187` 等 `noexcept(is_nothrow_copy_constructible<_Compare>::value)`（及 allocator `_S_nothrow_move` 条件分支） | C++98 无 `is_nothrow_copy_constructible`；比较器拷贝可抛 | 保持无标注；tag 移动构造（`map(const tag<map>&)`）现有实现拷贝比较器/分配器后窃取树根，未标 `throw()`（GCC 6.4 为条件），负向 C++14 assert 锁定 | **B-3** |
| `list`/`forward_list` 默认构造；`unordered_*` 默认构造 / 语言级 move ctor / move assign | `stl_list.h:585-587` `list() noexcept(is_nothrow_default_constructible<_Node_alloc_type>::value)`；`forward_list.h:439-441` 同构；`unordered_map.h:175/266` `= default`（move ctor 由 `_Hashtable(_Hashtable&&) noexcept`（`hashtable.h:408`）决定；move assign 由 `_Hashtable::operator=(_Hashtable&&)` 条件 noexcept（`hashtable.h:451-454`）决定） | 默认构造依赖 allocator 构造；`unordered_*` tag 移动构造已按 `_Hashtable(_Hashtable&&) noexcept` 标 `throw()`（P0-6）；tag 移动赋值保持无标注（GCC 条件）；语言级 `T(T&&)` 不存在属 B-2 | `list()`/`forward_list()` 保持无标注（GCC 6.4 条件 noexcept）；`unordered_*` tag 移动赋值保持无标注；语言级 `C(C&&)` 不存在属 B-2 | **B-2/B-3** |
| `priority_queue` move ctor / move assign；`stack`/`queue` move assign（条件面） | `stl_queue.h:453` 条件 `noexcept(noexcept(_Sequence(std::move(...))))`；`stl_queue.h:453-476` 等；`stack`/`queue` 的 allocator 扩展 ctor 无标注 | 依赖底层容器 move/分配器 trait | 保持无标注（未改 `stack.hpp`/`queue.hpp`/`priority_queue.hpp`） | **B-3** |
| `vector` `shrink_to_fit` | `stl_vector.h:725-727` 无 noexcept 标注；`bits/allocator.h:218-250` `__shrink_to_fit_aux` 吞异常 | 公开面 cxx14 既有 `noexcept`（矩阵与 std 一致）；实现走辅助 try/catch | 未改 | A |

### 3.3 `vector<bool>` `get_allocator` / `operator[]` 口径（含既有实现缺陷登记）

- **`operator[]`**：GCC 6.4 `stl_bvector.h:854/:861` 未标 noexcept，C++14 [vector.bool] 概要亦未要求 `noexcept`；本机 `std::vector<bool>` 实测 0，cxx14 同为 0 → **A（非缺口）**，保持原样。
- **`get_allocator()`**：C++14 [vector.bool] 概要明确写 `allocator_type get_allocator() const noexcept;`（[vector.bool] 概要 23.3.7；[container.requirements] 通用要求之外，概要逐成员给出）。但 GCC 6.4 `stl_bvector.h:565` 的公开 `get_allocator()` 包装未标 noexcept（仅 `:462` `_Bvector_base::get_allocator` 无条件 noexcept），本机 libstdc++ 13 实测 `noexcept(std::vector<bool>&::get_allocator())` = 0（`std::vector<int>` 为 1），cxx14 同为 0。即：**参考实现与本库一致，但均偏离 C++14 标准文本**。
- 处置：**非 1.1.5 引入**（1.1.4 基线即无标），G5 轮不改库代码（只做测试/门禁整改），登记为 **B / 既有实现缺陷**（§5.9），并回报 lead 协调后续归属轮给 `vector<bool>::get_allocator()` 补 `throw()`（同时需评估 `vector<bool>` 的 `allocator_type` 返回路径可抛性——当前实现返回成员拷贝，`throw()` 前提与 `vector<int>` 相同）；C++14 测试以 `!noexcept` 锁定现状并加注标准要求。

## 4. P0 修复详情

> 编号对照（源码/测试注释中的追踪号）：**A-CONTAINER-1.1.5-001** = `deque::shrink_to_fit` 异常吞吐（`deque.hpp:532`）；**-002** = `_Hashtable` 与 4 个 `unordered_*` 的 tag 移动构造 noexcept（`unordered_map.hpp:197` 等）；**-003** = `list`/`forward_list` 分配器构造与 tag 移动构造 noexcept；**-004** = 公开面无条件 noexcept 观察器/访问器补 `throw()`；**-005** = `detail/container/allocated_ptr.hpp` 构造 noexcept（`allocated_ptr.hpp:81/99`）。

### 4.1 P0-1：`array` 无条件 noexcept 面补 `throw()`（23 处）

- GNU/GCC 6.4 `stl_array.h:122-200`：`begin/end/rbegin/rend/cbegin/cend/crbegin/crend`（含 const 重载）、`size/max_size/empty`、`front/back/data`、`operator[]`（含 const）全部为裸 `noexcept`。
- 修复：`include/cxx14/container/array.hpp` 23 处声明补 `throw()`（hunks 156–306）；`at`（抛 `out_of_range`）与 `swap`（GCC 6.4 条件 noexcept）不加。
- 语义：函数体为 `_AT_Type::_S_ref` 指针解引用/长度常量，不抛。

### 4.2 P0-2：`vector` / `vector<bool>` 的 `cbegin/cend/crbegin/crend` 补 `throw()`（8 处）

- GCC 6.4 `stl_vector.h:621-648`、`stl_bvector.h:812-824` 为裸 `noexcept`；cxx14 `begin/end/rbegin/rend` 已有 `throw()`，仅缺 c 族。
- 修复：`include/cxx14/container/vector.hpp` 1815/1824/1833/1842（`vector<T>`）与 3247/3251/3255/3259（`vector<bool>`）补 `throw()`。

### 4.3 P0-3：`deque` 无条件 noexcept 面 + `shrink_to_fit` 异常吞吐

- GCC 6.4 `stl_deque.h:1341` `shrink_to_fit() noexcept`；`bits/allocator.h:218-250` `__shrink_to_fit_aux::_S_do_it(_Tp&) noexcept { try { __c = _Tp(__c); return true; } catch(...) { return false; } }`。
- 修复：`include/cxx14/container/deque.hpp` 补 `throw()` 28 处：`get_allocator`、`begin/end/rbegin/rend/cbegin/cend/crbegin/crend`、`size/max_size/empty/clear/pop_front/pop_back/front/back/operator[]` 及 const（hunks 1395–1620、2547–2613）；`shrink_to_fit()` 标 `throw()`（1623）；`__shrink_to_fit_aux::_S_do_it`（528–545）补 `throw()` 并改为 `try { _Deque __tmp(__c); __c.swap(__tmp); return true; } catch (...) { return false; }`（GCC 6.4 `bits/allocator.h:218-250` `_S_do_it` 同语义：分配/构造失败时保持原容器不变并返回 false）；`_M_shrink_to_fit()`（3174）无需改动（`__shrink_to_fit_aux` 仅在容量可收缩时被调用并返回 bool，`shrink_to_fit` 吞掉失败结果）。
- 行为测试：`DequeShrinkToFitSwallowsThrowingCopy`（元素拷贝 armed 抛异常 → `shrink_to_fit()` 不终止、不抛，元素值不变）；`DequeShrinkToFitActuallyShrinks`（无抛时完成收缩）。

### 4.4 P0-4：`list` / `forward_list` 无条件 noexcept 面（57 处）

- GCC 6.4 `stl_list.h:831-960, 1009-1037, 1083, 1123, 1353, 1373, 1393-1539, 1657`；`forward_list.h:659-755, 996, 1042, 1059-1108, 1235`；构造：`stl_list.h:580/611/700`、`forward_list.h:345/611/639/642`（默认/分配器/tag 移动构造、析构）。
- 修复：
  - `list.hpp`：`throw()` 33 处（hunks 935–1598）：`list(const allocator_type&)`（935，GCC 6.4 `stl_list.h:596` 无条件 `_GLIBCXX_NOEXCEPT`）、`get_allocator`（1014）、`list(const cxx14::tag<list>&)`（1018，O(1) 窃取节点）、`begin/end/rbegin/rend/cbegin/cend/crbegin/crend`、`empty/size/max_size/front/back`、`pop_front/pop_back`、`swap`、`clear`、`splice` 全族（含 C++11 rvalue/const_iterator 形态）、`reverse`。默认构造 `list()` 保持无标注（GCC 6.4 `stl_list.h:585-587` 为条件 `noexcept(is_nothrow_default_constructible<_Node_alloc_type>::value)`）。
  - `forward_list.hpp`：`throw()` 24 处（hunks 954–2314）：`forward_list(const _Alloc&)`（954，GCC 6.4 `forward_list.h:449` 无条件 `noexcept`）、`forward_list(const cxx14::tag<forward_list>&)`（1055，O(1) 窃取节点）、`get_allocator`、`before_begin`、`begin/end/cbegin/cbefore_begin/cend`、`empty/max_size`、`swap`、`clear`、`splice_after` 全族、`reverse`。默认构造 `forward_list()` 保持无标注（GCC 6.4 `forward_list.h:439-441` 条件 noexcept）；析构见 §5.8。
- 说明：`splice`/`splice_after` 体为指针改接（`_M_transfer`/`_M_splice_after`），不触碰用户 T；`_M_check_equal_allocators` 以 `CXX14_BUILTIN_ABORT()` 处理 alloc 不等（不抛）。`list`/`forward_list` tag 移动构造体为分配器拷贝（`_Node_alloc_type(...)`）+ 指针窃取；与 GCC 6.4 无条件 noexcept 对齐（分配器拷贝抛则 terminate，同 GCC 契约）。
- 行为测试：`ListTagMoveStealsNodes`、`ForwardListTagMoveStealsNodes`（移动后源清空、元素保留、节点指针被窃取）；`UnconditionalOpsDoNotTouchThrowingElements` 覆盖 `clear`/`pop_front` 等不触用户拷贝。

### 4.5 P0-5：`map` / `multimap` / `set` / `multiset` 无条件 noexcept 面（60 处）

- GCC 6.4：`stl_map.h:328-457, 1043`、`stl_multimap.h` 同构、`stl_set.h:308-397, 650`、`stl_multiset.h` 同构 → `get_allocator`、`begin/end/rbegin/rend/cbegin/cend/crbegin/crend`（含 const）、`empty/size/max_size`、`clear` 为无条件 noexcept；`swap` 为条件（B-1，未加）。
- 修复：`map.hpp` 17 处、`multimap.hpp` 17 处、`set.hpp` 13 处、`multiset.hpp` 13 处补 `throw()`（hunks 见 §7 表）；`at`、`key_comp`/`value_comp` 未动（A）。
- 语义：`clear` 走 `_M_erase` 递归摘节点 + `deallocate`（析构不抛）；比较器访问器为返回缓存比较器（GCC 6.4 本身 `_GLIBCXX_NOEXCEPT`）。
- 行为测试：`ThrowingComparatorInMapInsertPropagates`（比较器 armed 抛异常 → `insert` 传播 `runtime_error`，不 terminate；不变量：未插入、size 不变）；`ThrowingComparatorInMapSwapPropagates`（`swap` 无 `throw()`，比较器拷贝抛异常可传播；B-1 形态锁定）。

### 4.6 P0-6：4 个 `unordered_*` 无条件 noexcept 面 + `_Hashtable` tag 移动构造（65 处）

- GCC 6.4：`hashtable.h:483-520`（`begin/end/cbegin/cend` 等）、`unordered_map.h:289-351, 803, 932-1020`（`get_allocator/empty/size/max_size/begin/end/cbegin/cend/clear/bucket_count/max_bucket_count/load_factor/max_load_factor`）；`hashtable.h:1118` `_Hashtable(_Hashtable&&) noexcept` 无条件；`unordered_map.h:175` move ctor `= default`。
- 修复：
  - `unordered_map.hpp`（hunks 195/298–360/714–841，含 const 重载）、`unordered_multimap.hpp`、`unordered_set.hpp`、`unordered_multiset.hpp` 同构各 16 处 `throw()`：观察器、`clear`、`get_allocator`、桶/负载观察器、tag 移动构造。tag 移动赋值 `operator=(const tag<C>&)` 保持无标注：GCC 6.4 `_Hashtable::operator=(_Hashtable&&)` 为条件 noexcept（`hashtable.h:451-454`），归 B-3。
  - `unordered_*` 的 tag 移动构造原实现 `: _M_h(0, cxx14::move(__m._M_h.hash_function()), cxx14::move(__m._M_h.key_eq()), __m._M_h.get_allocator())` + `swap`（新分配桶、节点搬迁，可抛且非 O(1)）；改为 `: _M_h(cxx14::move(__m._M_h))` 并标 `throw()`，与 GCC 6.4 `= default`（`_Hashtable(_Hashtable&&) noexcept` 窃取）对齐。
  - `detail/container/hashtable.hpp` 新增 `_Hashtable(const cxx14::tag<_Hashtable>&) throw()`（449 起）：拷贝/移动 hash、key_eq（`__hashtable_base` 基类初始化）、移动分配器、窃取 `_M_buckets`/`_M_single_bucket`/`_M_bucket_count`/`_M_element_count`/`_M_rehash_policy`/`_M_next_resize`，随后 `__ht._M_reset()` 将源归还单桶状态（源保持可析构/可赋值）。
  - `hash`/`equal` 调用：公开 `unordered_*` 固定 `_Hashtable_traits<true, ...>`（缓存 hash），`_M_bucket_index(node, bkt)` 不调用户 hash；tag 移动构造不调用用户 hash/equal/谓词。行为测试：`UnorderedMapTagMoveStealsBucketsAndNodes`、`UnorderedMapTagMoveEmptySingleBucketSource`（空源移动后不悬垂）、`ThrowingHashInUnorderedInsertPropagates`（用户 hash armed 抛异常 → `insert` 传播，不 terminate）。

### 4.7 P0-7：`detail/container/allocated_ptr.hpp`（跨模块 memory 修复请求）

- 背景：`memory` 模块审计（r5-alloc2）发现 GCC 6.4 `bits/allocated_ptr.h:52` raw ctor `noexcept`、`:65` move/takeover ctor `noexcept`，cxx14 `detail/container/allocated_ptr.hpp`（container 归属）未标；探针在 `.../probes/memory/noexcept_cxx14_probe.cpp`。已同步 lead 并直接修复（文件归 container）。
- 修复：`__allocated_ptr(_Alloc& __a, pointer __p) throw()`（82 区域）；`__allocated_ptr(const __allocated_ptr& __other) throw()`（100 区域）；模板 `_Ptr` ctor 按 GCC 6.4 保持无标注；`operator=(nullptr_t)` 无对应重载（GCC 6.4 :78 noexcept）记 B-4。
- 证据：`alloc_ptr_probe` 输出 raw ctor `noexcept`=1、takeover copy `is_nothrow_constructible<P, const P&>`=1、模板 ctor=0；C++14 测试静态断言覆盖前两项及模板 ctor 负向。

## 5. P1/B 登记（本轮不修）

### 5.1 B-1：12 个条件 `swap` 保持无标注

- 清单与 GCC 6.4 依据见 §3.2；对拍矩阵 12 项 DIFF 全在此：`array::swap`、`map/multimap/set/multiset::swap`、`unordered_map/unordered_multimap/unordered_set/unordered_multiset::swap`、`stack/queue/priority_queue::swap`。
- 理由：GCC 6.4 为 `noexcept(expr)`/`_GLIBCXX_NOEXCEPT_IF`；C++98 无 `noexcept(expr)`、无 `is_nothrow_swappable`、无 `is_always_equal` 的常量表达式探测；无条件 `throw()` 会承诺「比较器/元素 swap 抛异常即 terminate」，与 GCC 6.4 条件语义相反，且可能违反用户可见行为（`MapSwapPropagatesComparatorThrow` 验证当前可传播）。
- 备注：`deque`/`list`/`forward_list`/`vector`/`vector<bool>` 的 `swap` 在 GCC 6.4 为无条件 noexcept，cxx14 已具备（矩阵 SAME）；本轮未新增（已存在）。
- 参考侧观察：本机 libstdc++ 13 对部分条件 swap 已无条件化（如 `array::swap` 视 `is_nothrow_swappable` 在 C++17 后简化），故 std13 对拍为 1 而 GCC 6.4 为条件；以 GCC 6.4 为基准记 B。

### 5.2 B-2：tag 移动模型下 `is_nothrow_*` 语言操作假阴性

- cxx14 在 C++98 无语言级 move ctor/assign，移动入口为 `C(cxx14::tag<C>)` 构造与 `operator=(const tag<C>&)`（1.1.4 契约 B12）。`cxx14::is_nothrow_move_constructible<T>` 在 C++14 模式展开为 `is_nothrow_constructible<T, T&&>`（测 `T(T&&)`，对 cxx14 容器落到拷贝构造 → false），C++98 模式为 `is_nothrow_copy_constructible<T>`；`is_nothrow_move_assignable` 同构。
- 后果：对 `list`/`forward_list`/`unordered_*` 等「tag 移动构造已标 `throw()`」的容器，`is_nothrow_constructible<C, cxx14::tag<C>>` 为 **true**（真实判定），但 `is_nothrow_move_constructible<C>` 在 C++14 模式仍为 false（与 std 的 true 不同）→ 记 B；`is_nothrow_constructible<C, C&&>` 同理（`C&&` 非 tag）。
- 不建议为对齐 std 而把 `is_nothrow_move_constructible<C>` 特判为 tag 查询：1.1.4 已定案其语义（B12），且容器 tag 移动仅覆盖容器自身，不由 `is_nothrow_move_constructible` 统一改变；契约/文档已登记。

### 5.3 B-3：条件构造/赋值保持无标注

- 清单及 GCC 6.4 依据见 §3.2：`vector` 默认构造/move assign、`vector<bool>` move assign、`deque` move assign、`map`/`multimap`/`set`/`multiset` 移动 ctor、`list`/`forward_list` 默认构造、`unordered_*` 默认构造与语言级 move、`priority_queue` 移动 ctor/assign、`stack`/`queue` move assign。
- 说明：`list()`/`forward_list()` GCC 6.4 无标注（allocator 构造可抛）；本机 std 为条件。`unordered_*` tag 移动已按 `_Hashtable(_Hashtable&&) noexcept` 对齐（P0-6），但语言级 `C(C&&)` 不存在属 B-2。
- 其中 15 项为 `ctor_traits` 的 DIFF 来源（如 `vector` default ctor/move ctor/move assign、`deque` move assign、`map`/`set`/`unordered_*` move ctor/assign 等）；另 72 项为 B-2 假阴性。

### 5.4 B-4：`allocated_ptr::operator=(nullptr_t)` 无对应重载

- GCC 6.4 `bits/allocated_ptr.h:78` 有 `__allocated_ptr& operator=(nullptr_t) noexcept`（释放托管对象并置空）；cxx14 仅有 `operator=(const __allocated_ptr&)`（接管）。属功能缺口而非异常规范缺口（P1），登记不改；当前 memory 模块对 `allocated_ptr` 使用不依赖该重载。

### 5.5 B-5：detail 层非缓存 hash 模式下 `_M_bucket_index` 的 `throw()` 前提

- `hashtable.hpp:941-945`：`_Hashtable::_M_bucket_index(__node_type* __n) const throw()` 转调 `__hash_code_base::_M_bucket_index(__n, _M_bucket_count)`。
  - 缓存模式（`_Hashtable_traits<true, ...>`，`_Hash_code_base<_Key,_Value,_ExtractKey,_H1,_H2,_Hash,true>`）：`_M_bucket_index(const __node_type*, n)` = `_M_h2()(__p->_M_hash_code, n)`（`_Mod_range_hashing`，仅模运算，不调用户 hash）→ `throw()` 安全。
  - 非缓存模式（`_Hash_code_base<..., _Default_ranged_hash, false>`，`hashtable_policy.hpp:655-661`）：`_M_bucket_index(const __node_type*, n)` = `_M_ranged_hash()(_M_extract()(...), n)`，会调用用户 `_H1` hash（可抛）。若以 `_Hashtable_traits<false, ...>` 直接实例化 `_Hashtable`，则 `_M_bucket_index` 的 `throw()` 内可能调用可抛用户 hash → terminate 风险。
- 可达性：4 个公开 `unordered_*` 固定 `_Hashtable_traits<true, ...>`（`unordered_map.hpp:126`、`unordered_multimap.hpp:125`、`unordered_set.hpp:94`、`unordered_multiset.hpp:107`，缓存 hash），该路径不可达；`hashtable.hpp` 为 detail 私有模板，无公开面入口。登记不改；若后续开放 `_Hashtable_traits<false>` 或非缓存公开容器，须先使 `_M_bucket_index` 去 `throw()`。
- 用户 equal/hash 调用点核对：`_M_equals`（`hashtable_policy.hpp:1295`）未标 `throw()`；`_M_hash_code` 等用户 hash 调用点均无 `throw()`；新增的 `_Hashtable` tag 移动构造（`hashtable.hpp:452`）不调用户 hash/equal。`ThrowingHashInUnorderedInsertPropagates` 验证缓存模式下用户 hash 抛异常经 `insert` 正常传播。

### 5.6 B-6：`tag<T>` 构造与 `cxx14::move()` 非 noexcept（跨模块 move 观察）

- `cxx14::move(x)` 返回 `tag<T>`（按值）；`tag(T&)` 构造与 `move(T&)` 返回均无 `throw()`。因此用户写 `noexcept(T(cxx14::move(x)))` 在 C++14 模式为 **false**（即使 `T` 的 tag 构造已标 `throw()`；原因是 `cxx14::move(x)` 本身的 `noexcept`=0 且 tag 拷贝传递），而 `noexcept(T(std::move(x)))` 对 move-only/带 noexcept move ctor 的 T 为 true；`noexcept(cxx14::move(x))` 也是 0。
- 容器内部使用 tag 时以 `is_nothrow_constructible<C, tag<C>>`/`is_nothrow_constructible<T, const tag<T>&>` 判定，不受影响；`move_if_noexcept` 走 `has_tag_ctor`（1.1.4 契约），亦不受影响。
- 建议 move 模块 owner 评估给 `tag(T&)` 与 `move(T&)` 标 `throw()`（改动局部）；但涉及全库 `tag` 语义与跨模块一致性，**不在 container 范围**，仅登记回报 lead。C++14 测试未对 `noexcept(T(cxx14::move(x)))` 作断言（避免依赖未定语义），只测 `is_nothrow_constructible<C, tag<C>>` 与 `noexcept(C(tag 左值))`。

### 5.7 B-7：`~forward_list()` 未显式 `throw()`

- GCC 6.4 `forward_list.h:561` 为 `~forward_list() noexcept`；cxx14 `forward_list.hpp:1067` 为 `~forward_list() `（无 `throw()`，空体）。C++14 语言模式下析构函数隐式 noexcept，`noexcept(declval<forward_list<int>&>().~forward_list())` 与 std 一致（无矩阵/构造矩阵差异，故非 P0）；C++98 目标档无 noexcept 语义。本轮未改（保持「最小」与已构建验证状态一致）；建议后续轮次统一清理或登记为 A/可选。其余容器析构（`vector`/`deque`/`list`/`map`/`set`/`unordered_*` 等）已有 `throw()` 或隐式 noexcept，无对拍差异。

### 5.9 B-8：`vector<bool>::get_allocator()` 未按 C++14 [vector.bool] 标 `noexcept`（既有实现缺陷）

- 标准：[vector.bool] 概要要求 `allocator_type get_allocator() const noexcept;`（与 `vector<int>`/`deque`/`list` 等 `get_allocator` 一致）。
- 现状：cxx14 `include/cxx14/container/vector.hpp` 的 `vector<bool>::get_allocator()` 无 `throw()`（继承 `_Bvector_base::get_allocator` 的拷贝路径）；GCC 6.4 `stl_bvector.h:565` 公开包装未标（`:462` 基类为 noexcept）；本机 libstdc++ 13 实测 0。三处一致 → 对齐参考实现但偏离标准文本。
- 影响：`noexcept(std::declval<cxx14::vector<bool>&>().get_allocator())` 为 false，与 `noexcept(std::declval<std::vector<int>&>().get_allocator())` 为 true 不一致；`is_nothrow_*` 观察面受影响。属 1.1.4 基线既有实现缺口，**非 1.1.5 引入**（1.1.5 的 P0 面仅按 GCC 6.4 无条件 noexcept 清单补齐，`get_allocator` 对 `vector<bool>` 在 GCC 6.4 公开面未标，未纳入）。
- 处置：本轮 G5 只做测试/门禁整改，**不改库代码**；登记为 **B / 既有实现缺陷**，建议后续归属轮（container owner）给 `vector<bool>::get_allocator()` 补 `throw()`（返回 `allocator_type` 拷贝，与 `vector<int>::get_allocator()` 同前提），并同步 C++98/C++14 正向断言与 §3.3 表格；已回报 lead 协调。
- 说明：`vector<bool>` 的 `operator[]` 标准未要求 `noexcept`（各实现均 0），非缺陷。

## 6. P2（本轮处置）

### 6.1 测试补齐

- 新增 `tests/unit/container/container_noexcept_cxx14_a_review_test.cpp`（C++98 gtest，13 TEST / 100 EXPECT）：
  - 正向编译期：成员指针 `ret (Cls::*p)(params) throw() = &Cls::name` 锁定公开面 P0 修复面（array 观察器/`operator[]`；vector/vbool c 族；deque 全套含 `shrink_to_fit`；list/fwd 观察器、`clear`、`pop`、`splice` 族、`reverse`、`swap`、`get_allocator`、默认/分配器构造、tag 移动构造；4×assoc 观察器/`get_allocator`/`clear`；4×unordered 观察器/`clear`/`get_allocator`/桶与负载观察器；`hashtable` tag 移动构造不直接测，由容器 tag 移动覆盖）。`allocated_ptr` 为 detail 内部类型，不在 tests 引用（内部实现缺陷登记见 §4.7/§5.4）。
  - 负向运行期（`throw()`/无 `throw()` 下用户操作抛异常必须传播、不得 terminate）：`ThrowingComparatorInMapInsertPropagates`、`ThrowingComparatorInMapSwapPropagates`、`ThrowingHashInUnorderedInsertPropagates`、`ThrowingElementInArraySwapPropagates`（`array::swap` 无 `throw()`，元素抛异常可传播；B-1 形态）、`ThrowingElementInListPushBackPropagates`、`DequeShrinkToFitSwallowsThrowingCopy`。
  - 行为正向：`DequeShrinkToFitActuallyShrinks`、`UnconditionalOpsDoNotTouchThrowingElements`、`ListTagMoveStealsNodes`、`ForwardListTagMoveStealsNodes`、`UnorderedMapTagMoveStealsBucketsAndNodes`、`UnorderedMapTagMoveEmptySingleBucketSource`。
- 新增 `tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp`（C++14 模式，156 `static_assert` + 4 TEST）：
  - 静态断言修复面：`array`（观察器/`front/back/data`/`operator[]` 及 const）、`vector`/`vector<bool>`（`cbegin` 族 + 既有 `swap`/`clear`/`operator[]`）、`deque`（全套 + `shrink_to_fit`）、`list`/`forward_list`（全套 + 默认/分配器/tag 构造）、`map`/`set`/`unordered_*`（观察器、`get_allocator`、`clear`、桶/负载、tag 移动/赋值）。`allocated_ptr` 属 detail 内部实现，R14 整改后不在 tests 断言（缺陷登记保留在 §4.7/§5.4，测试只测公开 API）。
  - 静态断言 B 类形态：12 个 `swap` 的 `!noexcept`；`at` 的 `!noexcept`；`map`/`set` tag 移动 ctor `!noexcept`；`deque` tag 移动 ctor `!noexcept`；`list`/`forward_list` 默认构造 `!noexcept`。
  - 运行期（C++14 模式）：`ThrowingComparatorInMapInsertPropagates`、`ThrowingHashInUnorderedInsertPropagates`（用户比较器/hash 抛异常经 `insert` 传播）；`ThrowingElementSwapInArrayPropagates`（`array::swap` 元素抛异常传播）；`TagMoveStealsNodesAndBucketsCxx14Mode`（tag 移动在 C++14 模式下窃取节点/桶且源复位）。

### 6.2 负向编译用例 0 新增（载体原因）

- 本轮未新增 `tests/negative/container/*.cpp`：C++98 下无法以「编译期拒绝」形式跨编译器区分「过宽的 `throw()`」或「缺失 `throw()`」——成员指针从 `void (C::*)()` 到 `void (C::*)() throw()` 的转换 g++ 13 宽松接受（即使 `-pedantic-errors`），clang 18 拒绝；跨编译器形态不一致，不适合作为负向门禁。改以运行期异常传播测试（上节 5 项负向用例）锁定「无 `throw()` 的 API 必须传播用户异常」与「`throw()` 的 API 不触用户可抛操作」；C++14 测试以 `static_assert` 锁定 `false` 形态（12 swap、`at` 等）。已有 37 项负向用例全部通过（无回归）。

### 6.3 平台/口径备注

- 探针与测试均在 Ubuntu 24.04（g++ 13.3、clang 18）与 vendored GCC 6.4 源码对照下完成；1.1.5 三机严格验证由版本收尾统一执行（本报告不含三机结果）。
- `noexcept` 是 C++11 语言特性；1.1.5 的「C++14 对拍」在 C++14 语言模式（`g++ -std=c++14`）下完成，C++98 目标档以 `throw()` 等价形态与成员指针/运行期测试锁定。
- 测试侧不以任何平台/编译器/实现差异作为边界：C++14 对拍迁移至 `tests/cxx14/container/`，C++98 单测只保留本库契约直接断言、成员指针正向断言与运行期传播断言；标准强制项按 C++14 文本对拍。见 §10。

## 7. 变更文件

| 文件 | 改动 | 处数 |
|---|---|---|
| `include/cxx14/container/array.hpp` | 观察器/元素访问 `throw()` | 23 |
| `include/cxx14/container/vector.hpp` | `vector` 与 `vector<bool>` 的 `cbegin/cend/crbegin/crend` `throw()` | 8 |
| `include/cxx14/container/deque.hpp` | `__shrink_to_fit_aux::_S_do_it` 补 `throw()` + `try/catch`（1）；`shrink_to_fit()` 补 `throw()`（1）；观察器/访问器（23）与 `pop_front/pop_back/swap/clear`（3）补 `throw()` | 28 |
| `include/cxx14/container/list.hpp` | 无条件面 `throw()`（含默认/分配器/tag 移动构造、`splice` 族、`reverse`、`get_allocator`、`clear`、`pop`、`swap`） | 33 |
| `include/cxx14/container/forward_list.hpp` | 无条件面 `throw()`（含分配器/tag 移动构造、`splice_after` 族、`reverse`、`get_allocator`、`clear`、`swap`） | 24 |
| `include/cxx14/container/map.hpp` | 观察器/`get_allocator`/`clear` `throw()` | 17 |
| `include/cxx14/container/multimap.hpp` | 同上 | 17 |
| `include/cxx14/container/set.hpp` | 同上 | 13 |
| `include/cxx14/container/multiset.hpp` | 同上 | 13 |
| `include/cxx14/container/unordered_map.hpp` | 观察器/`clear`/`get_allocator`/桶与负载 `throw()`；tag 移动构造改 `_M_h(cxx14::move(...))` + `throw()` | 16 |
| `include/cxx14/container/unordered_multimap.hpp` | 同上 | 16 |
| `include/cxx14/container/unordered_set.hpp` | 同上 | 16 |
| `include/cxx14/container/unordered_multiset.hpp` | 同上 | 16 |
| `include/cxx14/detail/container/hashtable.hpp` | 新增 `_Hashtable(const tag<_Hashtable>&) throw()`（O(1) 窃取 + `__ht._M_reset()`） | 1（+27 行实现） |
| `include/cxx14/detail/container/allocated_ptr.hpp` | raw ctor、takeover copy ctor 补 `throw()` | 2 |
| `tests/unit/container/container_noexcept_cxx14_a_review_test.cpp` | 新增（C++98 13 TEST） | 新文件 |
| `tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp` | 新增（C++14 156 static_assert + 4 TEST；R14 整改后） | 新文件 |
| `docs/验证/1.1.5/container.md` | 本报告 | 新文件 |

> 合计 15 个源码头、243 处 `throw()` 标注（含 1 处 `__shrink_to_fit_aux`、1 处 `_Hashtable` tag 移动构造、2 处 `allocated_ptr` 构造）+ `hashtable.hpp` 27 行新构造实现 + `deque::shrink_to_fit` 异常吞吐 + 4 个 `unordered_*` tag 移动实现调整。未触碰共享归属文件 `detail/container/pair.hpp`（utility）、`allocator.hpp`（memory）、`functional_hash.hpp`（functional），亦未改 `stack.hpp`/`queue.hpp`/`priority_queue.hpp`。

## 8. 测试与门禁结果

| 检查 | 命令 | 结果 |
|---|---|---|
| 构建目录 | `cmake -S . -B /home/honor/桌面/tmp/cxx14-115-container-build -G Ninja -DCMAKE_BUILD_TYPE=Release`（含 `CXX14_ENABLE_CXX14_TESTS=TRUE`）；`ninja -j2 <52 个 container 目标>` | 配置成功；**100/100 目标构建成功**（`build_container_after.log`） |
| container ctest | `ctest --test-dir <build> -R "unit_container|regression_container|cxx14_container" --output-on-failure` | **52/52 PASS**（36 unit + 15 regression + 1 cxx14；`ctest_container.log`） |
| 新 C++98 TU | 同上目标 `cxx14_test_unit_container_container_noexcept_cxx14_a_review_test` | **13/13 PASS**（100 EXPECT） |
| 新 C++14 TU | 同上目标 `cxx14_test_cxx14_container_container_noexcept_cxx14_a_review_test` | **4/4 PASS**（156 static_assert 编译期通过；R14 整改后） |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4` | **37/37 PASS**（`negative_container.log`） |
| 守卫 | `tools/test_purity.py --module container --gate` / `tools/check_contract_refs.py --module container` / `tools/check_test_includes.py` / `tools/check_license_headers.py` / `tools/layer_guard.py --gate` / `tools/check_layout.py` | purity 8 项 FAIL 0；契约 6 项 FAIL 0；include 粒度 PASS（1052 条 cxx14 include，允许 21 头）；license total=854 bad=0；layer PASS（158 头，违规 0，悬空 0）；layout 合规 |
| C++98 严格头编译 | 17 公开头 ×（g++ 13.3、clang 18）`-std=c++98 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only` | 4 组合全部通过（0 告警/0 错误） |
| C++14 严格头编译 | 17 公开头 ×（g++ 13.3、clang 18）`-std=c++14 -Wall -Wextra -Werror -fsyntax-only` | 全部通过 |
| 探针 | `noexcept_matrix_new`（357 case） | 修复前 191 DIFF → 修复后 **12 DIFF**（全部 §5.1 B-1 `swap`） |
| 探针 | `ctor_traits_new`（222 case） | 修复前 94 DIFF → 修复后 **88 DIFF**（§5.2/§5.3 B 类） |
| 探针 | `alloc_ptr_probe` | raw ctor `noexcept`=1；takeover copy `is_nothrow_constructible<P,const P&>`=1；模板 ctor=0 |

## 9. 复现（关键探针）

```bash
cd /home/honor/桌面/tmp/cxx14-115-worktrees/container
# 0) 工作区状态
git branch --show-current   # ver115/container
git log -1 --oneline        # 84acc17ae 或本轮提交

# 1) 对拍矩阵（C++14 语言模式；std = 本机 libstdc++ 13 / GCC 6.4 基准）
cd /home/honor/桌面/tmp/cxx14-115-probes/container
g++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/container/include \
    noexcept_matrix.cpp -o noexcept_matrix_new && ./noexcept_matrix_new | tail -20
g++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/container/include \
    ctor_traits.cpp -o ctor_traits_new && ./ctor_traits_new | tail -30
# 预期：matrix 357 case 仅 12 项 DIFF（swap 族，B-1）；ctor_traits 222 case 88 项 DIFF（B-2/B-3）

# 2) 严格头编译（C++98 目标档 & C++14 档）
for std in c++98 c++14; do
  for cc in g++ clang++; do
    $cc -std=$std -pedantic-errors -Wall -Wextra -Werror \
        -I /home/honor/桌面/tmp/cxx14-115-worktrees/container/include \
        -fsyntax-only /home/honor/桌面/tmp/cxx14-115-probes/container/all_headers.cpp \
        && echo "OK $cc $std"
  done
done

# 3) container 构建与测试（串行、-j2 封顶）
cmake -S . -B /home/honor/桌面/tmp/cxx14-115-container-build \
      -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_CXX14_TESTS=TRUE
ninja -C /home/honor/桌面/tmp/cxx14-115-container-build -j2 \
      cxx14_test_unit_container_container_noexcept_cxx14_a_review_test \
      cxx14_test_cxx14_container_container_noexcept_cxx14_a_review_test
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-container-build \
      -R "unit_container|regression_container|cxx14_container" --output-on-failure
# 预期：52/52 PASS

# 4) 负向与守卫
python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4   # 37/37
python3 tools/test_purity.py --repo . --module container --gate
python3 tools/check_contract_refs.py --repo . --module container
python3 tools/check_test_includes.py --repo .
python3 tools/check_license_headers.py --repo .
python3 tools/layer_guard.py --repo . --gate
python3 tools/check_layout.py --repo .
```

探针原始文件与日志均在 `/home/honor/桌面/tmp/cxx14-115-probes/container/`（`matrix_old.out`、`matrix_new.out`、`traits_old.out`、`traits_new.out`、`alloc_ptr_probe`、`build_container*.log`、`ctest_container.log`、`negative_container.log`），不入库。

## 10. 铁面测试整改（G5，2026-12-19）

按「测试不带平台/编译器/实现差异闸门；标准强制项与 `std::` 严格对拍（或等价直接断言）；标准未强制项登记契约选择」口径整改，不改库代码、不改断言语义强度：

1. **trait 精确性闸门**：本模块 C++98 单测原本 0 处使用 `CXX14_EXPECT_TRAIT_*`/`cxx14_trait_exact.hpp`（无需删除）。
2. **注释中性化**：`tests/unit/container`、`tests/regression/container`、`tests/cxx14/container`、`tests/negative/container` 全量去除对具体标准库/编译器/参考实现/实现差异的依赖措辞（改为标准条款与契约描述）；断言未删未弱化。`tests/negative/container` 7 项与 `tests/regression/container` 15 项仅改注释。
3. **C++14 标准对拍保留并复核**（`tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp`，156 `static_assert` + 4 TEST）：
   - 修复面（array/vector/deque/list/forward_list/4×assoc/4×unordered 的无条件 `throw()` 面）为直接 `static_assert(noexcept(...))`，与 C++14 标准强制项一致；
   - 条件形态（12 个 `swap`、`at`、tag 移动 ctor、默认构造）以 `!noexcept` / `!std::is_nothrow_*` 锁定，与 `std::` 对拍口径一致；
   - C++98 侧成员指针正向断言（`ret (Cls::*p)(params) throw() = &Cls::name`）保留，运行期异常传播断言保留（`ThrowingComparatorInMapInsertPropagates` 等）。
4. **标准强制项直接断言登记**：`array`/`vector`/`deque`/`list`/`forward_list` 及关联容器观察器、`get_allocator`、`clear`、`pop`、`splice`、`reverse` 等 cxx14 与标准库实现/标准文本一致，已由 `static_assert` 逐项锁定。
5. **既有实现缺陷登记（非本轮引入，未改库）**：`vector<bool>::get_allocator()` 在 C++14 [vector.bool] 概要中为无条件 `noexcept`，但 cxx14 1.1.5 与对照 `std::vector<bool>` 实测均为 false（`operator[]` 亦非 noexcept，标准未强制）；`container_noexcept_cxx14_a_review_test.cpp` 的 vbool 区段已按「标准要求 vs 实测」注明并保留 `!noexcept` 断言，本报告登记并回报 lead 协调归属轮修复。`allocator_traits::construct/destroy` 等 GCC 6.4→13 参考漂移项不进入本模块断言。
6. **验证**（两编译器串行 `-j2`）：GCC 13.3 与 Clang 18.1 构建全部 102 个 G5 模块目标（container 52 / tuple 21 / memory 13 / variadic 16）**RC=0**（211 步）；`ctest -R container` **52/52 PASS**（两编译器）；negative container **37/37 PASS**（GCC 口径 runner）；严格头编译与既有门禁不变。

7. **历史删除项复核**：1.1.5 五机适配提交（`37bdfde3c`/`870d6eaf3`/`d74c9f92e`）未触及 `tests/{unit,cxx14,regression,negative}/container/**`（`git show --stat` 核对），即本模块不存在被平台适配删掉的 `std::` 对拍；`vector<bool>` 相关 `get_allocator`/`operator[]` 口径按 §3.3/§5.9 复核并登记（`get_allocator` 标准强制项不因参考实现/本机 std 同为 0 而写成 A）。

8. **R11/R14 铁面门禁整改（2026-12-19 补）**：删除 `tests/unit/container/assoc_unordered_test.cpp` 未使用的 `<algorithm>` 头（R11，非 C++14 测试禁 oracle 标准头）；删除 `tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp` 中引用 `cxx14::detail::container::__allocated_ptr` 的 3 条 `static_assert`（raw/takeover 构造与模板 ctor 负向，R14「tests 不得引用内部实现」），静态断言 159→156；`allocated_ptr` 缺陷登记保留在 §4.7/§5.4/§6.1（库修复不变），测试侧只保留公开 API 断言。其余公开 API noexcept 断言与运行期异常传播测试不变。

### 10.1 G5 复核结果（2026-12-19）

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| 构建（102 个 G5 模块目标） | RC=0（211 步，`build_gcc.log`） | RC=0（211 步，`build_clang.log`） |
| `ctest -R container` | 52/52 PASS（`ctest_gcc_per_module.log`） | 52/52 PASS（`ctest_clang.log`） |
| `ctest -R tuple` / `memory` / `variadic` | 21/21 / 13/13 / 16/16 PASS | 21/21 / 13/13 / 16/16 PASS |
| negative（container/tuple/memory/variadic） | 37/21/13/7 PASS（`negative_gcc.log`） | —（runner 按 GCC 口径） |

> 探针与日志在 `/home/honor/桌面/tmp/cxx14-iron-probes/g5/`，不入库；四模块合并 `ctest -R "container|tuple|memory|variadic"` 99/99 PASS（`ctest_gcc.log`）。
