# container 模块测试契约（关联/无序容器 + adapters 半区）

> 半区：`map`/`multimap`/`set`/`multiset`、`unordered_map`/`unordered_multimap`/
> `unordered_set`/`unordered_multiset`、`queue`/`priority_queue`/`stack`。
> 序列容器半区（`vector`/`deque`/`list`/`forward_list`/`array`）见另一任务
> `container-sequences.md`；两半合并为 `container.md` 由 lead/后续任务完成。
> 口径见 [`../test-spec.md`](../test-spec.md)、[`_TEMPLATE.md`](_TEMPLATE.md)。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `container`（聚合头 `#include <cxx14/container/container.hpp>`；move-only 键等需伞头 `<cxx14/cxx14.hpp>`） |
| 公开头文件（本半区） | 11 个：`map.hpp`(202 行)、`multimap.hpp`(175)、`set.hpp`(140)、`multiset.hpp`(129)、`unordered_map.hpp`(176)、`unordered_multimap.hpp`(164)、`unordered_set.hpp`(148)、`unordered_multiset.hpp`(145)、`queue.hpp`(82)、`priority_queue.hpp`(84)、`stack.hpp`(78)；**排除** `detail/` 与序列半区头 |
| 标准依据 | [associative] 23.4（[associative.map] / [associative.set] / 表 102 复杂度/异常保证）；[unord] 23.5（表 103）；[container.adaptors] 23.6（[queue] / [priority.queue] / [stack]）；[container.requirements] 通用要求 |
| 测试目录 | `tests/unit/container/`（**24 TU，131 gtest 用例** + 3 组 oracle；r4 新增 `container_alloc_ctor_stateful_test.cpp` 8 用例，见 §6 A-R4-CONTAINER-001..004）、`tests/negative/container/`（8 条负向） |
| 负责任务 | task-49 / 分支 `feat/test-container-assoc`（基线 `feat/test-rewrite` `4b3c492`） |
| 完成状态 | **已完成（2026-12-03）**：本半区覆盖率 line 100% / branch 100%（§4 两套数字）；purity/scope 门禁 PASS；负向 8/8 PASS（g++ 15.2）；mutation 3 条 KILLED；新缺陷 1 条已修复（BUG-TESTREWRITE-CONTAINER-001 → task-108，红测转绿、12 行缺陷例外已删，见 §6） |
| A/B/C/D | A 类 62 行；B 类 31 行（边界均写并测）；C 类 6 行、D 类 4 行（负向证明不提供） |

## 1. 接口契约表

> 一行一个接口族；族内成员在同一行列出（全部经正向/oracle/负向覆盖）。
> **A**=语义等价；**B**=有边界近似（边界已写）；**C/D**=不提供（负向测试证明）。
> 所有成员均满足 [container.requirements] 的异常保证（`insert` 强保证、`erase` 不抛）与
> 复杂度（有序 O(log n)、无序均摊 O(1)），复杂度/异常有计数器与抛异常用例锁定（§1.4/§5）。

### 1.1 有序关联容器（`map`/`multimap`/`set`/`multiset`，[associative] 23.4）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 1 | `map`/`multimap`/`set`/`multiset` 类型别名（`key_type`/`mapped_type`/`value_type`/`key_compare`/`value_compare`/`allocator_type`/`iterator`/`const_iterator`/`reverse_iterator`/`size_type`/`difference_type`/`reference`/`const_reference`） | A | [associative] 23.4.4.1/23.4.6.1 | 类型与标准一致；`value_type = pair<const Key,T>` | — | `assoc_map_test`/`assoc_set_test`/`assoc_multimap_test`/`assoc_multiset_test`：type_aliases |
| 2 | 构造族：默认、比较器、比较器+分配器、单参分配器（CONTAINER-002）、范围、范围+比较器、范围+比较器+分配器、拷贝、拷贝+分配器、tag 移动、tag 移动+分配器 | A（B：tag 载体） | [associative] 23.4.4.2 | 逐项构造/复制/移动；分配器扩展版本语义 | B：C++11 右值引用构造用 `cxx14::tag<X>` 载体；**无 alloc 的 tag 移动构造**传播源 allocator（O(1) 接管）；**`(const tag<X>&, const allocator_type&)` 与 `(const X&, const allocator_type&)` 的 allocator 语义**：`copy+alloc` 用传入 allocator 逐元素复制；`tag move+alloc` 按**运行期 allocator 相等性**分派——相等 → O(1) 接管（源变空），不等 → 目标 allocator 逐元素重建节点后清空源（禁止跨 allocator deallocate 的 UB）。有状态 allocator 安全；`map`/`multimap` 的这两个形态原缺失、round 4 补齐（A-R4-CONTAINER-002/003/004 已修） | `assoc_map_test.cpp:constructors` + `assoc_contract_test.cpp:AllocatorOnlyConstructor` + `assoc_contract_test.cpp:AllocatorExtendedTagMove` + `container_alloc_ctor_stateful_test.cpp:Map/MultiMap/UnorderedMap/UnorderedMultiMap/UnorderedSet/UnorderedMultiSet` |
| 3 | 赋值：`operator=(const X&)`、`operator=(tag<X>)`（含自赋值/自 tag 赋值） | A | [associative] 23.4.4.2 | copy assign 不传播 allocator；**tag move assign 按 POCMA 分派**（true/相等 → O(1) 接管；false 且不相等 → 目标 allocator 重建节点、源节点由源 allocator 释放）；自赋值安全 | tag 自赋值分支已测；A-CONTAINER-W2-004 修复 | `assoc_map_test.cpp:assignment` + `assoc_contract_test.cpp:SelfTagAssignment` |
| 4 | 迭代器：`begin/end/cbegin/cend/rbegin/rend/crbegin/crend`（含 const 形态） | A | [associative] 23.4.4.3 | 按 key 升序；反向对称；iterator→const_iterator 可转换 | — | `assoc_map_test.cpp:iterators` + `assoc_contract_test.cpp:OracleCasesMatchStd`（含 `map_first_key/map_last_key/map_reverse_sum` 场景） |
| 5 | 容量：`empty/size/max_size` | A | [associative] 23.4.4.3 | — | — | 各 TU + oracle |
| 6 | 修改器：`clear`、`insert(value)`、`insert(tag<value>)`、`insert(hint,value)`、`insert(hint,tag)`、`insert(pair<U1,U2>)` 互操作入口、`insert(first,last)`、`emplace`(0~8 元)、`emplace_hint`、`erase(pos)`/`erase(const_iterator)`/`erase(first,last)`/`erase(key)`、`swap` | A（B：tag/hint/互操作） | [associative] 23.4.4.4 | 唯一/等键语义；返回 `pair<iterator,bool>`/iterator/无；`erase(cbegin())` 可用（CONTAINER-003） | B：右值载体用 tag；`insert(hint, std::make_pair(move(k),v))` 无转发入口（见 §6 边界）；hint 正确时摊还 O(1) | `assoc_contract_test.cpp:EraseCbegin` + `assoc_contract_test.cpp:HintInsert` + `assoc_moveonly_test.cpp:MapKeyEmplace` |
| 7 | 查找：`count/find/lower_bound/upper_bound/equal_range`（const/非 const） | A（B：透明重载） | [associative] 23.4.4.5 | 对数复杂度；等价键区间连续 | B：透明比较器（`is_transparent`）成员模板按 C++14 语义启用 | `assoc_map_test.cpp:lookup` + `assoc_transparent_test` + `assoc_contract_test.cpp:TransparentComparatorLookup` |
| 8 | 观察器：`key_comp/value_comp` | A | [associative] 23.4.4.5 | 返回比较器副本；`value_comp` 按 key 比较 | 有状态比较器已验证 | `assoc_contract_test.cpp:Observers` |
| 9 | `map` 专属：`at`（const/非 const，越界抛 `std::out_of_range`）、`operator[](const key_type&)`、`operator[](tag<key_type>)`（C++14 `operator[](key_type&&)` 载体）、`operator[](tag)` 对 move-only 键 | A（B：tag 载体） | [associative] 23.4.4.3/表 102 | `at` 越界抛出；`operator[]` 插入默认值；tag 形态不拷贝 key | B：`operator[]` 对 **move-only mapped_type** 不可用（C++14 piecewise 语义，见 §6）；已存在键的 tag 形态不消耗实参 | `assoc_map_test:at` + `assoc_contract_test:MapAt` + `assoc_moveonly_test:MapKey*` |
| 10 | 分配器感知：`get_allocator`；分配/释放配平（构造/插入/拷贝/赋值/swap/clear） | A | [associative] 23.4.4.1 + [allocator.requirements] | `get_allocator()` 返回构造用分配器；无泄漏 | 分配器相等/不相等路径均测（不相等路径见 §6 红） | `assoc_contract_test.cpp:AllocatorBalance` |
| 11 | 非成员比较：`==/!=/</<=/>/>=`（同类型） | A | [associative] 23.4.7 | 按字典序；大小不同/同大小不同值 | 六个运算两向均测 | `assoc_contract_test:*Comparisons` + oracle `map_cmp_*` |

### 1.2 无序关联容器（`unordered_map` 等 4 类，[unord] 23.5）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 12 | 类型别名（`key_type`/`mapped_type`/`value_type`/`hasher`/`key_equal`/`allocator_type`/`iterator`/`const_iterator`/`local_iterator`/`const_local_iterator`/`size_type` 等） | A | [unord] 23.5.4.1 | 与标准一致 | — | `unordered_contract_test.cpp:TypeAliases` |
| 13 | 构造族：默认、桶数、桶数+hash+eq、桶数+hash+eq+alloc、单参分配器（CONTAINER-002）、范围族、拷贝、拷贝+分配器、tag 移动、tag 移动+分配器 | A（B：tag 载体） | [unord] 23.5.4.2 | 桶接口初始状态可观察；分配器扩展语义 | tag 载体边界同 §6；`copy+alloc` 用传入 allocator 复制、`tag move+alloc` 按运行期 allocator 相等性分派（相等 O(1) 接管/不等目标 allocator 重建后清源）——`unordered_map`/`unordered_multimap` 的这两个形态 round 4 前分别忽略 `__a`/跨 allocator 窃取，A-R4-CONTAINER-002/003 已修 | `unordered_contract_test.cpp:AllocatorOnlyConstructor` + `unordered_contract_test.cpp:Constructors` + `container_alloc_ctor_stateful_test.cpp:UnorderedMap/UnorderedMultiMap` |
| 14 | 赋值：拷贝、tag 移动（含自赋值） | A | [unord] 23.5.4.2 | tag 移动赋值按 allocator 相等性分派（相等 → O(1) 窃取；不等 → 逐元素 move 到自身 allocator、源清空；A-011） | 自 tag 赋值分支已测；POCMA/is_always_equal 为本库“不传播近似”，判据=运行期 allocator 比较 | `unordered_contract_test.cpp:SelfTagAssignment` + `unordered_contract_test.cpp:Constructors` + `container_allocator_move_stateful_test.cpp`（12 容器矩阵） |
| 15 | 迭代器：`begin/end/cbegin/cend`（无反向迭代器，标准如此） | A | [unord] 23.5.4.3 | 遍历集合一次；迭代器失效边界见 #22 | — | `unordered_contract_test.cpp:BucketInterface` + `unordered_contract_test.cpp:IteratorValidity` |
| 16 | 容量：`empty/size/max_size` | A | [unord] 23.5.4.3 | — | — | 各 TU + oracle |
| 17 | 修改器：`clear`、`insert`（value/tag/hint/range）、`emplace`(0~8)、`emplace_hint`、`erase(pos/range/key)`、`swap` | A（B：tag/hint） | [unord] 23.5.4.4 | 唯一/等键语义；均摊 O(1) | B：1 元 `emplace`/`insert(tag)` 对 **move-only value_type**（`unique_ptr` 键）不可用（局部 `value_type` 拷贝限制，见 §6）；2 元 `emplace(move(k),v)` 可用（COMPOSITE-003） | `unordered_contract_test.cpp:Modifiers` + `assoc_moveonly_test.cpp:UnorderedMapKeyEmplace` |
| 18 | 查找：`count/find/equal_range`（const/非 const） | A | [unord] 23.5.4.5 | 均摊 O(1)；等键组连续相邻（标准要求） | — | `unordered_contract_test.cpp:Lookup` + oracle `u_find_hit_value/u_count_miss/u_equal_range_len`（场景名见 `OracleCasesMatchStd`） |
| 19 | 桶接口：`bucket_count/max_bucket_count/bucket_size/bucket(key)` | A | [unord] 23.5.4.6 | `Σ bucket_size == size`；`bucket(k)` 有效 | — | `unordered_contract_test:BucketInterface` + oracle `u_bucket_sizes_sum` |
| 20 | 局部迭代器：`begin(n)/end(n)/cbegin(n)/cend(n)`（const/非 const） | A | [unord] 23.5.4.6 | 单桶遍历元素数 == `bucket_size(n)`；合计 == size | 单行转调（cleanup landing-pad 分支登记见 §4） | `unordered_contract_test:LocalIterators` + oracle `u_local_iter_sum` |
| 21 | 哈希策略：`load_factor/max_load_factor/rehash/reserve` | A | [unord] 23.5.4.6/表 103 | `load_factor ≤ max_load_factor`；`rehash(n)`/`reserve(n)` 桶数下界；rehash 摊还 O(n) | 复杂度用哈希计数器断言（§5） | `unordered_contract_test:HashPolicy` + oracle `u_load_factor_ok/u_reserve_invariant` + `assoc_complexity_test:UnorderedAmortizedConstant` |
| 22 | 迭代器失效：rehash 后迭代器失效但**引用/指针保持有效**；reserve 后未 rehash 时迭代器保持有效 | A | [unord] 23.5.4.6/表 103 | 引用稳定性 | — | `unordered_contract_test:IteratorValidity` |
| 23 | 观察器：`hash_function/key_eq`（含带状态 hash/eq） | A | [unord] 23.5.4.5 | 返回构造时副本，可观察状态 | — | `unordered_contract_test:Observers` |
| 24 | 分配器感知：`get_allocator`、分配配平 | A | [unord] 23.5.4.1 | 同有序容器 | **A-011 已修**：tag 移动赋值按 allocator 相等性分派（相等 → O(1) 窃取；不等 → 逐元素 move 到自身 allocator，源清空；CAP 探针 mismatch 28→0，与 std 逐字节 SAME） | `unordered_contract_test.cpp:AllocatorBalance`、`container_allocator_move_stateful_test.cpp` |
| 25 | 非成员比较：`==/!=`（无序容器无 `<`） | A | [unord] 23.5.7 | 大小相同且逐键等价；多重容器按 (key, 第二值) 多重集比较 | 四类失败路径（大小/键缺失/映射值/多重性）均测 | `unordered_contract_test:Comparisons` + oracle `u_cmp_*` |
| 26 | `type_index` 键作无序容器键（swap ADL） | B | [unord] + [type.index] | 键在单 TU 内判等；成员/自由 swap、容器自身 swap 正确 | B：内部链接类型跨 TU 判等由宿主 ABI 决定（typeindex 模块文档边界，非本模块缺陷） | `unordered_contract_test:TypeIndexKeySwapAdl` |

### 1.3 容器适配器（`queue`/`priority_queue`/`stack`，[container.adaptors] 23.6）

| # | 接口族 | A/B/C/D | 标准条款 | 语义要求 | 边界/近似 | 测试用例 |
|---|---|---|---|---|---|---|
| 27 | `queue`：类型别名、构造（默认/底层容器/拷贝/tag 移动）、`operator=`、`front/back`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`（成员/非成员）、六个比较运算符 | A（B：tag 载体） | [queue] 23.6.3 | FIFO；底层容器可替换（deque/list） | B：右值 push 用 `push(const T&)` 口径（`tag` 载体为 C++14 `push(T&&)` 等价物） | `adapter_stack_queue_test` + `adapter_contract_test:QueueBasics/QueueStackComparisons` |
| 28 | `stack`：类型别名、构造（默认/底层容器/拷贝/tag 移动）、`operator=`、`top`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`、六个比较运算符 | A（B：tag 载体） | [stack] 23.6.5 | LIFO；底层容器可替换（deque/vector/list） | 同上 | `adapter_stack_queue_test` + `adapter_contract_test:StackBasics/QueueStackComparisons` |
| 29 | `priority_queue`：类型别名（`value_compare`）、构造（默认/比较器/比较器+容器/范围/范围+比较器/tag 移动）、赋值、`top`、`empty/size`、`push`、`emplace`(0~8)、`pop`、`swap`（成员/非成员） | A（B：比较器口径） | [priority.queue] 23.6.4 | 大顶堆；`Compare` 定制（`greater` → 小顶堆）；底层容器可替换（vector/deque） | B：默认 `Compare` 是内部 less 类型（公开面只在 `value_compare` 类型上可观察）；**`priority_queue<move-only>::push` 受 `detail/container/algorithm.hpp` push_heap 拷贝限制（BUG-ALGO-009 残余，已登记待修，不当本模块缺陷）** | `adapter_priority_queue_test` + `adapter_contract_test:PriorityQueueHeapProperty` |
| 30 | 适配器比较运算符口径：`queue`/`stack` 有六个；`priority_queue` **不提供任何比较运算符**（C++14 未定义） | A / C（priority_queue 比较） | [queue]/[stack] 23.6.3.6/23.6.5.6；[priority.queue] 无 | 与 C++14 一致；不得提供 C++14 没有的接口 | C：`priority_queue ==` 等不存在（负向证明 `neg_adapter_priority_queue_compare.cpp`） | `adapter_contract_test:PriorityQueueNoComparisons` + 负向 |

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

## 2. oracle 双标准差分清单（3 组，全部逐项一致）

| 组 | 被测契约 | 用例表 | 参考侧 | 被测侧 TU | 用例数 | 运行结果 |
|---|---|---|---|---|---|---|
| 1 | 有序关联容器：插入/查找/删除/at/比较/回环/allocator 构造/tag 移动/键序 | `oracle/assoc_contract_cases.hpp` | `oracle/assoc_contract_stdref.cpp`（std C++14） | `assoc_contract_test.cpp` | **47** | 全部一致（`AssocContract.OracleCasesMatchStd`） |
| 2 | 无序关联容器：size/count/find/equal_range/==/负载因子不变式/桶求和/局部迭代器/tag 移动 | `oracle/unordered_contract_cases.hpp` | `oracle/unordered_contract_stdref.cpp` | `unordered_contract_test.cpp` | **35** | 全部一致（`UnorderedContract.OracleCasesMatchStd`） |
| 3 | 适配器：queue/stack 顺序、比较、priority_queue 堆序/弹出序列/定制比较器/底层容器替换 | `oracle/adapter_contract_cases.hpp` | `oracle/adapter_contract_stdref.cpp` | `adapter_contract_test.cpp` | **23** | 全部一致（`AdapterContract.OracleCasesMatchStd`） |

已知差异清单：**无**（三组均无白名单/静默差异；oracle 只取标准规定可观察量，不比较实现定义的 raw bucket_count）。

## 3. 负向测试清单（8 条，g++ 15.2 PASS）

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

命令：`python3 tools/run_negative_tests.py --repo . --module container --jobs 2`
（结果：`总计 8 项：PASS 8`；`test_purity.py --gate` 同一份 NEG-EXPECT 措辞检查 PASS）

## 4. 覆盖率记录（公开接口口径）

口径：`coverage_report.py --module container --backend lcov`；本文件给出**本半区 11 个公开头子集**的数字（序列半区由另一任务负责，模块级 gate 尚未全绿）。

| 头文件 | line（剔除例外前） | branch（剔除例外前） | line（剔除例外后） | branch（剔除例外后） | 例外分布 |
|---|---|---|---|---|---|
| `map.hpp` | 203/203 = 100% | 57/58 = 98.3% | 202/202 = 100% | 50/50 = 100% | 合并伪影 1 行 |
| `multimap.hpp` | 175/175 = 100% | 24/24 = 100% | 175/175 = 100% | 24/24 = 100% | — |
| `set.hpp` | 141/143 = 98.6% | 37/39 = 94.9% | 140/140 = 100% | 36/36 = 100% | ~~缺陷致死 3 行~~（已修复删除） |
| `multiset.hpp` | 130/132 = 98.5% | 33/35 = 94.3% | 129/129 = 100% | 32/32 = 100% | ~~缺陷致死 3 行~~（已修复删除） |
| `unordered_map.hpp` | 183/183 = 100% | 62/77 = 80.5% | 176/176 = 100% | 43/43 = 100% | cleanup 6 行 + 伪影 1 行 |
| `unordered_multimap.hpp` | 173/173 = 100% | 57/72 = 79.2% | 164/164 = 100% | 40/40 = 100% | cleanup 6 行 + 伪影 3 行 |
| `unordered_set.hpp` | 149/151 = 98.7% | 37/42 = 88.1% | 148/148 = 100% | 35/35 = 100% | ~~缺陷致死 3 行~~（已修复删除） |
| `unordered_multiset.hpp` | 146/148 = 98.6% | 40/45 = 88.9% | 145/145 = 100% | 38/38 = 100% | ~~缺陷致死 3 行~~（已修复删除） |
| `queue.hpp` | 82/82 = 100% | 4/4 = 100% | 82/82 = 100% | 4/4 = 100% | — |
| `priority_queue.hpp` | 84/84 = 100% | 19/19 = 100% | 84/84 = 100% | 19/19 = 100% | — |
| `stack.hpp` | 78/78 = 100% | 4/4 = 100% | 78/78 = 100% | 4/4 = 100% | — |
| **本半区合计（缺陷修复前历史）** | **1544/1552 = 99.48%** | **374/419 = 89.26%** | **1523/1523 = 100%** | **325/325 = 100%** | 登记 29 行 → 剔除 29 行/94 分支 |
| **本半区合计（缺陷修复后，预期）** | **1535/1535 = 100%** | **345/345 = 100%** | **1535/1535 = 100%** | **345/345 = 100%** | 12 行缺陷例外删除（恢复 12 行/20 分支键且均已覆盖）；剩余 17 行结构性例外/74 分支键 |

**两套数字**：
- **剔除前**：line 1544/1552 = 99.48%，branch 374/419 = 89.26%；
- **剔除后**（`container-associative.coverage-exceptions`，29 行登记）：line **1523/1523 = 100%**，branch **325/325 = 100%**；
- **缺陷修复后**（task-108，删除 12 行缺陷例外；test 主干重跑复核）：line **1535/1535 = 100%**，branch **345/345 = 100%**（剩余 17 行 cleanup/伪影例外不变）。
- 模块级（全 container，含未交付的序列半区）：剔除本半区例外后 line 2356/2745 = 85.8% / branch 506/690 = 73.3% —— 未达 100% 的部分全部在 `vector/deque/list/forward_list/array/container.hpp`（task-93 域）。

**不可达条数分布**：缺陷致死（防御）0 条（BUG-TESTREWRITE-CONTAINER-001 修复后已删除）/ cleanup landing-pad 12 条 / 多实例 gcov 分支编号合并伪影 5 条 / 异常边 0 条（工具 `--filter exception` 自动剔除，不计分母）。
登记文件：[`container-associative.coverage-exceptions`](container-associative.coverage-exceptions)（逐行写原因；原 12 行缺陷致死条目已随修复删除）。

命令与结果摘要：

```bash
cmake -S . -B build -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
ctest --test-dir build -R "unit_container"          # 修复后 17/17 PASS（原唯一红=缺陷锁定用例已转绿）
python3 tools/coverage_report.py --build-dir build --module container --backend lcov \
  --exceptions docs/test-contract/container-associative.coverage-exceptions --verbose
# 本半区子集：剔除前 line 99.48%/branch 89.26% → 剔除后 line 100%/branch 100%
```


### 4.1 task-61 签名级探针 + 模块覆盖率实测（v8.3 口径）

- **探针**：`tests/unit/container/api_conformance_associative_test.cpp` 覆盖本文件 §1 的
  **30 个 A/B 行**（`// CONFORMANCE-ROW: container-associative:<N>`，行号 1-30；C 行由 §3 负向用例证明）。
  与序列半区文件合计 **145 行**，门禁 PASS：`container 契约行=160 探针标记=145 探针文件=2`。
- 探针锁定类型别名、构造族（含 allocator 扩展/tag 载体）、赋值、迭代器、容量、修改器
  （insert/emplace 0~8/emplace_hint/erase/swap）、查找（含透明比较器 B 类）、观察器、
  map 专属 at/operator[]、无序桶接口/局部迭代器/哈希策略/失效语义、type_index 键、
  queue/stack/priority_queue 全族与比较口径；每个 TEST 真实调用接口。
- **覆盖率命令与实测**（同 §4 序列半区命令；模块级两半区合计，旧锚点未迁移口径）：
  line **5755/5786 = 99.5%**，branch **2330/2436 = 95.6%**；剩余 31 条未覆盖项见
  `_review/container-coverage-gaps.md`（`[EH]` 7 / `[UB]` 2 / `[C]` 20 / `[待定]` 2）。


### 4.2 task-70 决策点分支收口（v1.5 分支口径实测）

- 同序列半区：新增 `tests/unit/container/coverage_gap_fill_test.cpp`（22 TEST），其中
  `CoverageGapAssoc.*` 覆盖本半区被内联实例化带出的决策点：move-only 键
  `map::operator[](tag)` 的 `__i == end()`/`key_comp` 三条值臂；
  `unordered_map::operator==` 的缺失键/映射值不等值臂；
  `unordered_multimap` 比较的计数不等/多重值相等/不等值臂。
- 实测（`_cov_container`，同 §4 序列半区命令）：line **5757/5757 = 100.0%**，
  branch **1055/1080 = 97.7%**；残余 39 行/59 臂逐行分类见
  `_review/container-task70-gaps.md`（`[C]` 37 / `[UB]` 2；旧锚点未迁移口径）。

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
  相等分配器路径修复前后分配数不变；`ctest -L cxx14_module_container` 37/37 TU 全部通过。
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
   **本库不修**（修复需偏离改造基底）。探针：`_hunt/container/probe/probe_extremes.cpp`
   （证据见 `_hunt/container-findings.md` §2 B-02）；不写真实巨量分配的回归用例。

## 7. 先红后绿（mutation）证据

| # | 契约点 | 注入位置 | 注入内容（kind/old→new） | 结果 | 还原 |
|---|---|---|---|---|---|
| M1 | `map::at` 越界检测 | `map.hpp:425` | `flip-comparison`: `__i == end()` → `!=` | **KILLED**：`test_rc=-6`（`assoc_contract_test` 中 `at_throws` 触发未捕获 `std::out_of_range`），构建仍成功 | 还原后 `test_rc=0`（绿） |
| M2 | `unordered_map::operator==` 键缺失检测 | `unordered_map.hpp:833` | `flip-comparison`: `__j == __y.end()` → `!=` | **KILLED**：`test_rc=-11`（`unordered_contract_test:Comparisons` 崩溃/失败） | 还原后 `test_rc=0`（绿） |
| M3 | `map::operator==` 大小比较 | `map.hpp:956` | `flip-comparison`: `size() ==` → `!=` | **KILLED**：`test_rc=1`，gtest 输出 `FAILED`（`assoc_contract_test:MapComparisons`） | 还原后 `test_rc=0`（绿） |

脚本：`probe/_t49_mutation.py`（工作区 `/home/wpx/桌面/tmp/cxx14/probe/`）；每次变异-构建-运行-还原，
且还原后重新构建确认绿色；`git status` 确认公开头零污染。


### 7.1 task-61 签名级探针先红后绿（跨半区证据）

- 探针先红后绿证据由序列半区文件共用：把 `vector::insert(const_iterator,size_type,const value_type&)`
  返回类型故意改成 `void` → `api_conformance_sequences_test.cpp` 编译失败（红）→ 还原后 PASS（绿），
  完整输出见 `_review/probe-redgreen.txt`。
- 关联半区探针（map/unordered/adapters）在同一门禁/覆盖率口径下运行；本任务真实接口缺陷
  （list/forward_list tag 移动入口不可实例化）虽属序列头，但由同一成员指针探针机制发现，
  红→修→绿证据见 `_review/container-probes.md` §2 与 `_review/tag-red.txt`。

## 8. 完成核对清单

- [x] 公开头逐个列尽（本半区 11 个公开头 × 38 个接口族/行为行；`grep` 枚举成员无遗漏；序列半区不在本文件）
- [x] A 类等价验证；B 类边界与近似登记并测试；C/D 类有负向用例（8 条）
- [x] 每契约簇有 gtest 断言（17 TU / 71 用例；无恒真、无运行时跳过、无 detail include —— `test_purity --gate` PASS）
- [x] oracle 双标准差分 3 组（47+35+23 = 105 用例表项），全部一致，已知差异清单为空
- [x] `tests/negative/container/` 8 条负向用例，NEG-EXPECT 措辞无关，PASS 8/8
- [x] 本半区 line/branch 100%（剔除前 99.48%/89.26% → 剔除后 100%/100%；缺陷修复后 1535/1535 行、345/345 分支；剩余 17 行结构性例外逐条登记并分类）
- [x] 复杂度实测（对数/均摊/摊还）与异常保证（insert 强保证、erase 不抛）有计数器/抛异常断言
- [x] mutation 3 条 KILLED（红→绿闭环）
- [x] `test_scope_matrix --gate` PASS；`test_purity --gate` PASS；`git status` 仅本任务域文件
- [x] 报告 `test-rewrite-container-associative.md`（git 历史归档）说明已覆盖/未覆盖（含理由）/边界/验证证据/两套覆盖率数字
