# container 模块 API 对照表（1.0.6）

> 模块：`container` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `container` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**977 行 = A 264 / B 631 / C 57 / D 25**，其中 C++98 可直接使用（inherited）**73** 行、C++14 delta **904** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **977 差异行**；`docs/test-contract/container-sequences.md` + `docs/test-contract/container-associative.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面 17 个容器头（16 个子头 + 聚合头 `container.hpp`），覆盖序列容器、有序/无序关联容器与 3 个适配器。

target 面（1715 行）明显大于 reference（1303 行）：C++11 变参模板被展开为 **0~8 元定长重载**、C++11 右值入口以
`cxx14::tag<T>` 载体重载、类型别名与构造族按 C++98 语法显式声明。`target.csv` 的 `modules` 列对 `hash<vector<bool>>` 这 1 行 class_template
（`container/vector.hpp:2957`）同时标注 `bitset; typeindex`（标准特化声明归属），本表按 `module=container` 统计。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/container/container.hpp` | 69 | 聚合头（69 行），include 全部子头 |
| `include/cxx14/container/array.hpp` | 397 | `<array>`：定长聚合容器 |
| `include/cxx14/container/vector.hpp` | 4611 | `<vector>` + `vector<bool>` |
| `include/cxx14/container/deque.hpp` | 3894 | `<deque>` |
| `include/cxx14/container/list.hpp` | 2380 | `<list>` |
| `include/cxx14/container/forward_list.hpp` | 2555 | `<forward_list>` |
| `include/cxx14/container/map.hpp` | 1252 | `<map>` |
| `include/cxx14/container/multimap.hpp` | 909 | `<multimap>` |
| `include/cxx14/container/set.hpp` | 1042 | `<set>` |
| `include/cxx14/container/multiset.hpp` | 1088 | `<multiset>` |
| `include/cxx14/container/unordered_map.hpp` | 995 | `<unordered_map>` |
| `include/cxx14/container/unordered_multimap.hpp` | 934 | `<unordered_multimap>` |
| `include/cxx14/container/unordered_set.hpp` | 1006 | `<unordered_set>` |
| `include/cxx14/container/unordered_multiset.hpp` | 1043 | `<unordered_multiset>` |
| `include/cxx14/container/queue.hpp` | 435 | 适配器 `<queue>` |
| `include/cxx14/container/priority_queue.hpp` | 416 | 适配器 `<queue>`（priority_queue） |
| `include/cxx14/container/stack.hpp` | 430 | 适配器 `<stack>` |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [container.requirements] 23.2、[array] 23.3.2、[deque] 23.3.3、[forwardlist] 23.3.4、[list] 23.3.5、[vector] 23.3.6、[vector.bool] 23.3.7、[associative] 23.4、[unord] 23.5、[container.adaptors] 23.6 | — |
| reference 面（GCC 6.4 C++14） | 1303 行 | `api-surface/reference.csv` 中 `module=container` 的公开条目 |
| target 面（本库） | 1715 行 | `api-surface/target.csv` 中 `module=container` 的公开条目 |
| 差异行（A/B/C/D 全集） | 977 行 | `diff/differences.csv`；本模块 977 = A+B+C+D（见 §2） |
| 模块归属 | `container`（`hash`/`tuple_element` 等特化公开声明同时被 bitset/typeindex 引用） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 91 |
| target_only | 503 |
| signature_mismatch | 374 |
| kind_mismatch | 9 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 264 | 264 | 1.0.5 未变（无升级行） |
| B | 631 | 631 | 1.0.5 未变（无升级行） |
| C | 57 | 57 | 1.0.5 未变（无升级行） |
| D | 25 | 25 | 1.0.5 未变（无升级行） |
| **合计** | 977 | 977 | A+B+C+D = 本模块 977 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 65 | 199 | 264 |
| B | 0 | 631 | 631 |
| C | 0 | 57 | 57 |
| D | 8 | 17 | 25 |
| **合计** | 73 | 904 | 977 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 595 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 36 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 0 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/container-sequences.md` + `docs/test-contract/container-associative.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `container-emplace` | 499 | target_only×468/signature_mismatch×31 | B×499 | [vector.modifiers] / [deque.modifiers] / [list.modifiers] /… | B499 已提供·可复现边界 | emplace/emplace_back/emplace_front/emplace_after/emplace(pos,...) 的 C++11 变参 `Args&&...` → **0~8 元定长展开**（C++98 无变参/转发引用），9 元起硬错；临时量实参退回 `const&` 档（B8）；非 const 左值按非 const 引用转发。1.0.5 新增 `neg_sequence_deque_emplace_9_args.cpp` / `neg_assoc_map_emplace_9_args.cpp`。契约 seq #40/#43/#63/#78/#102/#121、assoc #6/#17/#27-29；证据 `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, EmplaceArityMatrix)`、`unit/container/assoc_emplace_return_type_test.cpp`。 | `bits/stl_deque.h:1596` → `container/deque.hpp:2400` | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1；§9 |
| `global-noexcept-artifact` | 158 | signature_mismatch×158 | A×158 | C++14 接口的 noexcept/constexpr 标注（C++98 不可表达） | A158 已提供·语义等价 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本库公开面（C 类，见各模块文档）… | `array:199` → `container/array.hpp:263` | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-tag-rvalue` | 90 | signature_mismatch×52/reference_only×32/target_only×6 | B×90 | [container.requirements] 23.2.1 | B90 已提供·可复现边界 | C++11 右值入口（tag 移动构造/赋值、`push_*(T&&)`、`insert(T&&)`、`merge/splice`、`operator[]`（`key&&` 键右值入口），含 `+alloc` 变体）以 `cxx14::tag<T>` 载体提供：调用点须写 `cxx14::move(x)`；`+alloc` 按**运行期 allocator 相等性**分派（相等 O(1) 接管并清空源，不等目标 allocator 重建元素后清空源）。契约 seq #20/#23/#54/#55/#70/#71/#93/#94、assoc #2/#3/#13/#14；证据 `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, {Vector,Deque,List,ForwardList}TagMovesDispatchOnRuntimeAllocator)`。 | `bits/stl_list.h:681`（reference-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1；§9 |
| `container-initlist` | 56 | signature_mismatch×37/reference_only×17/kind_mismatch×2 | C×56 | [container.requirements] / C++11 initializer_list | C56 不提供（C++98 不可模拟） | initializer_list 构造/赋值/插入重载需花括号实参语法，C++98 不可书写/模拟 → 不提供（contract container-sequences #115 / container-associative #31） | `bits/unordered_set.h:856` → `container/unordered_multiset.hpp:254` | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-transparent` | 36 | signature_mismatch×36 | B×36 | [associative] 23.4.4.5 / [unord] | B36 已提供·可复现边界 | fix（1.0.5 补证据）：C++14 透明比较器异构查找（成员模板 + `is_transparent` SFINAE）仅有序容器提供，无序异构查找（C++20）不提供；原用例用可隐式转 `int` 的 `long` 无法证明异构路径，1.0.5 补**不可隐式转换**的 `TaggedKey` 用例后边界可复现；诊断面依赖编译器成员模板能力，保留 B。契约 assoc #7；证据 `unit/container/assoc_transparent_lookup_test.cpp:TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)`。 | `bits/stl_map.h:1131` → `container/map.hpp:1101` | `docs/test-contract/container-associative.md` §1；§9 |
| `container-representation` | 27 | target_only×21/signature_mismatch×6 | A×27 | [container.requirements] 23.2/[sequence.reqmts]/[associative] 23.2 | A27 已提供·语义等价 | 仅形参名/constexpr/=default 等表示差异；签名规范化后语义同一 | `bits/stl_bvector.h:1271` → `container/vector.hpp:4569` | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-alloc-ctor` | 19 | reference_only×19 | A×19 | [container.requirements] 23.2.1 / [unord.cons] / [queue.cons] | A19 已提供·语义等价 | C++11 分配器感知构造（allocator-extended ctor：unordered_*(size_type,alloc)、priority_queue(comp,seq,alloc)、queue(const Alloc&) 等）属真实缺面… | `bits/unordered_map.h:225`（reference-only） | `docs/test-contract/container-associative.md` §1 |
| `container-pairing-artifact` | 16 | signature_mismatch×15/reference_only×1 | A×16 | [array.tuple] 23.3.2.9/[container.requirements]… | A16 已提供·语义等价 | array 的 `get(array&)`/`get(const array&)` 由 target 等价提供；reference_only/签名差异属重载配对错位，左值形态语义等价 | `array:298`（reference-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-inputiter-constraint` | 15 | signature_mismatch×15 | A×15 | [sequence.reqmts] 23.2.3 | A15 已提供·语义等价 | C++14 输入迭代器约束（_RequireInputIter / enable_if 模板默认实参）在 C++98 以模板形参 SFINAE 近似表达；合法实参语义一致（契约各构造/assign/insert A 行） | `bits/stl_deque.h:1119` → `container/deque.hpp:1372` | `docs/test-contract/container-sequences.md` §1 |
| `container-internal-d` | 14 | reference_only×14 | D×14 | [alg.move] 25.4.6/[associative] 23.4.7 / [unord] 23.5.7 | D14 不提供（废弃/C++17+/政策） | deque 迭代器专用 move/move_backward 重载是 GCC 6.4 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用 cxx14::move/move_backward 已可用） | `bits/stl_deque.h:416`（reference-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-template-params` | 13 | signature_mismatch×13 | A×13 | [container.requirements] 23.2.1 | A13 已提供·语义等价 | 容器类模板默认模板实参拼写差异：std::allocator/std::less/std::hash/std::equal_to 换成本库等价实体（detail::container::allocator / less / cxx14::hash / equal_to）… | `bits/stl_deque.h:829` → `container/deque.hpp:1279` | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-ctor-representation` | 10 | signature_mismatch×10 | A×10 | [container.requirements] 23.2.1 | A10 已提供·语义等价 | 构造族重载配对错位/形参命名或 =default 表示差异（如 copy+alloc 形参名 __m/__x、unordered 默认构造 =default）；对应构造形态 target 均已提供，语义等价 | `bits/stl_map.h:223` → `container/map.hpp:207` | `docs/test-contract/container-associative.md` §1 |
| `container-extension-d` | 8 | target_only×5/reference_only×3 | D×8 | [vector.bool] 23.3.7/组织契约（cxx14.md §10 内部契约面）/[priority.queue]… | D8 不提供（废弃/C++17+/政策） | `_Bit_reference` 自由 `swap` 三形态是 libstdc++ 对 `std::vector<bool>` 位代理的扩展（C++14 标准未要求 `swap` 代理重载）… | `bits/stl_bvector.h:112`（reference-only） | `docs/test-contract/container-sequences.md` §1 |
| `container-kindmix-tag` | 6 | kind_mismatch×6 | B×6 | [container.requirements] / [unord] 23.5.4.4 | B6 已提供·可复现边界 | kind 差异由 tag 载体表达 C++11 右值形态（适配器 tag 移动构造、`insert(value_type&&)` ↔ `insert(const tag<value_type>&)`）；C++98 无右值引用，语义等价、语法不同。契约 assoc #2/#6/#13。 | `bits/stl_queue.h:515` → `container/priority_queue.hpp:113` | `docs/test-contract/container-associative.md` §1；§9 |
| `container-uses-allocator` | 3 | reference_only×3 | A×3 | [allocator.uses.trait] 20.6.7.1 / [queue]/[stack] | A3 已提供·语义等价 | queue/stack/priority_queue 的 uses_allocator 偏特化是 C++11 allocator-aware 构造的配套设施，C++98 可等价实现（转发底层容器 uses_allocator）… | `bits/stl_queue.h:351`（reference-only） | `docs/test-contract/container-associative.md` §1 |
| `container-leak` | 2 | target_only×2 | D×2 | 组织契约（detail 内部）/组织契约（公开面净化） | D2 不提供（废弃/C++17+/政策） | 内部实现命名空间 container_adaptor_detail（queue/stack 适配器比较器 __queue_equal/__queue_less 等）泄漏到公开面；政策：内部实现应移入 detail::container，不属 std 兼容公开面 | `container/queue.hpp:62`（target-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-array-rvalue-c` | 1 | signature_mismatch×1 | C×1 | [array.tuple] 23.3.2.9 | C1 不提供（C++98 不可模拟） | array 的 C++14 右值 get 重载（get(array&&)/get(const array&&)）依赖右值引用，C++98 不可诚实模拟且 target 未提供 tag 形态 → 不提供（另一行左值形态为等价/配对 artifact） | `array:290` → `container/array.hpp:376` | `docs/test-contract/container-sequences.md` §1 |
| `container-ftm` | 1 | reference_only×1 | D×1 | SD-6 feature-test macro | D1 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_generic_associative_lookup），非 C++14 标准接口；本库不提供特性检测宏族 | `bits/stl_tree.h:77`（reference-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |
| `container-kindmix-alloc` | 1 | kind_mismatch×1 | A×1 | [queue.cons]/[stack.cons]/[priority.queue] | A1 已提供·语义等价 | kind 差异为适配器 allocator 扩展构造（C++11）与 target tag 构造的重载配对错位；allocator 扩展构造属真实缺面（见 A 组），tag 构造为 B 载体 | `bits/stl_queue.h:451` → `container/priority_queue.hpp:131` | `docs/test-contract/container-associative.md` §1 |
| `container-standard-member` | 1 | target_only×1 | A×1 | [unord.hash] 20.5.14 / [vector.bool] 23.3.7 | A1 已提供·语义等价 | vector<bool> 的 hash 特化友元前置声明；标准 [unord.hash]/hash<vector<bool>> 语义由 target 等价提供（reference 抽取表示差异） | `container/vector.hpp:2957`（target-only） | `docs/test-contract/container-associative.md` §1 |
| `container-swap-pairing` | 1 | reference_only×1 | A×1 | [container.requirements] swap | A1 已提供·语义等价 | 容器/适配器自由 swap 以模板形态提供（配对错位或 target 侧为 inline 模板）；语义等价（契约各容器 swap A 行） | `bits/stl_queue.h:618`（reference-only） | `docs/test-contract/container-sequences.md` §1 + `docs/test-contract/container-associative.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 977 行中 inherited **73** 行、delta **904** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `container-ctor-representation` | 3 | 7 | `std::priority_queue::priority_queue<_Tp, _Sequence, _Compare>`、`std::vector::vector<_Tp, _Alloc>`、`std::vector::vector<bool, type-parameter-0-0>` |
| `container-internal-d` | 8 | 6 | `std::operator!=`、`std::operator<`、`std::operator<=`、`std::operator==` 等 |
| `container-representation` | 1 | 26 | `std::swap` |
| `container-template-params` | 8 | 5 | `std::deque`、`std::list`、`std::map`、`std::multimap` 等 |
| `global-noexcept-artifact` | 53 | 105 | `std::deque::back`、`std::deque::begin`、`std::deque::empty`、`std::deque::end` 等 |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现（delta） | 23 | allocator-extended 构造 19 行（unordered_*/适配器 `(size_type, alloc)`、`(comp, seq, alloc)` 等）+ `uses_allocator<queue/stack/priority_queue>` 3 行 + 适配器 allocator 构造配对 1 行 | 契约 `container-associative.md` 构造族/`uses_allocator` 行；`unit/container/assoc_allocator_extended_ctor_test.cpp:TEST(AssocAllocatorExtendedCtor, OrderedRangeWithAllocator)`、`unit/container/adapters_allocator_ctor_test.cpp` |
| 1.0.5 B→A | 0 | 本模块无 B→A 升级；36 行 `container-transparent` 为 fix（仍 B） | `b-actions/core.csv`（keep-B 595 / fix 36） |

> 全库 1.0.4 A 实现 102 = error 65 行 C++98 inherited/forwarding + container 23 + concurrency 12 + functional `bit_not` 2；
> 本模块贡献其中的 23 行**均为 C++14 delta**（allocator-aware 构造在 C++98 可诚实实现但属 C++11/14 新增设施）。

## 5. 与 GCC 6.4 公开面差异摘要

reference **1303** 行 / target **1715** 行 / diff **977** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 91 | 24 | 32 | 17 | 18 |
| target_only | 503 | 22 | 474 | 0 | 7 |
| signature_mismatch | 374 | 217 | 119 | 38 | 0 |
| kind_mismatch | 9 | 1 | 6 | 2 | 0 |

**差异要点（与 GCC 6.4 容器/适配器公开面对比）**

- **target 面更大**（1715 vs 1303）：C++11 变参被展开为 **0~8 元定长重载**、C++11 右值入口以 `tag<T>` 载体重载、
  类型别名/构造族按 C++98 语法显式声明，导致 target 条目更多；这部分主要是 B 载体与 A 表示差异。
- **不提供面（reference_only 中的 C/D）**：`initializer_list` 构造/赋值/insert 56 行（C）；`vector<bool>` 代理自由 `swap`
  等 libstdc++ 扩展 8 行、deque 迭代器内部 move 重载 14 行、`__cpp_lib_*` 1 行、内部命名空间泄漏 2 行（D）。
- **target_only 503 行**：`container-emplace` 468（0~8 元定长展开产生的重载）、表示/装配 artifact 21、tag 载体 6、
  内部泄漏 2、`hash<vector<bool>>` 友元 1。
- **signature_mismatch 374 行**：`noexcept/constexpr` 未表达 158、emplace 定长 31、tag 载体 52、透明查找 36、
  模板默认实参/形参表示 13+10+27 等。
- **1.0.4 A 实现在本模块**：allocator-extended 构造 19 + `uses_allocator` 3 + 配对 1 = 23 行（delta），补齐后容器
  allocator-aware 语义与 C++14 一致。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 631 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 57 / D 25 行是**显式不提供**，均有负向用例锁定“真的没有”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `container-sequences.md` | 125 行 = A 104 / B 14 / C 7 / D 0 | 有（§9：序列半区 211 行 B） | `tests/unit/container/`：30 TU / 357 TEST | `tests/negative/container/`：22 条 |
| `container-associative.md` | 39 行 = A 30 / B 1 / C 4 / D 4 | 有（§9：关联半区 420 行 B） | 同上 | 同上 |

**契约口径说明**：两份契约共 164 个**接口族**（A 134 / B 15 / C 11 / D 4），分类 CSV 977 行是**差异行**；
容器 emplace/tag 载体按 0~8 元分别展开，差异行数远大于接口族数，二者不可直接比较。

**1.0.5 证据增量**：新增 `tests/unit/container/assoc_transparent_lookup_test.cpp` 的
`TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)`（不可隐式转换的 `TaggedKey`，证明透明异构查找真实启用）；
新增负向 `neg_sequence_deque_emplace_9_args.cpp`、`neg_assoc_map_emplace_9_args.cpp`（锁定 0~8 元定长上限）。
1.0.4 A 实现（allocator-extended 构造 23 行）的契约锚点见 `container-associative.md` 构造族与 `uses_allocator` 行。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module container --gate`。

## 7. 复现与维护

```bash
# 1) 公开面抽取（GCC 6.4 C++14 参考面 / 本库 target 面）
python3 tools/api_surface.py --repo . --surface reference --formats csv
python3 tools/api_surface.py --repo . --surface target --formats csv
# 2) 差量
python3 tools/api_surface_diff.py --repo .
# 3) C++98 可直接使用面标注（inherited / delta）
python3 tools/api_surface.py --repo . --classify-cxx98
```

> 口径自检：本模块 977 = A 264 + B 631 + C 57 + D 25；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [序列半区契约](../../test-contract/container-sequences.md)
- [关联/无序/适配器半区契约](../../test-contract/container-associative.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/container/`](../../../tests/unit/container/)、[`tests/negative/container/`](../../../tests/negative/container/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
