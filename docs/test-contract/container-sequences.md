# container 序列容器半区契约（vector / vector&lt;bool&gt; / deque / list / forward_list / array）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `container`（聚合头 `#include <cxx14/container/container.hpp>`） |
| 本文件范围 | `include/cxx14/container/` 下序列容器公开头 5 个：array.hpp（438 行）、vector.hpp（4644 行）、deque.hpp（3913 行）、list.hpp（2409 行）、forward_list.hpp（2584 行）；聚合头 `container.hpp`（75 行）另计（行数按 2026-12-24 1.1.10 工作树 `wc -l` 实测（vector.hpp 1.1.10 +11 行）） |
| 标准依据 | C++14 `[container.requirements]` 23.2；`[array]` 23.3.2；`[deque]` 23.3.3；`[forwardlist]` 23.3.4；`[list]` 23.3.5；`[vector]` 23.3.6；`[vector.bool]` 23.3.7；cppreference C++14 对应页面；GCC 5.4/7.5 libstdc++ 公开头 |
| 测试目录 | `tests/unit/container/`（**38 个 TU / 420 个 TEST**，两半区合计：序列半区 17 TU / 256 TEST + 关联半区 14 TU / 107 TEST（1.1.9 `adapters_ctor_constraints_test.cpp` 12 TEST 之外，1.1.10 新增 `assoc_transparent_single_header_test.cpp` 3 TEST）+ 共享 7 TU / 57 TEST）；`tests/cxx14/container/`（7 个 TU / 42 个 TEST，C++14 标准模式对拍；1.1.9 新增 2-TU 链接/ODR 测试 `container_cxx14_linkage_test.cpp` + `_tu2.cpp` 6 TEST；1.1.10 新增 `container_cxx14_type_attrs_test.cpp` 10 TEST）；`tests/negative/container/`（**53 条负向用例**——1.1.11 修订 55→53：删 2 条 N3，N1 41 / N2 12 / N3 0，见 §15；1.1.9 新增 4 条、1.1.10 新增 5 条 `NEG-STD: c++14`：2 条 `value_compare` 构造面 + 3 条适配器 `{}` 空花括号越权）；跨模块断言见 `tests/integration/` |
| 分差依据 | `docs/API分析/06-container.md`；`docs/cxx14兼容说明.md` §3/§6 |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **1.1.6 当前快照 + 1.1.7/1.1.8/1.1.9/1.1.10/1.1.11 补记**：契约 142 行（A 108 / B 27 / C 7 / D 0）；`tests/unit/container/` 38 个 TU / 420 TEST；`tests/cxx14/container/` 7 个 TU / 42 TEST；负向 53 条；1.1.6 已修 array constexpr、get noexcept 与 min/max constexpr（见 `docs/验证/1.1.6/container.md`）；1.1.7 已修 unordered 空 final 类型 EBO（A-CONTAINER-1.1.7-001）并登记顺序容器 final 分配器为 B（见 §1.7、§11）；1.1.8 完成标准属性/对齐/TLS 审查（P0 = 0，B 登记见 §1.7 #130-#134 与 §12，负向 #16-#18）；1.1.9 完成声明/链接/ODR 与默认实参审查（P0 = 1：适配器分配器扩展构造旁路实参吸收，修复与负向在关联半区 `container-associative.md` §13/§3 #13；序列半区新增 A #135/#136 与 6-TEST 2-TU 链接/ODR 测试 `container_cxx14_linkage_test.cpp`+`_tu2.cpp`，无新 B、无新负向）；1.1.10 完成类型/成员/模板属性审查（P0 = 2：① `vector<int>::iterator`/`const_iterator` 迭代器非字面类型（GCC 6.4 `__normal_iterator` 构造 constexpr）→ 4 处构造补 `CXX14_DETAIL_CONSTEXPR`（#137）；② 适配器 `{}` 空花括号越权由关联半区 `__adaptor_ctor_pass` 默认构造私有+友元收口（见 `container-associative.md` §13/#43 注记/负向 #14-#16）；另新增 A #138 序列类型属性表、B #139 `vector<bool>` 位迭代器/reference 与 `list` 标准布局边界登记；负向 #14-#16 共 5 条 C++14（两条 `value_compare` + 三条适配器 `{}`，新增于负向清单）；1.1.11 完成负向修订（N1/N2/N3 重分类：55→53，删 2 条 N3，N1 41 / N2 12 / N3 0；新增 §1.10 #140-#142 N2 载体边界登记（B +3）；库源码零改动；见 §15 与 `docs/验证/1.1.11/container.md`）；契约对账 `python3 tools/check_contract_refs.py --repo . --module container`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module container --gate` 输出为准 |
| 判定口径 | **A** = 与 C++14 std 语义等价；**B** = 有边界近似（写明边界）；**C** = C++98 不可诚实模拟（不提供）；**D** = 标准已废弃/移除（不提供）。C/D 类用负向测试证明「真的没有」；**N** = 负向分类（N1 = C++14 明确禁止/无此接口；N2 = C++14 合法但 C++98 载体边界，库明确不提供并给替代写法；N3 = 旧实现假设，1.1.11 起清零；见 §15） |

**A/B/C/D 计数**：A 类 108 行、B 类 27 行、C 类 7 行、D 类 0 行（共 142 行）；负向 53 条（N1 41 / N2 12 / N3 0，见 §15）。

## 1. 接口契约表

> 测试证据列：`TU:TEST` 形式；`[x]` = 已覆盖并有断言；`[~]` = 已覆盖但有已知边界。
> 复杂度列：标准要求；证据列由 `tests/` 中的 `// CONTRACT:` 标记回填。

### 1.1 `array`（`array.hpp`，[array] 23.3.2）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `template<class T, size_t N> struct array` | A | [array.overview] 23.3.2.1 | 定长聚合，元素连续存储，无用户 ctor | 聚合初始化需双花括号 `= {{...}}`（C++98 无列表初始化） | — | `N` 恒定 | `unit/container/seq_array_test.cpp:TEST(SeqArray, AggregateInitializationAndElementAccess)` | `[x]` |
| 2 | `T& operator[](size_type)` / `const T& operator[](size_type) const` | A | [array.access] 23.3.2.2 | 不检查越界 | 越界 UB（同 std） | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, AggregateInitializationAndElementAccess)` | `[x]` |
| 3 | `T& at(size_type)` / `const T& at(size_type) const` | A | [array.access] 23.3.2.2 | 越界抛 `out_of_range` | — | 强 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, AtChecksBoundsAndThrowsOutOfRange)` | `[x]` |
| 4 | `T& front()` / `T& back()` / const 两版 | A | [array.access] 23.3.2.2 | 首/尾元素引用 | `N==0` 时调用 UB | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, AggregateInitializationAndElementAccess)` | `[x]` |
| 5 | `T* data()` / `const T* data() const` | A | [array.access] 23.3.2.2 | 连续存储首地址 | — | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, AggregateInitializationAndElementAccess)` | `[x]` |
| 6 | `begin/cbegin/end/cend`（4 个） | A | [array.iterators] 23.3.2.3 | 指针迭代器；`cbegin/cend` 为 C++14 新增 | — | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, IteratorsAndReverseIterators)` | `[x]` |
| 7 | `rbegin/crbegin/rend/crend`（4 个） | A | [array.iterators] 23.3.2.3 | `reverse_iterator<T*>` | — | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, IteratorsAndReverseIterators)` | `[x]` |
| 8 | `constexpr size_type size()` / `max_size()` / `bool empty()` | A | [array.capacity] 23.3.2.4 | `size()==N`；`empty()==(N==0)` | `N==0` 支持（front/back 除外） | 不抛 | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, SizeMaxSizeAndEmptyIncludingZeroExtent)` | `[x]` |
| 9 | `void fill(const T&)` | A | [array.fill] 23.3.2.6 | 全部元素赋值为 `u` | — | 随 `T::operator=` | O(N) | `unit/container/seq_array_test.cpp:TEST(SeqArray, FillAndMemberSwap)` | `[x]` |
| 10 | `void swap(array&)` | A | [array.swap] 23.3.2.7 | 交换全部元素 | — | 随元素 swap | O(N) | `unit/container/seq_array_test.cpp:TEST(SeqArray, FillAndMemberSwap)` | `[x]` |
| 11 | `template<size_t I> T& get(array&)` 等 4 版 | A | [array.tuple] 23.3.2.9 | 编译期下标取元素 | `I>=N` 编译错误；右值 `get(array&&)` 返回 `tag<T>` 载体（C++14 为 `T&&`；B，见 §1.10 #140、§15 N2；取值写 `cxx14::get<0>(cxx14::move(a)).get()`） | — | O(1) | `unit/container/seq_array_test.cpp:TEST(SeqArray, TupleProtocol)` | `[x]` |
| 12 | `cxx14::tuple_size<array>` / `tuple_element<I, array>` 特化 | A | [array.tuple] 23.3.2.9 | 元组协议 | — | — | — | `unit/container/seq_array_test.cpp:TEST(SeqArray, TupleProtocol)` | `[x]` |
| 13 | 自由函数 `a == b` / `!=` / `<` / `<=` / `>` / `>=` | A | [array] 23.3.2.1 | 逐元素比较 | — | 随元素比较 | O(N) | `unit/container/seq_array_test.cpp:TEST(SeqArray, ComparisonOperators)` | `[x]` |
| 14 | 自由函数 `swap(a, b)` | A | [array.special] 23.3.2.8 | 等价 `a.swap(b)` | — | — | O(N) | `unit/container/seq_array_test.cpp:TEST(SeqArray, NonMemberSwap)` | `[x]` |

### 1.2 `vector`（`vector.hpp`，[vector] 23.3.6）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 15 | 类型别名 `value_type/allocator_type/size_type/.../iterator/const_iterator` | A | [vector.overview] 23.3.6.1 | 随机访问迭代器；`iterator→const_iterator` 单向转换 | — | — | — | `unit/container/seq_vector_test.cpp:TEST(SeqVector, TypeAliasesAndIteratorConversion)` | `[x]` |
| 16 | `vector()` / `vector(const allocator_type&)` | A | [vector.cons] 23.3.6.2 | 空容器、不分配 | — | `noexcept` 近似（C++98 不拼写） | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, Constructors)` | `[x]` |
| 17 | `vector(size_type n)` / `+alloc` / `vector(n, v)` / `+alloc` | A | [vector.cons] 23.3.6.2 | n 个值初始化/拷贝元素 | `n > max_size()` 错误类型：标准要求 `length_error`；本库 `vector(n)` fill 构造先按 n 真实巨分配 → 分配器失败抛 `bad_alloc`（与 std 不同，`HUNT-R1-C1-04` 登记，见 §1.7.1）；`resize/reserve/insert` 已与 std 同为 `length_error` | 强（失败无泄漏） | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, Constructors)` | `[x]` |
| 18 | `vector(InputIt first, InputIt last)` / `+alloc` | A | [vector.cons] 23.3.6.2 | 区间构造；整数实参按 `(n,v)` 分派 | 区间为 input 迭代器/forward 迭代器两路 | 强 | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, RangeConstructorsAndIntegerDispatch)` | `[x]` |
| 19 | `vector(const vector&)` / `+alloc` | A | [vector.cons] 23.3.6.2 | 深拷贝 | — | 强 | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, Constructors)` | `[x]` |
| 20 | `vector(const cxx14::tag<vector>&)` / `+alloc` | B | [vector.cons]（C++11 移动构造的 C++98 载体） | 无 alloc 形态：接管源存储，源变空；`+alloc` 形态：**运行期 allocator 相等性分派**——相等 → O(1) 接管存储（源变空）；不等 → 用传入 allocator 分配新存储、逐元素 `move_if_noexcept` 过去后清空源（`vector<bool>` 无元素级 move→复制位图后清空） | 调用点须写 `cxx14::move(x)`；不是语言级 move；`+alloc` 不等分支不是 O(1) 且可能随元素移动/复制抛出（A-R4-CONTAINER-001 修复前无条件窃取→跨 allocator 释放 UB） | 无 alloc：不抛；`+alloc`：等价路径不抛、不等路径随元素 | 无 alloc O(1)；`+alloc` O(1)/O(n) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, VectorTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_vector_test.cpp:TEST(SeqVector, TagMoveConstructor)` | `[x]` |
| 21 | `~vector()` | A | — | 析构全部元素并释放存储 | — | 不抛 | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, DestructorReleasesElementsAndStorage)` | `[x]` |
| 22 | `operator=(const vector&)` | A | [vector] 23.3.6.1 | 拷贝赋值；自赋值安全 | 目标容量三路径（分配/缩小/就地扩） | 基本~强混合（同 libstdc++） | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, CopyAssignment)` | `[x]` |
| 23 | `operator=(const cxx14::tag<vector>&)` | B | [vector]（C++11 移动赋值的 C++98 载体） | allocator 相等 → O(1) 接管源存储；不等 → 逐元素 `move_if_noexcept` 到**自身 allocator** 存储后清空源（A-011） | 自移动守卫（`this != &x`）；POCMA/is_always_equal 为本库“不传播近似”，判据=运行期 allocator 比较；`vector<bool>` 无 move 语义→逐元素拷贝后清空 | 不抛 | O(1)/O(n) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, VectorTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_move_assign_empty_test.cpp:TEST(ContainerMoveAssignEmptySource, VectorEmptySourceBecomesEmpty)`；`unit/container/seq_vector_test.cpp:TEST(SeqVector, TagMoveAssignment)` | `[x]` |
| 24 | `assign(size_type n, const T& v)` | A | [vector.modifiers] 23.3.6.5 | 替换为 n 个 v | n 三区间：>capacity / >size / <=size | 基本（失败容器有效） | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, AssignFill)` | `[x]` |
| 25 | `assign(InputIt first, InputIt last)` | A | [vector.modifiers] 23.3.6.5 | 区间替换 | input/forward 分派两路 | 基本 | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, AssignRange)` | `[x]` |
| 26 | `get_allocator() const` | A | [vector] 23.3.6.1 | 返回分配器 | — | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, GetAllocator)` | `[x]` |
| 27 | `at(size_type)` / const 版 | A | [vector.access] 23.3.6.3 | 越界抛 `out_of_range` | — | 强 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, ElementAccess)` | `[x]` |
| 28 | `operator[]` / const 版 | A | [vector.access] 23.3.6.3 | 不检查越界 | 越界 UB | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, ElementAccess)` | `[x]` |
| 29 | `front()` / `back()` / const 版 | A | [vector.access] 23.3.6.3 | 首/尾引用 | 空容器调用 UB | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, ElementAccess)` | `[x]` |
| 30 | `data()` / const 版 | A | [vector.access] 23.3.6.3 | 连续存储首地址 | 空容器实现定义 | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, DataIsContiguousStorage)` | `[x]` |
| 31 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend`（8 个） | A | [vector.iterators] 23.3.6.4 | 随机访问迭代器；C++14 的 c/r 形态 | — | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, Iterators)` | `[x]` |
| 32 | `size/max_size/capacity/empty` | A | [vector.capacity] 23.3.6.3 | 容量查询 | — | 不抛 | O(1) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, CapacityQueries)` | `[x]` |
| 33 | `reserve(size_type)` | A | [vector.capacity] 23.3.6.3 | 预分配；`n>max_size()` 抛 `length_error` | 不缩小容量 | 强 | O(n)（搬家） | `unit/container/seq_vector_test.cpp:TEST(SeqVector, ReserveAndLengthError)` | `[x]` |
| 34 | `shrink_to_fit()` | A | [vector.capacity] 23.3.6.3 | 非绑定请求；失败不抛出 | 元素搬移抛异常时 catch 返回（容器不变） | 基本（不抛） | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, ShrinkToFit)` | `[x]` |
| 35 | `clear()` | A | [vector.modifiers] 23.3.6.5 | 析构全部，容量不变 | — | 不抛 | O(n) | `unit/container/seq_vector_test.cpp:TEST(SeqVector, Clear)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)` | `[x]` |
| 36 | `insert(const_iterator pos, const T&)` | A | [vector.modifiers] 23.3.6.5 | 插入拷贝 | pos 末尾/中间/扩容三路 | 强（单元素） | 均摊 O(1)（末尾）/O(n)（中间） | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, InsertSingle)` | `[x]` |
| 37 | `insert(const_iterator pos, cxx14::tag<T>)` | B | [vector.modifiers]（C++11 右值重载的 C++98 载体） | 用 tag 移动构造插入 | 与 `insert(pos, const T&)` / `insert(pos, n, v)` 不二义（历史 CONTAINER-001） | 强 | 同上 | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, InsertTagCarrier)` | `[x]` |
| 38 | `insert(const_iterator pos, size_type n, const T&)` | A | [vector.modifiers] 23.3.6.5 | 插入 n 个副本；`n==0` no-op；**返回指向首个插入元素的 iterator**（C++11 起语义；F-01/task-25 修复前返回 void） | elems_after>n / <=n 两侧；扩容路径；`n==0` 返回原 pos | 强（n>1 时基本~强） | O(n+距离) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, InsertFillReturnValue)` | `[x]` |
| 39 | `insert(const_iterator pos, InputIt first, InputIt last)` | A | [vector.modifiers] 23.3.6.5 | 区间插入；空区间 no-op；**返回指向首个插入元素的 iterator（空区间返回 pos）**（C++11 起语义；F-01/task-25 修复前返回 void） | input/forward 分派 | 强 | O(n+区间长) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, InsertRangeReturnValue)` | `[x]` |
| 40 | `emplace(const_iterator pos, Args&&...)` 0~8 元 | B | [vector.modifiers]（C++11 变参 → 0~8 元定长） | 原位构造，返回新元素迭代器；**非 const 左值实参按非 const 引用转发**（B8，元素构造绑定原对象） | **上限 8 实参**（兼容说明 §3/§4）；9 元编译失败（负向）；C++98 无逐参转发：实参混入临时量时整组退回 `const&` 档 | 强 | 同上 | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, EmplaceArityMatrix)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, VectorEmplacePositionBindsNonConstReference)` | `[x]` |
| 41 | `erase(const_iterator pos)` / `erase(first, last)` | A | [vector.modifiers] 23.3.6.5 | 单点/区间删除 | 移动赋值搬移（move-only 中间位置可用，历史 CONTAINER-004） | 基本 | O(n) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, Erase)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)` | `[x]` |
| 42 | `push_back(const T&)` / `push_back(cxx14::tag<T>)` | A/B | [vector.modifiers] | 尾部追加（拷贝 / tag 移动） | tag 版为 C++11 右值 push_back 的 C++98 载体 | 强（单元素） | 均摊 O(1) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, PushBackCopyAndTag)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)` | `[x]` |
| 43 | `emplace_back(Args&&...)` 0~8 元 | B | [vector.modifiers] | 尾部原位构造；**0 次元素自身拷贝**（历史 XM-1）；**非 const 左值实参按非 const 引用转发**（B8，快路径/扩容路径都绑定原对象） | 0~8 实参上限；扩容路径也不经临时对象；实参混入临时量时整组退回 `const&` 档 | 强 | 均摊 O(1) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, EmplaceBackArityAndZeroCopies)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, VectorEmplaceBackBindsNonConstReference)` | `[x]` |
| 44 | `pop_back()` | A | [vector.modifiers] 23.3.6.5 | 删除末尾元素 | 空容器 UB | 不抛 | O(1) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, PopBack)` | `[x]` |
| 45 | `resize(size_type)` / `resize(size_type, const T&)` | A | [vector.capacity] 23.3.6.3 | 增删到 n（默认/拷贝填充） | 缩小不改变容量；增大走 `_M_default_append` | 强（失败容器不变） | O(n) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, Resize)` | `[x]` |
| 46 | `swap(vector&)` / 自由 `swap` | A | [vector.special] 23.3.6.6 | 常数交换缓冲 | — | 不抛 | O(1) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, Swap)` | `[x]` |
| 47 | 比较运算 `== != < <= > >=` | A | [vector] 23.3.6.1 | 逐元素字典序比较 | — | 随元素比较 | O(min(n,m)) | `unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, Comparisons)` | `[x]` |
| 48 | `vector<bool>` 位代理 `reference`/`const_reference` | A | [vector.bool] 23.3.7 | 代理可写回、可 `flip`、可转型 bool | C++98 无 `operator!` 等少量成员，按 GCC 源忠实保留 | 不抛 | O(1) | `unit/container/seq_vector_bool_test.cpp:TEST(SeqVectorBool, ProxyReferenceSemantics)` | `[x]` |
| 49 | `vector<bool>` 位迭代器（含 const）全部随机访问运算 | A | [vector.bool] 23.3.7 | 跨字算术/比较 | — | 不抛 | O(1) | `unit/container/seq_vector_bool_test.cpp:TEST(SeqVectorBool, BitIteratorsRandomAccessAcrossWords)` | `[x]` |
| 50 | `vector<bool>::flip()` | A | [vector.bool] 23.3.7 | 全部位取反 | — | 不抛 | O(n/字宽) | `unit/container/seq_vector_bool_test.cpp:TEST(SeqVectorBool, Flip)` | `[x]` |
| 51 | `vector<bool>::data()` | A（GCC 源忠实桩 `void data()`） | [vector.bool] 23.3.7 | 返回 void（GCC 6.4 原文即 `void data()`） | 无指针语义（GCC 源保留） | — | — | `unit/container/seq_vector_bool_test.cpp:TEST(SeqVectorBool, DataReturnsVoid)` | `[x]` |
| 52 | `vector<bool>` 其余容器接口（capacity/resize/assign/insert/erase/swap/比较） | A | [vector.bool] 23.3.7 | 与 vector 同契约的位实现；emplace/emplace_back 的 1 元非 const 左值档按位值写入（B8） | 位级节点/字边界搬移 | 同 vector | 同 vector | `unit/container/seq_vector_bool_test.cpp:TEST(SeqVectorBool, ContainerInterface)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, VectorBoolKeepsValueSemantics)` | `[x]` |

### 1.3 `deque`（`deque.hpp`，[deque] 23.3.3）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 53 | 类型别名（含随机访问迭代器） | A | [deque.overview] 23.3.3.1 | — | — | — | — | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, TypeAliases)` | `[x]` |
| 54 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [deque.cons] 23.3.3.2 | 同 vector；tag 版为 C++98 移动载体 | 空 deque 也预分配 1 个节点 | 强 | O(1)/O(n) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, DequeTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_deque_test.cpp:TEST(SeqDeque, Construction)` | `[x]` |
| 55 | `operator=(const deque&)` / `operator=(tag)` | A/B | [deque] 23.3.3.1 | 拷贝赋值 / O(1) 接管 | 自赋值/自移动守卫 | 基本 | O(n)/O(1) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, DequeTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_deque_test.cpp:TEST(SeqDeque, Assignment)`；`unit/container/seq_move_assign_empty_test.cpp:TEST(ContainerMoveAssignEmptySource, DequeEmptySourceBecomesEmpty)` | `[x]` |
| 56 | `assign(n, v)` / `assign(first, last)` | A | [deque.modifiers] 23.3.3.4 | 替换内容 | 区间 input/整数分派 | 基本 | O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, Assign)` | `[x]` |
| 57 | `at` / `operator[]` / `front` / `back`（const 两套） | A | [deque.access] 23.3.3.3 | 随机访问；`at` 越界 `out_of_range` | `operator[]` 越界 UB | 强（at） | O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, ElementAccess)` | `[x]` |
| 58 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend` | A | [deque.iterators] | 随机访问迭代器；跨块算术 | 迭代器失效规则：两端插入不失效中间、中间插入全失效 | 不抛 | O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, Iterators)` | `[x]` |
| 59 | `size/max_size/empty`（**无 capacity/reserve/data**） | A | [deque.capacity] 23.3.3.3 | C++14 deque 无 capacity/reserve/data | 不提供 reserve/data（负向证明） | 不抛 | O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, CapacityQueries)` | `[x]` |
| 60 | `shrink_to_fit()` | B | [deque.capacity] 23.3.3.3 | 非绑定请求；实现按「临时容器逐元素 move_if_noexcept + swap」复刻，元素搬运为**拷贝语义**（deque 文件头约定） | B：元素搬运为拷贝语义（`deque.hpp` 文件头继承约定）→ **move-only 元素不可用**；释放失败不抛 | 基本 | O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, ShrinkToFit)` | `[x]` |
| 61 | `push_back` / `push_front`（拷贝 + tag 移动） | A/B | [deque.modifiers] 23.3.3.4 | 两端追加；tag 版 C++98 移动载体 | 分块边界：快路径/新节点 aux 路径（历史 COMPOSITE-001/XM-2 退化拷贝） | 强 | 均摊 O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, PushBackAndFront)` | `[x]` |
| 62 | `pop_back` / `pop_front` | A | [deque.modifiers] | 两端删除 | 空容器 UB | 不抛 | O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, PopBackAndFront)` | `[x]` |
| 63 | `emplace_back/emplace_front/emplace(pos, ...)` 0~8 元 | B | [deque.modifiers] | 原位构造；返回 void（pos 版返回 iterator）；**非 const 左值实参按非 const 引用转发**（B8，快路径/节点边界 aux 路径都绑定原对象） | **上限 8 实参**；节点边界 aux 路径；实参混入临时量时整组退回 `const&` 档 | 强 | 均摊 O(1)/O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, EmplaceArityMatrix)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, DequeBackAndFrontBindNonConstReferenceAtBoundaries)` | `[x]` |
| 64 | `insert(pos, v)` / `insert(pos, n, v)` / `insert(pos, first, last)` / `insert(pos, tag)` | A/B | [deque.modifiers] | 中间/首/尾插入；tag 为右值载体 | 距首/尾较近一侧搬移；分块边界 | 强（单元素） | O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, InsertVariants)` | `[x]` |
| 65 | `erase(pos)` / `erase(first, last)` | A | [deque.modifiers] | 单点/区间删除；**move-only 元素中间位置可用**（历史 R1） | 同标准失效规则 | 基本 | O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, Erase)` | `[x]` |
| 66 | `resize(n)` / `resize(n, v)` | A | [deque.capacity] | 增删到 n | 超 max_size：标准要求 `length_error`；`deque(size_t(-1))` 构造实测 `bad_alloc`（差异，`HUNT-R1-C1-04`，见 §1.7.1），`deque::resize/assign/insert` 实测 `length_error` 与 std 一致 | 强 | O(n) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, Resize)` | `[x]` |

> **sanitizer 覆盖口径（task-58 P1-C，2026-12）**：deque 超 `max_size` 的异常路径原依赖
> 「`max_size()+1` 真实巨分配」，ASan/TSan 会在 C++ 抛异常前按 `allocation-size-too-big`
> abort，历史测试因此按 `__SANITIZE_ADDRESS__` 整段跳过（=skip，违反零放行门禁）。
> 现已改为**注入式 allocator**（`reject_above` 阈值即抛 `std::bad_alloc`）：
> `sequence_deque_extra_test.cpp:resize_assign_errors`、
> `sequence_internal_edges_test.cpp`「reserve_map_at_back/front」、
> `sequence_remaining_arms_test.cpp`「超 max_size fill insert」三处全部移除条件跳过，
> 64/32 位与 ASan/TSan 走同一条真实代码路径；断言语义（抛 bad_alloc/length_error、
> 容器保持原状）不变。
| 67 | `clear()` / `swap(deque&)` / 自由 swap | A | [deque.modifiers] | 清空/常数交换 | — | 不抛 | O(n)/O(1) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, ClearAndSwap)` | `[x]` |
| 68 | 比较运算 `== != < <= > >=` | A | [deque] 23.3.3.1 | 字典序 | — | 随元素比较 | O(min(n,m)) | `unit/container/seq_deque_test.cpp:TEST(SeqDeque, Comparisons)` | `[x]` |

### 1.4 `list`（`list.hpp`，[list] 23.3.5）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 69 | 类型别名（双向迭代器） | A | [list.overview] 23.3.5.1 | — | — | — | — | `unit/container/seq_list_test.cpp:TEST(SeqList, TypeAliases)` | `[x]` |
| 70 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [list.cons] 23.3.5.2 | 同标准；tag 版 C++98 移动载体 | 分配器传播简化契约（见兼容文档）；**tag move+alloc 且运行期 allocator 不等**时目标按自身 allocator 重建、源容器可能保留元素（标准只承诺源「有效未指定」，std 实现会清空；`HUNT-R1-C1-05` 登记，见 §1.7.1） | 强 | O(1)/O(n) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, ListTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_list_test.cpp:TEST(SeqList, Construction)` | `[x]` |
| 71 | `operator=(const list&)` / `operator=(tag)` | A/B | [list] 23.3.5.1 | 拷贝赋值 / 移动赋值 | 移动赋值分派：propagate\|\|always_equal → O(1) 窃取；否则逐元素。**不等 allocator 的 tag 移动赋值后源可保留节点**（有效未指定，std 清空；`HUNT-R1-C1-05`，见 §1.7.1） | 基本 | O(n)/O(1) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, ListTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_list_test.cpp:TEST(SeqList, Assignment)`；`unit/container/seq_move_assign_empty_test.cpp:TEST(ContainerMoveAssignEmptySource, ListEmptySourceBecomesEmpty)`；`unit/container/seq_move_assign_empty_test.cpp:TEST(ContainerMoveAssignEmptySource, ListNonEmptySourceStealsAndStaysUsable)` | `[x]` |
| 72 | `assign(n, v)` / `assign(first, last)` | A | [list.modifiers] 23.3.5.5 | 替换内容 | 区间 input/整数分派 | 基本 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Assign)` | `[x]` |
| 73 | `get_allocator()` | A | [list] 23.3.5.1 | — | — | — | — | `unit/container/seq_list_test.cpp:TEST(SeqList, GetAllocator)` | `[x]` |
| 74 | `empty/size/max_size` | A | [list.capacity] 23.3.5.3 | `size()` O(1)（维护计数） | — | 不抛 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, CapacityQueries)` | `[x]` |
| 75 | `front/back`（const 两套） | A | [list.access] 23.3.5.4 | 首/尾引用 | 空容器 UB | 不抛 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, FrontAndBack)` | `[x]` |
| 76 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend` | A | [list.iterators] | 双向迭代器；C++14 的 c/r 形态 | — | 不抛 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, Iterators)` | `[x]` |
| 77 | `insert(pos, v)` / `insert(pos, n, v)` / `insert(pos, first, last)` / `insert(pos, tag)` | A/B | [list.modifiers] 23.3.5.5 | 插入（返回 iterator）；`n==0` 返回 pos | 区间 input 分派；元素逐个拷贝 | 强（单元素）/基本（n>1） | O(n)（n 元素）/O(1)（单元素） | `unit/container/seq_list_test.cpp:TEST(SeqList, InsertVariants)` | `[x]` |
| 78 | `emplace(pos, ...)` 0~8 元 / `emplace_front` / `emplace_back` | B | [list.modifiers] | 原位构造；**非 const 左值实参按非 const 引用转发**（B8，节点内就地构造绑定原对象） | 上限 8 实参；实参混入临时量时整组退回 `const&` 档 | 强 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, EmplaceArityMatrix)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, ListAllEntryPointsBindNonConstReference)` | `[x]` |
| 79 | `erase(pos)` / `erase(first, last)` | A | [list.modifiers] | 单点/区间删除；仅失效被删迭代器 | — | 基本 | O(1)/O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Erase)` | `[x]` |
| 80 | `push_back/push_front`（拷贝 + tag） / `pop_back/pop_front` | A/B | [list.modifiers] | 两端增删；tag 版 C++98 移动载体 | — | 强 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, PushPop)` | `[x]` |
| 81 | `resize(n)` / `resize(n, v)` | A | [list.capacity] | 增删到 n | 默认构造抛异常时回滚已建节点 | 强 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Resize)` | `[x]` |
| 82 | `clear()` | A | [list.modifiers] | 清空并释放节点 | — | 不抛 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Clear)` | `[x]` |
| 83 | `splice(pos, other)` / `splice(pos, other, it)` / `splice(pos, other, first, last)` | A | [list.ops] 23.3.5.6 | 节点转移，**O(1)**、不拷贝/不分配 | 跨容器 / 自身 / 区间边界 | 不抛 | **O(1)**（整表/单元素）；区间 O(距离) | `unit/container/seq_list_test.cpp:TEST(SeqList, Splice)` | `[x]` |
| 84 | `remove(const T&)` / `remove_if(pred)` | A | [list.ops] | 删除相等元素 | 实参为自身元素（addressof 比较）路径 | 随比较 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Remove)` | `[x]` |
| 85 | `unique()` / `unique(pred)` | A | [list.ops] | 删除相邻重复 | 二元谓词；相邻相等边界 | 随比较 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Unique)` | `[x]` |
| 86 | `merge(other)` / `merge(other, comp)` | A | [list.ops] | 归并两个有序链表，O(1) 节点转移 | 空表 / 自合并 | 随比较 | O(n+m) 比较 | `unit/container/seq_list_test.cpp:TEST(SeqList, Merge)`；`unit/container/seq_list_test.cpp:TEST(SeqList, MergeSelfWithComparatorIsNoOp)` | `[x]` |
| 87 | `sort()` / `sort(comp)` | A | [list.ops] | 稳定排序，O(N log N) | 比较次数实测 ~N log N | 随比较 | O(N log N) | `unit/container/seq_list_test.cpp:TEST(SeqList, Sort)` | `[x]` |
| 88 | `reverse()` | A | [list.ops] | O(n) 反转 | — | 不抛 | O(n) | `unit/container/seq_list_test.cpp:TEST(SeqList, Reverse)` | `[x]` |
| 89 | `swap(list&)` / 自由 swap | A | [list.special] | O(1) 交换 | — | 不抛 | O(1) | `unit/container/seq_list_test.cpp:TEST(SeqList, Swap)` | `[x]` |
| 90 | 比较运算 `== != < <= > >=` | A | [list] | 字典序 | 长度不同短路 | 随比较 | O(min(n,m)) | `unit/container/seq_list_test.cpp:TEST(SeqList, Comparisons)` | `[x]` |
| 91 | （**无** `operator[]` / `at` / `data`） | C | [list] 23.3.5 | 链表无随机访问 | 负向证明不提供 | — | — | 负向 `neg_sequence_list_subscript.cpp` | `[x]` |

### 1.5 `forward_list`（`forward_list.hpp`，[forwardlist] 23.3.4）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 92 | 类型别名（前向迭代器） | A | [forwardlist.overview] 23.3.4.1 | — | — | — | — | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, TypeAliases)` | `[x]` |
| 93 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [forwardlist.cons] 23.3.4.2 | 同标准；tag 版 C++98 移动载体 | tag move+alloc 且 allocator 不等时源容器状态（有效未指定；`HUNT-R1-C1-05`，见 §1.7.1） | 强 | O(1)/O(n) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, ForwardListTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Construction)` | `[x]` |
| 94 | `operator=(const forward_list&)` / `operator=(tag)` | A/B | [forwardlist] 23.3.4.1 | 拷贝赋值 / 移动赋值 | 移动赋值：分配器相等走 O(1)，否则 clear+逐元素；**不等 allocator 时源保留元素**（有效未指定，std 清空；`HUNT-R1-C1-05`，见 §1.7.1） | 基本 | O(n)/O(1) | `unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, ForwardListTagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Assignment)`；`unit/container/seq_move_assign_empty_test.cpp:TEST(ContainerMoveAssignEmptySource, ForwardListEmptySourceBecomesEmpty)` | `[x]` |
| 95 | `assign(n, v)` / `assign(first, last)` | A | [forwardlist.modifiers] 23.3.4.4 | 替换内容 | 区间长/短分派（insert_after/erase_after） | 基本 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Assign)` | `[x]` |
| 96 | `get_allocator()` | A | [forwardlist] | — | — | — | — | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, GetAllocator)` | `[x]` |
| 97 | `before_begin()` / `cbefore_begin()` | A | [forwardlist.iterators] 23.3.4.3 | 首前迭代器 | — | 不抛 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, BeforeBegin)` | `[x]` |
| 98 | `begin/end/cbegin/cend` | A | [forwardlist.iterators] | 前向迭代器 | **无 rbegin/rend**（负向证明） | 不抛 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Iterators)` | `[x]` |
| 99 | `empty` / `max_size`（**无 size()**） | A | [forwardlist.capacity] 23.3.4.5 | C++14 标准无 size() | 负向证明不提供 | 不抛 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, CapacityQueries)` | `[x]` |
| 100 | `front()` | A | [forwardlist.access] | 首元素引用 | 空容器 UB | 不抛 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Front)` | `[x]` |
| 101 | `insert_after(pos, v)` / `insert_after(pos, n, v)` / `insert_after(pos, first, last)` / `insert_after(pos, tag)` | A/B | [forwardlist.modifiers] 23.3.4.4 | 在 pos 后插入，返回末元素迭代器（n==0 返回 pos） | 区间 input 分派；**无默认插入 n 重载**（负向） | 强/基本 | O(1)/O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, InsertAfterVariants)` | `[x]` |
| 102 | `emplace_after(pos, ...)` 0~8 元 / `emplace_front` | B | [forwardlist.modifiers] | 原位构造；**非 const 左值实参按非 const 引用转发**（B8，节点内就地构造绑定原对象） | 上限 8 实参；实参混入临时量时整组退回 `const&` 档 | 强 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, EmplaceArityMatrix)`；`unit/container/seq_emplace_nonconst_test.cpp:TEST(SeqEmplaceNonConst, ForwardListEntryPointsBindNonConstReference)` | `[x]` |
| 103 | `erase_after(pos)` / `erase_after(first, last)` | A | [forwardlist.modifiers] | 删除 pos 之后元素/区间 | — | 基本 | O(1)/O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, EraseAfter)` | `[x]` |
| 104 | `push_front`（拷贝 + tag）/ `pop_front` | A/B | [forwardlist.modifiers] | 头部增删 | **无 push_back/pop_back**（负向证明） | 强 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, PushPopFront)` | `[x]` |
| 105 | `resize(n)` / `resize(n, v)` | A | [forwardlist.capacity] | 增删到 n | 默认构造抛异常时回滚已建节点 | 强 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Resize)` | `[x]` |
| 106 | `clear()` | A | [forwardlist.modifiers] | 清空释放节点 | — | 不抛 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Clear)` | `[x]` |
| 107 | `splice_after(pos, other)` / `splice_after(pos, other, it)` / `splice_after(pos, other, first, last)` | A | [forwardlist.ops] 23.3.4.6 | 节点转移，**O(1)**，返回 void | 空表/整表/区间边界（`__end==0` 分支）；**空区间 `last==before_begin` 形态为继承边界，见 §1.7** | 不抛 | **O(1)** | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, SpliceAfterVariants)` | `[x]` |
| 108 | `remove(const T&)` / `remove_if(pred)` | A | [forwardlist.ops] | 删除相等元素 | 实参为自身元素路径 | 随比较 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Remove)` | `[x]` |
| 109 | `unique()` / `unique(pred)` | A | [forwardlist.ops] | 删相邻重复 | 二元谓词 | 随比较 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Unique)` | `[x]` |
| 110 | `merge(other)` / `merge(other, comp)` | A | [forwardlist.ops] | 归并，O(1) 节点转移 | 空表边界 | 随比较 | O(n+m) 比较 | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Merge)` | `[x]` |
| 111 | `sort()` / `sort(comp)` | A | [forwardlist.ops] | 稳定排序 O(N log N) | **比较器抛出 → effects unspecified**（`[forwardlist.ops]` 仅承诺顺序 unspecified）；实现继承 libstdc++：实测可挂死或丢元素+节点泄漏，与 std GCC15 逐 k 一致（`HUNT-R3-B-01`，登记见 §1.7.2） | 随比较（异常时仅顺序 unspecified；见 §1.7.2） | O(N log N) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Sort)` | `[x]` |
| 112 | `reverse()` | A | [forwardlist.ops] | O(n) 反转 | — | 不抛 | O(n) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Reverse)` | `[x]` |
| 113 | `swap(forward_list&)` / 自由 swap | A | [forwardlist.special] | O(1) 交换 | — | 不抛 | O(1) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Swap)` | `[x]` |
| 114 | 比较运算 `== != < <= > >=` | A | [forwardlist] | 字典序 | 长度不同短路 | 随比较 | O(min(n,m)) | `unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Comparisons)` | `[x]` |

### 1.6 跨容器 / C 类（不提供，负向证明）

| # | 接口/用法 | 类 | 依据 | 不提供原因 | 负向用例 | 覆盖 |
|---|---|---|---|---|---|---|
| 115 | `initializer_list` 构造/插入重载 | C | [vector.cons]/[deque.cons] 等 C++11 新增；兼容说明 §6/§13 | C++98 无 initializer_list 语法，不能诚实模拟 | `neg_sequence_vector_initializer_list.cpp` | `[x]` |
| 116 | 非成员 `size/empty/data`（`cxx14::size(v)` 等） | C | C++17 `[container.access]`，超出 C++14 目标 | 兼容说明 §13「C++17 及以后一律排除」 | `neg_sequence_nonmember_size.cpp` | `[x]` |
| 117 | `const_iterator` → `iterator` 隐式转换 | C | [container.requirements] const 正确性 | 标准不提供反向转换 | `neg_sequence_cbegin_const_iterator.cpp` | `[x]` |
| 118 | `deque::reserve()` / `deque::data()` | C | [deque] 23.3.3 未提供 | 与参考实现一致 | `neg_sequence_deque_reserve.cpp` | `[x]` |
| 119 | `list::operator[]` / `at` / `data` | C | [list] 未提供 | 链表无随机访问 | `neg_sequence_list_subscript.cpp` | `[x]` |
| 120 | `forward_list::size()` / `rbegin` / `push_back` | C | [forwardlist] 未提供 | 单向链表标准面 | `neg_sequence_forward_list_size.cpp` / `_rbegin.cpp` / `_push_back.cpp` | `[x]` |
| 121 | `emplace*` 超过 8 元实参 | B（边界） | 兼容说明 §3/§4（0~8 元定长） | 变长模板不可用，第 9 元无重载 | `unit/container/seq_boundaries_test.cpp:TEST(SeqBoundaries, EmplaceArityUpperBoundIsEight)`；负向 `neg_sequence_vector_emplace_back_9_args.cpp` | `[x]` |
| 122 | move-only 元素经拷贝入口插入 | B（边界） | 兼容说明 §3/§4 | C++98 移动必须显式 tag；拷贝入口要求 CopyInsertable | `unit/container/seq_boundaries_test.cpp:TEST(SeqBoundaries, MoveOnlyElementsUseTagEntry)`；负向 `neg_sequence_move_only_element.cpp` | `[x]` |

> **1.1.11 N 类标注**：本表 8 条负向中 N1 = #116–#120（C++14 无该接口或非法用法：非成员 `size/empty/data` 为 C++17、`const_iterator`→`iterator` 非法、`deque` 无 `reserve`/`data`、`list` 无 `operator[]`、`forward_list` 无 `size`/`rbegin`/`push_back`；GCC 6.4 与宿主 C++14 同样拒绝）；N2 = #115（C++98 无 `initializer_list` 语法；替代：数组 + 迭代器范围插入/逐元素 `insert`）、#121（`emplace*` 仅 0~8 元定长；替代：拆成 ≤8 元 + 修改，或先构造值再 `insert(value_type)`/`emplace(value)`）、#122（move-only 元素经拷贝入口；替代：元素类型提供 `T(const cxx14::tag<T>&)` 构造后 `emplace_back(args)` 原位构造或 `push_back(cxx14::move(x))` 走 tag 入口；无 tag 构造的 move-only 类型本库无插入入口，见 §1.10 #142）。逐条判定与替代写法见 §15 与 `docs/验证/1.1.11/container.md` §2/§5。

### 1.7 B 类边界登记（实现继承 / 非标准语义承诺）

> 本库部分实现逐条改造自 GCC 6.4 libstdc++，其中少数**前置条件边缘形态**与
> GCC 实现同源：行为与宿主 libstdc++ 一致，但**不承诺** C++14 标准文字语义。
> 这些边界按宪法口径登记为 B 类（边界近似），测试锁定"实际行为/合法形态"，
> 不用会触发泄漏的形态做回归。

| # | 接口/用法 | 类 | 边界内容 | 与 std 对照（GCC 15 libstdc++） | 测试锁定 |
|---|---|---|---|---|---|
| 123 | `forward_list::splice_after(pos, other, before_first, before_last)`，且 `before_first == before_last == other.before_begin()`（"空区间"的最左形态） | B（继承边界） | `_M_splice_after` 的终止条件 `while (__end && __end->_M_next != __last._M_node)` 在 `__last==before_begin` 时永远无法命中（`__end` 只会向 0 走），退化为 `_M_transfer_after(__b, 0)`：把 **other 整条链表**挂到 pos 后，并让原链表节点不可达（**ASan/LSan 32B、valgrind 32B definitely lost**）；C++14 [forwardlist.ops] 语义上该区间为空 → 应 no-op。 | **与 `std::forward_list`（GCC 15）实测逐字节相同**：同一复现 `x=2 y=0` 且同样 32B 泄漏（`fl_splice_std.cpp`，git 历史归档）→ 上游继承边界，**本库不修**（非本库引入；修复需改实现并偏离上游行为）。 | `unit/container/seq_boundaries_test.cpp:TEST(SeqBoundaries, ForwardListSpliceAfterLegalEmptyRange)` |
| 124 | `deque::shrink_to_fit()`（move-only 元素） | B（文档化降级） | 实现用「临时 vector 逐元素 move_if_noexcept + swap」复刻 GCC 的 `__shrink_to_fit_aux`；元素搬运走**拷贝**语义（`deque.hpp` 文件头约定），因此 move-only 元素调用 `shrink_to_fit()` 硬编译失败；std C++14 该场景合法（MoveInsertable）。 | 与 `std::deque` 对照：`std` 可编译；本库为文档化 B 边界（非缺陷，`x_mo_matrix_compile.cpp -DMO2_DEQ_SHRINK` 锁定）。 | `unit/container/seq_boundaries_test.cpp:TEST(SeqBoundaries, DequeShrinkToFitCopySemantics)` |

| 125 | `max_size()`（全部容器；底层 `new_allocator::max_size`） | B（继承基线口径） | 本库 `allocator::max_size()` 返回 `size_t(-1)/sizeof(_Tp)`（**与 GCC 6.4 `ext/new_allocator.h` 原文一致**，移植保真）；现行 libstdc++ 在容器层按 `PTRDIFF_MAX` 收窄。实测：64 位 `cxx14::vector<int>::max_size()=4611686018427387903` vs `std::vector<int>=2305843009213693951`；32 位 `1073741823` vs `536870911`（前者超过 `difference_type` 可表示上限）；`unordered_map` 口径同为 `SIZE_MAX/sizeof`（4× std）。 | 与 GCC 6.4 基线一致、与 GCC 15 不同；属「忠实移植基线」的继承口径，**本库不修**（改回 `PTRDIFF_MAX` 会偏离改造基底）。风险仅在「`reserve(max_size())` 级真实分配」时可致 iterator 差值溢出（实际触发需先成功分配 >2GB/32 位 >8GB，概率极低）。 | `unit/container/seq_boundaries_test.cpp:TEST(SeqBoundaries, MaxSizeInheritedBaseline)` |
| 126 | `vector` + 用户 final 分配器 | B（继承边界；1.1.7 登记） | `_Vector_impl : public _Tp_alloc_type`（`vector.hpp:609`）未排除 final 类型 → 从 final 分配器派生硬错误（C++14 [class.derived]/1）。 | **与 GCC 6.4 `bits/stl_vector.h:80` 及宿主 libstdc++ 15 实测一致**（同样无法从 final 分配器派生）→ 上游继承边界，本库不修。 | 负向 `tests/negative/container/neg_sequence_vector_final_allocator.cpp`（`NEG-STD: c++14`） |
| 127 | `deque` + 用户 final 分配器 | B（继承边界；1.1.7 登记） | `_Deque_impl : public _Tp_alloc_type`（`deque.hpp:1122`）未排除 final 类型 → 同上硬错误。 | 与 GCC 6.4 `bits/stl_deque.h:548` 及宿主 libstdc++ 15 一致 → 不修。 | 负向 `neg_sequence_deque_final_allocator.cpp` |
| 128 | `list` + 用户 final 分配器 | B（继承边界；1.1.7 登记） | `_List_impl : public _Node_alloc_type`（`list.hpp:528`）未排除 final 类型 → 同上硬错误。 | 与 GCC 6.4 `bits/stl_list.h:324` 及宿主 libstdc++ 15 一致 → 不修。 | 负向 `neg_sequence_list_final_allocator.cpp` |
| 129 | `forward_list` + 用户 final 分配器 | B（继承边界；1.1.7 登记） | `_Fwd_list_impl : public _Node_alloc_type`（`forward_list.hpp:466`）未排除 final 类型 → 同上硬错误。 | 与 GCC 6.4 `bits/forward_list.h:282` 及宿主 libstdc++ 15 一致 → 不修。 | 负向 `neg_sequence_forward_list_final_allocator.cpp` |
| 130 | `list` / `forward_list` + `alignof > 256` 的 over-aligned 元素 | B（继承边界；1.1.8 登记） | 节点元素的就地存储用 `aligned_storage<sizeof(_Tp), alignof(_Tp)>`（`list.hpp:334-335`、`forward_list.hpp:282-283`），本库 `aligned_storage` 只提供 1/2/4/8/16/32/64/128/256 对齐桶 → `alignas(512)` 元素在节点实例化期硬错误（g++：`invalid use of incomplete type`；clang++：`implicit instantiation of undefined template`）。 | **非 GCC 6.4 基线**：GCC 6.4 `__gnu_cxx::__aligned_membuf`/`__aligned_buffer` 经 `__attribute__((aligned))` 无桶上限，标准 [meta.type.synop] 也不设上限；本库受 `aligned_storage` 桶上限约束（与 `type-traits` 契约 #43、`move` 契约 #33 同一边界），按 B 类登记、不冒充 A。 | 负向 `tests/negative/container/neg_sequence_list_over_256_align.cpp`、`neg_sequence_forward_list_over_256_align.cpp`（均 `NEG-STD: c++14`） |
| 131 | `vector` tag 移动插入（`insert(pos, cxx14::move(x))`）在容量富余时 + over-aligned >256 | B（继承边界；1.1.8 登记） | 容量富余（`size() < capacity()`）时该入口走 `_M_insert_aux_arg_spare` 的临时槽 `move_detail::aligned_buffer<_Tp>`（`vector.hpp:4482/4500`）→ 同 1..256 对齐桶硬错误；无富余容量时改走重分配路径（不经临时槽）可正常工作——同一容器随容量状态而异的边界。 | 非 GCC 6.4 基线（GCC 6.4 `vector::insert` 无临时槽；`aligned_buffer` 无桶上限），与 `type-traits` #43 / `move` #33 同源；按 B 类登记，标准要求的 over-aligned vector 支持在 ≤256 对齐下完整成立（见 #132）。 | 负向 `neg_sequence_vector_move_insert_over_256_align.cpp`（`NEG-STD: c++14`） |
| 132 | over-aligned 元素（16/32/64/128/256 对齐）的地址对齐保证（`array`/`vector`/`deque`/`list`/`forward_list`） | B（实现继承/表示；1.1.8 登记） | C++17 前无对齐 `operator new`，本库由 `detail/container/allocator.hpp` 的手工对齐分配路径（`__aligned_default_align()=CXX14_ALIGNOF(long double)`、`__aligned_alloc`/`__aligned_free`，`allocator.hpp:98-126,206-225`）保证 `alignof(T) > alignof(long double)` 类型的元素按 `alignof(T)` 对齐；≤基础对齐的元素走 `::operator new`/`malloc` 自然对齐。容器对象本身只取指针的自然对齐（`alignof(container)==alignof(void*)`，与 `::std` 同名容器一致），不因元素类型变 over-aligned；`array<T,N>` 对齐/大小 = 元素对齐/大小。 | **与 GCC 6.4 设计一致**（GCC 6.4 `new_allocator` 同样无对齐 `operator new` 支持；但其 `aligned_storage` 无桶上限，故 >256 见 #130/#131）。C++14 标准未规定容器对象对齐，本项锁定 libstdc++ 基线口径；元素对齐是 [container.requirements] 与 [basic.align] 的可观察要求。 | `tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp:TEST(ContainerCxx14AlignAttrTls, VectorKeepsOverAlignedElementAlignment)` 等 8 TEST（16/32/64/128/256 五档 + 大 sizeof 元素 + 容器对象对齐） |
| 133 | 标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）公开消费点 | B（不适用登记；1.1.8 登记） | 序列容器公开头 0 处 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`（grep 0；无 `CXX14_NORETURN`/`CXX14_DEPRECATED` 消费点）。`at()` 越界路径调 `detail::container::__throw_out_of_range[_fmt]`，其实现在 error 模块 `detail/error/throw_helpers.hpp:45-76` 标 `CXX14_NORETURN`（C++14 展开 `[[noreturn]]`，模块外、只读）；容器侧仅 `using` 转发。不新增属性声明、不伪造消费点。 | 标准对容器公开接口无属性强制要求（`at` 的可观察契约是越界抛 `std::out_of_range`，实测符合；`noexcept(at)==false` 与 `::std` 一致）；`-Werror -Wall -Wextra -pedantic-errors` 严格档全 TU 零告警。 | `container_cxx14_align_attr_tls_test.cpp:TEST(ContainerCxx14AlignAttrTls, AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean)`；报告 §2 grep 证据 |
| 134 | TLS（`thread_local`/`__thread`）公开 API 与内部载体 | B（不适用登记；1.1.8 登记） | 序列容器公开头 0 处 `thread_local`/`__thread`/TLS 载体（grep 0）；C++14 [container.requirements] 无 TLS 接口，故无公开 API 缺口、不新增公开 TLS API。用户侧 `thread_local` 容器按线程独立（双线程实证；每线程懒构造/线程退出析构由语言保证）；C++98 无 `thread_local`（B，该档不可用）。 | 标准不要求容器提供 TLS 设施；用户侧 `thread_local cxx14::vector/map/array` 与 `::std` 语义一致（各线程独立实例）。 | `container_cxx14_align_attr_tls_test.cpp:TEST(ContainerCxx14AlignAttrTls, UserThreadLocalContainersArePerThread)` |

### 1.7.1 已登记的 A 类语义偏差（不新增契约行；`HUNT-R1-C1` 收口）

> 下列两处是 R1 bug 狩猎确认的「与 C++14 std 可观察差异 / 契约文字不准」，按
> 契约边界登记（不改实现，不新增 §1 行以免扰动既有 `// CONTRACT:` 行号口径）：

- **C1-04 `n > max_size()` 的异常类型**：C++14 [container.requirements] 要求
  `n > max_size()` 时抛 `length_error`。实测 cxx14 `vector<int> v(size_t(-1))` /
  `deque<int> d(size_t(-1))` / `assign(size_t(-1))` 等 fill 构造路径按**真实巨分配**
  由分配器先失败 → `bad_alloc`（std GCC 15 = `length_error`）；`resize/reserve/insert`
  路径已与 std 一致抛 `length_error`。调用方需同时兜底 `length_error` 与 `bad_alloc`
  （ASan 下巨分配会先 `allocation-size-too-big` abort，已用注入式 allocator 规避测试）。
  对应边界登记：#17（vector）、#66（deque）。
- **C1-05 `list`/`forward_list` 的 tag 移动 + 不等有状态 allocator 源状态**：标准只承诺
  源「有效未指定」；std 参考实现在 allocator 扩展 move ctor/assign 会清空源，cxx14 的
  `list`/`forward_list` 在不等 allocator 路径保留源元素（`vector`/`deque` 清空 → 同库内
  不一致）。既有测试已按「有效未指定」文档化（`seq_allocator_test.cpp`），**不判缺陷**；
  对应边界登记：#70（list 构造）、#71（list 赋值）、#93（forward_list 构造）、
  #94（forward_list 赋值）。

### 1.7.2 R3 异常安全边界补记（不新增契约行；`HUNT-R3-B` 收口）

> R3 异常安全狩猎对 17 模块做“第 k 次操作抛异常”注入（13 个矩阵 TU、993 次注入、
> 与 std GCC15 逐注入点对拍），确认唯一缺陷为 `forward_list::sort` 比较器抛出路径，
> 其余均为与 std 一致的标准边界（`r3-b-exceptions.md` §1/§2，工作区归档）。
> 本节只登记、不改库、不改 include 注释，**不新增 §1 契约行**（避免扰动既有
> `// CONTRACT:` 行号口径）；`HUNT-R3-B-01` 不判为移植引入的 A 类差异（与 std 同可观察行为）。

- **`forward_list::sort(comp)` 比较器抛出（`HUNT-R3-B-01`，继承上游 libstdc++，非移植引入）**：
  C++14 `[forwardlist.ops]/28` 只承诺异常时元素顺序 unspecified；实测本库与宿主 std（GCC 15
  libstdc++）**逐 k 完全一致**：6 元素 `{5,3,8,1,9,2}` + 比较器第 k 次调用抛异常时，k=1/2/5
  挂死（进程超时、永不返回）、k=3/4/6 元素丢失（after=5/5/4）、ASan/LSan 报 16B 节点泄漏
  （`_Fwd_list_node`），k=0（首次比较即抛）恰好安全。根因：实现为裸指针自底向上归并排序，
  排序全程直接改写各节点 `_M_next`，容器头只在函数最后一行一次性回接，且**全函数无
  `try/catch`**（`forward_list.hpp` 的 `sort(_Comp)`）；比较器抛出后局部链处于半重构态 →
  节点不可达（元素丢失 + 泄漏）或链首尾成环（迭代器遍历挂死）。
  **契约口径**：比较器抛出时**不承诺元素保持、不承诺不挂死、不承诺不泄漏**；消费方若比较器
  可能抛出，只能按“可放弃该容器（且可接受进程挂起）”使用。**不修**：与 std 可观察行为一致，
  修复需改实现并偏离上游；`unit/container/seq_forward_list_test.cpp:TEST(SeqForwardList, Sort)`
  只锁定正常路径稳定性，不覆盖比较器抛出。
- **`list::sort` 与 `forward_list::sort` 异常安全口径不一致（`HUNT-R3-B-S4`，仅登记）**：
  `list::sort`（无比较器版同构）在排序外层有 `try{...}catch(...){ 逐槽 splice 回接; throw; }`
  的 catch-relink，注释明示“保证基本异常保证（不丢元素、不泄漏）”；`forward_list::sort`
  缺少同等处理 → 同库同名/同类操作异常保证不一致。本次**只登记不修**（修复须改实现并同步
  两模块注释与契约，需与上游行为对齐决策）；消费方**不应把 `list::sort` 的基本保证外推到
  `forward_list::sort`**。

### 1.8 1.1.9 声明/链接/ODR 与默认实参（A 类新增）

> 依据：`接口属性审查范围.md` §6；GCC 6.4 基线 `bits/stl_vector.h`、`bits/stl_deque.h`、`bits/stl_list.h`、
> `bits/forward_list.h`、`bits/stl_array.h`；宿主 libstdc++ 15 对照；完整报告见 `docs/验证/1.1.9/container.md`。
> 序列半区公开头 1.1.9 零改动；以下两行由 2-TU 链接/ODR 测试（`container_cxx14_linkage_test.cpp` + `_tu2.cpp`）
> 与既有正/负向用例锁定。

| # | 接口/用法 | 类 | 标准依据 | 口径 | 边界 / 备注 | 测试锁定 |
|---|---|---|---|---|---|---|
| 135 | 序列半区命名空间/可见性/链接/ODR：公开自由函数（`operator==/!=/</<=/>/>=`、`swap`、`get`）、成员模板（`emplace` 0~8 元、`insert`/`assign` 等）、默认分配器 `cxx14::container::allocator`、`array::get`/`vector::push_back`/`size` 的 inline 实体 | A（1.1.9 审查） | [container.requirements] 23.2；[array] 23.3.2；[vector] 23.3.6；C++14 [basic.def.odr] 3.2；GCC 6.4 `bits/stl_vector.h` 等 | 公开 inline 函数/函数模板/类模板成员在两 TU 各自 odr-use（取址+调用）后：主程序比较函数指针/成员指针相等（单一实体地址）、无重复强符号、无未定义符号；默认分配器为 `cxx14::container::allocator<T>` 同一实体；`array::get`、`vector::push_back/size`、比较运算符、`swap` 均跨 TU 可调用且地址一致 | 无 B 边界：本库全部 inline 定义（无 `extern template`/显式实例化/匿名命名空间）；`detail/container/hashtable_policy.hpp` 的 `__prime_list`（`const` 数组）为内部链接、`__fast_bkt` 为局部 static，均不泄漏为强符号；GCC 6.4 `_Prime_rehash_policy::_M_next_bkt` 在 `src/hashtable_c++0x.cc` 非 inline 定义，本库按 `inline` 头文件实现（header-only 约定） | `tests/cxx14/container/container_cxx14_linkage_test.cpp:TEST(ContainerLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)`、`AddressTableEntriesAreCallableAcrossTus` |
| 136 | 序列半区默认实参与构造签名：`vector(size_type)` / `vector(size_type, const allocator_type&)`、`deque`/`list`/`forward_list` 对应构造、`resize(n)` 与 `resize(n, value)`、`vector(n, value, alloc)`、`insert` 默认实参、`assign(n, value)` 等 | A（1.1.9 审查） | [vector] 23.3.6.2；[deque] 23.3.3.2；[list] 23.3.5.2；[forwardlist] 23.3.4.2；GCC 6.4 C++14 分支（`vector(size_type n, const allocator_type& a = allocator_type())` 等） | 与 GCC 6.4 C++14 分支逐项对齐：`resize(n)` / `resize(n, value)` 为两个重载（`value_type()` 默认实参不暴露第二参数默认形态）；`vector(size_type)` 与 `vector(size_type, allocator)`、`deque`/`list` 同形（`explicit` 保持）；默认实参（`deque(n, value)` 的 `value_type()`、`forward_list(n, alloc)` 等）跨 TU 语义一致（两 TU 构造结果相同、`size`/内容一致）；`vector<bool>::insert(pos, bool = bool())` 默认实参与 GCC 6.4 `stl_bvector.h` 同形 | 无 B 边界：与 GCC 6.4 的差异仅 C++98 兼容分支（GCC C++14 分支已分拆为多载，本库同样分拆）；`vector(size_type n, const allocator_type&)` 与 GCC 6.4 的 `vector(size_type n, const allocator_type& a = allocator_type())` 在 C++14 可观察等价（后者调用 `vector(n, value_type(), a)` 语义） | `tests/cxx14/container/container_cxx14_linkage_test.cpp:TEST(ContainerLinkage, DefaultArgumentsAreConsistentAcrossTus)`；既有 `unit/container/seq_*` 正向与 `neg_sequence_*` 负向 |

### 1.9 1.1.10 类型/成员/模板属性与 GCC 6.4 对拍（A/B 类新增）

> 依据：`接口属性审查范围.md` §7（1.1.10 类型/成员/模板属性专章）；`docs/1.1.10计划书.md`；GCC 6.4 基线
> `bits/stl_vector.h`、`bits/stl_deque.h`、`bits/stl_array.h`、`bits/stl_bvector.h`、`bits/stl_iterator.h`、`bits/c++config.h`；
> 宿主 libstdc++ 15 对照；完整报告见 `docs/验证/1.1.10/container.md`。序列半区公开头仅改 `vector.hpp`（P0-2）。

| # | 接口/用法 | 类 | 标准依据 | 口径 | 边界 / 备注 | 测试锁定 |
|---|---|---|---|---|---|---|
| 137 | `vector<T>::iterator`/`const_iterator` 字面类型与常量构造：默认构造与 `explicit` 单参构造为 `constexpr`（`constexpr vector<int>::iterator it;` / `constexpr iterator it(ptr);` 可常量求值） | A（1.1.10 修复，P0-2） | [vector.overview] 23.3.6；[iterator.requirements] 24.2；GCC 6.4 `bits/stl_iterator.h:757-760`（`__normal_iterator` 默认/`explicit` 构造带 `_GLIBCXX_CONSTEXPR`=C++11 起 `constexpr`；转换构造非 constexpr） | `CXX14_DETAIL_CONSTEXPR` 仅加在 `__normal_iterator` 默认构造与 `explicit` 单参构造（`vector.hpp` 通用与 const 特化共 4 处），转换构造保持非 constexpr；`vector<int>::iterator`/`const_iterator` 在 C++14 下 `is_literal_type`=1、`is_trivially_copyable`=1、`is_standard_layout`=1、`sizeof`=8、`is_default_constructible`=1，与 GCC 6.4/宿主一致；`vector<bool>::iterator`、`deque`/`list`/`forward_list`/`map`/`unordered_*` 迭代器保持非字面类型（GCC 6.4 无 constexpr 构造）；C++98 模式 `CXX14_DETAIL_CONSTEXPR` 为空（无回归） | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, VectorIteratorsAreLiteralAndConstexprConstructible)`；既有 `unit/container/` 迭代器测试 |
| 138 | 序列容器公开类型属性表：`vector`/`deque`/`list`/`forward_list` 的 `is_trivial`/`is_trivially_copyable`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_default_constructible`/`is_copy_constructible`/`sizeof` 与 GCC 6.4 头基线逐项对拍 | A（1.1.10 审查） | [container.requirements] 23.2；[vector.overview] 23.3.6；[deque.overview] 23.3.3；[list.overview] 23.3.5；[forwardlist.overview] 23.3.4；GCC 6.4 `bits/stl_vector.h:360+`、`bits/stl_deque.h:548+`、`bits/stl_list.h:503+`、`bits/forward_list.h:282+`；`-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6` 直测 | `vector<int>`/`deque<int>`/`forward_list<int>`：`0/0/1/0/0/1/1`；`list<int>`：`0/0/1/0/0/1/1`（其布局差异见 #139）；`array<int,3>`：`1/1/1/1/0/1/1`、`sizeof`=12；`array<int,0>`：`1/1/1/1/0/1/1`、`sizeof`=1；`deque`/`vector` `sizeof` 与 GCC 6.4 对拍（容器对象大小属实现定义，按 GCC 6.4 锁定，宿主 libstdc++ 15 若不同不随漂移） | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, SequenceTypeAttributesMatchGcc64Baseline)` |
| 139 | `vector<bool>` 位迭代器/`reference` 与 `list` 标准布局边界：`vector<bool>::iterator`/`const_iterator` 非字面类型；`vector<bool>::reference` 默认构造在 GCC 6.4/本库为真（宿主 libstdc++ 15 为假）；`list<int>` `is_standard_layout`=1、`sizeof`=16（GCC 6.4 为 0/24、宿主为 0/24） | B（1.1.10 登记） | [vector.bool] 23.3.7；C++14 [class.prop] 9；GCC 6.4 `bits/stl_bvector.h:70-78`、`bits/stl_list.h:323-350/503`；宿主 libstdc++ 15 对照 | `vector<bool>::iterator`/`const_iterator`：`is_literal_type`=0、`is_trivially_copyable`=1、`is_standard_layout`=1、`is_default_constructible`=1、`sizeof`=16（与 GCC 6.4/宿主一致）；`vector<bool>::reference`：`is_literal_type`=0、`is_trivially_copyable`=1、`is_standard_layout`=1、`is_trivially_default_constructible`=0、`is_default_constructible`=1（锁 GCC 6.4 `_Bit_reference() noexcept`，宿主 15 移除该默认构造 → 不随宿主漂移、不作标准承诺）；`list<int>`：本库 `_List_node_base` 仅两指针且直接嵌入 `_List_base::_List_impl`（`list.hpp:304/527-531`）→ SL=1、16B；GCC 6.4 `_List_impl` 继承 `_Node_alloc_type` 且含 `_List_node<size_t>` 哨兵 → SL=0、24B；布局/标准布局为可观察表示差异、非接口语义，不修（改布局会破坏节点基类复用/EBO 与既有 ABI），如实登记为 B，标准可观察语义（遍历/size/splice/reverse）不受影响 | `tests/cxx14/container/container_cxx14_type_attrs_test.cpp:TEST(ContainerCxx14TypeAttrs, VectorBoolIteratorAndReferenceBoundaries)`、`ListStandardLayoutBoundaryIsImplementationDefined` |

### 1.10 1.1.11 负向修订 B 类边界登记（C++98 载体决定 / 非标准语义承诺）

> 依据：`docs/1.1.11计划书.md` §3；`接口属性审查范围.md` §7.6；`docs/验证/1.1.11/container.md` §2/§5。
> 本组为负向用例重分类时确认的「C++14 合法但本库 C++98 载体明确不提供」边界（N2）；不新增接口，只登记与替代写法。

| # | 接口/用法 | 类 | 边界内容 | 与 C++14 std / GCC 6.4 对照 | 替代写法 | 测试锁定 |
|---|---|---|---|---|---|---|
| 140 | `array` 右值 `get<I>(array&&)` 直接按值取元素（`int v = cxx14::get<0>(cxx14::move(a));`） | B（tag 载体边界；1.1.11 登记） | `get<0>(const tag<array>&)` 返回 `tag<T>` 载体；`tag<T>` 无隐式值转换（1.1.2 载体设计，见 `move` 契约），不能隐式绑定 `T&&`/`T` 实参 | **非 GCC 6.4 基线**：GCC 6.4 `bits/stl_array.h` 的 `get(array&&)` 返回 `T&&`，`int v = get<0>(std::move(a))` 合法；本库 C++14 下 `cxx14::get<0>(cxx14::move(a))` 返回 `tag<int>`，直接取值编译错 | 直接取元素值写 `cxx14::get<0>(cxx14::move(a)).get()`；或把该 `tag` 送入移动入口（`v.push_back(cxx14::get<0>(cxx14::move(a)))` 等） | `tests/negative/container/neg_container_array_get_rvalue_value.cpp`（`NEG-STD: c++14`） |
| 141 | `array` 右值构造（`cxx14::array<int,3> b(cxx14::move(a));`） | B（tag 载体边界；1.1.11 登记） | `move(array&)` 对类类型不返回副本而返回 `tag<array>`（`move` 契约 `is_trivial_for_move` 显式排除类类型/数组），且本库保持 `array` 聚合性、不提供 `array(tag<array>)` 构造 → 右值构造不成立 | **非 GCC 6.4 基线**：C++14 聚合 `array` 的 `b(std::move(a))` 走隐式移动构造（GCC 6.4/宿主均通过）；本库无该入口 | `array<int,3> b(a);` 拷贝（元素可拷贝时）；move-only 元素的 `array` 不可拷贝/移动构造（B 边界同 1.1.2 B2） | `tests/negative/container/neg_container_array_rvalue_ctor.cpp`（`NEG-STD: c++14`） |
| 142 | move-only 元素 / 无 `tag` 构造类型的裸临时量移动（`v.push_back(PrivCopy())` 等） | B（C++98 无右值引用 / tag 构造 explicit；1.1.11 登记） | C++98 无右值引用，库用 `tag<T>` 表达移动；裸临时量无法打 tag（`move(T&)` 只绑左值），且无 `tag` 构造的 move-only 元素经拷贝入口/`push_back(tag)` 仍要求拷贝构造 → 编译失败；`emplace_back`/`emplace`/`insert` 的扩容路径实例化 `__uninitialized_move_if_noexcept_a`（`vector.hpp:143/162/4568`），对无 `tag` 构造的 move-only 类型同样要求拷贝 → 连空容器 `emplace_back` 亦不可用（`list`/`deque` 的 `emplace_back` 同，探针 `alt_mv_emplace`/`alt_mv_nothrow`） | **非 GCC 6.4 基线**：C++14 `v.push_back(PrivCopy())`、`v.emplace_back(7)` 在 `noexcept` 移动下合法（GCC 6.4 `p3` 探针通过）；本库 move-only 元素必须带 `tag` 构造（探针 `alt_mv_tag` 通过） | ① 元素类型提供 `T(const cxx14::tag<T>&)` 构造：`v.emplace_back(args)` 原位构造或先具名再 `v.push_back(cxx14::move(x))` 均可（实测通过）；② 无 `tag` 构造的 move-only 类型本库不提供插入入口（B 边界）；③ 裸临时量先落具名变量，再按 ①/② 处理 | `tests/negative/container/neg_container_move_only_temporary.cpp`（`NEG-STD: c++14`）；边界探针 `alt_mv_emplace`/`alt_mv_nothrow`/`alt_mv_tag` |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/container/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module container`）。

## 3. 负向测试清单（18 条；全模块 53 条，g++ 15.2 / clang++ 22.1 均 53/53 PASS；1.1.11 修订：55→53，删 2 条 N3 `neg_container_adaptor_detail_not_exported.cpp`、`neg_container_protected_impl_access.cpp`，见 §7/§15）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | initializer_list 不提供 | `neg_sequence_vector_initializer_list.cpp` | `is not a member\|no type named\|does not name a type\|has not been declared` | 编译失败 |
| 2 | 非成员 size 不提供（C++17） | `neg_sequence_nonmember_size.cpp` | `is not a member\|no matching function\|no member named\|has not been declared` | 编译失败 |
| 3 | forward_list 无 size() | `neg_sequence_forward_list_size.cpp` | `has no member named .size.\|no member named .size.\|no matching function` | 编译失败 |
| 4 | deque 无 reserve() | `neg_sequence_deque_reserve.cpp` | `has no member named .reserve.\|no member named .reserve.\|no matching function` | 编译失败 |
| 5 | list 无 operator[] | `neg_sequence_list_subscript.cpp` | `no match for .operator\[\]\|has no member named .operator\|invalid types\|no matching function` | 编译失败 |
| 6 | emplace 9 元超上限（B 类边界） | `neg_sequence_vector_emplace_back_9_args.cpp` | `no matching (function\|member function)\|no match for .call\|no matching function for call` | 编译失败 |
| 7 | move-only 元素拷贝入口被拒 | `neg_sequence_move_only_element.cpp` | `is private\|within this context\|cannot access\|no matching function` | 编译失败 |
| 8 | forward_list 无 rbegin | `neg_sequence_forward_list_rbegin.cpp` | `has no member named .rbegin.\|no member named .rbegin.\|no matching function` | 编译失败 |
| 9 | forward_list 无 push_back | `neg_sequence_forward_list_push_back.cpp` | `has no member named .push_back.\|no member named .push_back.\|no matching function` | 编译失败 |
| 10 | const_iterator 不能反向退化为 iterator | `neg_sequence_cbegin_const_iterator.cpp` | `cannot convert\|no viable conversion\|no matching (function\|constructor)\|conversion from` | 编译失败 |
| 11 | emplace 9 元超上限（deque 带 position 形态；1.0.5 新增） | `neg_sequence_deque_emplace_9_args.cpp` | `no matching (function\|member function)\|no match for .call\|no matching function for call\|too many arguments` | 编译失败 |
| 12 | vector 不支持 final 分配器（B 类边界；1.1.7 新增，与 GCC 6.4 `stl_vector.h:80`/libstdc++ 15 一致） | `neg_sequence_vector_final_allocator.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 13 | deque 不支持 final 分配器（B 类边界；1.1.7 新增，与 GCC 6.4 `stl_deque.h:548`/libstdc++ 15 一致） | `neg_sequence_deque_final_allocator.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 14 | list 不支持 final 分配器（B 类边界；1.1.7 新增，与 GCC 6.4 `stl_list.h:324`/libstdc++ 15 一致） | `neg_sequence_list_final_allocator.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 15 | forward_list 不支持 final 分配器（B 类边界；1.1.7 新增，与 GCC 6.4 `forward_list.h:282`/libstdc++ 15 一致） | `neg_sequence_forward_list_final_allocator.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 16 | list 不支持 >256 对齐元素（B 类边界；1.1.8 新增） | `neg_sequence_list_over_256_align.cpp` | `incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template` | 编译失败 |
| 17 | forward_list 不支持 >256 对齐元素（B 类边界；1.1.8 新增） | `neg_sequence_forward_list_over_256_align.cpp` | 同上（`incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template`） | 编译失败 |
| 18 | vector tag 移动插入（容量富余路径）不支持 >256 对齐元素（B 类边界；1.1.8 新增） | `neg_sequence_vector_move_insert_over_256_align.cpp` | 同上（`incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template`） | 编译失败 |

运行：`python3 tools/run_negative_tests.py --repo . --module container --jobs 4`
实际结果：**总计 53 项，FAIL 0 项**（g++ 15.2 与 clang++ 22.1 均 53/53 PASS；本节序列半区负向 18 条全部编译失败且命中措辞无关正则；1.1.7 的 4 条 final 分配器用例与 1.1.8 的 3 条 >256 对齐用例均为 `NEG-STD: c++14`；1.1.9 的 4 条适配器旁路实参负向与 1.1.10 的 5 条 `{}`/`value_compare` 用例属关联半区 §3 #13-#16；1.1.11 修订后 53 = 本表 18 + 关联半区 §3 表列 21 + 1.0.x 遗留 14，详见 §15 与 `docs/验证/1.1.11/container.md`）。

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module container --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 完成核对清单

- [x] 公开头文件逐个列尽（5 个序列头；`container.hpp` 聚合头由 cxx14 模块契约负责）
- [x] A 类等价验证；B 类边界（tag 移动 / emplace≤8 元 / 跨 std 边界 / 数组聚合初始化 / max_size 基线口径 #125）已登记并测试；C/D 类负向用例
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include，purity gate PASS）
- [x] oracle 双标准差分 1 组（36 用例，无已知差异）
- [x] `tests/negative/container/` 覆盖 C/D 类与禁止用法（37 例，NEG-EXPECT 措辞无关，1.1.6 复跑 37/37 PASS）
- [x] `coverage_report.py --module container --gate`（历史记录：line 100% 3822/3822；branch 100% 1560/1560；1.1.6 以实际门禁输出为准）
- [ ] 每契约簇 mutation KILLED（3 条注入见 §5，实测结果待补）
- [x] `ctest -L cxx14_module_container` 全绿（历史 15/15；1.1.6 当前：unit 36 + std14 2 + regression 15 = 53，以集成实际输出为准）
- [x] `test_purity` 全绿
- [x] 报告说明已覆盖 / 未覆盖（含理由）/ 边界 / 验证证据

---

## 7. 1.0.3 公开面收缩（task-4）

- queue/stack 适配器比较助手命名空间 `container_adaptor_detail` 移入 `detail::container::adaptor`；`queue/stack` 公开成员与比较语义不变。
- 负向锁定：**1.1.11 修订删除**——原 `tests/negative/container/neg_container_adaptor_detail_not_exported.cpp` 锁定旧内部命名空间名 `cxx14::container_adaptor_detail` 不可见，属实现细节（N3，非 C++14 可观察属性）；对外语义（旧助手命名空间不再作为公开面承诺）保留在 §1.3 适配器行、`docs/API分析/api-surface/prune-report.md` 与适配器公开面测试；删除理由与去向见 §15 与 `docs/验证/1.1.11/container.md` §3。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 9. 1.0.5 B 类边界复核（task-26，序列半区）

> 输入：`docs/API分析/api-surface/classification/core.csv` container 模块 B 行 **631** 条；本文件覆盖序列半区 **211** 条（`container-emplace` 176 / `container-tag-rvalue` 35；关联/无序/适配器半区见 `container-associative.md` §9）。逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。
> 计数口径：契约 §1 按**接口族**一行，分类 CSV 按**差异行**一行，二者不是同一计数口径（§1 的 B 行数与 852 不可直接比较）。

| 组 | B 行（本半区） | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `container-emplace` | 176 | keep-B | emplace/emplace_back/emplace_front/emplace_after/emplace(pos,...) 的 C++11 变参 `Args&&...` → **0~8 元定长展开**（C++98 无变参/转发引用）：9 元起硬错；实参混入临时量时整组退回 `const&` 档（B8）；非 const 左值实参按非 const 引用转发 | #40/#43/#63/#78/#102/#121；`unit/container/seq_vector_modifiers_test.cpp:TEST(SeqVector, EmplaceArityMatrix)/(EmplaceBackArityAndZeroCopies)`；`unit/container/seq_emplace_nonconst_test.cpp`（0~8 档 + `ConstLvalueAndTemporaryKeepConstSemantics`）；负向 `neg_sequence_vector_emplace_back_9_args.cpp`（既有）+ **1.0.5 新增** `neg_sequence_deque_emplace_9_args.cpp` |
| `container-tag-rvalue` | 35 | keep-B | 移动构造/赋值、`push_back/push_front(T&&)`、`insert(T&&)`、`merge/splice(T&&)` 等 C++11 右值入口以 `cxx14::tag<T>` 载体提供（调用点须写 `cxx14::move(x)`）；`+alloc` 形态按**运行期 allocator 相等性**分派：相等 O(1) 接管并清空源，不等目标 allocator 逐元素重建后清空源（与 std「有效未指定」可观察状态不同） | #20/#23/#54/#55/#70/#71/#93/#94；`unit/container/seq_allocator_test.cpp:TEST(SeqAllocator, {Vector,Deque,List,ForwardList}TagMovesDispatchOnRuntimeAllocator)`；`unit/container/seq_allocator_propagation_edges_test.cpp`；HUNT-R1-C1-05 |
|（继承边界）| — | keep-B | `emplace* >8 元`、move-only 经拷贝入口、`forward_list::splice_after` 空区间、`deque::shrink_to_fit` move-only、`max_size` 基线口径按既有 #121-#125 保留 | #121-#125；`unit/container/seq_boundaries_test.cpp` 对应 TEST；负向 `neg_sequence_*` 族 |

> 不破坏声明：未改 `include/` 源码；1.0.5 只新增 9 元负向用例把「0~8 定长上限」从文档承诺变成可复现门禁，既有正向/负向断言未改。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本契约范围 **534** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `container-emplace` | 499 | keep-B 499 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `container-tag-rvalue(序列容器)` | 35 | keep-B 30 / fix 5 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。B 边界均为 C++98 语言/载体/元数限制；1.0.5 已把纯抽取 artifact（min/max 两值、default_delete）升级，本契约范围剩余项无诚实升级依据。
- **修复（fix）：本契约范围 5 行（全仓 16 行，其余 11 行见 `container-associative.md` §10）** tag 移动赋值入口——`BUG-108-B-CORE-01`：`include/cxx14/detail/container/allocator.hpp` 三个分配器类补同型拷贝赋值，消除 C++14 消费方严格档 `-Werror=deprecated-copy`（tag 移动赋值路径）；B 边界（tag 载体 + allocator 运行期相等性分派）不变。回归：`b-review/probes/consumer_cxx14_strict.cpp` 修前 FAIL（5 处错误）/ 修后 PASS；永久 C++98 可编译性锚点 `tests/unit/container/allocator_copy_assign_test.cpp`。
- **边界可复现**：`container:emplace_seq`、`container:emplace_assoc`、`container:emplace_forwarding`、`container:kindmix_tag`、`container:tag_move`、`container:transparent`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.7 virtual/override/final 复审补记（task-163）

> 依据：`接口属性审查范围.md` §4；GCC 6.4 基线（顺序容器 EBO 基类均无 `__is_final` 守卫）；
> 宿主 libstdc++ 15 对照。完整报告见 `docs/验证/1.1.7/container.md`。

- **P0 归属（不在本半区）**：`A-CONTAINER-1.1.7-001`（unordered 空 final Hasher/KeyEqual/Allocator 的
  EBO 硬错误）修复在 `detail/container/hashtable_policy.hpp`，契约与负向见 `container-associative.md` §11。
  序列容器公开头（`array/vector/deque/list/forward_list`）无虚函数、无 `override`/`final` 声明点、
  无访问控制变更；`-Wsuggest-override` 告警 0。
- **B 类边界（与 GCC 6.4、libstdc++ 15 一致，不修）**：`vector`/`deque`/`list`/`forward_list` 以分配器为
  EBO 基类且不排除 final 类型；用户 final 分配器在 C++14 档硬错误（4 个 `NEG-STD: c++14` 负向用例锁定）。
  登记见 §1.7 表 #126-#129。
- **C++14 final 用户类型正向能力**：final **比较器**用于 `map/set/multiset`、final **派生容器**
  （`FinalVec final : cxx14::vector<int>`）与 final 比较器用于 `stack/queue/priority_queue` 均与
  `::std::` 对拍通过（`tests/cxx14/container/container_cxx14_final_test.cpp` 6 TEST，g++/clang++ 6/6 PASS）；
  无 final 分配器的顺序容器正向用例（见 §1.7 #129 边界）。
- **C++98/C++11 档**：`override`/`final` 关键字不可用（B 类）；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`
  为空，`CXX14_DETAIL_IS_FINAL` 在 C++98 档回退 0；序列容器语义不变。

> 不破坏声明：未改 §1 A/B/C/D 行；仅更新 §1.7 边界登记、§3 负向清单与本节；源码未改序列容器公开头。

## 12. 1.1.8 标准属性 / 对齐 / TLS 审查补记（task-191）

> 依据：`接口属性审查范围.md` §5；GCC 6.4 基线 `bits/stl_list.h:112`、`bits/stl_tree.h:153`、
> `include/c++/6/type_traits:2031-2052`；宿主 libstdc++ 15 对照。完整报告见 `docs/验证/1.1.8/container.md`。

- **P0 = 0**：序列容器公开头无标准属性消费点、无 TLS 载体、无对齐缺陷；`alignas`/`alignof` 仅经
  T0 `attributes.hpp` 宏间接用于 `detail/container/allocator.hpp`（memory 模块写域，未改）。
- **B 类登记（1.1.8 新增）**：`list`/`forward_list` 的 >256 对齐元素（#130）、`vector` tag 移动插入
  容量富余路径（#131）、over-aligned 元素对齐与容器对象自然对齐（#132）、标准属性零消费点（#133）、
  TLS 无公开 API/无内部载体（#134）；负向用例 #16-#18 均在 C++14 档锁定。
- **与 type-traits/move 边界同源**：`aligned_storage` 1..256 对齐桶上限由 `type-traits` #43 与
  `move` #33 登记；本半区不重复定义，只在容器入口处锁定表现。`vector` 在 ≤256 对齐下所有入口
  （含 reserve 后 tag 移动插入、emplace、insert、resize、erase、shrink_to_fit、拷贝/tag 移动）均保持
  元素对齐；>256 且无富余容量时 `insert(pos, cxx14::move(x))` 走重分配路径可工作（属 #131 边界之外的
  实现细节，不承诺）。
- **正向证据**：`tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp`（11 TEST，g++/clang++
  严格档 11/11 PASS）：vector/deque/list/forward_list/array 五档对齐（16..256）、大 sizeof 元素、
  容器对象对齐（与 `::std` 对拍）、`at()` 越界抛 `std::out_of_range` 与 `noexcept` 规格对拍、
  用户侧 `thread_local` 容器双线程独立性。
- **C++98 档**：无 `alignas`/`alignof`/`thread_local` 语言关键字（B 类，C++14 模式才有该语义面）；
  容器公开接口与 C++98 语义不变。
- **未改库代码**：本轮 0 个库头改动（序列半区公开头与 `detail/container/**` 均未动；`allocator.hpp`
  属 memory 写域且既有 over-aligned 手工对齐路径经实测正确）；`detail/platform/**` 未改。

> 不破坏声明：未改 §1 既有 A/B/C/D 行；仅新增 §1.7 #130-#134、§3 #16-#18、本节与 §0 计数；源码零改动。

## 13. 1.1.9 声明/链接/ODR 与默认实参审查补记（task-217）

> 依据：`接口属性审查范围.md` §6；GCC 6.4 基线 `bits/stl_vector.h`、`bits/stl_deque.h`、`bits/stl_list.h`、
> `bits/forward_list.h`、`bits/stl_array.h`；宿主 libstdc++ 15 对照。完整报告见 `docs/验证/1.1.9/container.md`。

- **P0 = 1（跨半区，见 `container-associative.md` §13）**：适配器分配器扩展构造旁路参数吸收多余实参；序列半区公开头不涉及该修复条款。
- **A 新增（§1.8）**：#135 序列半区命名空间/可见性/链接/ODR（公开自由函数、成员模板、默认分配器跨 TU 单一地址/无重复强符号，2-TU 测试锁定）；#136 默认实参与构造签名（`vector(size_type)`/`deque(size_type, value)`/`list`/`forward_list` 等与 GCC 6.4 C++14 分支逐项对齐；`resize(n)`/`resize(n, v)` 双载、`vector(size_type, allocator)` 双载）。
- **B 类不新增**：序列半区 1.1.9 无新 B 边界；>256 对齐、final 分配器、tag 移动插入、`shrink_to_fit` 等旧边界不变（§1.7 #123-#134）。
- **负向**：序列半区无新增负向；container 负向 46→50（4 条 C++14 适配器旁路实参负向，关联半区 §3 #13）。
- **未改**：序列半区公开头（`array`/`vector`/`deque`/`list`/`forward_list`）0 改动；`container.hpp` 未改；
  `detail/container/{allocator,functional,functional_hash,algorithm,...}.hpp` 归属 memory/functional 写域，未改；
  `detail/platform/**` 未改。

> 不破坏声明：未改 §1.1–§1.6 既有行与 §1.7 #123-#134；仅新增 §1.8 #135-#136、§3 计数行、本节与 §0 计数。

## 14. 1.1.10 类型/成员/模板属性审查补记（task-237）

> 依据：`接口属性审查范围.md` §7（1.1.10 专章）；GCC 6.4 基线 `bits/stl_vector.h`、`bits/stl_deque.h`、
> `bits/stl_list.h`、`bits/stl_array.h`、`bits/stl_bvector.h`、`bits/stl_iterator.h`、`bits/c++config.h`；
> 宿主 libstdc++ 15 对照；报告 `docs/验证/1.1.10/container.md`。

- **P0 = 1（序列半区，P0-2）**：`vector<int>::iterator`/`const_iterator` 非字面类型（GCC 6.4 `__normal_iterator`
  默认构造与 `explicit` 单参构造为 `_GLIBCXX_CONSTEXPR`）；`vector.hpp` 4 处构造补 `CXX14_DETAIL_CONSTEXPR`
  （`vector.hpp:362/364` 通用与 `:513/515` const 特化），转换构造保持非 constexpr（GCC 6.4 同）。
- **A 新增（§1.9）**：#137 vector 迭代器字面类型与常量构造（P0-2 修复）；#138 序列容器公开类型属性表
  与 GCC 6.4 逐项对拍。
- **B 登记**：#139 `vector<bool>` 位迭代器/reference 与 `list<int>` 标准布局边界（`vector<bool>::reference`
  默认构造锁 GCC 6.4；`list` SL=1/16B vs GCC 6.4 0/24B、不修只登记，标准语义不变）。
- **负向**：序列半区无新增负向；container 负向 50→55（5 条均在关联半区 §3 #14-#16：`value_compare`
  构造面 2 条、适配器 `{}` 空花括号 3 条）。
- **未改**：`array`/`deque`/`list`/`forward_list`/`container.hpp` 未改；`vector.hpp` 仅 P0-2 的 4 处 `CXX14_DETAIL_CONSTEXPR`
  与注释；`detail/container/**` 中适配器支撑头 `adaptor_ctor_pass.hpp` 归属容器适配器修复（见 `container-associative.md` §14）；
  `detail/platform/**` 未改。跨模块 `functional/function_objects.hpp` 由 w118b-7 删除 9 个透明特化旧定义（见关联半区 §14）。

> 不破坏声明：未改 §1.1–§1.8 既有行；仅新增 §1.9 #137-#139、§3 计数行、§14 与 §0 计数；1.1.6–1.1.9 既有 A/B/C/D 行零改动。

## 15. 1.1.11 负向测试修订（task-259）

> 依据：`docs/1.1.11计划书.md` §3（N1/N2/N3 判定规则）、`接口属性审查范围.md` §7.6；报告 `docs/验证/1.1.11/container.md`。
> 范围：`tests/negative/container/` 全 55 条逐条重分类；库源码 `include/**` 零改动。

- **重分类结果**：N1 = 41、N2 = 12、N3 = 2（删除）→ 55→53；N3 清零。分类总表（55 行）见报告 §2。
- **N3 删除（2 条）**：`neg_container_adaptor_detail_not_exported.cpp`（锁旧内部命名空间名）、`neg_container_protected_impl_access.cpp`（锁内部成员名 `_M_impl`）——均非 C++14 属性；删除理由/去向见报告 §3 与 §7。
- **N1（41 条）**：C++14 强制无成员/非法用法（`set::operator[]`、const 写穿、`const_iterator`→`iterator`、`forward_list` 无 `size/rbegin/push_back`、`deque` 无 `reserve`、`list` 无 `operator[]`、`priority_queue` 无比较、`value_compare` 保护构造/无默认构造、分配器扩展构造 `_Uses` 约束、显式构造 copy-init、move-only 拷贝入口/拷贝构造、容器无 `operator bool`），或 C++17/20 新增设施在 C++14 基线不存在（`insert_or_assign`/`try_emplace`/`merge`/`extract`/`contains`/非成员 `size`/无序异构查找），或 final 分配器 EBO 基线继承（GCC 6.4 同拒绝）；GCC 6.4 与宿主 std `-std=c++14` 对拍记录见报告 §7。
- **N2（12 条，保留并写替代写法）**：emplace 9 元 3 条（#121）、`initializer_list` 2 条（#115，另见关联半区 #31）、>256 over-aligned 4 条（#130/#131）、`array` 右值 `get` 直接取值 1 条（新增 §1.10 #140）、`array` 右值构造 1 条（新增 §1.10 #141）、move-only 裸临时量 1 条（新增 §1.10 #142）；逐条替代写法见报告 §5 与 §1.10。
- **未发现「本应支持却被负向锁定」的 C++14 接口**：`array` 右值 `get` 锁的是 `tag<T>` 无隐式值转换（1.1.2 ref 轮次已定 B 载体边界，非 C1）；直线值承载（`get<0>(move(a)).get()`）与移动入口可用，不删除负向。
- **契约同步**：§0 测试目录/完成状态/判定口径/计数（负向 55→53、契约 139→142 行、B +3）；§1.1 #11 边界补右值 `get` 注记；§1.6 N 类注记；新增 §1.10 #140-#142；§3 标题与运行说明（53 条、53/53）；§7 N3 删除说明；本 §15。
- **验证**：`run_negative_tests.py --module container` 53/53（g++/clang++）；`check_contract_refs.py --module container` 6 项 PASS（A/B 契约行 159、B 边界行 18、标记 328/36 文件）；`test_purity.py --gate` 16/16；`git diff --check` 干净；相关 ctest 全绿。真实输出见 `docs/验证/1.1.11/container.md` §7。

> 不破坏声明：未改库源码；未改 §1.1–§1.9 既有 A/B/C/D 行（仅 #11 “边界/近似”列补注记）；§1.7 既有 B 行零删除；唯一计数变化为新增 §1.10 #140-#142（B 24→27、共 139→142）与负向 55→53（N3 删除 2 条）。
