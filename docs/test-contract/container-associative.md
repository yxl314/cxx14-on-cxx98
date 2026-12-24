# container 模块测试契约（关联/无序容器 + adapters 半区）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `container`（聚合头 `#include <cxx14/container/container.hpp>`；move-only 键等需伞头 `<cxx14/cxx14.hpp>`） |
| 公开头文件（本半区） | `include/cxx14/container/` 下 11 个：map.hpp（1267 行）、multimap.hpp（924 行）、set.hpp（1052 行）、multiset.hpp（1097 行）、unordered_map.hpp（1001 行）、unordered_multimap.hpp（940 行）、unordered_set.hpp（1012 行）、unordered_multiset.hpp（1049 行）、queue.hpp（449 行）、priority_queue.hpp（480 行）、stack.hpp（444 行）；聚合头 `container.hpp`（75 行）另计；实现支撑头 `include/cxx14/detail/container/adaptor_ctor_pass.hpp`（74 行，1.1.9 新增、1.1.10 收口：默认构造私有+友元；适配器分配器扩展构造的 SFINAE 旁路类类型）——行数按 2026-12-24 1.1.10 工作树 `wc -l` 实测 |
| 标准依据 | [associative] 23.4（[associative.map] / [associative.set] / 表 102 复杂度/异常保证）；[unord] 23.5（表 103）；[container.adaptors] 23.6（[queue] / [priority.queue] / [stack]）；[container.requirements] 通用要求 |
| 测试目录 | `tests/unit/container/`（**38 个 TU / 420 个 TEST**，两半区合计：序列半区 17 TU / 256 TEST + 关联半区 14 TU / 107 TEST（1.1.9 `adapters_ctor_constraints_test.cpp` 12 TEST 之外，1.1.10 新增 `assoc_transparent_single_header_test.cpp` 3 TEST）+ 共享 7 TU / 57 TEST）；`tests/cxx14/container/`（7 个 TU / 42 个 TEST，C++14 标准模式对拍；1.1.9 新增 2-TU 链接/ODR 测试 `container_cxx14_linkage_test.cpp` + `_tu2.cpp` 6 TEST；1.1.10 新增 `container_cxx14_type_attrs_test.cpp` 10 TEST）；`tests/negative/container/`（**53 条负向用例**——1.1.11 修订 55→53：删 2 条 N3，N1 41 / N2 12 / N3 0，见 §15；1.1.9 新增 4 条、1.1.10 新增 5 条 `NEG-STD: c++14`：2 条 `value_compare` 构造面 + 3 条适配器 `{}` 空花括号越权）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **1.1.6 当前快照 + 1.1.7/1.1.8/1.1.9/1.1.10/1.1.11 补记**：契约 50 行（A 36 / B 6 / C 4 / D 4，行数不变）；`tests/unit/container/` 38 个 TU / 420 TEST；`tests/cxx14/container/` 7 个 TU / 42 TEST；负向 53 条；1.1.7 已修 unordered 空 final Hasher/KeyEqual/Allocator 的 EBO 硬错误（A-CONTAINER-1.1.7-001，见 §11）；1.1.8 完成标准属性/对齐/TLS 审查（P0 = 0，B 登记见 §1.5 #40-#41 与 §12，负向 #12）；1.1.9 完成声明/链接/ODR 与适配器审查（P0 = 1：适配器分配器扩展构造 `void* = 0` 旁路实参吸收，见 §13 与 §1.3 #43；另修 `priority_queue::swap` 的 ADL 二义（#45）与默认比较器迁回公开 `cxx14::less`（#44）；新增 B #42、A #43-#45、负向 #13 4 条 C++14）；1.1.10 完成类型/成员/模板属性审查（P0 = 3：P0-1 `map`/`multimap::value_compare` 补 GCC 6.4 三别名 `first_argument_type`/`second_argument_type`/`result_type`（#46，1.1.9 报告残留）；P0-2 `vector` 迭代器字面类型/常量构造（序列半区 #137）；P0-3 9 个透明 `<void>` 特化由 `functional/function_objects.hpp` 迁入 `detail/container/functional.hpp` 并单头可达（#47，跨 functional 协作）；另 P0-4 `__adaptor_ctor_pass` 默认构造私有+友元收口 `{}` 空花括号越权（1.1.9 F2，负向 #16；注记于 #43 与 §14）；新增 A #48 类型属性对拍表、B #49 宿主 libstdc++ 15 `standard_layout` 漂移及 B #50 无序容器 `local_iterator` 平凡性边界登记；负向 50→55）；1.1.11 完成负向修订（N1/N2/N3 重分类：55→53，删 2 条 N3，N1 41 / N2 12 / N3 0；关联半区 16 条负向全部保留，分类与替代写法见 §15 与 `docs/验证/1.1.11/container.md`；本半区契约行数不变、库源码零改动）；契约对账 `python3 tools/check_contract_refs.py --repo . --module container`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module container --gate` 输出为准 |
| A/B/C/D | A 类 36 行、B 类 6 行、C 类 4 行、D 类 4 行（共 50 行） |

## 1. 接口契约表

> 一行一个接口族；族内成员在同一行列出（全部经正向/负向覆盖）。
> **A**=语义等价；**B**=有边界近似（边界已写）；**C/D**=不提供（负向测试证明）。
> 所有成员均满足 [container.requirements] 的异常保证（`insert` 强保证、`erase` 不抛）与
> 复杂度（有序 O(log n)、无序均摊 O(1)），复杂度/异常有计数器与抛异常用例锁定（§1.4/§5）。

### 1.1 有序关联容器（`map`/`multimap`/`set`/`multiset`，[associative] 23.4）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 1 | `map`/`multimap`/`set`/`multiset` 类型别名（`key_type`/`mapped_type`/`value_type`/`key_compare`/`value_compare`/`allocator_type`/`iterator`/`const_iterator`/`reverse_iterator`/`size_type`/`difference_type`/`reference`/`const_reference`） | A | [associative] 23.4.4.1/23.4.6.1 | 类型与标准一致；`value_type = pair<const Key,T>` | — | `unit/container/assoc_map_test.cpp:TEST(AssocMap, TypeAliases)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, TypeAliases)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, TypeAliases)` |
| 2 | 构造族：默认、比较器、比较器+分配器、单参分配器（CONTAINER-002）、范围、范围+比较器、范围+比较器+分配器、**范围+分配器（C++14 [map.cons]/[multimap.cons] 分配器扩展范围构造）**、拷贝、拷贝+分配器、tag 移动、tag 移动+分配器 | A（B：tag 载体） | [associative] 23.4.4.2 | 逐项构造/复制/移动；分配器扩展版本语义 | B：C++11 右值引用构造用 `cxx14::tag<X>` 载体；**无 alloc 的 tag 移动构造**传播源 allocator（O(1) 接管）；**`(const tag<X>&, const allocator_type&)` 与 `(const X&, const allocator_type&)` 的 allocator 语义**：`copy+alloc` 用传入 allocator 逐元素复制；`tag move+alloc` 按**运行期 allocator 相等性**分派——相等 → O(1) 接管（源变空），不等 → 目标 allocator 逐元素重建节点后清空源（禁止跨 allocator deallocate 的 UB）。有状态 allocator 安全；`map`/`multimap` 的这两个形态原缺失、round 4 补齐（A-R4-CONTAINER-002/003/004 已修） | `unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MultiMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, SetPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MultiSetPropagation)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, Constructors)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Constructors)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Constructors)`；`unit/container/assoc_allocator_extended_ctor_test.cpp:TEST(AssocAllocatorExtendedCtor, OrderedRangeWithAllocator)`；`unit/container/assoc_allocator_extended_ctor_test.cpp:TEST(AssocAllocatorExtendedCtor, AllocatorFailureDuringConstruction)` |
| 3 | 赋值：`operator=(const X&)`、`operator=(tag<X>)`（含自赋值/自 tag 赋值） | A | [associative] 23.4.4.2 | copy assign 不传播 allocator；**tag move assign 按 POCMA 分派**（true/相等 → O(1) 接管；false 且不相等 → 目标 allocator 重建节点、源节点由源 allocator 释放）；自赋值安全 | tag 自赋值分支已测；A-CONTAINER-W2-004 修复 | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, SelfTagAssignmentMatrix)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, Assignment)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Assignment)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Assignment)` |
| 4 | 迭代器：`begin/end/cbegin/cend/rbegin/rend/crbegin/crend`（含 const 形态） | A | [associative] 23.4.4.3 | 按 key 升序；反向对称；iterator→const_iterator 可转换 | — | `unit/container/assoc_map_test.cpp:TEST(AssocMap, Iterators)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Iterators)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Iterators)` |
| 5 | 容量：`empty/size/max_size` | A | [associative] 23.4.4.3 | — | — | `unit/container/assoc_map_test.cpp:TEST(AssocMap, Capacity)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Capacity)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Capacity)` |
| 6 | 修改器：`clear`、`insert(value)`、`insert(tag<value>)`、`insert(hint,value)`、`insert(hint,tag)`、`insert(pair<U1,U2>)` 互操作入口、`insert(first,last)`、`emplace`(0~8 元)、`emplace_hint`、`erase(pos)`/`erase(const_iterator)`/`erase(first,last)`/`erase(key)`、`swap` | A（B：tag/hint/互操作） | [associative] 23.4.4.4 | 唯一/等键语义；返回 `pair<iterator,bool>`**（unique：set/map）**/iterator**（multi：multiset/multimap）**/无；`emplace`/`emplace_hint` **1~8 元全部档**的返回类型均按 unique/multi 语义（HUNT-EX-EM-01 修复后 8 元档与低元数档一致）；const 左值/临时量走既有 `const&` 档拷贝构造；`erase(cbegin())` 可用（CONTAINER-003） | B：右值载体用 tag；`insert(hint, std::make_pair(move(k),v))` 无转发入口（见 §6 边界）；hint 正确时摊还 O(1)；**emplace/emplace_hint 非 const 左值实参按非 const 引用转发**（B8；map/multimap 的 pair 构造边界仍为 `const&`，3 元起 mapped_type 引用形参可直接绑定原对象）；实参混入临时量时整组退回 `const&` 档 | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, EraseCbegin)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, OrderedLogarithmicComplexity)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, InsertExceptionStrongGuarantee)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, EraseNoThrow)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, Modifiers)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, MultiMapModifiers)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, MultiSetModifiers)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Modifiers)`；`unit/container/assoc_emplace_nonconst_test.cpp:TEST(AssocEmplaceNonConst, SetAndMultisetEmplaceBindNonConstReference)`；`unit/container/assoc_emplace_nonconst_test.cpp:TEST(AssocEmplaceNonConst, MapAndMultimapEmplaceBindNonConstReference)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, SetUniqueAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, MultisetMultiAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, MapUniqueAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, MultimapMultiAllArities)`；`regression/container/hunt_ex_unordered_multi_emplace_test.cpp:TEST(ContainerRegression, HuntExEm01MultiFamily8EmplaceReturnsIterator)` |
| 7 | 查找：`count/find/lower_bound/upper_bound/equal_range`（const/非 const） | A（B：透明重载） | [associative] 23.4.4.5 | 对数复杂度；等价键区间连续 | B：透明比较器（`is_transparent`）成员模板按 C++14 语义启用 | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, OrderedLogarithmicComplexity)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, Lookup)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Lookup)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Lookup)`；`unit/container/assoc_transparent_lookup_test.cpp:TEST(AssocTransparent, MapHeterogeneousLookup)`；`unit/container/assoc_transparent_lookup_test.cpp:TEST(AssocTransparent, MultiMapHeterogeneousLookup)`；`unit/container/assoc_transparent_lookup_test.cpp:TEST(AssocTransparent, SetHeterogeneousLookup)`；`unit/container/assoc_transparent_lookup_test.cpp:TEST(AssocTransparent, MultiSetHeterogeneousLookup)` |
| 8 | 观察器：`key_comp/value_comp` | A | [associative] 23.4.4.5 | 返回比较器副本；`value_comp` 按 key 比较 | 有状态比较器已验证 | `unit/container/assoc_map_test.cpp:TEST(AssocMap, Observers)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Observers)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Observers)` |
| 9 | `map` 专属：`at`（const/非 const，越界抛 `std::out_of_range`）、`operator[](const key_type&)`、`operator[](tag<key_type>)`（C++14 `operator[](key_type&&)` 载体）、`operator[](tag)` 对 move-only 键 | A（B：tag 载体） | [associative] 23.4.4.3/表 102 | `at` 越界抛出；`operator[]` 插入默认值；tag 形态不拷贝 key | B：`operator[]` 对 **move-only mapped_type** 不可用（C++14 piecewise 语义，见 §6）；已存在键的 tag 形态不消耗实参 | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, MapAtOutOfRange)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, MapAtAndSubscript)` |
| 10 | 分配器感知：`get_allocator`；分配/释放配平（构造/插入/拷贝/赋值/swap/clear） | A | [associative] 23.4.4.1 + [allocator.requirements] | `get_allocator()` 返回构造用分配器；无泄漏 | 分配器相等/不相等路径均测（不相等路径见 §6 红） | `unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MultiMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, SetPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, MultiSetPropagation)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, InsertExceptionStrongGuarantee)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, InsertAllocFailureGuarantee)`；`unit/container/assoc_map_test.cpp:TEST(AssocMap, AllocatorBalance)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, AllocatorBalance)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, AllocatorBalance)` |
| 11 | 非成员比较：`==/!=/</<=/>/>=`（同类型） | A | [associative] 23.4.7 | 按字典序；大小不同/同大小不同值 | 六个运算两向均测 | `unit/container/assoc_map_test.cpp:TEST(AssocMap, Comparisons)`；`unit/container/assoc_multi_test.cpp:TEST(AssocMulti, Comparisons)`；`unit/container/assoc_set_test.cpp:TEST(AssocSet, Comparisons)` |

### 1.2 无序关联容器（`unordered_map` 等 4 类，[unord] 23.5）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 12 | 类型别名（`key_type`/`mapped_type`/`value_type`/`hasher`/`key_equal`/`allocator_type`/`iterator`/`const_iterator`/`local_iterator`/`const_local_iterator`/`size_type` 等） | A | [unord] 23.5.4.1 | 与标准一致 | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, TypeAliases)` |
| 13 | 构造族：默认、桶数、桶数+hash+eq、桶数+hash+eq+alloc、**桶数+分配器、桶数+hash+分配器（C++14 [unord] 分配器扩展桶数构造）**、单参分配器（CONTAINER-002）、范围族、拷贝、拷贝+分配器、tag 移动、tag 移动+分配器 | A（B：tag 载体） | [unord] 23.5.4.2 | 桶接口初始状态可观察；分配器扩展语义 | tag 载体边界同 §6；`copy+alloc` 用传入 allocator 复制、`tag move+alloc` 按运行期 allocator 相等性分派（相等 O(1) 接管/不等目标 allocator 重建后清源）——`unordered_map`/`unordered_multimap` 的这两个形态 round 4 前分别忽略 `__a`/跨 allocator 窃取，A-R4-CONTAINER-002/003 已修。**已知近似（`HUNT-R1-C2-06`）**：`copy+alloc` / `tag move+alloc` 不复制源 `max_load_factor`（目标取默认 1.0），与改造基线 GCC 6.4 及宿主 std 可观察不同；C++14 [unord.req] 未明写随构造复制策略，登记见 §6 边界 8 | `unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMultiMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedSetPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMultiSetPropagation)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Constructors)`；`unit/container/assoc_allocator_extended_ctor_test.cpp:TEST(AssocAllocatorExtendedCtor, UnorderedBucketCountWithAllocator)`；`unit/container/assoc_allocator_extended_ctor_test.cpp:TEST(AssocAllocatorExtendedCtor, AllocatorFailureDuringConstruction)` |
| 14 | 赋值：拷贝、tag 移动（含自赋值） | A | [unord] 23.5.4.2 | tag 移动赋值按 allocator 相等性分派（相等 → O(1) 窃取；不等 → 逐元素 move 到自身 allocator、源清空；A-011） | 自 tag 赋值分支已测；POCMA/is_always_equal 为本库“不传播近似”，判据=运行期 allocator 比较。**已知近似（`HUNT-R1-C2-06`）**：不等 allocator 的 tag 移动赋值保持目标 `max_load_factor`、不复制源策略（与 HUNT-R1-C2-04 的不等分支同源），登记见 §6 边界 8 | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, SelfTagAssignmentMatrix)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Assignment)` |
| 15 | 迭代器：`begin/end/cbegin/cend`（无反向迭代器，标准如此） | A | [unord] 23.5.4.3 | 遍历集合一次；迭代器失效边界见 #22 | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Iterators)` |
| 16 | 容量：`empty/size/max_size` | A | [unord] 23.5.4.3 | — | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Capacity)` |
| 17 | 修改器：`clear`、`insert`（value/tag/hint/range）、`emplace`(0~8)、`emplace_hint`、`erase(pos/range/key)`、`swap` | A（B：tag/hint） | [unord] 23.5.4.4 | 唯一/等键语义；均摊 O(1)；`emplace`/`emplace_hint` **1~8 元全部档**返回类型按 unique/multi 语义（unordered_set/unordered_map → `pair<iterator,bool>`；unordered_multiset/unordered_multimap → iterator；8 元档与低元数档一致，HUNT-EX-EM-01 修复前 unordered_multiset const& 8 元曾误存为 pair 导致实例化失败）；const 左值/临时量走既有 `const&` 档 | B：1 元 `emplace`/`insert(tag)` 对 **move-only value_type**（`unique_ptr` 键）不可用（局部 `value_type` 拷贝限制，见 §6）；2 元 `emplace(move(k),v)` 可用（COMPOSITE-003）；**emplace/emplace_hint 非 const 左值实参按非 const 引用转发**（B8；实参混入临时量时整组退回 `const&` 档） | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, UnorderedAmortizedConstantComplexity)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Modifiers)`；`unit/container/assoc_emplace_nonconst_test.cpp:TEST(AssocEmplaceNonConst, UnorderedSetAndMultisetBindNonConstReference)`；`unit/container/assoc_emplace_nonconst_test.cpp:TEST(AssocEmplaceNonConst, UnorderedMapAndMultimapBindNonConstReference)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, UnorderedSetUniqueAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, UnorderedMultisetMultiAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, UnorderedMapUniqueAllArities)`；`unit/container/assoc_emplace_return_type_test.cpp:TEST(AssocEmplaceReturnType, UnorderedMultimapMultiAllArities)`；`regression/container/hunt_ex_unordered_multi_emplace_test.cpp:TEST(ContainerRegression, HuntExEm01UnorderedMultisetEmplace8ReturnsIterator)` |
| 18 | 查找：`count/find/equal_range`（const/非 const） | A | [unord] 23.5.4.5 | 均摊 O(1)；等键组连续相邻（标准要求） | — | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, UnorderedAmortizedConstantComplexity)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Lookup)` |
| 19 | 桶接口：`bucket_count/max_bucket_count/bucket_size/bucket(key)` | A | [unord] 23.5.4.6 | `Σ bucket_size == size`；`bucket(k)` 有效 | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, BucketInterface)` |
| 20 | 局部迭代器：`begin(n)/end(n)/cbegin(n)/cend(n)`（const/非 const） | A | [unord] 23.5.4.6 | 单桶遍历元素数 == `bucket_size(n)`；合计 == size | 单行转调（cleanup landing-pad 分支登记见 §4） | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, LocalIterators)` |
| 21 | 哈希策略：`load_factor/max_load_factor/rehash/reserve` | A | [unord] 23.5.4.6/表 103 | `load_factor ≤ max_load_factor`；`rehash(n)`/`reserve(n)` 桶数下界；rehash 摊还 O(n) | 复杂度用哈希计数器断言（§5） | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, UnorderedAmortizedConstantComplexity)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, HashPolicy)` |
| 22 | 迭代器失效：rehash 后迭代器失效但**引用/指针保持有效**；reserve 后未 rehash 时迭代器保持有效 | A | [unord] 23.5.4.6/表 103 | 引用稳定性 | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, IteratorValidity)` |
| 23 | 观察器：`hash_function/key_eq`（含带状态 hash/eq） | A | [unord] 23.5.4.5 | 返回构造时副本，可观察状态 | — | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Observers)` |
| 24 | 分配器感知：`get_allocator`、分配配平 | A | [unord] 23.5.4.1 | 同有序容器 | **A-011 已修**：tag 移动赋值按 allocator 相等性分派（相等 → O(1) 窃取；不等 → 逐元素 move 到自身 allocator，源清空；CAP 探针 mismatch 28→0，与 std 逐字节 SAME） | `unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMultiMapPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedSetPropagation)`；`unit/container/assoc_allocator_propagation_test.cpp:TEST(AssocAllocator, UnorderedMultiSetPropagation)`；`unit/container/assoc_contract_test.cpp:TEST(AssocContract, InsertAllocFailureGuarantee)`；`unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, AllocatorBalance)` |
| 25 | 非成员比较：`==/!=`（无序容器无 `<`） | A | [unord] 23.5.7 | 大小相同且逐键等价；多重容器按 (key, 第二值) 多重集比较 | 四类失败路径（大小/键缺失/映射值/多重性）均测 | `unit/container/assoc_unordered_test.cpp:TEST(AssocUnordered, Comparisons)` |
| 26 | `type_index` 键作无序容器键（swap ADL） | B | [unord] + [type.index] | 键在单 TU 内判等；成员/自由 swap、容器自身 swap 正确 | B：内部链接类型跨 TU 判等由宿主 ABI 决定（typeindex 模块文档边界，非本模块缺陷） | `unit/container/assoc_contract_test.cpp:TEST(AssocContract, TypeIndexKeySwapAdl)` |

### 1.3 容器适配器（`queue`/`priority_queue`/`stack`，[container.adaptors] 23.6）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 27 | `queue`：类型别名、构造（默认/底层容器/拷贝/tag 移动/**分配器扩展 `(const Alloc&)`、`(const Container&, const Alloc&)`、`(const queue&, const Alloc&)`**）、`operator=`、`front/back`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`（成员/非成员）、六个比较运算符 | A（B：tag 载体） | [queue] 23.6.3 | FIFO；底层容器可替换（deque/list）；分配器扩展构造把分配器传入底层容器（C++14 `_Uses<_Alloc>` 约束=仅 `uses_allocator<Sequence, Alloc>` 为真时可用；1.1.9 P0 修复：SFINAE 旁路默认实参由 `void* = 0` 改为类类型 `__adaptor_ctor_pass`，`queue(alloc, 0)` 等越权形态被拒——负向 `neg_adapter_allocator_ctor_requires_uses_allocator.cpp` + `neg_cxx14_adapter_queue_allocator_pass_argument.cpp`、`neg_cxx14_adapter_queue_sequence_allocator_pass_argument.cpp`） | B：右值 push 用 `push(const T&)` 口径（`tag` 载体为 C++14 `push(T&&)` 等价物）；右值**底层容器**构造见 §1.5 #42 | `unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, QueueBasics)`；`unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, QueueComparisons)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, AdaptersForwardNonConstReferences)`；`unit/container/adapters_allocator_ctor_test.cpp:TEST(AdaptersAllocatorCtor, QueueAllocatorExtendedCtors)`；`unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, QueueAllocatorCtorsRejectPassArgument)` |
| 28 | `stack`：类型别名、构造（默认/底层容器/拷贝/tag 移动/**分配器扩展 `(const Alloc&)`、`(const Container&, const Alloc&)`、`(const stack&, const Alloc&)`**）、`operator=`、`top`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`、六个比较运算符 | A（B：tag 载体） | [stack] 23.6.5 | LIFO；底层容器可替换（deque/vector/list）；分配器扩展构造语义同 queue（`uses_allocator<Stack, Alloc>` 约束）；1.1.9 P0 修复：旁路默认实参改类类型 `__adaptor_ctor_pass`（负向 `neg_cxx14_adapter_stack_allocator_pass_argument.cpp`） | 右值 push 同 queue（`tag` 载体）；右值底层容器构造见 §1.5 #42 | `unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, StackBasics)`；`unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, StackComparisons)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, AdaptersForwardNonConstReferences)`；`unit/container/adapters_allocator_ctor_test.cpp:TEST(AdaptersAllocatorCtor, StackAllocatorExtendedCtors)`；`unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, StackAllocatorCtorsRejectPassArgument)` |
| 29 | `priority_queue`：类型别名（`value_compare`）、构造（默认/比较器/比较器+容器/范围/范围+比较器/tag 移动/**分配器扩展 `(const Alloc&)`、`(const Compare&, const Alloc&)`、`(const Compare&, const Container&, const Alloc&)`、`(const priority_queue&, const Alloc&)`**）、赋值、`top`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`（成员/非成员） | A（1.1.9 起比较器口径转 A） | [priority.queue] 23.6.4 | 大顶堆；`Compare` 定制（`greater` → 小顶堆）；底层容器可替换（vector/deque）；分配器扩展构造语义同 queue（1.1.9 P0：旁路默认实参改类类型 `__adaptor_ctor_pass`，`0`/`nullptr`/指针形态 10 种越权实参被拒——负向 `neg_cxx14_adapter_priority_queue_allocator_pass_argument.cpp`；`{}` 空花括号边界见 #43），且 `(Compare, Container, Alloc)` 按 **LWG 2537** 建堆（GCC 6.4 原文漏调 make_heap，按修正后的 C++14 口径实现） | 1.1.9：默认 `Compare` = 公开 `cxx14::less<value_type>`，`value_compare` 同型（与 GCC 6.4 的 `std::less` 同型；`cxx14::container::less` 同一实体别名）；`swap` 的比较器交换按两阶段 ADL 分派（§1.3 #45）；**`priority_queue<move-only>::push` 受 `detail/container/algorithm.hpp` push_heap 拷贝限制（BUG-ALGO-009 残余，已登记待修，不当本模块缺陷）** | `unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, PriorityQueueBasics)`；`unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, PriorityQueueSwapAndContainerReplacement)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, AdaptersForwardNonConstReferences)`；`unit/container/adapters_allocator_ctor_test.cpp:TEST(AdaptersAllocatorCtor, PriorityQueueAllocatorExtendedCtors)`；`unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, PriorityQueueAllocatorCtorsRejectPassArgument)`、`PriorityQueueSwapWithDefaultLess`、`...WithExplicitPublicLess`、`...ExchangesStatefulComparator`、`...CallsAdlComparatorSwap`、`...WorksForAdlSwappableOnlyComparator` |
| 30 | 适配器比较运算符口径：`queue`/`stack` 有六个；`priority_queue` **不提供任何比较运算符**（C++14 未定义） | A / C（priority_queue 比较） | [queue]/[stack] 23.6.3.6/23.6.5.6；[priority.queue] 无 | 与 C++14 一致；不得提供 C++14 没有的接口 | C：`priority_queue ==` 等不存在（负向证明 `neg_adapter_priority_queue_compare.cpp`） | `unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, QueueComparisons)`；`unit/container/seq_adapters_test.cpp:TEST(SeqAdapters, StackComparisons)` |
| 39 | 分配器感知设施：`uses_allocator<queue<_Tp,_Seq>, _Alloc>` / `uses_allocator<stack<_Tp,_Seq>, _Alloc>` / `uses_allocator<priority_queue<_Tp,_Sequence,_Compare>, _Alloc>` 偏特化（转发底层容器的 `uses_allocator<_Sequence, _Alloc>::type`） | A | [allocator.uses.trait] 20.6.7.1；[queue] 23.6.3.1 / [stack] 23.6.5.1 / [priority.queue] 23.6.4.1 | 适配器是否 allocator-aware 由底层容器决定；`::value`/`::type` 与 C++14 原文一致（派生自 `integral_constant`） | C++98 用同一继承形态实现；偏特化定义在 `cxx14::detail::memory`（`uses_allocator` 主模板所在命名空间），经 `cxx14::uses_allocator` using 声明可见 | `unit/container/adapters_allocator_ctor_test.cpp:TEST(AdaptersAllocatorCtor, UsesAllocatorTraitForAdaptors)` |
| 43 | 适配器分配器扩展构造约束（`queue`/`stack`/`priority_queue` 共 10 个 `(Alloc)` 扩展形态） | A（1.1.9 P0 修复；`{}` 残留为 B 边界，1.1.10 处理） | [queue] 23.6.3.1 / [stack] 23.6.5.1 / [priority.queue] 23.6.4.1；GCC 6.4 `bits/stl_queue.h:102-160,499-558`（C++14 `_Uses<_Alloc>` 默认模板实参） | 仅当 `uses_allocator<Sequence, Alloc>::value` 为真时参与重载；C++98 用**类类型**默认实参 `detail::container::__adaptor_ctor_pass` 表达（`adaptor_ctor_pass.hpp`，空类；默认构造为 public、无转换构造），调用点多余实参 `0`/`nullptr`/指针常量不再被旁路参数吸收；10 种越权形态（`(alloc,0)`、`(seq,alloc,0)`、`(copy,alloc,0)`、`(pq,alloc,0)` 等）均 `no matching` 编译失败。**边界（1.1.9 复核 F2，1.1.10 处理）**：`{}` 空花括号可值初始化该公共空类，10 形态中 9 种（`queue(alloc,{})`、`queue(seq,alloc,{})`、`queue(copy,alloc,{})`、`stack` 3 种、`priority_queue(cmp,cont,alloc,{})`、`priority_queue(pq,alloc,{})` 等）仍被接受，`priority_queue(alloc,{})` 因 `iterator_traits<allocator<int>>` 硬错；旧 `void* = 0` 同样接受 `{}`，非 1.1.9 回归；与 GCC 6.4 `_Uses` 并非完全同样严格（`0`/`nullptr`/指针已拒，仅 `{}` 残留）；C++14 参照（std/GCC 6.4）全拒 | `unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, QueueAllocatorCtorsRejectPassArgument)`、`StackAllocatorCtorsRejectPassArgument`、`PriorityQueueAllocatorCtorsRejectPassArgument`；负向 §3 #13（4 条 `NEG-STD: c++14`）；`{}` 残留无仓内负向（1.1.10 补） |
| 44 | 关联/适配器侧默认比较器同型与跨 TU 链接/ODR：`map`/`multimap`/`set`/`multiset` 默认 `Compare = cxx14::less<_Key>`；`priority_queue` 默认 `Compare = cxx14::less<value_type>`；`cxx14::container::less` 为同一实体别名；默认分配器 `cxx14::container::allocator`；公开非成员/成员模板与 `unordered_*` 键判等实体 | A（1.1.9 变更/审查） | [associative] 23.4.4.1/23.4.1；[unord] 23.5；[priority.queue] 23.6.4；1.1.9 `cxx14::less` 主模板迁入容器支撑层 `detail/container/functional.hpp` 后为唯一实体（`detail/container/functional_hash.hpp`、`functional/function_objects.hpp` 与 `cxx14::container::less` 均同实体） | 默认 `key_compare`/`value_compare` 与 `cxx14::less<T>` `is_same`（不再与 GCC 6.4/`std::less` 分型）；两 TU 各自取址/调用后主程序比较：公开 inline 函数模板（`operator==`/`swap`/`less::operator()`/`array::get`/`vector::push_back`/`size`/`pq::push|top|swap`）跨 TU 单一地址、无重复强符号；默认实参（`vector(size_type)`/`deque(size_type, value)` 等）跨 TU 语义一致；`unordered_*` 的 `hasher==cxx14::hash`/`key_equal==cxx14::equal_to`（`unordered_set` 为同一实体别名） | `tests/cxx14/container/container_cxx14_linkage_test.cpp:TEST(ContainerLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)`、`AddressTableEntriesAreCallableAcrossTus`、`DefaultComparatorIsPublicLessAcrossTus`、`DefaultArgumentsAreConsistentAcrossTus`、`UnorderedInternalLinkageConsistent`；`unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, DefaultCompareIsPublicLessType)` |
| 45 | 适配器 `swap` 与 ADL：`priority_queue::swap`（成员/非成员 `cxx14::swap`）对默认/显式 `cxx14::less`、有状态比较器、仅 ADL 可交换比较器的行为 | A（1.1.9 修复） | [priority.queue] 23.6.4.4；GCC 6.4 `bits/stl_queue.h:600-613`（`using std::swap; swap(c,...); swap(comp,...)` 两阶段） | `cxx14::less` 主模板迁入 `cxx14` 顶层后无限定 `swap(comp, ...)` 会同时命中 `cxx14::swap` 与 `std::swap` 二义；1.1.9 用 `detail::container::__pq_swap_compare` 分派：`has_adl_swap<Compare>` 为真走 `using ::std::swap; swap(...)`（调用用户命名空间 ADL 定制 `swap`，含仅可拷贝不可赋值类型），否则走 `::std::swap`；元素交换仍为 `swap(c, ...)`（底层容器特化） | `unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, PriorityQueueSwapWithDefaultLess)`、`...WithExplicitPublicLess`、`...ExchangesStatefulComparator`、`...CallsAdlComparatorSwap`、`...WorksForAdlSwappableOnlyComparator`；`tests/cxx14/container/container_cxx14_linkage_test.cpp:TEST(ContainerLinkage, CrossTuSwapBehavesConsistently)` |

### 1.4 C/D 类不提供清单（负向测试证明「真的没有」）

| # | 接口 | 标准版本 | 判定 | 替代写法 | 负向用例 |
|---|---|---|---|---|---|
| 31 | 初始化列表构造/插入（`map<int,int> m{{1,2}}`、`insert({k,v})`） | C++11 | C | 数组+迭代器范围插入 | `neg_assoc_no_initializer_list.cpp` |
| 32 | `insert_or_assign`（map/unordered_map） | C++17 | D | `m[k]=v` / `insert` 后赋值 | `neg_assoc_no_insert_or_assign.cpp` |
| 33 | `try_emplace`（map/unordered_map） | C++17 | D | `emplace` / `operator[]` | `neg_assoc_no_try_emplace.cpp` |
| 34 | node handle：`extract`/`merge`/`node_type` | C++17 | D | 逐元素移动 | `neg_assoc_no_node_merge.cpp` |
| 35 | `contains`（全部容器） | C++20 | D | `count(k) != 0` / `find(k) != end()` | `neg_unordered_no_contains.cpp` |
| 36 | 无序容器异构查找（透明 hash/eq） | C++20 | C | 仅有序容器支持 `is_transparent`（#7 B 类） | `neg_unordered_no_hetero_lookup.cpp` |
| 37 | `set` 的 `operator[]` | 从未提供 | C | 不适用（set 无映射语义） | `neg_assoc_set_no_subscript.cpp` |
| 38 | `priority_queue` 比较运算符 | C++14 无 | C | 比较底层序列（需自行暴露） | `neg_adapter_priority_queue_compare.cpp` |

> **1.1.11 N 类标注**：本表 8 条负向中 N1 = #32–#35、#37、#38（C++17/20 新增设施在 C++14 基线不存在，或 C++14 本无该接口：`insert_or_assign`/`try_emplace`/`merge`/`extract`/`contains`/`set::operator[]`/`priority_queue` 比较；GCC 6.4 与宿主 `-std=c++14` 同样拒绝）；N2 = #31（`initializer_list`：C++98 无该语法；替代：数组 + 迭代器范围插入/逐元素 `insert`）、#36（无序异构查找：C++20 才加透明 hash/eq；替代：有序容器 `is_transparent` 或先转换键类型）。逐条判定见 §15 与 `docs/验证/1.1.11/container.md` §2/§5。

### 1.5 B 类边界登记（实现继承 / 非标准语义承诺；1.1.8–1.1.9）

> 本库部分实现逐条改造自 GCC 6.4 libstdc++，其中少数前置条件边缘形态与 GCC 实现同源或受本库
> `aligned_storage` 桶上限/属性/TLS 口径约束；按宪法口径登记为 B 类（边界近似），测试锁定"实际行为"。

| # | 接口/用法 | 类 | 边界内容 | 与 std / GCC 6.4 对照 | 测试锁定 |
|---|---|---|---|---|---|
| 40 | `unordered_set`/`unordered_multiset`/`unordered_map`/`unordered_multimap` + `alignof > 256` 的 over-aligned 元素 | B（继承边界；1.1.8 登记） | 节点元素的就地存储用 `detail::aligned_buffer<_Value>`（`hashtable_policy.hpp:232/924`）→ `aligned_storage<sizeof, alignof>` 的 1..256 对齐桶 → `alignas(512)` 元素在节点实例化期硬错误（g++：`invalid use of incomplete type`；clang++：`implicit instantiation of undefined template`）。有序容器（tree 节点直接内嵌 `_Val` 成员，`tree.hpp:499`）不受此限，任意 over-aligned 键/值可用。 | **非 GCC 6.4 基线**：GCC 6.4 `hashtable_policy.h` 的 `__aligned_buffer` 无桶上限；本库受 `aligned_storage` 桶上限约束（与 `type-traits` 契约 #43、`move` 契约 #33 同一边界），按 B 类登记、不冒充 A。 | 负向 `tests/negative/container/neg_assoc_unordered_set_over_256_align.cpp`（`NEG-STD: c++14`） |
| 41 | 关联容器（有序/无序）与适配器（`stack`/`queue`/`priority_queue`）的 over-aligned 元素（16/32/64/128/256 对齐）地址对齐 | B（实现继承/表示；1.1.8 登记） | 有序节点直接内嵌 `pair<const Key, T>`/`_Val`（`tree.hpp:499`）、无序节点经 `aligned_buffer`、适配器沿用底层容器（deque/vector/list）；元素按 `alignof(T)` 对齐由 `detail/container/allocator.hpp` 的手工对齐分配路径（`allocator.hpp:98-126,206-225`；C++17 前无对齐 `operator new`）保证；容器对象自身只取指针的自然对齐（`alignof(container)==alignof(void*)`，与 `::std` 同名容器一致，适配器继承底层容器对齐），不因元素类型变 over-aligned。 | **与 GCC 6.4 设计一致**（GCC 6.4 `new_allocator` 同样无对齐 `operator new` 支持）；C++14 标准未规定容器对象对齐，本项锁定 libstdc++ 基线口径；元素对齐是 [container.requirements]/[basic.align] 的可观察要求。标准属性与 TLS 口径同 `container-sequences.md` #133/#134（关联/适配器公开头同样 0 消费点、0 载体，正向/负向证据见该两行）。 | `tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp:TEST(ContainerCxx14AlignAttrTls, OrderedAssociativeContainersKeepOverAlignedElementAlignment)`、`UnorderedContainersKeepOverAlignedElementAlignment`、`AdaptorsKeepOverAlignedElementAlignment`、`LargeOverAlignedElementsKeepAlignment`、`ContainerObjectAlignmentIsNatural` |

| 42 | 适配器右值底层容器构造（C++14 `queue(_Sequence&&)`、`stack(_Sequence&&)`、`priority_queue(const Compare&, _Sequence&&)` 等） | B（tag 载体边界；1.1.9 登记） | 本库以 `tag<T>` 载体表达右值/移动语义；`queue`/`stack`/`priority_queue` 只提供 `(const Sequence&)` 与 `tag<适配器>` 入口，**没有** `tag<Sequence>` 的右值底层容器入口：`cxx14::queue<int>(cxx14::move(seq))` 经 `deque` 的 `tag` 构造（`tag<deque>`→`deque` 隐式转换）按 `(const _Sequence&)` 复制降级（实测：`queue` 3 次拷贝、`stack` 2 次、`priority_queue(cmp, seq)` 5 次，源容器被清空，GCC 6.4/`std` 同形态 0 次拷贝）；`tag<Sequence>` 不可构造、`tag<queue>` 可构造（`is_constructible` 锁定）；`priority_queue` 的 `(const Compare&, _Sequence&&)` 同理缺失 | **非 GCC 6.4 基线**：GCC 6.4 C++14 分支 `stl_queue.h:130,156,570` 有 `explicit queue(_Sequence&& __c = _Sequence())` 等零拷贝入口；本库未新增 tag 载体入口（避免 1.1.9 扩展公开面）；按 B 类登记，用户需改用 `queue<...> q(cxx14::move(q_other))` 或预先构造容器 | `unit/container/adapters_ctor_constraints_test.cpp:TEST(AdaptersCtorConstraints, RvalueSequenceCtorUsesCopyFallbackBoundary)`、`RvalueSequenceCtorCopiesElementsAtBoundary` |

### 1.6 1.1.10 类型/成员/模板属性与 GCC 6.4 对拍（A/B 类新增）

> 依据：`接口属性审查范围.md` §7（1.1.10 类型/成员/模板属性专章）；`docs/1.1.10计划书.md`；GCC 6.4 基线
> `bits/stl_map.h`、`bits/stl_multimap.h`、`bits/stl_tree.h`、`bits/hashtable.h`、`bits/hashtable_policy.h`、
> `bits/stl_queue.h`、`bits/stl_stack.h`、`bits/stl_function.h`；宿主 libstdc++ 15 对照；完整报告见
> `docs/验证/1.1.10/container.md`。

| # | 接口/用法 | 类 | 标准依据 | 口径 | 边界 / 备注 | 测试锁定 |
|---|---|---|---|---|---|---|
| 46 | `map`/`multimap::value_compare` 的二元谓词别名：`first_argument_type`、`second_argument_type`（均 = `value_type`）、`result_type`（= `bool`）；受保护构造/不可默认构造/可拷贝/`is_trivially_copyable`=1/`is_standard_layout`=1/`sizeof`=1 | A（1.1.10 修复，P0-1） | [associative.map] 23.4.4.1/23.4.4.2；[associative] 23.4.4；GCC 6.4 `bits/stl_map.h:108-140`（`value_compare : public binary_function<value_type, value_type, bool>`）、`bits/stl_multimap.h` 同构 | 1.1.9 只读复核发现 `value_compare` 缺 `binary_function` 三别名（`std`/GCC 6.4 经 `binary_function` 继承可得）；1.1.10 直接内联声明 3 个 `typedef`（不引入 C++17 已移除的 `binary_function` 基类，语义等价），`map`/`multimap` 均补齐；构造面保持 GCC 6.4 口径：`value_compare(const key_compare&)` 受保护、不可默认构造（`!is_default_constructible`、`!is_constructible<value_compare, key_compare>`）、可拷贝、`is_trivially_copyable`=1、`is_standard_layout`=1、`sizeof`=1；调用行为与 `::std` 对拍；不改变 `key_compare`/`value_comp()` 语义 | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, MapAndMultimapValueCompareArgumentTypes)`、`MapAndMultimapValueCompareTraitsAndCall`；负向 `tests/negative/container/neg_cxx14_map_value_compare_default_ctor.cpp`（§3 #14）、`neg_cxx14_map_value_compare_ctor_protected.cpp`（§3 #15） |
| 47 | 透明比较器 `<void>` 特化在容器聚合头下的可达性与异构查找：仅 `#include <cxx14/container/container.hpp>`（或 `map.hpp`/`set.hpp`/`unordered_set.hpp` 等容器头）即可用 `cxx14::less<>`、`greater<>`、`equal_to<>`、`not_equal_to<>`、`less_equal<>`、`greater_equal<>`、`logical_and<>`、`logical_or<>`、`logical_not<>`，`is_transparent` 为真且 `map`/`set`/`unordered_*` 异构查找生效；主模板 `less<int>` 等非透明、`is_transparent` 不存在 | A（1.1.10 修复，P0-3） | [associative] 23.4.4；[unord] 23.5；[comparison] 20.14 / [func.require]；GCC 6.4 `bits/stl_map.h:52`（`#include <bits/stl_function.h>`）、`bits/stl_function.h:382`（`struct less` 及 `less<void>` 透明特化）、`bits/stl_tree.h` 异构查找；宿主 libstdc++ 15 同 | 1.1.9 时 9 个透明 `<void>` 特化只在 `functional/function_objects.hpp`（仅经 `functional/functional.hpp` 或伞头可达），容器聚合头下 `less<>` 落到主模板 `less<void>`（`cannot form a reference to 'void'`，1.1.10 探针实测），与 GCC 6.4 `map` 经 `stl_function.h` 即得 `less<void>` 不一致；1.1.10 将 9 个特化（`less<void>` 在 `cxx14` 层，其余 8 个在 `detail::container` 层，与主模板同层）迁入 `detail/container/functional.hpp`（唯一实体）；`functional/function_objects.hpp` 旧定义由 functional 写域 w118b-7 删除；三条包含路径（仅容器聚合头 / 仅 `functional/functional.hpp` / 伞头）均可用，无重复定义/ODR 冲突；仅 `<void>` 特化带 `is_transparent`，`less<int>` 等保持非透明；`less<>` 等作为 `key_compare` 模板参数可配 `map`/`set`/`unordered_*`；`less<void>` 在容器头下 `is_empty`=1、`operator()` 可调用 | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, TransparentSpecializationsHaveIsTransparentAndWork)`、`TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader`；`tests/unit/container/assoc_transparent_single_header_test.cpp`（C++98 单头 3 TEST：仅 `container.hpp` 下 `less<void>`/`greater<void>`/`equal_to<void>` 实例化与异构 `find`） |
| 48 | 关联/无序容器与适配器公开类型属性表：`map`/`multimap`/`set`/`multiset`/`unordered_map`/`unordered_multimap`/`unordered_set`/`unordered_multiset`/`queue`/`stack`/`priority_queue` 的 `is_trivial`/`is_trivially_copyable`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_default_constructible`/`is_copy_constructible`/`sizeof` 与 GCC 6.4 逐项对拍；默认比较器别名 `key_compare` = `cxx14::less<int>`（`priority_queue::value_compare` 同） | A（1.1.10 审查） | [associative] 23.4；[unord] 23.5；[container.adaptors] 23.6；GCC 6.4 `bits/stl_map.h`、`bits/stl_set.h`、`bits/stl_multiset.h`、`bits/hashtable.h:170+`、`bits/stl_queue.h:120/450+`、`bits/stl_stack.h:110+`；`-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6` 直测 | 表值（triv/tc/sl/lit/empty/def/copy/sizeof）：`map`/`multimap`/`set`/`multiset` `0/0/1/0/0/1/1`，`sizeof` 48；`unordered_map`/`unordered_set`（及 multi）`0/0/1/0/0/1/1`，`sizeof` 56；`queue`/`stack` `0/0/1/0/0/1/1`，`sizeof` 80；`priority_queue` `0/0/1/0/0/1/1`，`sizeof` 32；`map`/`multimap::value_compare` `0/1/1/0/0/0/1`，`sizeof` 1；均与 GCC 6.4 直测一致；`standard_layout=1` 与 GCC 6.4 一致而宿主 libstdc++ 15 的有序/无序容器为 0（见 #49）；适配器类型别名（`container_type`/`value_compare`/`size_type` 等）与 GCC 6.4 对拍 | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, AssociativeAndAdaptorTypeAttributesMatchGcc64Baseline)`；既有 `unit/container/` 适配器/关联正向 |
| 49 | 宿主 libstdc++ 15 与 GCC 6.4 的类型属性漂移边界：`map`/`multimap`/`set`/`multiset`/`unordered_*` 的 `is_standard_layout`（GCC 6.4=1，宿主 15=0）；`vector<bool>::reference` 默认构造（GCC 6.4=1，宿主 15=0）；`vector<bool>::iterator` 字面类型（GCC 6.4=0，宿主 15=1） | B（1.1.10 登记） | C++14 [class.prop] 9、[vector.bool] 23.3.7；GCC 6.4 与宿主 libstdc++ 15 对照（实现定义属性） | 实现定义类型属性以 GCC 6.4 唯一直测基线锁定：`map` 等 `is_standard_layout`=1（GCC 6.4；宿主 15 为 0，不随宿主漂移）；`vector<bool>::reference` 默认构造=1（GCC 6.4 `_Bit_reference() noexcept`；宿主 15 无）；`vector<bool>::iterator` 非字面类型（GCC 6.4；宿主 15 为字面类型）→ 锁 GCC 6.4；不修改标准可观察行为；`is_standard_layout`/`sizeof` 等不作标准跨实现承诺 | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, AssociativeAndAdaptorTypeAttributesMatchGcc64Baseline)`（B 注记）、`VectorBoolIteratorAndReferenceBoundaries` |
| 50 | 无序容器 `local_iterator`/`const_local_iterator` 的 `is_trivially_copyable` 边界：本库 `tc=1`，GCC 6.4（及宿主 libstdc++ 15）`tc=0`；`is_standard_layout=1`、`is_default_constructible=1`、`is_copy_constructible=1`、`sizeof`=24（x86-64）与 GCC 6.4 一致；桶内遍历/递增/比较语义一致 | B（1.1.10 登记） | C++14 [iterator.requirements] 24.2、[unord] 23.5.4；GCC 6.4 `bits/hashtable_policy.h:1338-1375`（`_Local_iterator_base<...,true>` 全默认）与 `1420-1495`（`<...,false>` 用户拷贝/赋值/析构）；宿主 libstdc++ 15 同 | 实现定义属性：`is_trivially_copyable` 对迭代器非标准强制；根因是缓存策略差异——GCC 6.4 对 `std::hash<int>` 走 `__cache_default=false` → `_Local_iterator_base<false>` 带用户拷贝/赋值/析构 → `tc=0`；本库 `_Hashtable_traits<true,…>` 固定 cached（`unordered_map.hpp:51`、`unordered_multimap.hpp:56` 已注明设计取舍）→ `<true>` 平凡 → `tc=1`；改 cache 会牵动节点布局与既有设计，且非标准可观察语义 → 登记 B 不修；测试锁定当前值与 GCC 6.4 基线（宿主 `local_iterator` 亦 `tc=0`，反证非标准强制） | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, UnorderedLocalIteratorTriviallyCopyableBoundary)` |

## 2. oracle 双标准差分清单（3 组，全部逐项一致）

> **历史记录**：旧 `tests/unit/container/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module container`）。

## 3. 负向测试清单（16 条 / 21 个用例文件；全模块 53 条，g++ 15.2 / clang++ 22.1 均 53/53 PASS；1.1.11 修订：55→53，删 2 条 N3 `neg_container_adaptor_detail_not_exported.cpp`、`neg_container_protected_impl_access.cpp`，见 §15）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 结果 |
|---|---|---|---|---|
| 1 | 初始化列表 C 类不提供 | `neg_assoc_no_initializer_list.cpp` | `initializer_list` | PASS |
| 2 | C++17 insert_or_assign 不提供 | `neg_assoc_no_insert_or_assign.cpp` | `insert_or_assign` | PASS |
| 3 | C++17 try_emplace 不提供 | `neg_assoc_no_try_emplace.cpp` | `try_emplace` | PASS |
| 4 | C++17 merge/extract 不提供 | `neg_assoc_no_node_merge.cpp` | `merge\|extract` | PASS |
| 5 | set 无 operator[] | `neg_assoc_set_no_subscript.cpp` | `operator\[\]` | PASS |
| 6 | C++20 contains 不提供 | `neg_unordered_no_contains.cpp` | `contains` | PASS |
| 7 | 无序容器无异构查找（C++20） | `neg_unordered_no_hetero_lookup.cpp` | `no matching function\|no viable conversion` | PASS |
| 8 | priority_queue 无比较运算符（C++14 无） | `neg_adapter_priority_queue_compare.cpp` | `operator==\|no match for` | PASS |
| 9 | 适配器分配器扩展构造的 `uses_allocator<Sequence, Alloc>` 约束（C++14 `_Uses<_Alloc>`）：无关分配器无匹配构造 | `neg_adapter_allocator_ctor_requires_uses_allocator.cpp` | `no matching function\|no instance of constructor matches\|no viable` | PASS |
| 10 | 关联容器 emplace 9 元超上限（B 类边界；1.0.5 新增） | `neg_assoc_map_emplace_9_args.cpp` | `no matching (function\|member function)\|no match for .call\|no matching function for call\|too many arguments` | PASS |
| 11 | 有序关联容器（tree）不支持 final 分配器（B 类边界；1.1.7 新增，与 GCC 6.4 `stl_tree.h:594`/stdlib++ 15 一致） | `neg_assoc_tree_final_allocator.cpp` | `cannot derive from .final.\|is marked .final.` | PASS |
| 12 | 无序关联容器不支持 >256 对齐元素（B 类边界；1.1.8 新增；hashtable 节点经 `aligned_buffer` 1..256 对齐桶） | `neg_assoc_unordered_set_over_256_align.cpp` | `incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template` | PASS |
| 13 | 适配器分配器扩展构造的旁路参数不可再吸收多余实参（P0 修复；1.1.9 新增；`(alloc,0)`/`(seq,alloc,0)`/`(cmp,alloc,0)`/`(pq,alloc,0)` 等 10 形态） | `neg_cxx14_adapter_queue_allocator_pass_argument.cpp`、`neg_cxx14_adapter_stack_allocator_pass_argument.cpp`、`neg_cxx14_adapter_priority_queue_allocator_pass_argument.cpp`、`neg_cxx14_adapter_queue_sequence_allocator_pass_argument.cpp` | `no matching function\|no matching constructor` | PASS |
| 14 | `map`/`multimap::value_compare` 不可默认构造（P0-1 修复面；GCC 6.4 `value_compare` 构造受保护，1.1.10 新增，C++14） | `neg_cxx14_map_value_compare_default_ctor.cpp` | `is private\|is protected\|within this context\|no matching function\|no matching constructor\|calling a private\|calling a protected` | PASS |
| 15 | `map::value_compare` 不能由 `key_compare` 公开构造（P0-1 修复面；GCC 6.4 构造受保护，1.1.10 新增，C++14） | `neg_cxx14_map_value_compare_ctor_protected.cpp` | `is private\|is protected\|within this context\|no matching function\|no matching constructor\|calling a private\|calling a protected` | PASS |
| 16 | 适配器分配器扩展构造 `{}` 空花括号越权（1.1.9 F2，1.1.10 收口；3 条 C++14：queue/stack/priority_queue 各 3 种形态） | `neg_cxx14_adapter_queue_empty_brace_pass_argument.cpp`、`neg_cxx14_adapter_stack_empty_brace_pass_argument.cpp`、`neg_cxx14_adapter_priority_queue_empty_brace_pass_argument.cpp` | `private\|no matching function\|no matching constructor\|calling a private\|is private`（pq 另含 `no type named .iterator_category.`） | PASS |

命令：`python3 tools/run_negative_tests.py --repo . --module container --jobs 4`
（实际结果：`总计 53 项，FAIL 0 项`，g++ 15.2 与 clang++ 22.1 均 53/53 PASS；本节关联半区负向 16 条（21 个用例文件）全部 PASS；1.1.9 的 4 条与 1.1.10 的 5 条均为 `NEG-STD: c++14`；1.1.11 修订后 53 = 序列半区 §3 表列 18 + 本节 21 + 1.0.x 遗留 14，详见 §15 与 `docs/验证/1.1.11/container.md`；`test_purity.py --gate` 同一份 NEG-EXPECT 措辞检查 PASS）

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module container --gate` 输出为准；本文件不固化新数字。

## 5. 复杂度与异常保证证据

| 契约点 | 断言方式（计数器） | 实测上界 | 用例 |
|---|---|---|---|
| 有序 `find/count/lower_bound/upper_bound/erase` O(log n) | 计数比较器（n=1024） | 命中/未命中 ≤ `2*ceil(log2 n)+2` = 22 次 | `assoc_complexity_test:OrderedLogarithmic` |
| 有序单次 `insert` O(log n) | 同上 | ≤ 22 次 | 同上 |
| 有序 `insert(hint)`（正确提示）摊还 O(1) | 只计 `insert` 自身比较（hint 的 lower_bound 不计） | 实测 max = **3 次**（断言 ≤ 6） | 同上 |
| 无序 `insert`/`find` 均摊 O(1) | 计数 hash/eq（n=4096） | 插入总 hash ≈ **3.48 n**、eq ≈ 0（断言 ≤ 12n）；find 命中 hash=1、未命中 hash=2（断言 ≤ 2/3） | `assoc_complexity_test:UnorderedAmortizedConstant` |
| `rehash` 摊还 O(n) / `reserve` 后无 rehash | 插入 1024 次观察 bucket_count 变化次数 | `reserve(2048)` 后变化 **0** 次 | 同上 |
| 单元素 `insert` 失败容器不变（元素构造抛出） | 抛异常类型 `throw_copy`，armed 抛 `int` | size/内容不变、无泄漏 | `assoc_complexity_test:InsertExceptionStrongGuarantee` |
| 单元素 `insert` 失败容器不变（分配失败） | `fail_alloc` 抛 `bad_alloc`，alloc/dealloc 计数 | size/内容不变，allocs == deallocs | `InsertAllocFailureGuarantee` |
| `erase` 不抛 | try/catch 包裹 erase/range erase/空容器 erase | 无异常；size 正确 | `EraseNoThrow` |

## 6. 已知边界 / 新缺陷（已修复）

**BUG-TESTREWRITE-CONTAINER-001（已修复，task-108）**
- 原缺陷：`set`/`multiset`/`unordered_set`/`unordered_multiset` 的
  `X(const tag<X>&, const allocator_type&)` 把分配器比较对象写成刚用 `__a` 构造的空容器
  （恒真）→ 分配器不相等时也走 swap，C++14 要求的逐元素 O(n) 移动分支为死代码。
- 修复：改为比较**源容器**分配器（`set/multiset`：`allocator_type(__x.get()._M_t.get_allocator()) == __a`；
  `unordered_*`：`allocator_type(__x.get()._M_h.get_allocator()) == __a`）。当时记录“`map`/`multimap`/
  `unordered_map`/`unordered_multimap` 无此构造，无需改动”——**该结论已被 round 4 推翻**：`map`/`multimap`
  不是“无此构造”而是**契约要求却缺失**，`unordered_map`/`unordered_multimap` 的 `+alloc` 构造存在但忽略
  传入 allocator/跨 allocator 窃取；见下方 A-R4-CONTAINER-002/003/004 条目。
- 验证：修复回归锁定 `assoc_allocator_tag_move_regression_test.cpp` 3/3 PASS；不等分配器节点分配数与 std 同阶
  （set/multiset 16 vs std 16；unordered_set 18 vs std 17，差 1 为目标容器初始 bucket 数组）；
  相等分配器路径修复前后分配数不变；`ctest -L cxx14_module_container` 全绿（历史记录；1.1.6 计数见 §0 与集成输出）。
- 覆盖率影响：12 行“缺陷致死分支”例外已从本文件删除（§4 修复后数字）。

**A-R4-CONTAINER-002（已修复，round 4）**
- 原缺陷：`unordered_map` / `unordered_multimap` 的 `(const cxx14::tag<X>&, const allocator_type&)` 用
  `(void)__a; _M_h.swap(...)`——忽略传入 allocator，目标以默认 allocator 释放源 allocator 分配的全部节点
  （跨 allocator deallocate，UB；`a2_umap_alloc_ctors.cpp` badfree=7+7，std=0，且 `get_allocator()` 与 std 不符）。
- 修复：参照同库 `unordered_set`/`unordered_multiset`——相等 → `_M_h.swap`（O(1) 接管）；不等 →
  `_M_h.insert(源区间)` 用传入 allocator 重建节点后 `源.clear()`（各 allocator 释放各自节点）。
- 验证：探针 cxx14 输出 == std（`b.alloc=2 a.size=0`、`badfree_after_dtor=0`、`total_badfree=0`）；
  `container_alloc_ctor_stateful_test.cpp:UnorderedMap/UnorderedMultiMap/UnorderedSet/UnorderedMultiSet` 锁定。

**A-R4-CONTAINER-003（已修复，round 4）**
- 原缺陷：`unordered_map` / `unordered_multimap` 的 `(const X&, const allocator_type&)` 写成
  `(void)__a; _M_h(__x._M_h)`——拷贝构造保留源 allocator，忽略传入 `__a`（`get_allocator()==1` 而非 3，
  与 [unord.map.cons]/[unord.multimap.cons] 不符）。
- 修复：`_M_h(0, 源 hash_function(), 源 key_eq(), __a)` + `_M_h.insert(源区间)`（同 `unordered_set` 拷贝+alloc 实现）。
- 验证：探针 `umap_copy_ctor: b.alloc=3 a.alloc=1` / `ummap_copy_ctor: c.alloc=3` 与 std 一致；
  上述回归 TU 的 copy+alloc 分支锁定。

**A-R4-CONTAINER-004（已修复，round 4）**
- 原缺陷：`map` / `multimap` 缺 `map(const map&, const Allocator&)` 与 `map(map&&, const Allocator&)` 的
  C++98 载体形态——C++14 [map.cons]/[multimap.cons] 要求、本文件 §1.1 #2 宣告 A 类提供，但探针
  `a3_map_alloc_ctors.cpp` / `a3b_multimap_alloc_ctors.cpp` 在 cxx14 侧硬编译失败（std 侧通过）。
- 修复：参照 `set.hpp` 的 allocator-extended 构造——copy+alloc 用 `__x.key_comp()` + `_Pair_alloc_type(__a)`
  逐元素 `_M_insert_unique/_M_insert_equal`；tag move+alloc 按运行期 `get_allocator()==__a` 分派
  （相等 → `_M_t.swap` O(1)；不等 → 目标 allocator 重建节点后 `源.clear()`）。
- 验证：两探针 cxx14 编译通过且输出与 std 一致（`b.alloc=2 c.alloc=3 c.size=1`）；
  `container_alloc_ctor_stateful_test.cpp:Map/MultiMap` 锁定。

**A-011（已修复，task-226；A-006 同族闭环）**
- 原缺陷：`vector`/`deque`/`forward_list` 与 `unordered_*` 四容器的 `operator=(const tag<X>&)` 直接窃取存储，未检查 allocator 相等性 → 有状态 allocator（POCMA=false、不相等）下目标 allocator 释放源 allocator 分配的内存（UB；CAP 探针 `probe/round3/cap/container/x_cap_allocmove.cpp` TOTAL mismatch=28，std=0）；`forward_list` move_assign 后源状态也与 std 不一致。
- 修复：tag 移动赋值按**运行期 allocator 相等性**分派（本库 POCMA/is_always_equal 为“不传播近似”）：相等 → O(1) 窃取（原路径）；不等 → 逐元素 `move_if_noexcept` 到自身 allocator 存储——`vector`/`deque`/`unordered_*` 随后清空源，`forward_list` 保留源节点（元素被移出、源非空，与 std 对齐）；`vector<bool>` 无 move 语义→逐元素拷贝后清空。
- 验证：CAP 探针 mismatch **28→0**、与 std C++14 输出逐字节 SAME；`container_allocator_move_stateful_test.cpp` 12 容器 × 12 TEST 全 PASS（全局 allocator 归属计数，错配释放=0）；容器 42/42 TU PASS、ASan 干净。

**已知边界（契约内声明，不当缺陷）**
1. `priority_queue<move-only>::push`：受 `detail/container/algorithm.hpp` 的 `push_heap` 拷贝限制
   （BUG-ALGO-009 残余，已登记待修）；`emplace`/`push` 对 move-only 元素暂不可用。
2. `map` 的 hint 形态 `insert(iterator, std::make_pair(move(k), v))` 未加转发入口：
   `insert(const_iterator, const value_type&)` 无法接收互操作 `std::pair`；请用
   `insert(std::make_pair(move(k),v))`（无 hint）或 `emplace_hint`。
3. move-only 载体限制（C++98 无右值引用，用 `cxx14::tag` 载体）：
   - ✅ 可用：`map<unique_ptr,int>::emplace(move(k),v)`、`insert(std::make_pair(move(k),v))`、
     `m[move(k)]`、`unordered_map::emplace(move(k),v)`、`multimap/unordered_multimap::emplace`、
     `mapped_type` move-only 经 `emplace(k, move(v))`；
   - ❌ 不可用（C++98 载体需局部 `value_type` 拷贝/默认构造）：`set<unique_ptr>` 1 元
     `emplace`/`insert(tag)`、`unordered_set<unique_ptr>`/`unordered_multiset` 的 1 元
     `emplace`、move-only **mapped_type** 的 `m[k]`、move-only mapped 的 `insert(value)`。
     这些不是 C++14 语义承诺（C++14 右值引用路径不可在 C++98 诚实模拟）。
4. 适配器比较运算符口径：`queue`/`stack` 提供 C++14 的六个；`priority_queue` 不提供任何比较
   （C++14 标准未定义）——负向用例 #8 锁定。
5. 透明比较器仅有序容器（B 类）：无序容器异构查找是 C++20，不提供。
6. `type_index` 键：内部链接类型跨 TU 判等受宿主 ABI 限制（typeindex 模块文档边界，非容器缺陷）。
7. **极端 `rehash`/`reserve` 入参不抛 `length_error`（B-02，继承 GCC 6.4 基线，不修）**：
   `_Prime_rehash_policy::_M_next_bkt(n)` 的二分条件用 `n + 1`，当 `n == SIZE_MAX` 时回绕为 0
   → 返回最小素数而非上界报错；实测 `unordered_map::rehash((size_t)-1)` **不抛**且 `bucket_count`
   回落 17（std GCC 15 抛 `bad_alloc`）；`reserve((size_t)-1)` 两侧均不抛（上游同源）。标准
   [unord.req] 要求 `n > max_size()` 时抛 `length_error`，但仅荒谬入参可触发，且 GCC 6.4 基线同源，
   **本库不修**（修复需偏离改造基底）。探针：`（已归档）`
   （证据见 `（已归档）` §2 B-02）；不写真实巨量分配的回归用例。
8. **`max_load_factor` 不随 allocator 扩展构造/赋值复制（`HUNT-R1-C2-06`，疑似·低，登记不修）**：
   四类 unordered 的 `copy+alloc`、`tag move+alloc`（不等 allocator）以
   `_M_h(0, 源 hash, 源 eq, __a)` 重建 → 再散列策略取默认 `max_load_factor=1.0`，
   不复制源策略；不等 allocator 的 tag 移动赋值同理保持目标值。改造基线 GCC 6.4
   （`_Hashtable(const _Hashtable&, const Allocator&)` / `(_Hashtable&&, const Allocator&)`
   均复制 `_M_rehash_policy`）与宿主 std 实测复制；C++14 [unord.req] 只明写
   hash/key_equal 的复制/移动，未明写 mlf → 按「基线保真」口径登记为 B 类近似，
   不判缺陷、本库不修。影响仅是 `max_load_factor()` 可观察值与后续 rehash 时机；
   复现：源 `max_load_factor(0.25)` → 目标 `copy+alloc` 实测 1.000（std 0.250）。

## 7. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 8. 完成核对清单

- [x] 公开头逐个列尽（本半区 11 个公开头 × 38 个接口族/行为行；`grep` 枚举成员无遗漏；序列半区不在本文件）
- [x] A 类等价验证；B 类边界与近似登记并测试；C/D 类有负向用例（37 条）
- [x] 每契约簇有 gtest 断言（本半区 12 TU / 92 TEST；共享 7 TU / 57 TEST；全模块两半区合计 36 TU / 405 TEST，另有 `tests/cxx14/container/` 2 TU / 9 TEST；无恒真、无运行时跳过、无 detail include —— `test_purity --gate` PASS）
- [x] oracle 双标准差分 3 组（47+35+23 = 105 用例表项），全部一致，已知差异清单为空
- [x] `tests/negative/container/` 37 条负向用例，NEG-EXPECT 措辞无关，1.1.6 复跑 PASS 37/37
- [x] 本半区 line/branch 100%（剔除前 99.48%/89.26% → 剔除后 100%/100%；缺陷修复后 1535/1535 行、345/345 分支；剩余 17 行结构性例外逐条登记并分类）
- [x] 复杂度实测（对数/均摊/摊还）与异常保证（insert 强保证、erase 不抛）有计数器/抛异常断言
- [x] mutation 3 条 KILLED（红→绿闭环）
- [x] `test_purity --gate` PASS；`git status` 仅本任务域文件
- [x] 报告 `test-rewrite-container-associative.md`（git 历史归档）说明已覆盖/未覆盖（含理由）/边界/验证证据/两套覆盖率数字

## 9. 1.0.5 B 类边界复核（task-26，关联/无序/适配器半区）

> 输入：`docs/API分析/api-surface/classification/core.csv` container 模块 B 行 **631** 条；本文件覆盖关联/无序/适配器半区 **420** 条（`container-emplace` 323 / `container-tag-rvalue` 55 / `container-kindmix-tag` 6 / `container-transparent` 36；序列半区见 `container-sequences.md` §9）。逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。
> 计数口径：契约 §1 按**接口族**一行，分类 CSV 按**差异行**一行，二者不是同一计数口径。

| 组 | B 行（本半区） | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `container-emplace` | 323 | keep-B | `emplace`(0~8 元)/`emplace_hint` 的 C++11 变参 → **0~8 元定长展开**（C++98 无变参/转发引用）：9 元起硬错；const 左值/临时量走 `const&` 档；非 const 左值按非 const 引用转发（B8；map/multimap 的 pair 构造边界仍为 `const&`）；1~8 元返回类型按 unique/multi 语义 | #6/#17/#27-29；`unit/container/assoc_emplace_return_type_test.cpp`（8 容器 1~8 元）；`unit/container/assoc_emplace_nonconst_test.cpp`；`unit/container/seq_emplace_nonconst_test.cpp:AdaptersForwardNonConstReferences`；负向 **1.0.5 新增** `neg_assoc_map_emplace_9_args.cpp` |
| `container-tag-rvalue` | 55 | keep-B | 有序/无序容器与适配器的 C++11 右值入口（tag 移动构造/赋值、`insert(value_type&&)`、`operator[](key_type&&)`、`push(T&&)`、+alloc 变体）以 `cxx14::tag<T>` 载体提供；`+alloc` 按运行期 allocator 相等性分派（相等 O(1) 接管/不等目标 allocator 重建后清源） | #2/#3/#13/#14/#27-29；`unit/container/assoc_allocator_propagation_test.cpp`（8 容器）；`unit/container/adapters_allocator_ctor_test.cpp`；`unit/container/seq_adapters_test.cpp` |
| `container-kindmix-tag` | 6 | keep-B | kind 差异由 tag 载体表达 C++11 右值形态（适配器 tag 移动构造、`insert(value_type&&)` ↔ `insert(const tag<value_type>&)`）；C++98 无右值引用，语义等价、语法不同 | #2/#6/#13；`unit/container/assoc_map_test.cpp`、`assoc_multi_test.cpp`、`assoc_unordered_test.cpp` 构造/赋值族 |
| `container-transparent` | 36 | fix（1.0.5 补证据） | C++14 透明比较器异构查找以成员模板 + `is_transparent` SFINAE 表达；仅有序容器提供，无序容器异构查找（C++20）不提供。原用例用可隐式转 `int` 的 `long`，**无法区分「透明成员模板」与「先转 key_type」**；1.0.5 补不可隐式转换的异构键用例后边界可复现；诊断面仍依赖编译器成员模板能力，保留 B | #7；`unit/container/assoc_transparent_lookup_test.cpp` 4 族 + **1.0.5 新增** `TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)`（`TaggedKey` 不可转换）；负向 `neg_unordered_no_hetero_lookup.cpp` |

> 不破坏声明：未改 `include/` 源码与既有 A/C/D 行；1.0.5 只补透明查找不可转换异构键证据与关联容器 emplace 9 元负向用例。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本契约范围 **97** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `container-tag-rvalue(关联/适配器)` | 55 | keep-B 44 / fix 11 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `container-kindmix-tag` | 6 | keep-B 6 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `container-transparent` | 36 | keep-B 36 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。B 边界均为 C++98 语言/载体/元数限制；1.0.5 已把纯抽取 artifact（min/max 两值、default_delete）升级，本契约范围剩余项无诚实升级依据。
- **修复（fix）：本契约范围 11 行（全仓 16 行，另 5 行见 `container-sequences.md` §10）** tag 移动赋值入口——`BUG-108-B-CORE-01`：`include/cxx14/detail/container/allocator.hpp` 三个分配器类补同型拷贝赋值，消除 C++14 消费方严格档 `-Werror=deprecated-copy`（tag 移动赋值路径）；B 边界（tag 载体 + allocator 运行期相等性分派）不变。回归：`b-review/probes/consumer_cxx14_strict.cpp` 修前 FAIL（5 处错误）/ 修后 PASS；永久 C++98 可编译性锚点 `tests/unit/container/allocator_copy_assign_test.cpp`。
- **边界可复现**：`container:emplace_seq`、`container:emplace_assoc`、`container:emplace_forwarding`、`container:kindmix_tag`、`container:tag_move`、`container:transparent`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.7 virtual/override/final 复审补记（task-163）

> 依据：`接口属性审查范围.md` §4（1.1.7 只读预审结论）；GCC 6.4 基线 `bits/hashtable_policy.h:966`；
> 宿主 libstdc++ 15 `bits/hashtable_policy.h:1012`。完整报告见 `docs/验证/1.1.7/container.md`。

- **A-CONTAINER-1.1.7-001（P0，已修）**：`detail/container/hashtable_policy.hpp` 的 `_Hashtable_ebo_helper`
  原判据 `bool __use_ebo = cxx14::is_empty<_Tp>::value` 未排除 final 类型；用户传入**空且 final** 的
  Hasher/KeyEqual/Allocator 时 EBO 走 `: _Tp` 派生 → C++14 档硬错误（g++：`cannot derive from 'final' base`；
  clang++：`base '...' is marked 'final'`；GCC 6.4 与 libstdc++ 15 均可用）。修复：统一改用 T0
  `override_spec.hpp` 的 `CXX14_DETAIL_IS_FINAL(_Tp)`：`!CXX14_DETAIL_IS_FINAL(_Tp) && is_empty<_Tp>`。
  回归：`tests/cxx14/container/container_cxx14_final_test.cpp` 6 TEST（final 空 Hash/Eq/Alloc 的
  `unordered_set/map/multiset/multimap` 与 `::std::` 对拍；final 有状态 Hasher；final 比较器的有序容器；
  final 容器/比较器的适配器；非 final 空类型回归），g++/clang++ 严格档 6/6 PASS。
- **B 类边界（与 GCC 6.4、libstdc++ 15 一致，不修）**：有序关联容器（红黑树）以分配器为 EBO 基类
  （GCC 6.4 `bits/stl_tree.h:594` `_Rb_tree_impl : public _Node_allocator`，本库 `tree.hpp:1341`），
  用户 final 分配器同样无法派生；不在 `__is_final` 排除范围。负向锁定：`neg_assoc_tree_final_allocator.cpp`
  （`NEG-STD: c++14`）。
- **C++98/C++11 档**：`override`/`final` 关键字及 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 为空
  （B 类，C++14 模式才有语言级语义面）；`CXX14_DETAIL_IS_FINAL` 在 C++14+ 展开 `__is_final`，内部判定
  在 C++98 档回退为 0（仅影响用户 final 类型在 C++98 档能否 EBO；C++98 无 final 用户类型可写）。
- **无其他改动**：有序/无序/适配器公开接口无虚函数、无 `override`/`final` 声明点、无访问控制变更；
  `-Wsuggest-override` 对 container TU 告警 0。

> 不破坏声明：未改 §1 A/B/C/D 行；仅修改 `include/cxx14/detail/container/hashtable_policy.hpp`
> （P0 守卫）与新增测试/负向用例；`pair.hpp`（utility）、`allocator.hpp`（memory）、
> `detail/platform/**`（umbrella-version/lead）未改。

## 12. 1.1.8 标准属性 / 对齐 / TLS 审查补记（task-191）

> 依据：`接口属性审查范围.md` §5；GCC 6.4 基线 `bits/hashtable_policy.h`、`bits/stl_tree.h:153`；
> 宿主 libstdc++ 15 对照。完整报告见 `docs/验证/1.1.8/container.md`。

- **P0 = 0**：关联/无序/适配器公开头无标准属性消费点、无 TLS 载体、无对齐缺陷；`alignas`/`alignof`
  仅经 T0 `attributes.hpp` 宏间接用于 `detail/container/allocator.hpp`（memory 模块写域，未改）。
- **B 类登记（1.1.8 新增，见 §1.5）**：`unordered_*` 的 >256 对齐元素（#40，负向 #12 锁定）；
  关联/适配器 over-aligned 元素对齐与容器对象自然对齐（#41）；标准属性零消费点（`at()` 越界经
  error 模块 `CXX14_NORETURN` 助手抛出）与 TLS 无公开 API/无内部载体口径同
  `container-sequences.md` #133/#134（本半区不重复定义）。
- **正向证据**：`tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp` 的 ordered/unordered/
  adaptor/large/object-alignment 5 TEST + `AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean`
  （`map::at`/`unordered_map::at` 越界抛 `std::out_of_range`、`noexcept` 规格与 `::std` 一致），
  g++/clang++ 严格档全 PASS；有序容器 `set/map/multiset/multimap` 的 over-aligned 键/值经 16..256
  五档实测对齐；`priority_queue`/`queue`/`stack` 的 `top`/`front`/`back` 地址与底层容器对齐一致。
- **C++98 档**：无 `alignas`/`alignof`/`thread_local` 语言关键字（B 类，C++14 模式才有该语义面）；
  关联/无序/适配器公开接口与 C++98 语义不变。
- **未改库代码**：本轮 0 个库头改动（`detail/container/**` 与关联/无序/适配器公开头均未动）；
  `detail/container/allocator.hpp` 属 memory 写域，未改；`detail/platform/**` 未改。

> 不破坏声明：未改 §1 既有 A/B/C/D 行与 §1.4 C/D 清单；仅新增 §1.5 B 边界表 #40-#41、§3 #12、
> 本节与 §0 计数；源码零改动。

## 13. 1.1.9 声明/链接/ODR 与适配器审查补记（task-217）

> 依据：`接口属性审查范围.md` §6；GCC 6.4 基线 `bits/stl_queue.h:102-160,499-613`、`bits/stl_map.h`、
> `bits/stl_set.h`、`bits/hashtable_policy.h`、`bits/stl_tree.h`；宿主 libstdc++ 15 对照。
> 完整报告见 `docs/验证/1.1.9/container.md`。

- **P0 = 1（A-CONTAINER-1.1.9-001，已修；`{}` 残留 F2 登记 1.1.10）**：适配器分配器扩展构造的 SFINAE 旁路参数原为
  `::type * = 0`（C++98 形态），会把调用点多余的 `0`/`nullptr`/指针吸收为第 2/3/4 实参，使 10 种越权形态
  （`queue(alloc, 0)`、`stack(alloc, 0)`、`priority_queue(cmp, seq, alloc, 0)` 等）被错误接受（比 C++14
  `_Uses<_Alloc>` 与 GCC 6.4 宽松）。1.1.9 改为类类型默认实参 `detail::container::__adaptor_ctor_pass`
  （`adaptor_ctor_pass.hpp`，空类、无转换构造），`queue.hpp`/`stack.hpp`/`priority_queue.hpp` 10 处构造同步；
  4 条 C++14 负向锁定（§3 #13）。`is_constructible` 正/负证据在 `tests/unit/container/adapters_ctor_constraints_test.cpp`。
  **F2（1.1.9 只读复核发现；1.1.10 已修，P0-4）**：`__adaptor_ctor_pass` 默认构造原为 public，`{}` 空花括号可值初始化该空类，
  10 种越权形态中 9 种 `{}` 形态（`queue(alloc,{})`、`queue(seq,alloc,{})`、`queue(copy,alloc,{})`、`stack` 3 种、
  `priority_queue(cmp,alloc,{})`、`priority_queue(cmp,cont,alloc,{})`、`priority_queue(pq,alloc,{})`）被接受，
  `priority_queue(alloc,{})` 硬错（经范围构造误匹配 `iterator_traits<allocator<int>>`，1.1.9 即硬错）。
  1.1.10 将 `__adaptor_ctor_pass` 默认构造改私有、公开拷贝构造、`friend` 三个适配器（同 `__error_ctor_pass` 模式；
  公开拷贝构造避免 AppleClang 严格 C++98 `-Wbind-to-temporary-copy`），9 种 `{}` 形态全部被拒；3 条 C++14 负向锁定（§3 #16）。
- **跨模块 P0（lead/w118b-7 协作，已修）**：`cxx14::less` 主模板由 smart_ptr 兼容层迁入容器支撑层
  `detail/container/functional.hpp`（唯一实体）；本半区同步把 `map`/`multimap`/`set`/`multiset` 默认 `Compare`
  改为 `cxx14::less<_Key>`、`priority_queue` 改为 `cxx14::less<value_type>`（删除旧 B 口径，见 #44）；随后
  `priority_queue::swap` 出现无限定 `swap(comp, ...)` 的 ADL 二义，按 GCC 6.4 两阶段语义用
  `__pq_swap_compare` 分派（#45）。
- **B 类登记（1.1.9 新增）**：适配器右值底层容器构造复制降级（#42，两条 unit 用例锁定）；不新增 tag 载体入口。
- **A 新增**：#43 适配器分配器扩展构造约束（P0 修复）；#44 默认比较器同型与跨 TU 链接/ODR（2-TU 测试）；#45 适配器 swap/ADL。
- **负向**：新增 4 条 `NEG-STD: c++14`（§3 #13），container 负向 46→50；g++ 15.2 / clang++ 22.1 均 50/50 PASS。
- **未改**：`detail/container/functional.hpp`/`functional/function_objects.hpp`/`detail/container/functional_hash.hpp` 归属
  functional 写域，由 lead/w118b-7 修改；`detail/container/allocator.hpp`（memory 写域）、`detail/platform/**`、序列半区公开头未改。

> 不破坏声明：未改 §1.1/§1.2/§1.4 既有行；#27/#28/#29 仅更新分配器约束/默认比较器/swap 证据与边界文字并保持 A 类；
> §1.5 仅新增 #42；§1.3 新增 #43-#45；§3 新增 #13；§0 计数按 45 行（A33/B4/C4/D4）同步；另行更新已改头文件行数与测试数。

## 14. 1.1.10 类型/成员/模板属性审查补记（task-237）

> 依据：`接口属性审查范围.md` §7（1.1.10 专章）；GCC 6.4 基线 `bits/stl_map.h`、`bits/stl_multimap.h`、
> `bits/stl_tree.h`、`bits/hashtable.h`、`bits/hashtable_policy.h`、`bits/stl_queue.h`、`bits/stl_stack.h`、
> `bits/stl_function.h`；宿主 libstdc++ 15 对照；报告 `docs/验证/1.1.10/container.md`。

- **P0 = 3（关联半区）+ 1 条跨半区/跨模块协作**：
  - P0-1 `map`/`multimap::value_compare` 缺 GCC 6.4 三别名 `first_argument_type`/`second_argument_type`/`result_type`
    （`std` 经 `binary_function` 继承可得；1.1.9 报告残留）；`map.hpp`/`multimap.hpp` 各补 3 个 `typedef`，不引入
    C++17 移除的 `binary_function`；负向 2 条（§3 #14-#15）。
  - P0-2 `vector<int>::iterator` 非字面类型（序列半区 #137；`vector.hpp` 4 处 `CXX14_DETAIL_CONSTEXPR`，详见 `container-sequences.md` §14）。
  - P0-3 9 个透明 `<void>` 特化迁入 `detail/container/functional.hpp`，容器聚合头可达 `less<>` 等（#47）；跨模块
    functional 写域由 w118b-7 删除 `function_objects.hpp` 旧定义并同步 functional 契约。
  - P0-4（1.1.9 F2 收口）`__adaptor_ctor_pass` 默认构造私有 + 公开拷贝构造 + `friend` 三个适配器，`{}` 9 种越权形态全部被拒
    （负向 #16 三条；#43 注记已更新）。
- **A 新增（§1.6）**：#46 `value_compare` 三别名；#47 透明 `<void>` 特化单头可达/异构查找；#48 关联/无序/适配器类型属性表
  与 GCC 6.4 对拍。
- **B 登记**：#49 宿主 libstdc++ 15 `standard_layout` 等实现定义属性与 GCC 6.4 漂移（锁 GCC 6.4，不随宿主漂移）；#50 无序容器
  `local_iterator`/`const_local_iterator` 的 `is_trivially_copyable`（本库 cache=true → `tc=1`，GCC 6.4 对 `hash<int>` 走
  `__cache_default=false` → `tc=0`；非标准强制属性，登记不修）。
- **负向**：关联半区 13→16 条（#14-#15 `value_compare` 构造面、#16 适配器 `{}` 三条），container 负向 50→55；g++ 15.2 /
  clang++ 22.1 均 55/55 PASS。
- **改动文件**：`include/cxx14/container/map.hpp`、`multimap.hpp`（+3 typedef 各）；`include/cxx14/container/vector.hpp`（序列半区，1.1.10 修正 `__normal_iterator` 构造 constexpr）；
  `include/cxx14/detail/container/functional.hpp`（+9 透明特化，386→530 行）；`include/cxx14/detail/container/adaptor_ctor_pass.hpp`
  （默认构造私有+友元）；`tests/cxx14/container/container_cxx14_type_attrs_test.cpp`（新增，10 TEST）；
  `tests/unit/container/assoc_transparent_single_header_test.cpp`（新增，C++98，3 TEST）；`tests/negative/container/` 新增 5 条 C++14 负向。
- **跨模块同步**：`include/cxx14/functional/function_objects.hpp`（w118b-7 删除旧 9 特化，206→68 行）；
  `docs/test-contract/functional.md`（w118b-7 同步 1.1.10 行/计数/§14）；`docs/验证/1.1.10/functional.md`（w118b-7 记录）；
  `docs/test-contract/README.md` 等由 lead/伞头收口。
- **未改**：`set`/`multiset`/`unordered_*` 公开头、`forward_list`/`deque`/`list`/`array`/`container.hpp`、`detail/container/functional_hash.hpp`
  （functional 写域）、`detail/container/allocator.hpp`（memory 写域）、`detail/platform/**` 未改；`functional/function_objects.hpp`
  由 w118b-7 修改。

> 不破坏声明：未改 §1.1–§1.5 既有行号语义（#43 仅更新 F2 注记与负向引用、#27/#28/#29 未动）；仅新增 §1.6 #46-#50、§3 #14-#16、
> §14 与 §0 计数；1.1.7–1.1.9 既有 A/B/C/D 行零删除。

## 15. 1.1.11 负向测试修订（task-259）

> 依据：`docs/1.1.11计划书.md` §3（N1/N2/N3 判定规则）、`接口属性审查范围.md` §7.6；报告 `docs/验证/1.1.11/container.md`。
> 范围：`tests/negative/container/` 全 55 条逐条重分类；库源码 `include/**` 零改动。

- **重分类结果**：N1 = 41、N2 = 12、N3 = 2（删除）→ 55→53；N3 清零。分类总表（55 行）见报告 §2；本半区 16 条（21 个用例文件）全部保留。
- **N3 删除（2 条，均属 1.0.x 遗留、不在本半区 §3 表）**：`neg_container_adaptor_detail_not_exported.cpp`（锁旧内部命名空间名）、`neg_container_protected_impl_access.cpp`（锁内部成员名 `_M_impl`）；理由/去向见报告 §3。
- **本半区 N1**：§3 #1–#9、#11–#16（16 行中除 #10 外全部）——分配器扩展构造约束/`{}` 越权（1.1.9/1.1.10 P0 修复面）、`priority_queue` 无比较、`set` 无 `operator[]`、C++17/20 新设施（`insert_or_assign`/`try_emplace`/`merge`/`extract`/`contains`）、`value_compare` 保护构造/无默认构造、final 分配器 EBO 基线继承（GCC 6.4 同拒绝）、无序异构查找（C++20）。
- **本半区 N2**：#10 `map` emplace 9 元（`neg_assoc_map_emplace_9_args.cpp`，B 登记：序列半区 #121 0~8 定长 + 本半区 §6 `container-emplace`（323）；替代：拆成 ≤8 元 + 修改/`insert(value_type)`）；#12 `unordered_*` + `alignof > 256`（`neg_assoc_unordered_set_over_256_align.cpp`，B #40；替代：≤256 对齐、有序容器节点内嵌或 `vector<T*>` 手管存储）。
- **关联半区 1.1.9/1.1.10 负向全部保留**（#13 4 条、#14-#15 2 条、#16 3 条）；`array` 右值 `get`/右值构造、move-only 裸临时量、`initializer_list`、emplace 9 元等 N2 的 B 登记在 `container-sequences.md` §1.10 #140-#142 与本节 §1.4 #31/#36。
- **契约同步**：§0 测试目录/完成状态（负向 55→53；行数仍 50 = A 36 / B 6 / C 4 / D 4）；§1.4 N 类注记；§3 标题/运行说明（53 条）；本 §15。
- **验证**：`run_negative_tests.py --module container` 53/53（g++/clang++）；`check_contract_refs.py --module container` 6 项 PASS；`test_purity.py --gate` 16/16；`git diff --check` 干净；相关 ctest 全绿。真实输出见 `docs/验证/1.1.11/container.md` §7。

> 不破坏声明：未改库源码；§1.1–§1.6 既有 A/B/C/D 行零改动；§3 仅改标题/运行说明，16 条负向行全部保留；仅 §0 计数、§1.4 N 注记与本节 §15 为本轮新增。
