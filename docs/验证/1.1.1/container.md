# 1.1.1 container：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | container（公开头 17 个：聚合头 `container.hpp` + 14 容器 + 3 适配器；私有支撑层 `include/cxx14/detail/container/**` 不在本轮写范围，仅作阅读对照） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/container` / `ver111/container`（基于 1.1.0 `11c465f3` 新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/stl_vector.h`、`bits/stl_bvector.h`、`bits/stl_deque.h`、`bits/stl_list.h`、`bits/forward_list.h`、`bits/stl_map.h`、`bits/stl_set.h`、`bits/stl_multimap.h`、`bits/stl_multiset.h`、`bits/unordered_map.h`、`bits/unordered_set.h`、`bits/stl_stack.h`、`bits/stl_queue.h`、`array` |
| 审计维度 | const 成员函数、const/non-const 重载对与返回类型、const 对象/const 引用 API 可用性、const_iterator 单向性、const 传播（写穿必须失败）、volatile 成员函数、mutable 数据成员、`get<N>(const array&)`；并登记本轮顺带核对的 noexcept/constexpr 载体属性 |
| 结论 | **P0 = 0**（const 对象 API / const 重载 / 返回类型 const 正确性全部与 GCC 6.4 一致；无 const 传播错位、无 const_iterator 退化、无 const 重载缺失）；P1 = 3 类（noexcept 族、array constexpr 载体、`vector<bool>::reference` 平凡拷贝构造载体）；P2 = 1（const/volatile 专项测试缺口 → 本轮补） |
| 测试 | 新增 `tests/unit/container/const_volatile_mutable_test.cpp`（10 TEST）；新增负向用例 3 个（`tests/negative/container/neg_const_*.cpp`） |
| 源码改动 | **无**（`include/cxx14/container/**` 未修改：P0 = 0，不做破坏 C++14 合法形态或 triviality 的伪修复） |
| 结果 | container 单元 **32/32 PASS**（新增 TU 10/10）；全量 ctest **248/248 PASS**；container 负向 **25/25 PASS**（新增 3 项）；test_purity 8/8、contract 6/6、include 粒度 / license / layer 全绿 |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象 / const API 不可用一律 P0**）、可编译但 const 传播错误（const 对象可被写）、const 重载缺失或返回类型丢失 const、const_iterator 退化为可变迭代器。
  - **P1**：C++98 不可精确表达的属性/载体近似（noexcept、constexpr、平凡性载体），已有文档化载体且有等价可用形态 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性（如容器无 `mutable` 数据成员、无 volatile 成员函数）。
- **对照方式（三轨）**
  1. **C++14 语言模式对拍**：同一探针以 `-std=c++14 -I include`（cxx14）与 `-std=c++14`（宿主 std）对照，逐项比较可编译性/返回类型/`noexcept`/trait 值；
  2. **C++98 目标档压测**：同一探针以 `-std=c++98 -I include`（g++-4.8 / g++-15）验证库实际目标档；
  3. **负向/反向**：const 对象写穿、const 对象修改器、const map `operator[]` 等必须编译失败，落 `tests/negative/container/`。
- **探针位置**（只读审计资产，桌面 tmp、不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/container111/run_const_matrix.py`（299 case：const 对象只读 API / 负向 const 修改器 / 返回类型）
  - `.../run_const_matrix2.py`（366 case：const 对象只读 API 扩展 + 非 const 返回类型 + 局部迭代器）
  - `.../run_const_matrix3.py`（113 case：返回类型 const 性的行为化探针——绑定/写穿/单向性）
  - `.../cases4`（60 case：const 对象比较/拷贝/allocator-extended 构造）、`cases5`（24 case：临时量/const 实参绑定）、`cases6`（54 case：4 无序容器 + multi 关联容器 const API）
  - `.../results_const*.json`、`cases*/`（逐 case 生成的 TU 与各编译器结果）
  - `/tmp/p1probe.cpp` + `/tmp/p1std.txt`、`/tmp/p1cxx.txt`（noexcept/triviality 载体对拍，§5）
  - `/tmp/cxprobe.cpp`（array constexpr 载体对拍，§5）

> 探针实现备注：C++98 无 `decltype`，且 GNU `__typeof__` 对左值表达式**丢失引用**，
> 不能用来精确比较 `const_reference`；因此返回类型检查分两轨：
> ① 值返回类型用 `__typeof__` + `is_same`；② 引用返回类型用**行为化探针**
> （能否绑定 `T&`、能否写穿、`&x` 能否赋给 `T*`）与**成员函数指针目标类型选择重载**
> （测试 TU 内直接写 `typedef C::const_reference (C::*)(C::size_type) const;`
> 并取 `&C::operator[]`）——这两轨都不依赖 C++11 语法。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 const 对象/const API 不可用、const 重载缺失、返回类型丢失 const、const 传播错误；container 的 const 面与 GCC 6.4 逐项一致（§3/§4） |
| P1 | 3 类 | ① **noexcept 族**：非 vector 容器的 const 只读成员（`size/empty/front/data/operator[]` 等）无 `noexcept`/`throw()`（vector/vector<bool> 因沿用 GCC C++98 分支的 `throw()` 而部分对齐），`noexcept(...)` std=1 / cxx14=0（§5-1）；② **`array` 的 constexpr 成员**：C++14 `array::operator[]/size/empty/front/back/data/begin/end…` 为 constexpr，cxx14 无 constexpr 载体（§5-2）；③ **`vector<bool>::reference` 平凡拷贝构造载体**：显式声明拷贝构造使 `is_trivially_copy_constructible` std=1 / cxx14=0（§5-3，归属 `=default/trivial` 族后续轮次） |
| P2 | 1 | const/volatile 专项测试缺口：既有单测仅零散覆盖 const 对象（`assoc_contract_test.cpp` 一处、`seq_vector_test.cpp` 一处），负向用例无 const 对象写穿/修改器 → **本轮补**（§6） |
| B 边界（保持） | 3 类 | ① `noexcept`/`constexpr` 等纯语法属性不模拟（既有文档化 B 类边界，契约 §9 keep-B）；② `vector<bool>::reference` 安全代理载体；③ C++14 `array` 右值 `get` 重载不提供（C 类，负向已固化，非本轮 const 维度） |
| N/A | 3 | volatile 成员函数（C++14 容器公开面为 0，cxx14 亦为 0）；`mutable` 数据成员（两侧公开容器均为 0）；ref-qualified 成员（C++14 容器公开面无 `&`/`&&` 限定成员） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P1** = 属性/载体登记；**N/A** = C++14 公开面无此属性；**B** = 既有登记边界。

### 3.1 const 对象/const 引用 API（正面对拍矩阵）

逐容器构造 `const C&`，调用 C++14 要求的全部只读 API；std（g++-15 -std=c++14）为期望，cxx14 在
`-std=c++98`（g++-4.8 / g++-15）与 `-std=c++14` 三档逐项对拍。

| # | 容器 | const 对象只读 API（全部实测可用） | 等级 | 证据 |
|---|---|---|---|---|
| 1 | `vector<T>` / `vector<bool>` | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`size/max_size/empty/capacity`、`operator[]`、`at`、`front/back/data`、`get_allocator` | A | `run_const_matrix.py` case `constobj_vector_*`/`constobj_vectorbool_*`；`const_volatile_mutable_test.cpp` `VectorConstObjectReads` |
| 2 | `deque<T>` | 同上（无 `capacity/data`） | A | `constobj_deque_*`；`SequenceConstObjectReads` |
| 3 | `list<T>` | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`size/max_size/empty`、`front/back`、`get_allocator` | A | `constobj_list_*`；`SequenceConstObjectReads` |
| 4 | `forward_list<T>` | `begin/end/cbegin/cend/before_begin/cbefore_begin`、`max_size/empty`、`front`、`get_allocator` | A | `constobj_forwardlist_*`；`SequenceConstObjectReads` |
| 5 | `array<T,N>` | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`size/max_size/empty`、`operator[]`、`at`、`front/back/data`、`get<N>(const array&)`、`tuple_size` | A | `constobj_array_*`、`const_get_array`；`ArrayConstObjectReads` |
| 6 | `map` | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`size/max_size/empty`、`at`、`find/count/equal_range/lower_bound/upper_bound`、`key_comp/value_comp`、`get_allocator` | A | `constobj_map_*`；`AssociativeConstObjectReads` |
| 7 | `multimap` / `multiset` / `set` | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`size/max_size/empty`、`find/count/equal_range/lower_bound/upper_bound`、`key_comp/value_comp`、`get_allocator` | A | `constobj_{multimap,multiset,set}_*`；`AssociativeConstObjectReads` |
| 8 | `unordered_map/multimap/set/multiset` | `begin/end/cbegin/cend`、`size/max_size/empty`、`find/count/equal_range`、`bucket_count/max_bucket_count/bucket_size/bucket`、`load_factor/max_load_factor`、`hash_function/key_eq`、`begin(n)/end(n)/cbegin(n)/cend(n)`、`get_allocator`、`at`（map 族） | A | `constobj_unordered_*`、`c2const_localtype_*`、`cases6`；`UnorderedConstObjectReads` |
| 9 | `stack` / `queue` / `priority_queue` | `top` / `front/back`、`size/empty` | A | `constobj_{stack,queue,priority_queue}_*`；`AdapterConstObjectReads` |

### 3.2 const / non-const 重载对与返回类型精确性

C++98 无 `decltype`，用「成员函数指针目标类型选择重载」在编译期锁死（任一缺失/返回类型错误即编译失败，见
测试 TU 的 `const_overload_*_checks`），并用行为化探针验证可写性。

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 10 | `vector`：`begin()` const 返回 `const_iterator`；非 const 返回 `iterator` | 成对 const 重载 | 一致 | A | `const_overload_pair_checks`；`run_const_matrix.py` `consttype_vector_v_begin` |
| 11 | `operator[]`/`at`/`front`/`back`：const 返回 `const_reference`，非 const 返回 `reference` | 成对 | 一致 | A | 同上；`cases3` `c3const_vector_ref_*`（const 结果不能绑定 `int&`/`int*`，非 const 可） |
| 12 | `data()`：const 返回 `const_pointer`，非 const 返回 `pointer` | 成对 | 一致 | A | `consttype_vector_v_data`；`cases3` `ref_data_mutptr` |
| 13 | `rbegin/rend/crbegin/crend` 返回类型 | const → `const_reverse_iterator` | 一致 | A | `consttype_vector_v_rbegin`；`const_overload_pair_checks` |
| 14 | 关联容器 `find/count/equal_range/lower_bound/upper_bound` const 返回 `const_iterator`/`pair<const_iterator,const_iterator>` | 成对 const 重载 | 一致 | A | `consttype_map_v_find(0`、`..._equal_range(0`；`const_overload_checks_assoc` |
| 15 | `map::at` const 返回 `const mapped_type&`；`map::operator[]` 无 const 重载 | 见 [map.access] | 一致 | A | `cases3` map `at_mutptr`/`neg`；`neg_const_associative_object_subscript.cpp` |
| 16 | `unordered_*` 局部迭代器：const 返回 `const_local_iterator`，非 const 返回 `local_iterator` | 成对 | 一致 | A | `const_overload_checks_unordered`；`cases6` |
| 17 | 适配器 `top/front/back` const 返回 `const_reference` | 是 | 一致 | A | `const_overload_checks_adapter`；`cases3` `c3const_stack_top_mutptr`（绑定 `int*` 必须失败） |
| 18 | `get_allocator() const` / `key_comp() const` / `value_comp() const` / `hash_function() const` / `key_eq() const` | const 成员 | 一致 | A | `const_overload_checks_assoc`/`_unordered`；§3.1 |
| 19 | const 对象只读 API 不改变容器状态 | 无副作用 | 一致（重复只读后 size/元素不变） | A | `ConstReadsDoNotMutateState` |

### 3.3 const_iterator 单向性 / 代理 / 比较 / 拷贝

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 20 | `iterator` → `const_iterator` 隐式转换 | 允许（单向） | 一致 | A | `impl_iter_to_constiter`；`ConstIteratorTypesAndConversions` |
| 21 | `const_iterator` → `iterator` 隐式转换 | **禁止** | 一致（校验在实例化处失败；GCC 同源实现） | A | `const_it_assign_reject_vector`（g++-15 双向 REJECT）；既有 `neg_sequence_cbegin_const_iterator.cpp` |
| 22 | `cbegin()/cend()` 在非 const 容器上也返回 `const_iterator` | 是 | 一致 | A | `cases3` `iter_from_cbegin`（赋给 `iterator` 必须失败）；`Cases3`/测试 TU |
| 23 | `vector<bool>::reference` 的 `operator bool()` 为**隐式**转换（非 explicit） | C++14 std 即隐式（`_Bit_reference`） | 一致（`operator bool() const throw()`，隐式） | A | `safe_vbool_*`（`bool b = v[0]`、`int i = v[0]` 两侧均 ACCEPT）；`ConstIteratorTypesAndConversions` |
| 24 | `vector<bool>` const 对象 `operator[]/at/front/back` 返回 `bool` 值；不可写穿 | `const_reference = bool` | 一致 | A | `consttype_vectorbool_*`；`cases3` `c3const_vectorbool_sub_write`（REJECT）/ `c3nonconst_vectorbool_sub_write`（ACCEPT） |
| 25 | const 对象拷贝构造 / 拷贝赋值 / 比较（`== != < <= > >=` / array `get`） | 取 `const&` | 一致 | A | `cases4`（60 case 全 0 差异）；`ConstObjectCopyCompareAllocator` |
| 26 | const 对象的 allocator-extended 构造（`C(const C&, const Alloc&)`） | 取 `const C&` | 一致（用 `C::allocator_type` 实测；**附注**：container 模块默认分配器是 `cxx14::container::allocator`，公开 `cxx14::allocator` 属 memory 模块，不在本模块头内） | A | `cases4` `b4_extalloc_*`；`cases5` |

### 3.4 const 传递/负向（const 对象不得修改）

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 27 | const 对象调用修改器：`clear/push_back/pop_back/resize/reserve/shrink_to_fit/assign/insert/erase/swap/flip/sort/merge/splice/remove/rehash/reserve/max_load_factor`（15 类容器 × 全部修改器，178 case） | 全部 REJECT | 全部 REJECT（一致） | A | `run_const_matrix2.py` `c2constneg_*`（178 case，std vs cxx14 三档全同）；`neg_const_sequence_object_mutator.cpp` |
| 28 | 经 const 重载写穿：`cv[0]=`、`cv.at(0)=`、`cv.front()=`、`*cv.begin()=`、`v.find(k)->second=` | 全部 REJECT | 全部 REJECT | A | `run_const_matrix.py` `constneg_*`；`neg_const_object_write_through_reference.cpp` |
| 29 | const `map` 上 `operator[]` | 无该重载（REJECT） | 一致 | A | `neg_const_associative_object_subscript.cpp`；`constneg_map_*` |

### 3.5 volatile / mutable / ref 限定

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 30 | volatile 成员函数 | C++14 容器公开面**无** volatile 成员函数 | `grep -c volatile include/cxx14/container/*.hpp` = **0**（全模块） | N/A（一致） | grep；`run_const_matrix.py` `volatile_obj_*`（`volatile C v; v.size()` 两侧均 REJECT） |
| 31 | `mutable` 数据成员 | C++14 公开容器类型无 `mutable` 数据成员 | `grep -c mutable include/cxx14/container/*.hpp` = **0** | N/A（一致） | grep |
| 32 | ref-qualified 成员（`&`/`&&`） | C++14 容器公开面无 ref-qualified 成员函数（右值形态由 `&&` 形参/重载表达，不是 ref 限定） | 无 ref 限定成员；右值入口以 `tag<T>` 载体表达（既有 B 类边界） | N/A / B | 源码对照；契约 `container-tag-rvalue` |
| 33 | `const volatile` 对象 | C++14 不要求可用（调用非 cv 成员非法） | 一致（`const volatile C v; v.size()` 两侧均 REJECT） | N/A（一致） | `run_const_matrix.py` |

## 4. P0 判定依据

- **const 对象 API 完整性**：14 个容器 + 3 个适配器在 `const C&` 视角下可调用 C++14 要求的全部只读 API（§3.1，约 900 个编译探针 0 差异）。
- **const 重载对**：`begin/end/cbegin/cend/rbegin/rend/crbegin/crend/operator[]/at/front/back/data/find/count/equal_range/lower_bound/upper_bound/key_comp/value_comp/hash_function/key_eq/bucket*/load_factor/局部迭代器/get_allocator/top/front/back` 的 const 重载均存在，且返回类型为 `const_iterator`/`const_reference`/`const_pointer`/`const_reverse_iterator`/`const_local_iterator`（测试 TU 以成员函数指针在编译期锁死，§3.2）。
- **const 传播**：const 对象写穿（`cv[0]=`、`*cv.begin()=`、`const map operator[]`）与全部修改器调用均编译失败（§3.4，178+ 负向 case + 3 个仓库负向用例）。
- **const_iterator 单向性**：`iterator → const_iterator` 可隐式，反向不可（§3.3）。
- **volatile / mutable**：C++14 容器公开面无 volatile 成员函数、无 mutable 数据成员；cxx14 同为 0 命中，volatile 对象调用在两侧均非法（§3.5）。
- **结论：P0 = 0，`include/cxx14/container/**` 无需修改。**

### 4.1 为什么不把「`vector<bool>::reference` 的隐式 bool」误判为缺陷

GCC 6.4 C++14 的 `_Bit_reference::operator bool()` 本身就是**隐式**（非 `explicit`）转换；
`bool b = v[0]`、`int i = v[0]` 在 std 与 cxx14 均合法（`safe_vbool_*` 探针三档全 ACCEPT），
属 A 等价，不是 safe-bool 边界。真正的 safe-bool（`explicit operator bool`）域是 smart_ptr/error
等模块，不在容器公开面。

## 5. P1 登记（本轮未改）

### 5.1 noexcept 族（P1，属性元数据）

| API（const 只读） | GCC 6.4 | cxx14 | 证据 |
|---|---|---|---|
| `array::size()/empty()/front()/back()/data()/operator[]` const | `noexcept`（`array` 头，C++14 分支） | 无 | `noexcept((*(const array<int,3>*)0)[0])`：std=1 / cxx14=0 |
| `list::size()/empty()/front()` const | `noexcept`（GCC 6.4 隐含 `_GLIBCXX_NOEXCEPT`） | 无 | std=1 / cxx14=0 |
| `deque::size()/operator[]` const | `noexcept` | 无 | std=1 / cxx14=0 |
| `map::size()` const、`set::size()` const、`unordered_*::size()` const | `noexcept` | 无 | std=1 / cxx14=0 |
| `vector::size()/empty()/operator[]/front()/data()` const | `noexcept` | 有 `throw()` 近似 | std=1 / cxx14=1（对齐，不列 P1） |
| `vector<bool>::size()` const | `noexcept` | `throw()` 近似 | std=1 / cxx14=1 |

> 说明：非 vector 容器沿用 GCC 6.4 **C++98 分支**（无 `_GLIBCXX_NOEXCEPT` 展开）的写法，
> 属既有文档化边界「noexcept 等纯语法差异不模拟」（契约 §9 keep-B、`global-noexcept-artifact`
> 158 行 A 类表示差异）。C++98 目标档不可表达 `noexcept`，本轮不伪加 `throw()`：
> 对可抛实现强加 `throw()` 会改变异常终止语义（例如自定义比较器/分配器可抛），风险大于收益。
> 与 trait 的一致性：`is_nothrow_*` 族在 C++98 档本就有「移动即拷贝」文档化近似（契约 §7 #14），
> 容器类型上的 `is_nothrow_move_constructible` 差异与该边界同源，未发现新的 trait 矛盾。

### 5.2 `array` 的 constexpr 成员（P1/载体）

| 场景 | C++14（GCC 6.4） | cxx14 | 证据 |
|---|---|---|---|
| `constexpr int x = a[0];`（`constexpr array`） | 合法（`array::operator[] const` 为 constexpr） | `constexpr` 不可表达：C++98 档语法错误；C++14 语言模式报 `call to non-constexpr function operator[]` | `/tmp/cxprobe.cpp`：std ACCEPT / cxx14 C++14-mode REJECT / C++98 REJECT |
| `constexpr a.size()` | constexpr | 非 constexpr | 同上 |

> 归属既有「容器级 constexpr 求值不提供（C 类，`vector.hpp`/`array.hpp` 文件头已登记）」边界；
> 本轮 const 维度不修（修需 C++14 值计算载体，超出 1.1.1 第一轮范围）。

### 5.3 `vector<bool>::reference` 平凡拷贝构造载体（P1，归属 =default/trivial 族）

| trait | GCC 6.4 | cxx14 | 证据 |
|---|---|---|---|
| `is_trivially_copy_constructible<vector<bool>::reference>` | 1（C++11 分支隐式拷贝构造） | **0**（`vector.hpp` 显式声明 `_Bit_reference(const _Bit_reference&) throw()`） | `/tmp/p1probe.cpp` std=1 / cxx14=0 |
| `is_trivially_copyable<vector<bool>::reference>` | 0（拷贝赋值用户提供） | 0 | 相同 |
| `is_trivially_copy_constructible<vector<bool>::const_iterator>` | 1 | 1 | 相同 |

> 显式拷贝构造是为 `-Wdeprecated-copy-with-user-provided-copy`（C++11+ 头文件 0 告警）而加，
> **语义等价、const 面无关**；仅 triviality 元数据差异，归属 1.1.1 的 `=default/trivial` 轮次，
> 本轮不改（改需按标准档分档生成声明，避免破坏新标准模式 0 告警）。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | container 的 const/volatile 专项测试缺口：既有单测仅 `assoc_contract_test.cpp`/`seq_vector_test.cpp` 各一处 const 对象使用，且负向用例无「const 对象写穿 / const 对象修改器 / const map operator[]」 | **本轮修复**：新增 `tests/unit/container/const_volatile_mutable_test.cpp`（10 TEST，纯 C++98，GLOB 自动注册）+ 3 个负向用例（§7） |
| P2-2 | 契约文档未登记「非 vector 容器 const 只读成员无 noexcept」与「array constexpr 成员未提供」的对照细节 | 写范围外（`docs/test-contract/`），记录于 §5 供后续契约修订；本轮不改契约 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/container/const_volatile_mutable_test.cpp` | 新增 | const/volatile/mutable 专项测试（10 TEST）：const 对象全 API、const/non-const 重载返回类型（成员函数指针编译期锁死）、const_iterator 单向性、const 拷贝/比较、只读无副作用 |
| `tests/negative/container/neg_const_sequence_object_mutator.cpp` | 新增 | const 序列容器调用 `push_back` 必须编译失败 |
| `tests/negative/container/neg_const_associative_object_subscript.cpp` | 新增 | const `map` 上 `operator[]` 必须编译失败 |
| `tests/negative/container/neg_const_object_write_through_reference.cpp` | 新增 | 经 const `operator[]` 返回的 `const_reference` 写穿必须编译失败 |
| `docs/验证/1.1.1/container.md` | 新增 | 本报告 |

`include/cxx14/container/**` **无源码改动**：P0 = 0。未触碰其他模块、未改契约/CI/版本号。

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-111-container-build`
（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `cmake --build . -j4`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| container 单元 | `ctest -R unit_container --output-on-failure` | **32/32 PASS**（新增 TU 10/10） |
| 全量单元+集成+回归+std14 | `ctest` | **248/248 PASS** |
| container 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4` | **25/25 PASS**（新增 3/3） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module container --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module container` | 6 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（854 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=762 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |

## 9. 复现（关键探针）

```sh
# 探针资产目录（桌面 tmp，只读审计，不入库）
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/container111

# 1) const 对象 API / const 重载 / 负向修改器矩阵（std C++14 vs cxx14 C++98×2 + C++14）
python3 $P/run_const_matrix.py        # 299 case
python3 $P/run_const_matrix2.py       # 366 case
python3 $P/run_const_matrix3.py       # 113 case（返回类型 const 性的行为化探针）

# 2) noexcept / triviality 载体对拍（std 与 cxx14 各跑一遍后 diff）
g++-15 -std=c++14 -w /tmp/p1probe.cpp -o /tmp/p1std && /tmp/p1std > /tmp/p1std.txt
g++-15 -std=c++14 -w -I include -DCXX14_SIDE /tmp/p1probe.cpp -o /tmp/p1cxx && /tmp/p1cxx > /tmp/p1cxx.txt
diff -y /tmp/p1std.txt /tmp/p1cxx.txt

# 3) array constexpr 载体
g++-15 -std=c++14 -w /tmp/cxprobe.cpp                       # std：ACCEPT
g++-15 -std=c++14 -w -I include -DCXX14_SIDE /tmp/cxprobe.cpp  # cxx14：REJECT（非 constexpr）
```

## 10. 复验记录（本轮执行）

| 检查 | 结果 |
|---|---|
| 全量 ctest | 248/248 PASS（0 failed） |
| container 单元 32 项（含新增 const TU） | 32/32 PASS |
| container 负向 25 项（含新增 3 项） | 25/25 PASS |
| 探针矩阵 299+366+113+60+24+54 case | 0 语义差异（差异全部为探针自身在 C++98 下的语法不可表达或已修正的探针缺陷） |
| gates（purity/contract/includes/license/layer） | 全绿 |
