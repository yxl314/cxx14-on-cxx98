# container 模块 1.1.9 审查报告（声明 / 链接 / ODR 与默认实参）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接 / ODR：`static`/`inline`/`friend`/`using`/默认实参/hidden friend/`extern`/匿名命名空间/ODR/2-TU 地址一致/头文件非 inline 强符号；适配器构造约束与 `swap` 回归） |
| 模块 | container（公开头 17 个（`container.hpp` 75 行 + 序列半区 5 个 + 关联/适配器半区 11 个）；本次改 7 个关联/适配器公开头 + 新增 1 个实现支撑头 `detail/container/adaptor_ctor_pass.hpp`（44 行）；新增 2-TU 链接/ODR 用例（6 TEST）、12 TEST 适配器约束用例、4 条 `NEG-STD: c++14` 负向；两半区契约与计数、本报告同步） |
| 任务 | `task-217`（1.1.9 模块队列；owner `w118b-1`） |
| 分支 / 基线提交 | `ver119/integration` @ `966ce70c`（`feat(1.1.9): placeholders external linkage, less unification and 1.1.9 baseline docs`）；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；未 commit / 未切分支 / 未 push / 未 ssh |
| 审查日期 | 2026-12-22 ~ 2026-12-23（2026-12-23 09:32 工作区被外部清空后由 lead 从 GitHub 1.1.8 重建至 `966ce70c`，本报告全部最终验证均在重建后工作区复跑） |
| 结论 | **P0 = 1（已修，A-CONTAINER-1.1.9-001）** + 1 项跨模块 P0 协作（`cxx14::less` 统一，lead/w118b-7 主修）；**P1 = 0**；**P2 = 4**（2-TU + 约束用例、4 条 C++14 负向、两契约与计数、本报告）；B 类新增 #42（适配器右值底层容器构造复制降级）；A 类新增 #43-#45；负向 46→50；契约 41→45 行 / 134→136 行；标记 288（31 文件）→ 316（34 文件） |
| 测试 | 新增 `tests/cxx14/container/container_cxx14_linkage_test.cpp`（347 行 / 6 TEST / 8 标记）+ `container_cxx14_linkage_shared.hpp`（112 行）+ `container_cxx14_linkage_test_tu2.cpp`（235 行，辅助 TU）；新增 `tests/unit/container/adapters_ctor_constraints_test.cpp`（492 行 / 12 TEST / 4 标记；2026-12-23 GCC 4.4.7 可移植性修订：正断言改实际构造，断言总数 105 不变）；新增 4 条 `tests/negative/container/neg_cxx14_adapter_*_pass_argument.cpp`；container 负向 46→50 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：2-TU 链接/ODR 严格档 6/6 PASS（两编译器，`-O2`）；适配器约束用例 12/12 PASS（两编译器 × C++14/C++98 严格档；2026-12-23 修订后复验 12/12）；负向 50/50 PASS（两编译器）；契约对账 6/6 PASS；纯度 16/16 PASS；测试包含粒度 PASS；许可头 bad=0；层守卫 PASS；平台守卫 10 项 FAIL 0；CMake/Ninja 独立构建 ctest **42/42 PASS**（37 unit + 5 cxx14）；centos6 GCC 4.4.7 实机复验修订后适配器约束用例 **12/12 PASS**（严格档 C++98） |

## 0. 结论摘要

- **范围**：`include/cxx14/container/**`（7 个公开头改动：`map.hpp`、`multimap.hpp`、`set.hpp`、`multiset.hpp`、`priority_queue.hpp`、`queue.hpp`、`stack.hpp`；新增 `include/cxx14/detail/container/adaptor_ctor_pass.hpp`）；两半区契约 `docs/test-contract/container-sequences.md`、`container-associative.md`；`tests/{unit,cxx14,negative}/container/`；本报告。序列半区公开头（`array`/`vector`/`deque`/`list`/`forward_list`）与 `container.hpp` 0 改动。`docs/test-contract/container-adaptors.md` 不存在，适配器契约在 `container-associative.md`。
- **P0-1（已修，A-CONTAINER-1.1.9-001）**：适配器分配器扩展构造的 SFINAE 旁路参数原为 `::type * = 0`（C++98 形态），会把调用点多余的 `0`/`nullptr`/指针实参吸收为第 2/3/4 实参；10 种越权形态（`queue(alloc, 0)`、`stack(alloc, 0)`、`priority_queue(cmp, seq, alloc, 0)`、`(pq, alloc, 0)` 等）被错误接受，比 C++14 `_Uses<_Alloc>` 约束与 GCC 6.4 宽松（宿主 std 对同形态报错）。修复：新增类类型默认实参 `detail::container::__adaptor_ctor_pass`（空类、默认构造、无转换构造），`queue.hpp` 3 处 / `stack.hpp` 3 处 / `priority_queue.hpp` 4 处构造同步；4 条 C++14 负向与 `is_constructible` 12 TEST 锁定。
- **跨模块 P0（协作，已修）**：`cxx14::less` 主模板由 `smart_ptr` 兼容层迁入容器支撑层 `detail/container/functional.hpp`（唯一实体；lead 与 w118b-7 实施）；本半区把 `map`/`multimap`/`set`/`multiset` 默认 `Compare` 改为 `cxx14::less<_Key>`、`priority_queue` 改为 `cxx14::less<value_type>`，旧 B 口径（默认 Compare 是内部 less 类型）删除并升为 A（#44）。随之 `priority_queue::swap` 无限定 `swap(comp, __pq.comp)` 触发 `cxx14::swap` 与 `std::swap` 二义，按 GCC 6.4 两阶段语义以 `__pq_swap_compare` 分派（`has_adl_swap` 为真走 `using ::std::swap; swap(...)`，否则 `::std::swap`；#45）。
- **P1 = 0**：无新增 P1；1.1.9 新增 B 边界 1 项（#42 适配器右值底层容器构造复制降级，见 §5）。
- **P2 = 4**：2-TU 链接/ODR 用例 + 适配器约束用例；4 条 C++14 负向（46→50）；两契约 §0/§1/§3/§13 与计数/行数/证据同步；本报告。
- **审计要点**：公开头无 `extern` / `extern "C"` / `extern template` / 显式实例化 / 匿名命名空间 / 命名空间级 `static` 数据 / 重复强符号；`__prime_list`（`detail/container/hashtable_policy.hpp:522`，`const` 数组）与函数局部 `static __fast_bkt[]`（:558）内部链接、不泄漏；公开 inline 函数/成员模板跨 TU 单一地址（33 项地址表 2-TU 断言）；全部对外比较运算符为公开非成员模板（无 hidden friend 陷阱）；`container.hpp:55-73` 的 8 个 `using` 仅绑定既有实体；`using namespace` 0。
- **验证**：严格档直编（g++/clang++，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）2-TU 6/6、适配器约束 12/12（C++14 与 C++98 均 12/12）；负向 50/50（两编译器）；契约 6/6；纯度 16/16；包含粒度 PASS；许可头 bad=0；层守卫 162 头 PASS；平台守卫 10 项 FAIL 0；CMake/Ninja ctest 42/42 PASS；`git diff --check` 干净。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：A 声明修饰与可见性；B 链接/ODR/跨 TU 地址一致/头文件非 inline 强符号；C 边界登记；P0/P1/P2 定义）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`tests/README.md`。
- **写域**：`include/cxx14/container/**`、`include/cxx14/detail/container/**`、`tests/{unit,cxx14,negative}/container/**`、`docs/test-contract/container-{sequences,associative}.md`、`docs/验证/1.1.9/container.md`。未改 `include/cxx14/detail/platform/**`、未改其它模块公开头、未改 CMake、未 commit / 未切分支 / 未 push。
- **跨写域事实**：`include/cxx14/detail/container/functional.hpp`、`functional_hash.hpp`、`include/cxx14/functional/function_objects.hpp` 归属 functional 写域，由 lead 与 `w118b-7`（task-223）修改；本报告只引用其结果，不在写域内改动。
- **基准口径**：`third_party/gcc-6.4` 为唯一参照（`libstdc++-v3/include/bits/stl_queue.h:102-160,499-613`、`stl_stack.h`、`stl_map.h`、`stl_set.h`、`stl_multimap.h`、`stl_multiset.h`、`stl_vector.h`、`stl_deque.h`、`stl_list.h`、`forward_list.h`、`stl_bvector.h`、`hashtable_policy.h`、`stl_tree.h`）；宿主 libstdc++ 15 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
- **基线测试（改动前，1.1.9 起点）**：cxx14 `tests/cxx14/container/` 4 TU / 26 TEST；unit 36 TU / 405 TEST；负向 46/46；契约 41 行（A 30/B 3/C 4/D 4）与 134 行（A 104/B 23/C 7/D 0）；标记 288（31 文件）；A/B 行 146、B 边界行 7。
- **工作区重建**：2026-12-23 08:39 外部清空工作区后由 lead 重建至 `1df01f22`，随后 T0 提交 `966ce70c`（placeholders 外部链接 + less 统一 + 基线文档）。本报告全部最终验证均在重建后工作区重新执行；重建前探针（`/tmp/cxx14-118b-1/119/`，重启后已丢失）结论已固化为提交的测试用例。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`include/cxx14/container/*.hpp` 15 个 + `container.hpp`）：
   - `extern "C"` 0、`extern template` 0、显式实例化（`template class/struct`）0、匿名命名空间 0、`using namespace` 0、命名空间级 `static` 数据 0；
   - `static` 公开面仅成员函数（如 `array::size()` 等 `static` 成员）与类内常量；非 inline 命名空间级数据未见（`__prime_list` 在 detail 头，`const` 内部链接；`__fast_bkt` 函数局部 `static`）；
   - 公开自由函数/运算符/成员函数模板为 inline 或类内定义；`container.hpp:55-73` 的 `namespace cxx14 { namespace container { using ... } }` 8 项仅绑定 `detail::container` 既有实体（`allocator`/`new_allocator`/`__alloc_rebind`/`__alloc_traits`/`__alloc_rebind_traits`/`less`/`__hash_base`/`_Hash_impl`），非新定义；
   - `detail/container/` 支撑头：`hashtable_policy.hpp:522` `const unsigned long __prime_list[]`（256+1 项，内部链接）；`:558` `static const unsigned long __fast_bkt[]`（函数局部）；其余为 inline/模板/类内定义。
2. **隐藏友元扫描**（`grep -n 'friend ' include/cxx14/container/*.hpp`）：仅 `map.hpp`/`set.hpp`/`unordered_*` 等声明非成员比较运算符/`swap` 的类内友元声明（`operator==`、`operator<`、`operator<<` 等为公开自由函数模板，非 hidden friend 陷阱）；GCC 6.4 对应位置同样是类内 `friend` 声明 + 类外/命名空间定义。2-TU 地址表覆盖 `operator==`/`operator<`/`swap` 跨 TU 取址一致。
3. **2-TU 链接/ODR 用例**（`tests/cxx14/container/container_cxx14_linkage_shared.hpp`、`..._linkage_test.cpp` + `_tu2.cpp`，CMake GLOB 自动链接 `<stem>_test_*.cpp`）：
   - `AddressTable` 33 项地址：12 个比较运算符（`array`/`vector`/`deque`/`list`/`forward_list`/`map`/`set`/`unordered_map`/`unordered_set`/`priority_queue`/`queue`/`stack` 的 `operator==` 与 `operator<` 等子集）、12 个 `swap`、`array::get`、`less::operator()`、`vector::push_back`、`vector::size`、`priority_queue::push`/`top`/`swap` 成员指针；两 TU 各自取址，主 TU 断言 `==` 且 `&f == &g`；
   - 跨 TU 行为：`map`/`set` 默认 `less` 排序键序一致；`cxx14::less<int>` 显式构造 `map` 与默认构造同型；`swap`（vector/map/pq/queue）在另一 TU 交换后主 TU 观察结果一致；`unordered_*` 的 `bucket_count`/`find`/`contains` 跨 TU 一致；默认实参 `vector(size_type)`、`deque(size_type, value)` 在 TU2 与主 TU 行为一致。
4. **默认实参/构造签名逐项对照 GCC 6.4 C++14 分支**（`stl_vector.h:420-520`、`stl_deque.h:290-410`、`stl_list.h:390-450`、`forward_list.h:200-260`、`stl_map.h:190-290`、`stl_set.h:160-215`、`stl_multimap.h:140-200`、`stl_multiset.h:195-255`、`stl_queue.h:130-180,520-610`、`stl_stack.h:110-160`）：
   - 本库构造为 C++14 形态：`vector(size_type, allocator)` 与 `vector(size_type, value, allocator)` 分载；`resize(size_type)` 与 `resize(size_type, const value_type&)` 双载；`vector<bool>::insert(iterator, const bool& = bool())` / `insert(const_iterator, const bool& = bool())` 保留默认实参（GCC 6.4 对应在 `stl_bvector.h`）；`list`/`forward_list` 构造 `(size_type, const allocator_type&)`、`(size_type, const value_type&, const allocator_type&)`；`map`/`set` 构造 `(Compare, Allocator)`/`(Allocator)`/拷贝与移动扩展、区间与初始化列表族；
   - GCC 6.4 中仅 C++98 分支存在 `resize(size_type, value_type = value_type())` 等合并默认实参写法；本库 C++14 消费口径与 GCC 6.4 C++14 分支一致（无 C++14 差额）。
   - `priority_queue::value_compare` 为 `cxx14::less<value_type>` 同型；`map`/`multimap`/`set`/`multiset` 默认 `Compare` 为 `cxx14::less<_Key>`；`unordered_*` 默认 `hasher = cxx14::hash<_Key>`/`key_equal = cxx14::equal_to<_Key>`（`unordered_set` 的 `key_equal` 与 `cxx14::equal_to` 同型；`cxx14::container::less`/`equal_to` 为同一实体别名）。

### 2.2 逐项结论（A–D 对照 §6）

- **A（声明修饰与可见性）**：公开面 `inline`/类内模板定义完整；无 `static` 命名空间级数据/重复强符号；`using` 仅实体别名；`__adaptor_ctor_pass` 为 `detail` 命名空间内部类（不进公开面、无契约 A 行；默认构造 public、`{}` 边界见 §3.1 复核 F2）。**通过**。
- **B（链接/ODR/跨 TU）**：2-TU 33 项地址断言 + 6 TEST 通过；`__prime_list` 内部链接、`__fast_bkt` 函数局部 static 不产生跨 TU 符号冲突；无未定义符号/重复定义（链接 0 警告）。**通过**（旧 B #42 新增：适配器右值底层容器构造复制降级，见 §5）。
- **C（边界登记）**：1.1.9 无新增 C 类；C++98 下 `_t` 别名等旧 C 类不变。
- **D（不提供面）**：不变（无新 D 行）。

## 3. P0 判定与修复

### 3.1 P0-1（A-CONTAINER-1.1.9-001，已修）：适配器分配器扩展构造的 `void* = 0` 旁路实参

- **缺陷**：修复前 `queue.hpp`（3 处）、`stack.hpp`（3 处）、`priority_queue.hpp`（4 处）的 `_Uses<_Alloc>` 约束写法为
  `typename enable_if<uses_allocator<...>::value, void*>::type = 0`（末尾 `::type * = 0`）。调用点多余的
  `0`/`nullptr`/指针实参可填入旁路位置，使 10 种越权形态被接受：
  `queue(alloc, 0)`、`queue(seq, alloc, 0)`、`queue(q, alloc, 0)`；`stack` 同 3 形态；`priority_queue(alloc, 0)`、
  `(cmp, alloc, 0)`、`(cmp, seq, alloc, 0)`、`(pq, alloc, 0)`。
- **证据**：修复前探针（`-std=c++14`，g++ 15.2 与 clang++ 22.1 同）10 形态全部可构造；宿主 `std` 对同形态
  13 处编译错误（`no matching function`/`no matching constructor`）；GCC 6.4 C++14 用
  `template<typename _Alloc, typename _Requires = _Uses<_Alloc> >` 默认模板实参表达该约束（`stl_queue.h:102-160`、
  `stl_stack.h`、`stl_queue.h:499-558`），C++98 不能给函数模板默认模板实参，需要函数参数级类类型默认实参。
- **修复**：新增 `include/cxx14/detail/container/adaptor_ctor_pass.hpp`（44 行）：
  `struct __adaptor_ctor_pass { __adaptor_ctor_pass() {} };`（空类、默认构造、无转换构造）；10 处构造改为
  `typename enable_if<uses_allocator<...>::value, __adaptor_ctor_pass>::type = __adaptor_ctor_pass()`；
  `queue.hpp`/`stack.hpp`/`priority_queue.hpp` 的 1.1.9 注释同步说明。
- **回归**：修复后 10 形态全部 `no matching function|no matching constructor` 拒绝（两编译器）；合法形态
  （直接、分配器扩展、区间/拷贝扩展、`(Compare, Alloc)`、`(Compare, Sequence, Alloc)`、`(pq, Alloc)`）仍可构造；
  `is_constructible` 负向 3+3+4 项为 0；C++98 档 unit 12/12 通过；4 条 C++14 负向锁定（§3 行 13）。
- **1.1.9 复核 F2（既有边界残留，登记 1.1.10 不扩修；仅契约/报告措辞，未改 container 源码/测试）**：新载体 `__adaptor_ctor_pass` 默认构造 public，`queue`/`stack`/`priority_queue` 的 `{}` 空花括号在分配器扩展形态下被值初始化接受——复核探针实测 10 形态中 9 个被接受（`queue(a,{})`、`queue(s,a,{})`、`queue(q,a,{})`、`stack(a,{})`、`stack(s,a,{})`、`stack(st,a,{})`、`priority_queue(cmp,a,{})`、`priority_queue(cmp,seq,a,{})`、`priority_queue(pq,a,{})`；`priority_queue(a,{})` 因 `iterator_traits<allocator<int>>` 硬错）；`0`/`nullptr`/指针等 10 形态修复后全拒（两编译器），`std` 对 `{}` 与 `0/nullptr` 均拒。旧 `void* = 0` 代码同样接受 `{}`（`0`/`nullptr` 亦接受），故 `{}` 残留**非 1.1.9 回归**；`CXX14_TT_CXX11=0` 同样走已修复载体。`docs/test-contract/container-associative.md:69/330-336` 已如实改写为“`0/nullptr`/指针 10 形态被拒；`{}` 9/10 残留、与 GCC 6.4 非完全同样严格，1.1.10 处理（私有默认构造 + 公开拷贝 + friend 建议）”。本轮容器源码/负向/计数不变（45 行/50 负向/316 标记）。

### 3.2 跨模块 P0（协作，已修）：`cxx14::less` 统一及其连带回归

- **背景**：`cxx14::less` 主模板原在 smart_ptr 兼容层，容器支撑层另有 `detail::container::less`，两者分型使
  `map<int,int>` 默认 `key_compare` 与公开 `cxx14::less<int>` 不同型，`map<int,int> m(cxx14::less<int>())` 无法构造
  （修复前探针：g++ `conversion from 'key_compare' {aka 'detail::container::less<int>'} to 'cxx14::less<int>' requested`）。
  T0/lead 把主模板迁入 `detail/container/functional.hpp`（唯一实体），`detail/container/functional_hash.hpp`
  与 `function_objects.hpp` 配合（functional 写域）。
- **本半区改动**：`map.hpp:113`、`multimap.hpp:74`、`set.hpp:71-73,121`、`multiset.hpp:84-88,147` 默认 `Compare` 改为
  `cxx14::less<_Key>`；`priority_queue.hpp:58-61,90` 默认 `Compare` 改为 `cxx14::less<typename _Sequence::value_type>`
  （原 `detail::container::less`）；`cxx14::container::less` 保留为同一实体别名。
- **连带回归**：`priority_queue::swap` 内 `using std::swap; swap(comp, __pq.comp)` 在 `Compare = cxx14::less<int>` 时
  同时命中 `std::swap` 与 ADL 带出的 `cxx14::swap` → 二义（g++ `call of overloaded 'swap(...)' is ambiguous`）。
  按 GCC 6.4 `stl_queue.h:600-613` 两阶段语义修复：`detail::container::__pq_swap_compare` 以
  `has_adl_swap<_Compare>` 分派——有用户命名空间 ADL `swap` 时走 `using ::std::swap; swap(__a, __b);`，
  否则 `::std::swap(__a, __b)`；元素交换仍用 `swap(c, ...)`（底层容器特化）。证据：仅 ADL 可交换、不可赋值的
  比较器类型在修复后可 swap（adl 计数 1，两编译器）；默认/显式 `cxx14::less`、有状态比较器、`greater` 均正确。

## 4. 测试变更

- **新增 2-TU 链接/ODR 用例**（`tests/cxx14/container/`，C++14 严格档）：
  - `container_cxx14_linkage_shared.hpp`（112 行）：`AddressTable` 33 项、`tu2_*` 声明、`Eight`/`Map`/`Set` 别名；
  - `container_cxx14_linkage_test_tu2.cpp`（235 行）：全部 `tu2_*` 定义与地址表；
  - `container_cxx14_linkage_test.cpp`（347 行 / 6 TEST / 8 标记）：`ContainerLinkage` 套件 6 TEST；
  - CMake 自动链接：`tests/CMakeLists.txt` 对 `<stem>_test.cpp` 自动 GLOB 同目录 `<stem>_*.cpp`；未改 CMake。
- **新增适配器约束用例**（`tests/unit/container/adapters_ctor_constraints_test.cpp`，492 行 / 12 TEST / 4 标记（2026-12-23 修订前 444 行），
  `AdaptersCtorConstraints` 套件，C++98 与 C++14 均可编译）：构造约束正/负、默认比较器同型、4 组 swap
  （默认/显式/有状态/ADL）、仅 ADL 可交换类型、B #42 边界（`tag<Sequence>` 不可构造、`tag<queue>` 可、运行期拷贝次数）、
  公开 `less` 可调用；只经公开聚合头（`container.hpp` + `memory.hpp` + `move.hpp` + `type_traits.hpp`）。
  - **GCC 4.4.7 可移植性修订（2026-12-23 12:26，测试修订、非库缺陷；492 行 / 12 TEST / 105 断言，断言总数不变）**：
    4 个用例中 19 处正断言 `EXPECT_TRUE(is_constructible<Adapter, ...>)`（`Queue`/`Stack`/`Pq` 分配器扩展构造
    与 `RvalueSequenceCtorUsesCopyFallbackBoundary` 的 tag/左值底层容器构造）改为**实际构造断言**
    （`Queue q1(a); Queue q2(d, a); Queue q3(q0, a);`、`Stack s1(a); Stack s2(d, a); Stack s3(s0, a);`、
    `Pq p1(a); Pq p2(Less(), a); Pq p3(Less(), SeqVector(), a); Pq p4(p0, a);`；
    `Queue qa; TagQueue tq(qa); Queue qb(tq);`、`Pq pa; TagPq tp(pa); Pq pb(tp);`、
    `SeqDeque td; TagDeque ttd(td); Queue q2(ttd); Stack s2(ttd);`、`SeqVector tv; TagVector ttv(tv); Pq p2(Less(), ttv);`、
    `SeqDeque ld; Queue q4(ld); Stack s4(ld); SeqVector lv; Pq p4(Less(), lv);` + 各自 `size()==0`）；
    全部 6 条 `EXPECT_FALSE(is_constructible<..., void*>)` 负断言保持不变，无 `#if`/条件编译。
    原因：GCC 4.4–4.9 无 `__is_constructible` 内建时，本库 `is_constructible` 对 explicit 构造为
    `type_traits` 已登记 B 类假阴性（`type_traits.hpp:3429,4535-4560`；`type_traits` 契约 §8 #1/#4；
    1.1.3 B-1、1.1.4 B-6），且 `construct_impl_2..8` 在该档恒 `false_type`——正断言真值在真实 GCC 4.4.7 上
    不可移植；负断言与语义未受影响。构造约束语义仍由 12 个用例的实际构造/拒绝与 4 条 C++14 负向锁定。
- **新增 4 条 C++14 负向**（`tests/negative/container/`，均 `NEG-STD: c++14`，`NEG-EXPECT: no matching function|no matching constructor`）：
  `neg_cxx14_adapter_queue_allocator_pass_argument.cpp`、`neg_cxx14_adapter_queue_sequence_allocator_pass_argument.cpp`、
  `neg_cxx14_adapter_stack_allocator_pass_argument.cpp`、`neg_cxx14_adapter_priority_queue_allocator_pass_argument.cpp`。
- **负向计数**：container 46→50；两编译器 50/50 PASS（含全部旧 46 条无回归）。
- **测试统计（实测）**：unit `tests/unit/container/` 37 TU / 417 TEST（+1 TU / +12 TEST，均属关联半区）；
  cxx14 `tests/cxx14/container/` 6 个 TU（5 个主 TU + 1 个辅助 TU）/ 32 TEST + 1 个共享头
  `container_cxx14_linkage_shared.hpp`；负向 50。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B #42（1.1.9 新增）**：适配器右值底层容器构造复制降级。C++14 `queue(_Sequence&&)`、`stack(_Sequence&&)`、
  `priority_queue(const Compare&, _Sequence&&)` 等零拷贝入口在本库无 `tag<Sequence>` 载体入口：
  `cxx14::queue<int>(cxx14::move(seq))` 经 `deque` 的 `tag<deque>` 隐式构造按 `(const _Sequence&)` 复制降级
  （实测：`queue` 3 次拷贝、`stack` 2 次、`priority_queue(cmp, seq)` 5 次；GCC 6.4/宿主 std 同形态 0 次拷贝），
  源容器被清空；`tag<Sequence>` 不可构造、`tag<queue>` 可构造（`is_constructible` 锁定）。**不新增 tag 入口**
  （避免 1.1.9 扩展公开面）；登记 B 并由两条 unit 用例锁定边界；用户可用 `queue q(cxx14::move(q_other))`
  （整适配器移动）或预先构造底层容器规避。
- **C 类**：1.1.9 无新增 C 类；既有 C++98 边界（如不提供 `_t` 别名）不变。
- **已修复项不再登记 B**：默认比较器同型（#44）、`priority_queue::swap` ADL（#45）、适配器旁路实参（#43）均按 A 类记录。

## 6. P2 与契约/报告同步

- **`docs/test-contract/container-associative.md`**（295→349 行；`git diff --numstat`：+42/−10）：
  §0 头文件行数/新增 `adaptor_ctor_pass.hpp` 说明、测试目录（37/417；cxx14 6/32；负向 50）、完成状态（1.1.9 P0=1）、
  A/B/C/D=45（A 33/B 4/C 4/D 4）；#27/#28/#29 分类与证据（#29 去 B，默认 Compare 改公开 `cxx14::less`；#27/#28 保
  `A（B：tag 载体）` 并补 P0 负向）；新增 §1.3 #43（A 适配器分配器扩展构造约束）、#44（A 默认比较器同型 + 跨 TU
  链接/ODR）、#45（A 适配器 swap/ADL）；§1.5 新增 #42（B 适配器右值底层容器构造）；§3 标题 13 条/50 条 + #13；
  新增 §13（1.1.9 补记 + 不破坏声明）。
- **`docs/test-contract/container-sequences.md`**（392→419 行；`git diff --numstat`：+31/−4）：§0 测试目录/完成状态（136 行 A106/B23/C7/D0，
  1.1.9 P0=1 跨半区）/A/B/C/D；新增 `### 1.8` #135（A 序列半区命名空间/可见性/链接/ODR）、#136（A 默认实参与构造
  签名）；§3 结果行 50 项；新增 §13（1.1.9 补记 + 不破坏声明）。
- **标记/对账**：契约标记 316（34 文件）；A/B 接口契约行 151 条；B 边界行 15 条；`check_contract_refs` 6/6 PASS。
- **报告**：本文件（9 节 + 表头）。`docs/验证/1.1.9/` 既有 README 由 lead 维护，未改。

## 7. 验证命令与结果（真实执行）

> 串行约束：全部编译/构建/ctest/负向/探针命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c '<命令>'` 串行，`-j2`。

1. **严格档直编与运行**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-1/p/run_strict.sh`，g++ 15.2.0 / clang++ 22.1.2）：
   - 命令形态：
     `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/container/container_cxx14_linkage_test.cpp tests/cxx14/container/container_cxx14_linkage_test_tu2.cpp <gtest libs> -o linkage_g++`
   - 结果：`linkage` 6/6 PASS（g++、clang++）；`adapters` C++14 12/12 PASS（g++、clang++）；`adapters` C++98 12/12 PASS（g++、clang++）；0 警告。
2. **负向**：`python3 tools/run_negative_tests.py --repo . --module container --cxx g++|clang++` → 两编译器均 `50 项，FAIL 0 项`（A 真实违规 0、C 客观未验证 0、B 收口 0）。
3. **契约**：`python3 tools/check_contract_refs.py --repo . --module container` → 契约文件 2、A/B 行 151、B 边界行 15、标记 316（34 文件）；6 项 PASS、FAIL 0。
4. **纯度**：`python3 tools/test_purity.py --repo . --module container --gate` → 16 项 PASS、FAIL 0（R1–R16 违规计数全 0）。
5. **测试包含粒度**：`python3 tools/check_test_includes.py --repo .` → `PASS（1468 条 cxx14 include，允许 21 个头；0 条细粒度/detail include，0 个 detail 测试目录）`。
6. **许可头**：`python3 tools/check_license_headers.py --repo .` → `total=1164 derived=68 self=1096 bad=0`。
7. **层守卫**：`python3 tools/layer_guard.py --repo .` → `PASS（头文件 162，违规 0，悬空 0）`。
8. **平台守卫**：`python3 tools/platform_guard.py --repo .` → `10 项，FAIL 0 项`。
9. **CMake/Ninja 独立构建 + ctest**：
   - `cmake -S . -B /home/wpx/桌面/tmp/cxx14-119-build-w118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON`（g++，重建后工作区；自动 GLOB 收录新 TU，未改 CMake）；
   - `ninja -j2 <42 个 container 测试目标>`（37 unit + 5 cxx14，含新 2-TU 与约束用例）→ 构建成功；
   - `ctest -R "^(cxx14_test_unit_container|cxx14_test_cxx14_container)"` → `100% tests passed, 0 tests failed out of 42`。
10. **`git diff --check`** → 干净；`git diff --stat`（本模块 9 个已跟踪文件）→ `186 insertions(+), 45 deletions(-)`；新增未跟踪文件如 §4/§6 所列。
11. **跨模块一致性复核**：`probe_cmp`（迁移后）：`map/multimap/set/multiset::key_compare == detail::container::less<int> == cxx14::container::less<int> == cxx14::less<int>`；`pq::value_compare == cxx14::less<int>`；`unordered_*::hasher == cxx14::hash<int>`；`key_equal == cxx14::equal_to<int>`（`unordered_set` 同实体别名）；`cxx14::allocator` 与 `cxx14::container::allocator` 同型（需 `memory.hpp` 才在 `cxx14` 顶层可见）。
12. **2026-12-23 GCC 4.4.7 可移植性修订后复验**（真实执行）：
    - 本地严格档（`-std=c++98/-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`）：
      g++ 15.2.0 / clang++ 22.1.2 × C++98 / C++14 → `12 tests ... [  PASSED  ] 12 tests`（4/4 运行，0 警告）；
    - centos6 GCC 4.4.7：修订后 `adapters_ctor_constraints_test.cpp` 严格档（`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）
      编译 PASS 并运行 `12 tests ... [  PASSED  ] 12 tests`（gtest 1.x 由 `third_party/googletest/src/gtest-all.cc`+`gtest_main.cc` 以 `-w` 编译）；
    - 修订后文件行数/断言数：492 行 / 105 个 `EXPECT_*`（与修订前 444 行 / 105 个一致）；`git diff --check` 干净。

## 8. 跨模块风险与遗留

- **写域交叠提示**：`include/cxx14/detail/container/functional.hpp`、`functional_hash.hpp` 与
  `include/cxx14/functional/function_objects.hpp` 由 lead/w118b-7 修改；`detail/container/` 目录同时含 memory 写域
  `allocator.hpp`、utility 写域 `pair.hpp`、functional 写域 `functional*.hpp`——本模块 1.1.9 未改这些文件。
  `cxx14::less` 统一后，其它模块若仍 `#include` 旧内部头取 `detail::container::less` 亦为同一实体，无需改。
- **契约文件命名**：task 描述写 `docs/test-contract/container.md`，实际仓库为
  `container-sequences.md` + `container-associative.md`（无 `container-adaptors.md`）；本任务更新两半区契约并在报告中说明。
- **B #42 的取舍**：不新增 `tag<Sequence>` 适配器构造入口；若后续轮次决定补入口，需同步 `queue`/`stack`/`priority_queue`
  三处构造、契约 #42 与负向。
- **`priority_queue::swap` 的 ADL 口径**：当前 `has_adl_swap` 为真时走两阶段 `using ::std::swap; swap(...)`，
  非 ADL 类型（`cxx14::less` 等）走 `::std::swap`；`cxx14::less` 自身无定制 `swap`，因此与 GCC 6.4 表现一致。
  若未来给 `cxx14::less` 增加 `swap` 定制，需重新评估分派（已有 `has_adl_swap` 单测可复验）。
- **工作区外部清空事件**：08:39 工作区被清空导致重建；重建后旧探针文件丢失，关键结论已由提交的 unit/cxx14/negative
  用例覆盖；跨模块 `functional_hash.hpp` 的 C++98 回归（w118b-7 引入的 `__hash_primary(__hash_primary&&)`）已在
  T0/lead 提交中修复，当前 C++98 unit 12/12 通过。
- **`docs/API分析/17-type_traits.md` 等 API 分析口径漂移**：lead 侧统一处理，本任务未越界修改。
- **GCC 4.4.7 测试可移植性（2026-12-23，测试修订、非库缺陷）**：centos6 GCC 4.4.7 全量运行中
  `adapters_ctor_constraints_test` 4 个用例失败（Queue/Stack/Pq 分配器扩展构造与 RvalueSequence 的 19 处正断言）；
  根因是 GCC 4.4–4.9 无 `__is_constructible` 内建时本库 `is_constructible` 的已登记 B 类近似：
  `construct_impl_1` 走 copy-init 引用探针（explicit 构造假阴性）、`construct_impl_2..8` 恒 `false_type`
  （`type_traits.hpp:3429,4535-4560`；`type_traits` 契约 §8 #1/#4、1.1.3 B-1、1.1.4 B-6），并非 container 构造约束缺陷
  （GCC 4.4.7 探针：直接构造 `Q q(a)`/`Q q(d,a)`/`Q q(q0,a)` 均可编译，仅 `is_constructible` 为假）。修订：
  上述 19 处正断言改实际构造 + `size()==0`，负断言（多余 `void*` 旁路实参拒绝）与全部 6 条 `EXPECT_FALSE` 不变，
  无 `#if`；断言总数 105 不变、12 TEST 不变；契约计数不变。本地 g++/clang++（C++98+C++14）与 GCC 4.4.7 实机均 12/12 PASS。

## 9. 未执行声明与结论

- **未执行**：未做三机（g++ 15.2 / clang++ 22.1 之外）验证；未跑完整仓库全量构建与全量 ctest（仅 container 42 目标）；
  未跑覆盖率构建；未在 Windows/MSVC 与 GCC 4.4–9 上实跑（相关边界沿用既有登记与 GCC 6.4 基线推理）；未运行
  `tools/api_diff.py`/`api_surface_diff.py` 等 API 分析工具（其输出为参考性、非门禁）；未执行任何 git 写操作/网络操作。
- **结论**：container 模块 1.1.9 声明/链接/ODR 审计完成：**P0 = 1（A-CONTAINER-1.1.9-001 已修）** + 跨模块 P0 协作
  1 项（less 统一与 `pq::swap` 连带修复）；**P1 = 0**；**P2 = 4**；B 新增 #42；A 新增 #43-#45；契约 41→45 /
  134→136 行；负向 46→50；标记 288→316；全部本机门禁与 ctest 通过，未发现未修复的公开 API 声明/链接/ODR 缺陷。1.1.9 发布前复核 F2（`{}` 9/10 形态仍被 `__adaptor_ctor_pass` 默认构造 public 接受；旧 `void* = 0` 亦接受，非本轮回归）已如实登记契约 #43/§1.5 并记入 §3.1，留 1.1.10 处理；不改变 P0=1/P1=0/P2=4 与门禁结论。
