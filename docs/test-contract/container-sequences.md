# container 序列容器半区契约（vector / vector&lt;bool&gt; / deque / list / forward_list / array）

> 任务：task-93「测试重写 · container 序列容器半区」（从 task-49 拆出并行）。
> 关联容器/无序/adapters 半区见 `container-associative.md`（task-49 主笔），两份
> 由 lead 汇总为 `container.md`。填写规则见 [`README.md`](README.md)，测试规范见
> [`../test-spec.md`](../test-spec.md)。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `container`（聚合头 `#include <cxx14/container/container.hpp>`） |
| 本文件范围 | 序列容器公开头 5 个：`array.hpp`、`vector.hpp`（含 `vector<bool>`）、`deque.hpp`、`list.hpp`、`forward_list.hpp` |
| 标准依据 | C++14 `[container.requirements]` 23.2；`[array]` 23.3.2；`[deque]` 23.3.3；`[forwardlist]` 23.3.4；`[list]` 23.3.5；`[vector]` 23.3.6；`[vector.bool]` 23.3.7；cppreference C++14 对应页面；GCC 5.4/7.5 libstdc++ 公开头 |
| 测试目录 | `tests/unit/container/sequence_*.cpp`（19 个 TU / 150 TEST）、`tests/unit/container/oracle/`（双标准差分）、`tests/negative/container/neg_sequence_*.cpp`（10 个负向用例） |
| 分差依据 | `docs/cxx14差分-02-STL.md` §2；`docs/cxx14模拟-02-STL.md` §2/§5/§6；`docs/cxx14兼容说明.md` §3/§6 |
| 负责任务 | task-93 / 分支 `feat/test-container-seq` |
| 完成状态 | 进行中：接口契约表/负向/oracle/复杂度/mutation 已交付；覆盖率见 §4（未达 100%，剩余行/分支已逐条列明原因与后续计划）。**v7.7.0 计数冻结：序列 TU 19 / TEST 150（集成树 HEAD 实测）；A-011 已修（序列容器 tag 移动赋值 allocator 分派，见 §1 #23 与 §6）** |
| 判定口径 | **A** = 与 C++14 std 语义等价；**B** = 有边界近似（写明边界）；**C** = C++98 不可诚实模拟（不提供）；**D** = 标准已废弃/移除（不提供）。C/D 类用负向测试证明「真的没有」 |

## 1. 接口契约表

> 测试证据列：`TU:TEST` 形式；`[x]` = 已覆盖并有断言；`[~]` = 已覆盖但有已知边界。
> 复杂度列：标准要求（实测证据见 `docs/test-contract/README.md` §复杂度与
> `sequence_complexity_test.cpp` 打印的实测表）。

### 1.1 `array`（`array.hpp`，[array] 23.3.2）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `template<class T, size_t N> struct array` | A | [array.overview] 23.3.2.1 | 定长聚合，元素连续存储，无用户 ctor | 聚合初始化需双花括号 `= {{...}}`（C++98 无列表初始化） | — | `N` 恒定 | `sequence_array_test.cpp:TEST(SequenceArray, ...)` | `[x]` |
| 2 | `T& operator[](size_type)` / `const T& operator[](size_type) const` | A | [array.access] 23.3.2.2 | 不检查越界 | 越界 UB（同 std） | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 3 | `T& at(size_type)` / `const T& at(size_type) const` | A | [array.access] 23.3.2.2 | 越界抛 `out_of_range` | — | 强 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 4 | `T& front()` / `T& back()` / const 两版 | A | [array.access] 23.3.2.2 | 首/尾元素引用 | `N==0` 时调用 UB | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 5 | `T* data()` / `const T* data() const` | A | [array.access] 23.3.2.2 | 连续存储首地址 | — | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 6 | `begin/cbegin/end/cend`（4 个） | A | [array.iterators] 23.3.2.3 | 指针迭代器；`cbegin/cend` 为 C++14 新增 | — | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 7 | `rbegin/crbegin/rend/crend`（4 个） | A | [array.iterators] 23.3.2.3 | `reverse_iterator<T*>` | — | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 8 | `constexpr size_type size()` / `max_size()` / `bool empty()` | A | [array.capacity] 23.3.2.4 | `size()==N`；`empty()==(N==0)` | `N==0` 支持（front/back 除外） | 不抛 | O(1) | `sequence_array_test.cpp` | `[x]` |
| 9 | `void fill(const T&)` | A | [array.fill] 23.3.2.6 | 全部元素赋值为 `u` | — | 随 `T::operator=` | O(N) | `sequence_array_test.cpp` | `[x]` |
| 10 | `void swap(array&)` | A | [array.swap] 23.3.2.7 | 交换全部元素 | — | 随元素 swap | O(N) | `sequence_array_test.cpp` | `[x]` |
| 11 | `template<size_t I> T& get(array&)` 等 4 版 | A | [array.tuple] 23.3.2.9 | 编译期下标取元素 | `I>=N` 编译错误 | — | O(1) | `sequence_array_test.cpp` | `[x]` |
| 12 | `cxx14::tuple_size<array>` / `tuple_element<I, array>` 特化 | A | [array.tuple] 23.3.2.9 | 元组协议 | — | — | — | `sequence_array_test.cpp` | `[x]` |
| 13 | 自由函数 `a == b` / `!=` / `<` / `<=` / `>` / `>=` | A | [array] 23.3.2.1 | 逐元素比较 | — | 随元素比较 | O(N) | `sequence_array_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 14 | 自由函数 `swap(a, b)` | A | [array.special] 23.3.2.8 | 等价 `a.swap(b)` | — | — | O(N) | `sequence_array_test.cpp` | `[x]` |

### 1.2 `vector`（`vector.hpp`，[vector] 23.3.6）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 15 | 类型别名 `value_type/allocator_type/size_type/.../iterator/const_iterator` | A | [vector.overview] 23.3.6.1 | 随机访问迭代器；`iterator→const_iterator` 单向转换 | — | — | — | `sequence_vector_test.cpp:type_aliases` | `[x]` |
| 16 | `vector()` / `vector(const allocator_type&)` | A | [vector.cons] 23.3.6.2 | 空容器、不分配 | — | `noexcept` 近似（C++98 不拼写） | O(1) | `sequence_vector_test.cpp:constructors` | `[x]` |
| 17 | `vector(size_type n)` / `+alloc` / `vector(n, v)` / `+alloc` | A | [vector.cons] 23.3.6.2 | n 个值初始化/拷贝元素 | 超 `max_size` 时实现由 allocator 先失败（bad_alloc，同 libstdc++） | 强（失败无泄漏） | O(n) | `sequence_vector_test.cpp`、`sequence_vector_extra_test.cpp:length_error_paths` | `[x]` |
| 18 | `vector(InputIt first, InputIt last)` / `+alloc` | A | [vector.cons] 23.3.6.2 | 区间构造；整数实参按 `(n,v)` 分派 | 区间为 input 迭代器/forward 迭代器两路 | 强 | O(n) | `sequence_vector_test.cpp:constructors`、`sequence_coverage_fill_test.cpp:vector_paths` | `[x]` |
| 19 | `vector(const vector&)` / `+alloc` | A | [vector.cons] 23.3.6.2 | 深拷贝 | — | 强 | O(n) | `sequence_vector_test.cpp` | `[x]` |
| 20 | `vector(const cxx14::tag<vector>&)` / `+alloc` | B | [vector.cons]（C++11 移动构造的 C++98 载体） | 无 alloc 形态：接管源存储，源变空；`+alloc` 形态：**运行期 allocator 相等性分派**——相等 → O(1) 接管存储（源变空）；不等 → 用传入 allocator 分配新存储、逐元素 `move_if_noexcept` 过去后清空源（`vector<bool>` 无元素级 move→复制位图后清空） | 调用点须写 `cxx14::move(x)`；不是语言级 move；`+alloc` 不等分支不是 O(1) 且可能随元素移动/复制抛出（A-R4-CONTAINER-001 修复前无条件窃取→跨 allocator 释放 UB） | 无 alloc：不抛；`+alloc`：等价路径不抛、不等路径随元素 | 无 alloc O(1)；`+alloc` O(1)/O(n) | `sequence_vector_test.cpp:constructors`、`sequence_coverage_fill_test.cpp:vector_paths`、`container_alloc_ctor_stateful_test.cpp:Vector/VectorBool` | `[x]` |
| 21 | `~vector()` | A | — | 析构全部元素并释放存储 | — | 不抛 | O(n) | 全部 TU + 计数类型断言 | `[x]` |
| 22 | `operator=(const vector&)` | A | [vector] 23.3.6.1 | 拷贝赋值；自赋值安全 | 目标容量三路径（分配/缩小/就地扩） | 基本~强混合（同 libstdc++） | O(n) | `sequence_vector_test.cpp:assignment`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 23 | `operator=(const cxx14::tag<vector>&)` | B | [vector]（C++11 移动赋值的 C++98 载体） | allocator 相等 → O(1) 接管源存储；不等 → 逐元素 `move_if_noexcept` 到**自身 allocator** 存储后清空源（A-011） | 自移动守卫（`this != &x`）；POCMA/is_always_equal 为本库“不传播近似”，判据=运行期 allocator 比较；`vector<bool>` 无 move 语义→逐元素拷贝后清空 | 不抛 | O(1)/O(n) | `sequence_coverage_fill_test.cpp:vector_paths`、`container_allocator_move_stateful_test.cpp`（12 容器矩阵） | `[x]` |
| 24 | `assign(size_type n, const T& v)` | A | [vector.modifiers] 23.3.6.5 | 替换为 n 个 v | n 三区间：>capacity / >size / <=size | 基本（失败容器有效） | O(n) | `sequence_vector_test.cpp:assignment`、`sequence_vector_extra_test.cpp:assign_fill_and_range` | `[x]` |
| 25 | `assign(InputIt first, InputIt last)` | A | [vector.modifiers] 23.3.6.5 | 区间替换 | input/forward 分派两路 | 基本 | O(n) | `sequence_vector_extra_test.cpp`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 26 | `get_allocator() const` | A | [vector] 23.3.6.1 | 返回分配器 | — | 不抛 | O(1) | `sequence_vector_test.cpp:allocator_aware` | `[x]` |
| 27 | `at(size_type)` / const 版 | A | [vector.access] 23.3.6.3 | 越界抛 `out_of_range` | — | 强 | O(1) | `sequence_vector_test.cpp:element_access` | `[x]` |
| 28 | `operator[]` / const 版 | A | [vector.access] 23.3.6.3 | 不检查越界 | 越界 UB | 不抛 | O(1) | `sequence_vector_test.cpp` | `[x]` |
| 29 | `front()` / `back()` / const 版 | A | [vector.access] 23.3.6.3 | 首/尾引用 | 空容器调用 UB | 不抛 | O(1) | `sequence_vector_test.cpp` | `[x]` |
| 30 | `data()` / const 版 | A | [vector.access] 23.3.6.3 | 连续存储首地址 | 空容器实现定义 | 不抛 | O(1) | `sequence_vector_test.cpp` | `[x]` |
| 31 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend`（8 个） | A | [vector.iterators] 23.3.6.4 | 随机访问迭代器；C++14 的 c/r 形态 | — | 不抛 | O(1) | `sequence_vector_test.cpp:iterators` | `[x]` |
| 32 | `size/max_size/capacity/empty` | A | [vector.capacity] 23.3.6.3 | 容量查询 | — | 不抛 | O(1) | `sequence_vector_test.cpp:capacity` | `[x]` |
| 33 | `reserve(size_type)` | A | [vector.capacity] 23.3.6.3 | 预分配；`n>max_size()` 抛 `length_error` | 不缩小容量 | 强 | O(n)（搬家） | `sequence_vector_test.cpp`、`sequence_vector_extra_test.cpp:length_error_paths` | `[x]` |
| 34 | `shrink_to_fit()` | A | [vector.capacity] 23.3.6.3 | 非绑定请求；失败不抛出 | 元素搬移抛异常时 catch 返回（容器不变） | 基本（不抛） | O(n) | `sequence_vector_extra_test.cpp:exception_guarantees`、`sequence_edge_branches_test.cpp` | `[x]` |
| 35 | `clear()` | A | [vector.modifiers] 23.3.6.5 | 析构全部，容量不变 | — | 不抛 | O(n) | `sequence_vector_test.cpp:modifiers` | `[x]` |
| 36 | `insert(const_iterator pos, const T&)` | A | [vector.modifiers] 23.3.6.5 | 插入拷贝 | pos 末尾/中间/扩容三路 | 强（单元素） | 均摊 O(1)（末尾）/O(n)（中间） | `sequence_vector_test.cpp`、`sequence_vector_insert_test.cpp` | `[x]` |
| 37 | `insert(const_iterator pos, cxx14::tag<T>)` | B | [vector.modifiers]（C++11 右值重载的 C++98 载体） | 用 tag 移动构造插入 | 与 `insert(pos, const T&)` / `insert(pos, n, v)` 不二义（历史 CONTAINER-001） | 强 | 同上 | `sequence_vector_extra_test.cpp:insert_tag_disambiguation`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 38 | `insert(const_iterator pos, size_type n, const T&)` | A | [vector.modifiers] 23.3.6.5 | 插入 n 个副本；`n==0` no-op；**返回指向首个插入元素的 iterator**（C++11 起语义；F-01/task-25 修复前返回 void） | elems_after>n / <=n 两侧；扩容路径；`n==0` 返回原 pos | 强（n>1 时基本~强） | O(n+距离) | `sequence_vector_extra_test.cpp:insert_fill_and_range`、`sequence_coverage_fill_test.cpp`、`sequence_vector_insert_return_test.cpp:FillMiddle`、`:FillReallocationPath`、`:RangeWithBidirectionalIterator` | `[x]` |
| 39 | `insert(const_iterator pos, InputIt first, InputIt last)` | A | [vector.modifiers] 23.3.6.5 | 区间插入；空区间 no-op；**返回指向首个插入元素的 iterator（空区间返回 pos）**（C++11 起语义；F-01/task-25 修复前返回 void） | input/forward 分派 | 强 | O(n+区间长) | `sequence_vector_extra_test.cpp:insert_fill_and_range`、`sequence_vector_insert_return_test.cpp:RangeWithPointers`、`:RangeEmptyReturnsPosition` | `[x]` |
| 40 | `emplace(const_iterator pos, Args&&...)` 0~8 元 | B | [vector.modifiers]（C++11 变参 → 0~8 元定长） | 原位构造，返回新元素迭代器 | **上限 8 实参**（兼容说明 §3/§4）；9 元编译失败（负向） | 强 | 同上 | `sequence_vector_extra_test.cpp:emplace_arity_matrix`、`sequence_coverage_fill_test.cpp`、负向 `neg_sequence_vector_emplace_back_9_args.cpp` | `[x]` |
| 41 | `erase(const_iterator pos)` / `erase(first, last)` | A | [vector.modifiers] 23.3.6.5 | 单点/区间删除 | 移动赋值搬移（move-only 中间位置可用，历史 CONTAINER-004） | 基本 | O(n) | `sequence_vector_test.cpp:modifiers`、`sequence_vector_extra_test.cpp:insert_erase_middle_move_only` | `[x]` |
| 42 | `push_back(const T&)` / `push_back(cxx14::tag<T>)` | A/B | [vector.modifiers] | 尾部追加（拷贝 / tag 移动） | tag 版为 C++11 右值 push_back 的 C++98 载体 | 强（单元素） | 均摊 O(1) | `sequence_vector_test.cpp`、`sequence_vector_extra_test.cpp:push_back_amortized_constant` | `[x]` |
| 43 | `emplace_back(Args&&...)` 0~8 元 | B | [vector.modifiers] | 尾部原位构造；**0 次元素自身拷贝**（历史 XM-1） | 0~8 实参上限；扩容路径也不经临时对象 | 强 | 均摊 O(1) | `sequence_vector_extra_test.cpp:emplace_back_zero_self_copies`、`sequence_complexity_test.cpp:vector_push_back_amortized` | `[x]` |
| 44 | `pop_back()` | A | [vector.modifiers] 23.3.6.5 | 删除末尾元素 | 空容器 UB | 不抛 | O(1) | `sequence_vector_test.cpp:modifiers` | `[x]` |
| 45 | `resize(size_type)` / `resize(size_type, const T&)` | A | [vector.capacity] 23.3.6.3 | 增删到 n（默认/拷贝填充） | 缩小不改变容量；增大走 `_M_default_append` | 强（失败容器不变） | O(n) | `sequence_vector_test.cpp`、`sequence_vector_extra_test.cpp:resize_shrink_and_realloc`、`sequence_edge_branches_test.cpp` | `[x]` |
| 46 | `swap(vector&)` / 自由 `swap` | A | [vector.special] 23.3.6.6 | 常数交换缓冲 | — | 不抛 | O(1) | `sequence_vector_test.cpp` | `[x]` |
| 47 | 比较运算 `== != < <= > >=` | A | [vector] 23.3.6.1 | 逐元素字典序比较 | — | 随元素比较 | O(min(n,m)) | `sequence_vector_test.cpp:comparisons` | `[x]` |
| 48 | `vector<bool>` 位代理 `reference`/`const_reference` | A | [vector.bool] 23.3.7 | 代理可写回、可 `flip`、可转型 bool | C++98 无 `operator!` 等少量成员，按 GCC 源忠实保留 | 不抛 | O(1) | `sequence_vector_test.cpp:vector_bool`、`sequence_vector_extra_test.cpp:vector_bool_proxy` | `[x]` |
| 49 | `vector<bool>` 位迭代器（含 const）全部随机访问运算 | A | [vector.bool] 23.3.7 | 跨字算术/比较 | — | 不抛 | O(1) | `sequence_vector_extra_test.cpp:vector_bool_bit_iterators`、`sequence_edge_branches_test.cpp` | `[x]` |
| 50 | `vector<bool>::flip()` | A | [vector.bool] 23.3.7 | 全部位取反 | — | 不抛 | O(n/字宽) | `sequence_vector_extra_test.cpp:vector_bool_proxy`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 51 | `vector<bool>::data()` | A（GCC 源忠实桩 `void data()`） | [vector.bool] 23.3.7 | 返回 void（GCC 6.4 原文即 `void data()`） | 无指针语义（GCC 源保留） | — | — | `sequence_vector_test.cpp:vector_bool` | `[x]` |
| 52 | `vector<bool>` 其余容器接口（capacity/resize/assign/insert/erase/swap/比较） | A | [vector.bool] 23.3.7 | 与 vector 同契约的位实现 | 位级节点/字边界搬移 | 同 vector | 同 vector | `sequence_vector_test.cpp:vector_bool`、`sequence_vector_extra_test.cpp`、`sequence_coverage_fill_test.cpp:vector_bool_paths` | `[x]` |

### 1.3 `deque`（`deque.hpp`，[deque] 23.3.3）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 53 | 类型别名（含随机访问迭代器） | A | [deque.overview] 23.3.3.1 | — | — | — | — | `sequence_deque_test.cpp:types_and_aliases` | `[x]` |
| 54 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [deque.cons] 23.3.3.2 | 同 vector；tag 版为 C++98 移动载体 | 空 deque 也预分配 1 个节点 | 强 | O(1)/O(n) | `sequence_deque_test.cpp:construction_and_assign`、`sequence_deque_extra_test.cpp` | `[x]` |
| 55 | `operator=(const deque&)` / `operator=(tag)` | A/B | [deque] 23.3.3.1 | 拷贝赋值 / O(1) 接管 | 自赋值/自移动守卫 | 基本 | O(n)/O(1) | `sequence_deque_test.cpp`、`sequence_deque_extra_test.cpp` | `[x]` |
| 56 | `assign(n, v)` / `assign(first, last)` | A | [deque.modifiers] 23.3.3.4 | 替换内容 | 区间 input/整数分派 | 基本 | O(n) | `sequence_deque_test.cpp:construction_and_assign`、`sequence_deque_extra_test.cpp:resize_assign_errors` | `[x]` |
| 57 | `at` / `operator[]` / `front` / `back`（const 两套） | A | [deque.access] 23.3.3.3 | 随机访问；`at` 越界 `out_of_range` | `operator[]` 越界 UB | 强（at） | O(1) | `sequence_deque_test.cpp:element_access` | `[x]` |
| 58 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend` | A | [deque.iterators] | 随机访问迭代器；跨块算术 | 迭代器失效规则：两端插入不失效中间、中间插入全失效 | 不抛 | O(1) | `sequence_deque_test.cpp:iterators`、`sequence_deque_extra_test.cpp:complexity_invariants` | `[x]` |
| 59 | `size/max_size/empty`（**无 capacity/reserve/data**） | A | [deque.capacity] 23.3.3.3 | C++14 deque 无 capacity/reserve/data | 不提供 reserve/data（负向证明） | 不抛 | O(1) | `sequence_deque_test.cpp`、负向 `neg_sequence_deque_reserve.cpp` | `[x]` |
| 60 | `shrink_to_fit()` | B | [deque.capacity] 23.3.3.3 | 非绑定请求；实现按「临时容器逐元素 move_if_noexcept + swap」复刻，元素搬运为**拷贝语义**（deque 文件头约定） | B：元素搬运为拷贝语义（`deque.hpp` 文件头继承约定）→ **move-only 元素不可用**；释放失败不抛 | 基本 | O(n) | `sequence_deque_extra_test.cpp:misc_standard_surface` | `[x]` |
| 61 | `push_back` / `push_front`（拷贝 + tag 移动） | A/B | [deque.modifiers] 23.3.3.4 | 两端追加；tag 版 C++98 移动载体 | 分块边界：快路径/新节点 aux 路径（历史 COMPOSITE-001/XM-2 退化拷贝） | 强 | 均摊 O(1) | `sequence_deque_test.cpp:push_pop_emplace`、`sequence_deque_extra_test.cpp`、`sequence_coverage_fill_test.cpp:deque_tag_and_boundary` | `[x]` |
| 62 | `pop_back` / `pop_front` | A | [deque.modifiers] | 两端删除 | 空容器 UB | 不抛 | O(1) | `sequence_deque_test.cpp` | `[x]` |
| 63 | `emplace_back/emplace_front/emplace(pos, ...)` 0~8 元 | B | [deque.modifiers] | 原位构造；返回 void（pos 版返回 iterator） | **上限 8 实参**；节点边界 aux 路径 | 强 | 均摊 O(1)/O(n) | `sequence_deque_extra_test.cpp`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 64 | `insert(pos, v)` / `insert(pos, n, v)` / `insert(pos, first, last)` / `insert(pos, tag)` | A/B | [deque.modifiers] | 中间/首/尾插入；tag 为右值载体 | 距首/尾较近一侧搬移；分块边界 | 强（单元素） | O(n) | `sequence_deque_test.cpp:insert_erase`、`sequence_deque_extra_test.cpp`、`sequence_coverage_fill_test.cpp` | `[x]` |
| 65 | `erase(pos)` / `erase(first, last)` | A | [deque.modifiers] | 单点/区间删除；**move-only 元素中间位置可用**（历史 R1） | 同标准失效规则 | 基本 | O(n) | `sequence_deque_test.cpp`、`sequence_deque_extra_test.cpp` | `[x]` |
| 66 | `resize(n)` / `resize(n, v)` | A | [deque.capacity] | 增删到 n | 超 max_size：实现与 libstdc++ 一致抛 bad_alloc | 强 | O(n) | `sequence_deque_test.cpp:resize_shrink_swap_compare`、`sequence_deque_extra_test.cpp` | `[x]` |

> **sanitizer 覆盖口径（task-58 P1-C，2026-12）**：deque 超 `max_size` 的异常路径原依赖
> 「`max_size()+1` 真实巨分配」，ASan/TSan 会在 C++ 抛异常前按 `allocation-size-too-big`
> abort，历史测试因此按 `__SANITIZE_ADDRESS__` 整段跳过（=skip，违反零放行门禁）。
> 现已改为**注入式 allocator**（`reject_above` 阈值即抛 `std::bad_alloc`）：
> `sequence_deque_extra_test.cpp:resize_assign_errors`、
> `sequence_internal_edges_test.cpp`「reserve_map_at_back/front」、
> `sequence_remaining_arms_test.cpp`「超 max_size fill insert」三处全部移除条件跳过，
> 64/32 位与 ASan/TSan 走同一条真实代码路径；断言语义（抛 bad_alloc/length_error、
> 容器保持原状）不变。
| 67 | `clear()` / `swap(deque&)` / 自由 swap | A | [deque.modifiers] | 清空/常数交换 | — | 不抛 | O(n)/O(1) | `sequence_deque_test.cpp` | `[x]` |
| 68 | 比较运算 `== != < <= > >=` | A | [deque] 23.3.3.1 | 字典序 | — | 随元素比较 | O(min(n,m)) | `sequence_deque_test.cpp` | `[x]` |

### 1.4 `list`（`list.hpp`，[list] 23.3.5）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 69 | 类型别名（双向迭代器） | A | [list.overview] 23.3.5.1 | — | — | — | — | `sequence_list_test.cpp` | `[x]` |
| 70 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [list.cons] 23.3.5.2 | 同标准；tag 版 C++98 移动载体 | 分配器传播简化契约（见兼容文档） | 强 | O(1)/O(n) | `sequence_list_test.cpp` | `[x]` |
| 71 | `operator=(const list&)` / `operator=(tag)` | A/B | [list] 23.3.5.1 | 拷贝赋值 / 移动赋值 | 移动赋值分派：propagate||always_equal → O(1) 窃取；否则逐元素 | 基本 | O(n)/O(1) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:move_assign_dispatch` | `[x]` |
| 72 | `assign(n, v)` / `assign(first, last)` | A | [list.modifiers] 23.3.5.5 | 替换内容 | 区间 input/整数分派 | 基本 | O(n) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp` | `[x]` |
| 73 | `get_allocator()` | A | [list] 23.3.5.1 | — | — | — | — | `sequence_list_test.cpp` | `[x]` |
| 74 | `empty/size/max_size` | A | [list.capacity] 23.3.5.3 | `size()` O(1)（维护计数） | — | 不抛 | O(1) | `sequence_complexity_test.cpp:size_constant_time` | `[x]` |
| 75 | `front/back`（const 两套） | A | [list.access] 23.3.5.4 | 首/尾引用 | 空容器 UB | 不抛 | O(1) | `sequence_list_test.cpp` | `[x]` |
| 76 | `begin/cbegin/end/cend/rbegin/crbegin/rend/crend` | A | [list.iterators] | 双向迭代器；C++14 的 c/r 形态 | — | 不抛 | O(1) | `sequence_list_test.cpp` | `[x]` |
| 77 | `insert(pos, v)` / `insert(pos, n, v)` / `insert(pos, first, last)` / `insert(pos, tag)` | A/B | [list.modifiers] 23.3.5.5 | 插入（返回 iterator）；`n==0` 返回 pos | 区间 input 分派；元素逐个拷贝 | 强（单元素）/基本（n>1） | O(n)（n 元素）/O(1)（单元素） | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:insert_assign_dispatch` | `[x]` |
| 78 | `emplace(pos, ...)` 0~8 元 / `emplace_front` / `emplace_back` | B | [list.modifiers] | 原位构造 | 上限 8 实参 | 强 | O(1) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:splice_and_emplace` | `[x]` |
| 79 | `erase(pos)` / `erase(first, last)` | A | [list.modifiers] | 单点/区间删除；仅失效被删迭代器 | — | 基本 | O(1)/O(n) | `sequence_list_test.cpp` | `[x]` |
| 80 | `push_back/push_front`（拷贝 + tag） / `pop_back/pop_front` | A/B | [list.modifiers] | 两端增删；tag 版 C++98 移动载体 | — | 强 | O(1) | `sequence_list_test.cpp` | `[x]` |
| 81 | `resize(n)` / `resize(n, v)` | A | [list.capacity] | 增删到 n | 默认构造抛异常时回滚已建节点 | 强 | O(n) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:resize_exception_rollback` | `[x]` |
| 82 | `clear()` | A | [list.modifiers] | 清空并释放节点 | — | 不抛 | O(n) | `sequence_list_test.cpp` | `[x]` |
| 83 | `splice(pos, other)` / `splice(pos, other, it)` / `splice(pos, other, first, last)` | A | [list.ops] 23.3.5.6 | 节点转移，**O(1)**、不拷贝/不分配 | 跨容器 / 自身 / 区间边界 | 不抛 | **O(1)**（整表/单元素）；区间 O(距离) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:splice_and_emplace`、`sequence_complexity_test.cpp:list_splice_constant` | `[x]` |
| 84 | `remove(const T&)` / `remove_if(pred)` | A | [list.ops] | 删除相等元素 | 实参为自身元素（addressof 比较）路径 | 随比较 | O(n) | `sequence_list_test.cpp`、`sequence_list_extra_test.cpp:remove_self_reference` | `[x]` |
| 85 | `unique()` / `unique(pred)` | A | [list.ops] | 删除相邻重复 | 二元谓词；相邻相等边界 | 随比较 | O(n) | `sequence_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 86 | `merge(other)` / `merge(other, comp)` | A | [list.ops] | 归并两个有序链表，O(1) 节点转移 | 空表 / 自合并 | 随比较 | O(n+m) 比较 | `sequence_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 87 | `sort()` / `sort(comp)` | A | [list.ops] | 稳定排序，O(N log N) | 比较次数实测 ~N log N | 随比较 | O(N log N) | `sequence_list_test.cpp`、`sequence_complexity_test.cpp:list_sort_nlogn` | `[x]` |
| 88 | `reverse()` | A | [list.ops] | O(n) 反转 | — | 不抛 | O(n) | `sequence_list_test.cpp` | `[x]` |
| 89 | `swap(list&)` / 自由 swap | A | [list.special] | O(1) 交换 | — | 不抛 | O(1) | `sequence_list_test.cpp` | `[x]` |
| 90 | 比较运算 `== != < <= > >=` | A | [list] | 字典序 | 长度不同短路 | 随比较 | O(min(n,m)) | `sequence_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 91 | （**无** `operator[]` / `at` / `data`） | C | [list] 23.3.5 | 链表无随机访问 | 负向证明不提供 | — | — | 负向 `neg_sequence_list_subscript.cpp` | `[x]` |

### 1.5 `forward_list`（`forward_list.hpp`，[forwardlist] 23.3.4）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界/近似 | 异常保证 | 复杂度 | 测试用例 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 92 | 类型别名（前向迭代器） | A | [forwardlist.overview] 23.3.4.1 | — | — | — | — | `sequence_forward_list_test.cpp` | `[x]` |
| 93 | 构造族（默认/alloc/n/n,v/区间/拷贝/tag 移动 + alloc 变体） | A/B | [forwardlist.cons] 23.3.4.2 | 同标准；tag 版 C++98 移动载体 | — | 强 | O(1)/O(n) | `sequence_forward_list_test.cpp` | `[x]` |
| 94 | `operator=(const forward_list&)` / `operator=(tag)` | A/B | [forwardlist] 23.3.4.1 | 拷贝赋值 / 移动赋值 | 移动赋值：分配器相等走 O(1)，否则 clear+逐元素 | 基本 | O(n)/O(1) | `sequence_forward_list_test.cpp` | `[x]` |
| 95 | `assign(n, v)` / `assign(first, last)` | A | [forwardlist.modifiers] 23.3.4.4 | 替换内容 | 区间长/短分派（insert_after/erase_after） | 基本 | O(n) | `sequence_forward_list_extra_test.cpp:assign_dispatch` | `[x]` |
| 96 | `get_allocator()` | A | [forwardlist] | — | — | — | — | `sequence_forward_list_test.cpp` | `[x]` |
| 97 | `before_begin()` / `cbefore_begin()` | A | [forwardlist.iterators] 23.3.4.3 | 首前迭代器 | — | 不抛 | O(1) | `sequence_forward_list_extra_test.cpp:basic_surface` | `[x]` |
| 98 | `begin/end/cbegin/cend` | A | [forwardlist.iterators] | 前向迭代器 | **无 rbegin/rend**（负向证明） | 不抛 | O(1) | `sequence_forward_list_test.cpp`、负向 `neg_sequence_forward_list_rbegin.cpp` | `[x]` |
| 99 | `empty` / `max_size`（**无 size()**） | A | [forwardlist.capacity] 23.3.4.5 | C++14 标准无 size() | 负向证明不提供 | 不抛 | O(1) | `sequence_forward_list_test.cpp`、负向 `neg_sequence_forward_list_size.cpp` | `[x]` |
| 100 | `front()` | A | [forwardlist.access] | 首元素引用 | 空容器 UB | 不抛 | O(1) | `sequence_forward_list_test.cpp` | `[x]` |
| 101 | `insert_after(pos, v)` / `insert_after(pos, n, v)` / `insert_after(pos, first, last)` / `insert_after(pos, tag)` | A/B | [forwardlist.modifiers] 23.3.4.4 | 在 pos 后插入，返回末元素迭代器（n==0 返回 pos） | 区间 input 分派；**无默认插入 n 重载**（负向） | 强/基本 | O(1)/O(n) | `sequence_forward_list_test.cpp`、`sequence_forward_list_extra_test.cpp:insert_after_dispatch`、负向 `neg_sequence_forward_list_push_back.cpp` | `[x]` |
| 102 | `emplace_after(pos, ...)` 0~8 元 / `emplace_front` | B | [forwardlist.modifiers] | 原位构造 | 上限 8 实参 | 强 | O(1) | `sequence_forward_list_test.cpp`、`sequence_forward_list_extra_test.cpp` | `[x]` |
| 103 | `erase_after(pos)` / `erase_after(first, last)` | A | [forwardlist.modifiers] | 删除 pos 之后元素/区间 | — | 基本 | O(1)/O(n) | `sequence_forward_list_test.cpp` | `[x]` |
| 104 | `push_front`（拷贝 + tag）/ `pop_front` | A/B | [forwardlist.modifiers] | 头部增删 | **无 push_back/pop_back**（负向证明） | 强 | O(1) | `sequence_forward_list_test.cpp`、负向 `neg_sequence_forward_list_push_back.cpp` | `[x]` |
| 105 | `resize(n)` / `resize(n, v)` | A | [forwardlist.capacity] | 增删到 n | 默认构造抛异常时回滚已建节点 | 强 | O(n) | `sequence_forward_list_test.cpp`、`sequence_forward_list_extra_test.cpp:resize_and_default_insert` | `[x]` |
| 106 | `clear()` | A | [forwardlist.modifiers] | 清空释放节点 | — | 不抛 | O(n) | `sequence_forward_list_test.cpp` | `[x]` |
| 107 | `splice_after(pos, other)` / `splice_after(pos, other, it)` / `splice_after(pos, other, first, last)` | A | [forwardlist.ops] 23.3.4.6 | 节点转移，**O(1)**，返回 void | 空表/整表/区间边界（`__end==0` 分支）；**空区间 `last==before_begin` 形态为继承边界，见 §1.7** | 不抛 | **O(1)** | `sequence_forward_list_test.cpp`、`sequence_forward_list_extra_test.cpp:splice_after_variants`、`sequence_complexity_test.cpp`、`sequence_edge_branches_test.cpp:forward_list_boundary_paths`（合法空区间） | `[x]` |
| 108 | `remove(const T&)` / `remove_if(pred)` | A | [forwardlist.ops] | 删除相等元素 | 实参为自身元素路径 | 随比较 | O(n) | `sequence_forward_list_test.cpp`、`sequence_forward_list_extra_test.cpp:remove_self_reference` | `[x]` |
| 109 | `unique()` / `unique(pred)` | A | [forwardlist.ops] | 删相邻重复 | 二元谓词 | 随比较 | O(n) | `sequence_forward_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 110 | `merge(other)` / `merge(other, comp)` | A | [forwardlist.ops] | 归并，O(1) 节点转移 | 空表边界 | 随比较 | O(n+m) 比较 | `sequence_forward_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |
| 111 | `sort()` / `sort(comp)` | A | [forwardlist.ops] | 稳定排序 O(N log N) | — | 随比较 | O(N log N) | `sequence_forward_list_test.cpp` | `[x]` |
| 112 | `reverse()` | A | [forwardlist.ops] | O(n) 反转 | — | 不抛 | O(n) | `sequence_forward_list_test.cpp` | `[x]` |
| 113 | `swap(forward_list&)` / 自由 swap | A | [forwardlist.special] | O(1) 交换 | — | 不抛 | O(1) | `sequence_forward_list_extra_test.cpp:basic_surface` | `[x]` |
| 114 | 比较运算 `== != < <= > >=` | A | [forwardlist] | 字典序 | 长度不同短路 | 随比较 | O(min(n,m)) | `sequence_forward_list_test.cpp`、`sequence_edge_branches_test.cpp` | `[x]` |

### 1.6 跨容器 / C 类（不提供，负向证明）

| # | 接口/用法 | 类 | 依据 | 不提供原因 | 负向用例 | 覆盖 |
|---|---|---|---|---|---|---|
| 115 | `initializer_list` 构造/插入重载 | C | [vector.cons]/[deque.cons] 等 C++11 新增；兼容说明 §6/§13 | C++98 无 initializer_list 语法，不能诚实模拟 | `neg_sequence_vector_initializer_list.cpp` | `[x]` |
| 116 | 非成员 `size/empty/data`（`cxx14::size(v)` 等） | C | C++17 `[container.access]`，超出 C++14 目标 | 兼容说明 §13「C++17 及以后一律排除」 | `neg_sequence_nonmember_size.cpp` | `[x]` |
| 117 | `const_iterator` → `iterator` 隐式转换 | C | [container.requirements] const 正确性 | 标准不提供反向转换 | `neg_sequence_cbegin_const_iterator.cpp` | `[x]` |
| 118 | `deque::reserve()` / `deque::data()` | C | [deque] 23.3.3 未提供 | 与参考实现一致 | `neg_sequence_deque_reserve.cpp` | `[x]` |
| 119 | `list::operator[]` / `at` / `data` | C | [list] 未提供 | 链表无随机访问 | `neg_sequence_list_subscript.cpp` | `[x]` |
| 120 | `forward_list::size()` / `rbegin` / `push_back` | C | [forwardlist] 未提供 | 单向链表标准面 | `neg_sequence_forward_list_size.cpp` / `_rbegin.cpp` / `_push_back.cpp` | `[x]` |
| 121 | `emplace*` 超过 8 元实参 | B（边界） | 兼容说明 §3/§4（0~8 元定长） | 变长模板不可用，第 9 元无重载 | `neg_sequence_vector_emplace_back_9_args.cpp` | `[x]` |
| 122 | move-only 元素经拷贝入口插入 | B（边界） | 兼容说明 §3/§4 | C++98 移动必须显式 tag；拷贝入口要求 CopyInsertable | `neg_sequence_move_only_element.cpp` | `[x]` |

### 1.7 B 类边界登记（实现继承 / 非标准语义承诺）

> 本库部分实现逐条改造自 GCC 6.4 libstdc++，其中少数**前置条件边缘形态**与
> GCC 实现同源：行为与宿主 libstdc++ 一致，但**不承诺** C++14 标准文字语义。
> 这些边界按宪法口径登记为 B 类（边界近似），测试锁定"实际行为/合法形态"，
> 不用会触发泄漏的形态做回归。

| # | 接口/用法 | 类 | 边界内容 | 与 std 对照（GCC 15 libstdc++） | 测试锁定 |
|---|---|---|---|---|---|
| 123 | `forward_list::splice_after(pos, other, before_first, before_last)`，且 `before_first == before_last == other.before_begin()`（"空区间"的最左形态） | B（继承边界） | `_M_splice_after` 的终止条件 `while (__end && __end->_M_next != __last._M_node)` 在 `__last==before_begin` 时永远无法命中（`__end` 只会向 0 走），退化为 `_M_transfer_after(__b, 0)`：把 **other 整条链表**挂到 pos 后，并让原链表节点不可达（**ASan/LSan 32B、valgrind 32B definitely lost**）；C++14 [forwardlist.ops] 语义上该区间为空 → 应 no-op。 | **与 `std::forward_list`（GCC 15）实测逐字节相同**：同一复现 `x=2 y=0` 且同样 32B 泄漏（`fl_splice_std.cpp`，git 历史归档）→ 上游继承边界，**本库不修**（非本库引入；修复需改实现并偏离上游行为）。 | `sequence_edge_branches_test.cpp:forward_list_boundary_paths` 只覆盖**合法空区间** `(before_begin, begin)`（两侧均 no-op，强断言 x/y 长度都不变）；继承边界形态以本表 + 报告记录，不写入会泄漏的回归用例。 |
| 124 | `deque::shrink_to_fit()`（move-only 元素） | B（文档化降级） | 实现用「临时 vector 逐元素 move_if_noexcept + swap」复刻 GCC 的 `__shrink_to_fit_aux`；元素搬运走**拷贝**语义（`deque.hpp` 文件头约定），因此 move-only 元素调用 `shrink_to_fit()` 硬编译失败；std C++14 该场景合法（MoveInsertable）。 | 与 `std::deque` 对照：`std` 可编译；本库为文档化 B 边界（非缺陷，`x_mo_matrix_compile.cpp -DMO2_DEQ_SHRINK` 锁定）。 | `sequence_deque_extra_test.cpp:misc_standard_surface`（拷贝语义版本）；B 边界以矩阵探针 `probe/round3/container/x_mo_matrix_compile.cpp` 记录，不写 move-only 回归用例。 |

| 125 | `max_size()`（全部容器；底层 `new_allocator::max_size`） | B（继承基线口径） | 本库 `allocator::max_size()` 返回 `size_t(-1)/sizeof(_Tp)`（**与 GCC 6.4 `ext/new_allocator.h` 原文一致**，移植保真）；现行 libstdc++ 在容器层按 `PTRDIFF_MAX` 收窄。实测：64 位 `cxx14::vector<int>::max_size()=4611686018427387903` vs `std::vector<int>=2305843009213693951`；32 位 `1073741823` vs `536870911`（前者超过 `difference_type` 可表示上限）；`unordered_map` 口径同为 `SIZE_MAX/sizeof`（4× std）。 | 与 GCC 6.4 基线一致、与 GCC 15 不同；属「忠实移植基线」的继承口径，**本库不修**（改回 `PTRDIFF_MAX` 会偏离改造基底）。风险仅在「`reserve(max_size())` 级真实分配」时可致 iterator 差值溢出（实际触发需先成功分配 >2GB/32 位 >8GB，概率极低）。 | 探针 `_hunt/container/probe/probe_extremes.cpp`（输出存档于 `_hunt/container-findings.md` §2 B-01）；不写会真实分配巨量内存的回归用例，按边界登记。 |
## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧 | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | 6 个序列容器的构造/容量/访问/修改器/比较/迭代器算术/splice/merge/sort/unique/remove/reverse（36 项观测值） | `oracle/sequence_oracle_cases.hpp`（`SEQ_ORACLE_CASE_LIST(NS)`） | `oracle/sequence_oracle_stdref.cpp`（-std=c++14，std:: 容器） | `sequence_oracle_test.cpp`（-std=c++98，cxx14:: 容器） | **无**（36/36 双向一致；B 类 tag 移动/8 元上限/initializer_list 边界不进入 oracle，由 gtest + 负向单列） |

运行：被测侧由 CMake 按 `oracle/<name>_stdref.cpp ↔ <name>_test.cpp` 自动配对，
两侧各自编译移植，运行期逐项比较名字与值，任何不一致 FAIL。

## 3. 负向测试清单

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | initializer_list 不提供 | `neg_sequence_vector_initializer_list.cpp` | `is not a member|no type named|does not name a type|has not been declared` | 编译失败 |
| 2 | 非成员 size 不提供（C++17） | `neg_sequence_nonmember_size.cpp` | `is not a member|no matching function|no member named|has not been declared` | 编译失败 |
| 3 | forward_list 无 size() | `neg_sequence_forward_list_size.cpp` | `has no member named .size.|no member named .size.|no matching function` | 编译失败 |
| 4 | deque 无 reserve() | `neg_sequence_deque_reserve.cpp` | `has no member named .reserve.|no member named .reserve.|no matching function` | 编译失败 |
| 5 | list 无 operator[] | `neg_sequence_list_subscript.cpp` | `no match for .operator\[\]|has no member named .operator|invalid types|no matching function` | 编译失败 |
| 6 | emplace 9 元超上限（B 类边界） | `neg_sequence_vector_emplace_back_9_args.cpp` | `no matching (function|member function)|no match for .call|no matching function for call` | 编译失败 |
| 7 | move-only 元素拷贝入口被拒 | `neg_sequence_move_only_element.cpp` | `is private|within this context|cannot access|no matching function` | 编译失败 |
| 8 | forward_list 无 rbegin | `neg_sequence_forward_list_rbegin.cpp` | `has no member named .rbegin.|no member named .rbegin.|no matching function` | 编译失败 |
| 9 | forward_list 无 push_back | `neg_sequence_forward_list_push_back.cpp` | `has no member named .push_back.|no member named .push_back.|no matching function` | 编译失败 |
| 10 | const_iterator 不能反向退化为 iterator | `neg_sequence_cbegin_const_iterator.cpp` | `cannot convert|no viable conversion|no matching (function|constructor)|conversion from` | 编译失败 |

运行：`python3 tools/run_negative_tests.py --repo . --module container`
实际结果：**10/10 PASS（全部编译失败且命中措辞无关正则）**。

## 4. 覆盖率记录（公开接口口径）

> **覆盖率构建口径（-O0 强制）**：`cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Release
> -DCXX14_ENABLE_COVERAGE=ON`；`CMakeLists.txt`（c7a7d59）把所有构建类型旗标
> 压平为 `-O0`，编译行实测 `-O0 -g --coverage -O0 -DNDEBUG --coverage -std=c++98`。
> 覆盖率构建一旦带优化，内联会让 cleanup landing-pad 分支膨胀、行/分支归属偏移，
> 产生大量假缺口（container 序列半区实测：Release -O3 下 branch 62.7%，纯 -O0 后
> 98%+）。工具 v1.4（cf239a6）：模板实例化分支按「block 内臂序号归一化 → 跨 block
> 按序号并集」归并，再剔除例外登记。

```bash
rm -rf build-cov && cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j2
ctest --test-dir build-cov -R "sequence_|oracle_smoke"
python3 tools/coverage_report.py --build-dir build-cov --module container --gate \
  --exceptions docs/test-contract/container-sequences.coverage-exceptions
```

### 4.1 三套数字（lead 要求）

| 口径 | line | branch |
|---|---|---|
| **原始臂数**（未归并 `raw_branch_*`） | 3851/3851 = **100.00%** | 1788/1915 = **93.37%** |
| **v1.4 归一化并集（例外前，gate 口径）** | 3851/3851 = **100.00%** | 1624/1655 = **98.13%** |
| **登记 88 条例外后（最终 gate）** | 3822/3822 = **100.00%** | 1560/1560 = **100.00%** |

- **最终门禁 PASS**：`container 100.0% 3822/3822 100.0% 1560/1560`，无未覆盖项。
- line 分母 3851→3822 是因 D 类按行登记（29 行）连带从行分母剔除；**例外前
  原始 line 覆盖为 3851/3851 = 100%**，无任何未覆盖行。
- **v7.7.0 计数冻结**：本半区明细文件 `container-sequences.coverage-exceptions` 实测 **103 条**；gate 使用合并的 `container.coverage-exceptions`（**123 条**，属 16 个例外文件 / 593 条 gate 口径）。下文 88 条为 v1.4 历史登记口径，保留可追溯。
- 例外构成 **88 条**：A/B/C 类 59 条（cleanup landing-pad 分支 38 + 行号归属伪影
  12 + 死代码/数学不可达/防御性 abort 9）+ **D 类 29 条**（gcov 臂号口径残余，
  对应并集残余 31 臂）。
- 与其它模块 branch 100% 的口径差异：container 序列半区是**重度模板实例化**
  （5 个公开头 × 18+ TU × 10+ 元素类型），lcov/geninfo 跨 TU 合并同一模板行时
  会拼接不同实例化的臂编号产生幽灵臂；其它模块实例化少，v1.4 归一化后即 100%。

### 4.2 D 类：gcov 臂号口径残余（单实例化独有）—— 29 行 / 31 臂

性质（BRDA 原始证据见例外文件与 §4.3）：同一模板行被多个 TU 实例化，geninfo
按 TU 合并时把不同实例化的 **arm 编号拼接**（源语言条件方向数 << BRDA 臂数），
v1.4 按 block 内序号归一化后仍无法与真实分支方向对齐，按 lead 裁决 3 登记。

### 4.3 D 类完整清单（29 行）+ 抽样证据（≥5 条）

完整清单（路径:行 归一化位置 → 残余位置）：

```
deque.hpp:1186 {0:T,1:F}→[1]        deque.hpp:3040 {0..3:T,4:F}→[4]
deque.hpp:3071 {0..2:T,3:F}→[3]     deque.hpp:3178 {0:T,1:F}→[1]
deque.hpp:3816 {0:F,1:T}→[0]        forward_list.hpp:2210 {0,1:T,2:F,3..5:T}→[2]
list.hpp:892 {0:T,1:F}→[1]          list.hpp:1104 {0:T,1:F,2..5:T}→[1]
list.hpp:1880 {0,1:T,2:F,3..5:T}→[2] list.hpp:2184 {0:F,1:T}→[0]
list.hpp:2693 {0..3:T,4:F,5:T}→[4]  list.hpp:2725 {0:T,1:F}→[1]
list.hpp:2737 {0..3:T,4:F}→[4]      list.hpp:2844/2845/2911/2925 {0:T,1:F}→[1]
vector.hpp:557 {0:F,1:T}→[0]        vector.hpp:1573 {0:T,1:F}→[1]
vector.hpp:2118 {0:T,1,2:F,3:T}→[1,2] vector.hpp:2320 {0..2:T,3:F,4,5:T}→[3]
vector.hpp:2720 {0:T,1:F}→[1]       vector.hpp:2806 {0:F,1:T}→[0]
vector.hpp:2808 {0:T,1:F}→[1]       vector.hpp:2895 {0:F,1:T}→[0]
vector.hpp:3281 {0:T,1,2:F,3:T}→[1,2] vector.hpp:3702 {0:T,1:F}→[1]
vector.hpp:3973 {0:T,1:F}→[1]       vector.hpp:4021 {0,2..6:T,1:F}→[1]
```

抽样证据（BRDA 原文）：

1. `list.hpp:2693`（`if (*__first2 < *__first1)`，源语言 2 方向却 6 臂）：
   `BRDA:2693,0,{0,2,4,5,6,7}  BRDA:2693,1,{0,2,4,5}  BRDA:2693,2,{0,1}` → 残余位置 4
2. `deque.hpp:3040`（`if (__position != begin())`，2 方向却 5 臂）：
   `BRDA:3040,0,{0,2,3}  BRDA:3040,1,{0,2,3,4,5}` → 残余位置 4
3. `deque.hpp:3046`（`if (__next != end())`，2 方向却 6 臂）：
   `BRDA:3046,0,{0,1,2,3}  BRDA:3046,1,{0,2,4,5}(全 '-')  BRDA:3046,2,{0,1}`
4. `vector.hpp:4021`（`&& __position == end()`，短路 2 方向却 7 臂）：
   `BRDA:4021,0,{0,1,2,3,4,5}  BRDA:4021,1,{0,1,2,4,5,6,7}` → 残余位置 1
5. `list.hpp:1104`（`|| _Node_alloc_traits::_S_always_equal()`，短路 2 方向却 6 臂）：
   `BRDA:1104,0,{...}` → 残余位置 1
6. `forward_list.hpp:2210`（`if (__pos == __i || __pos == __j)`，2 方向却 6 臂）→ 残余位置 2

### 4.4 覆盖率门禁结论

`coverage_report.py --module container --gate --exceptions container-sequences.coverage-exceptions`
→ **覆盖率门禁 PASS：container line 100% / branch 100%**。


### 4.2 task-61 签名级探针 + 模块覆盖率实测（v8.3 口径）

- **探针**：`tests/unit/container/api_conformance_sequences_test.cpp` 覆盖本文件 §1 的
  **115 个 A/B 行**（`// CONFORMANCE-ROW: container-sequences:<N>`，行号 1-66/69-90/92-114/121-124；
  C/D 行由 §3 负向用例证明）；与关联半区文件合计 **145 行**。门禁 PASS：
  `container 契约行=160 探针标记=145 探针文件=2`（无空标记/无悬空标记/探针文件无条件编译）。
- 每个 TEST 真实调用接口（不只取地址）；重载逐个锁定（insert/emplace/erase 的 const_iterator
  形态、tag 载体、fill/range、0~8 元 emplace、`vector<bool>` 全族）；另以 `Extra_*` 用例覆盖
  const 反向迭代、deque map 重增长与跨节点 fill、vector 中间位置 emplace、`vector<bool>` tag 入口
  等契约语义路径，使签名探针同时成为执行覆盖。
- **覆盖率命令与实测**（linux x86_64 / gcc 15.2 / Debug，本机）：
  ```
  cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
  cmake --build _cov -j4 --target $(cmake --build _cov --target help | grep -oE 'cxx14_test_unit_container_[a-z0-9_]+')
  find _cov -name '*.gcda' -delete
  ctest --test-dir _cov -L cxx14_module_container          # 52/52 PASS
  python3 tools/coverage_report.py --build-dir _cov --module container --gate --max-items 0
  ```
- 模块级（两半区合计，旧锚点未迁移口径）：line **5755/5786 = 99.5%**，
  branch **2330/2436 = 95.6%**；剩余 31 条未覆盖项逐条登记于
  `_review/container-coverage-gaps.md`（机器可解析 `[EH]` 7 / `[UB]` 2 / `[C]` 20 / `[待定]` 2，
  每条含 `头文件:行号 + 当前源码 + 分类 + 理由`）。lead 迁移锚点后预计 line 100%。


### 4.3 task-70 决策点分支收口（v1.5 分支口径实测）

- 新增 `tests/unit/container/coverage_gap_fill_test.cpp`（22 个 TEST，公开接口真实调用，
  无 include/ 改动、无条件编译）：定向覆盖 deque/list/forward_list 决策点，
  以及同模块被内联实例化带出的 map/unordered/vector 决策点：
  - deque：空/零填充 initialize、单参 allocator 构造、tag+alloc 移动（含源 map 空形态）、
    迭代器同节点/跨节点比较、emplace 的 begin/end/middle（0/1/2 元）、erase 首/中/尾/
    整区间/前端/后端/空区间、resize 增长/收缩/等长、istream 输入迭代器区间构造、tag 插入。
  - list：空源 tag 移动构造、move-only 与 POCMA true/false 有状态 allocator 移动赋值、
    assign 短/长/等长、merge 比较两臂、自 merge、空/非空与双方空 swap、splice 空区间/
    自 splice（pos==i 与 pos==j）、整表 splice。
  - forward_list：splice_after 的 pos==i / pos==j no-op、空区间/整表 splice 循环两臂。
  - map/unordered：move-only 键 operator[](tag) 的 end/key_comp 三条值臂、unordered_map
    与 unordered_multimap 比较的缺失键/映射值/计数/多重值各臂。
  - vector/vector<bool>：resize 增长/收缩/等长、末尾 insert 快/慢路径、fill n==0、
    空区间 erase、tag insert 末尾/非末尾、TinyAlloc 的 max_size 上界/正常值臂、
    vector<bool> max_size 两臂与位迭代器同字/跨字比较、bit allocator 相等/不等 tag 赋值。
- 实测（`_cov_container`，Debug + `-DCXX14_ENABLE_COVERAGE=ON`，gcc 15.2，v1.5 决策点口径）：
  - `cmake -S . -B _cov_container -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF`
  - 构建全部 container 测试目标，`ctest -L cxx14_module_container` → **53/53 PASS**
    （含新增 TU；`python3 tools/test_purity.py --repo .` PASS）。
  - `python3 tools/coverage_report.py --repo . --build-dir _cov_container --module container --gate --max-items 0`
    → line **5757/5757 = 100.0%**，branch **1055/1080 = 97.7%**；残余 **39 行 / 59 臂**
    逐行登记于 `_review/container-task70-gaps.md`（分类 `[C]` 37 行 / `[UB]` 2 行；
    其中 [C] 为决策点语句内调用点 EH 落板臂、for 增量/&& 记账臂、结构性不可达
    （deque map 恒非空、_M_default_append(0)、shrink helper 重复防御、map 压缩分支数学不可达）；
    [UB] 为 forward_list splice_after before_first==end() 与 list::swap 有状态 allocator 不等前置条件违反）。
- 旧锚点例外文件未改（由 lead 统一迁移）；迁移后按同一命令复核。

## 5. 先红后绿（mutation）证据

命令模板（在 Debug 构建上，先全绿基线，再注入、重跑、强制还原）：

```bash
python3 tools/test_mutation_smoke.py --repo . --build-dir build \
  --module container --file include/cxx14/container/<头>.hpp --line N --kind ...
```

| # | 契约点 | 注入位置 | 注入内容 | 结果 | 备注 |
|---|---|---|---|---|---|
| 1 | `vector::push_back/emplace_back` 容量分支（快路径 vs 扩容） | `include/cxx14/container/vector.hpp:995` | `flip-comparison: != → ==` | **MUTATION KILLED**（`SequenceEdgeBranches.vector_empty_paths` 失败） | baseline 14/14 绿；restore OK |
| 2 | `deque::push_back` 分块边界快路径 | `include/cxx14/container/deque.hpp:798` | `flip-comparison: == → !=` | **MUTATION KILLED**（5/14 测试失败） | baseline 14/14 绿；restore OK |
| 3 | `list::merge` 归并循环条件 | `include/cxx14/container/list.hpp:2219` | `flip-comparison: && → ||` | **MUTATION KILLED**（`SequenceList`/`SequenceListExtra` 失败） | baseline 14/14 绿；restore OK |

三条注入全部 **KILLED**（先全绿基线 → 注入 → 测试必须失败 → 自动还原并校验成功）；
完整输出见 `test-rewrite-container-sequences.md`（git 历史归档）§5。

### 5.1 第四轮 A 类修复：分配器扩展 tag 移动构造（A-R4-CONTAINER-001）

- 原缺陷：`vector` / `vector<bool>` 的 `(const cxx14::tag<X>&, const allocator_type&)` 无条件窃取源存储——
  目标容器用**传入 allocator** 构造，却接管**源 allocator** 分配的存储，析构时跨 allocator deallocate（UB；
  `probe/round4/container/a1_vec_tagctor_alloc.cpp` / `a4_vbool_tagctor_alloc.cpp` 的 BADFREE=1，std=0）。
  旧注释“C++98 分配器契约下分配器恒相等”是错误近似：本库允许有状态 allocator（`is_always_equal=false`）。
- 修复：按**运行期 allocator 相等性**分派——相等 → 原样 O(1) 窃取（源变空）；不等 → 用自身 allocator 经
  `__uninitialized_move_if_noexcept_a` 重建存储（`vector<bool>` 无元素级 move→`_M_copy_aligned` 复制位图）
  后清空源；异常路径释放新存储且不二次释放（`vector.hpp` 两处构造 + 注释同步）。
- 验证：两探针 cxx14 输出与 `-DORACLE_STD -std=c++14` 逐字节一致（`b.size=6/20 b.alloc=2 a.size=0`，
  `badfree=0`）；`container_alloc_ctor_stateful_test.cpp:Vector/VectorBool` 锁定（相等/不等 allocator、
  copy+alloc、`get_allocator()` 归属、全局错配释放计数=0）。


### 5.1 task-61 签名级探针先红后绿（契约签名故意改坏）

- 注入：`include/cxx14/container/vector.hpp:1372-1373`，把
  `iterator insert(const_iterator, size_type, const value_type&)` 的返回类型改为 `void`。
- 探针编译失败（红，`_review/probe-redgreen.txt`）：
  ```
  tests/api_probe/conformance.hpp:77:54: error: no matches converting function 'insert' to type
    'iterator (vector<int>::*)(const_iterator, long unsigned int, const int&)'
  tests/unit/container/api_conformance_sequences_test.cpp:584:28: error: conversion from 'void' to
    non-scalar type 'cxx14::vector<int>::iterator' requested
  ```
- 还原头文件后同一探针目标重建 PASS（绿）；`git status` 确认公开头零残留改动。
- 本任务另有**真实先红后绿**两例：list/forward_list 的 tag 移动入口对 scalar 不可实例化
  （成员指针探针红 → 修 `include/cxx14/container/{list,forward_list}.hpp` 的 tag 构造分派 → 绿），
  证据见 `_review/container-probes.md` 与 `_review/tag-red.txt`。

## 6. 完成核对清单

- [x] 公开头文件逐个列尽（5 个序列头；`container.hpp` 聚合头由 cxx14 模块契约负责）
- [x] A 类等价验证；B 类边界（tag 移动 / emplace≤8 元 / 跨 std 边界 / 数组聚合初始化 / max_size 基线口径 #125）已登记并测试；C/D 类负向用例
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include，purity gate PASS）
- [x] oracle 双标准差分 1 组（36 用例，无已知差异）
- [x] `tests/negative/container/` 覆盖 C/D 类与禁止用法（10 例，NEG-EXPECT 措辞无关，10/10 PASS）
- [x] `coverage_report.py --module container --gate` **PASS**（line 100% 3822/3822；branch 100% 1560/1560；88 条例外 = 59 结构性 + 29 条 D 类 gcov 臂号口径残余，见 §4）
- [ ] 每契约簇 mutation KILLED（3 条注入见 §5，实测结果待补）
- [x] `ctest -L cxx14_module_container` 全绿（15/15）
- [x] `test_scope_matrix` / `test_purity` 全绿
- [x] 报告说明已覆盖 / 未覆盖（含理由）/ 边界 / 验证证据
