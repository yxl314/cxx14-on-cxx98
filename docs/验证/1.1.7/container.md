# 1.1.7 container 审计与整改报告（virtual / override / final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（virtual / override / final） |
| 模块 | container（公开头 17 个 + 支撑层 `include/cxx14/detail/container/` 13 个；本轮改 `include/cxx14/detail/container/hashtable_policy.hpp`（+9/−3，12 行改动），并新增 C++14 测试 TU 1 个、`NEG-STD: c++14` 负向用例 5 条、更新契约文档 2 份、新增本报告） |
| 任务 | `task-163`（owner worker-3，1.1.7 审查线程池） |
| 基线 | 集成分支 `ver117/integration`（自 `main` `e282d19b` 切出），共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；T0 `override_spec.hpp`（task-161）与 T1 `NEG-STD: c++14`（task-162）已落盘。参考：C++14 N4140 [class.derived]/1、[class.virtual]、[class.dtor]/9、[namespace.std]/1；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/hashtable_policy.h:958-998`（`:966`）、`bits/stl_tree.h:594`、`bits/stl_vector.h:79-80`、`bits/stl_deque.h:547-548`、`bits/stl_list.h:323-324`、`bits/forward_list.h:281-282`；宿主 libstdc++ 15 `bits/hashtable_policy.h:1012`、`bits/stl_tree.h:1304`、`bits/stl_vector.h:139-140`、`bits/stl_deque.h:545-546`、`bits/stl_list.h:767-768`、`bits/forward_list.h:619-620` |
| 结论 | **P0 = 1**（`A-CONTAINER-1.1.7-001`：`unordered_*` 与空 `final` Hasher/KeyEqual/Allocator 组合时从 final 基类派生硬错误，已修复并正/负向锁定）；**P1/B 无新增需修**：5 条 B 边界登记（tree/vector/deque/list/forward_list 的 final 分配器 EBO 与 GCC 6.4/宿主 15 一致、不修；C++98/C++11 档宏语义；公开容器类非 final/无虚函数/无 override）；**P2**：新 TU、5 负向、契约文档计数与 1.1.7 补记、本报告 |
| 测试 | 新增 `tests/cxx14/container/container_cxx14_final_test.cpp`（1 TU / 6 TEST / 7 条 `static_assert` / 60 条 `EXPECT_*/ASSERT_*`，508 行）；`tests/cxx14/container/` 合计 3 TU / 15 TEST（既有 2 TU / 9 TEST 未改）；`tests/negative/container/` 37 → 42 条（新增 5 条 `NEG-STD: c++14`）；`tests/unit/container/` 36 TU / 405 TEST 未改 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）；新 TU 6/6 PASS（两编译器，严格档 0 告警）；既有 cxx14 2 TU 9/9 PASS（两编译器）；负向 42/42 PASS（两编译器）；受影响面 C++98 回归：关联容器+适配器 12 TU / 92 TEST PASS（g++）；C++98 冒烟、C++11 final 哈希探针、`-Wsuggest-override`（两编译器 0 告警）、契约/purity/include/license/layer/platform 门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2，clang 默认使用 libstdc++ 15）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机编译运行；MSVC 与多机数据不在本轮 worker 范围；1.1.7 尚未发布，未做三机严格验证。本轮结论只基于本机真实执行的命令。

## 1. 审计口径与 P 级定义

- 审计对象：
  - 公开头 17 个：`include/cxx14/container/{array,container,deque,forward_list,list,map,multimap,multiset,priority_queue,queue,set,stack,unordered_map,unordered_multimap,unordered_multiset,unordered_set,vector}.hpp`。
  - 支撑层 13 个：`include/cxx14/detail/container/{algorithm,allocated_ptr,allocator,functional,functional_hash,hashtable,hashtable_policy,iterator,memory,pair,string_hash,throw_helpers,tree}.hpp`。其中本轮仅改 `hashtable_policy.hpp`（容器归属）；`pair.hpp`（utility）、`functional.hpp`（container 归属但本轮未改）、`functional_hash.hpp`（functional）、`allocator.hpp`（memory）未动。
- 判定口径（1.1.7）：
  - **P0**：C++14 标准/基类契约要求的覆盖或 `final` 约束被违反并导致硬错误或运行时错误（例：虚函数签名不匹配/未覆盖、`override` 缺失导致静默隐藏、`final` 类型被当作可派生基类、多态删除缺虚析构、访问控制错误）。
  - **P1-B**：标准未要求、或本库以 C++98 基础实现无法忠实表达、或宿主/上游存在同类边界，需登记并锁定为负向/边界。
  - **P2**：文档（契约/报告）、测试缺口、计数滞后等。
- 标准与参考实现基线：
  - **C++14 [class.derived]/1**：`final` 类不可用作基类；[class.virtual] 定义 `override`/`final` 语义与协变返回；[class.dtor]/9 多态删除要求基类虚析构。
  - **C++14 容器条款**（[container.requirements]、[associative.reqmts]、[unord.req]、[sequence.reqmts]）：不要求容器公开类为 `final`，不要求虚函数/虚析构；GCC 6.4 容器公开类均无 `virtual`/`override`/`final` 声明，内部实现通过基类 EBO 封装分配器/哈希/比较器。
  - **GCC 6.4**：`_Hashtable_ebo_helper` 默认实参为 `!__is_final(_Tp) && __is_empty(_Tp)`（`bits/hashtable_policy.h:966`）；红黑树 `_Rb_tree_impl : public _Node_allocator`（`stl_tree.h:594`）、`vector::_Vector_impl : public _Tp_alloc_type`（`stl_vector.h:80`）、`_Deque_impl : public _Tp_alloc_type`（`stl_deque.h:548`）、`_List_impl : public _Node_alloc_type`（`stl_list.h:324`）、`_Fwd_list_impl : public _Node_alloc_type`（`forward_list.h:282`）均**未**排除 `final` 类型。
  - **宿主 libstdc++ 15**：`_Hashtable_ebo_helper` 同样为 `!__is_final(_Tp) && __is_empty(_Tp)`（`bits/hashtable_policy.h:1012`）；`tree/vector/deque/list/forward_list` 同样直接以分配器为基类（`bits/stl_tree.h:1304`、`bits/stl_vector.h:139-140`、`bits/stl_deque.h:545-546`、`bits/stl_list.h:767-768`、`bits/forward_list.h:619-620`），未排除 `final`。
  - **属性族基线**：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 在 C++14+ 标准模式展开为 `override`/`final`，C++98/C++11 为空；`CXX14_DETAIL_IS_FINAL(_Tp)` 展开为 `__is_final(_Tp)`（`CXX14_COMPILER_GNU_BEFORE_4007` 时回退 `0`），均为内部/兼容入口（`include/cxx14/detail/platform/compiler/override_spec.hpp`，由 `platform.hpp:51` 引入）。`hashtable_policy.hpp` 直接 `#include <cxx14/detail/platform/compiler/override_spec.hpp>`（`:6`），与旁侧 `noexcept_spec.hpp` 的独立包含方式一致。

## 2. 规范清单与对照表

### 2.1 全模块 virtual / override / final 盘点

| 范围 | 事实（源码位置） | 结论 |
|---|---|---|
| 公开头 17 个 | 无 `virtual` 函数、无 `override`/`final` 声明、无公开多态基类；容器公开类均非 `final`、无用户声明析构/虚析构 | 与 GCC 6.4、C++14 容器条款一致；无 P0 |
| `hashtable_policy.hpp` | 内部实现大量以模板实参为基类（EBO）：`_Hash_code_base` → `_Hashtable_ebo_helper<0,_ExtractKey>/<1,_Hash>`（`:636-638`、`:717-721`、`:805-809`）；`_Hashtable_alloc` → `_Hashtable_ebo_helper<0,_NodeAlloc>`；`_Hashtable` → `_Hashtable_base`/`_Hashtable_alloc`；`_Hashtable_ebo_helper` 特化 `:161`/`:181` 以 `_Tp` 为基类/成员 | **P0 所在**（`A-CONTAINER-1.1.7-001`，见 §3） |
| `tree.hpp` | `_Rb_tree_impl : public _Node_allocator`（`:1341`）；无虚函数/override/final | 与 GCC 6.4/宿主一致；final 分配器边界登记 B-1 |
| `vector.hpp` / `deque.hpp` / `list.hpp` / `forward_list.hpp` | `_Vector_impl : public _Tp_alloc_type`（`vector.hpp:608-609`）、`_Deque_impl : public _Tp_alloc_type`（`deque.hpp:1121-1122`）、`_List_impl : public _Node_alloc_type`（`list.hpp:527-528`）、`_Fwd_list_impl : public _Node_alloc_type`（`forward_list.hpp:465-466`） | 与 GCC 6.4/宿主一致；final 分配器边界登记 B-2 |
| `functional.hpp` / `functional_hash.hpp` | 函数对象/哈希模板无虚函数；无 `final` 标记 | 无 P0；未改 |
| `allocator.hpp` / `pair.hpp` / `throw_helpers.hpp` / `string_hash.hpp` / `allocated_ptr.hpp` / `iterator.hpp` / `memory.hpp` / `algorithm.hpp` / `hashtable.hpp` | 无虚函数/override/final；`hashtable.hpp` 仅聚合 `_Hashtable` 实现；`allocated_ptr` 非多态资源管理 | 无 P0；未改 |
| 全库 `-Wsuggest-override` | 容器头全量 + 新测试 TU 在 g++ `-Wsuggest-override -Werror`、clang++ 严格档下 0 告警 | 不存在“应标 override 未标”的虚覆盖 |

### 2.2 `final` 类型作为模板实参矩阵（本机实测 + 源码对照）

| 场景 | GCC 6.4 源码 | 宿主 libstdc++ 15 | 本库修复前 | 本库修复后 | 结论 |
|---|---|---|---|---|---|
| `unordered_set/map/multiset/unordered_map` + 空 `final` Hash/KeyEqual/Allocator | `!__is_final && __is_empty`（`hashtable_policy.h:966`）→ 不派生，可用 | 同（`hashtable_policy.h:1012`），实测可用 | **编译失败**：`cannot derive from 'final' base` | 可用（`tests/cxx14/container/container_cxx14_final_test.cpp` 对拍 std） | **P0 已修** |
| `unordered_*` + 空 `final` 状态哈希/比较器（非空） | `__is_empty` 为假 → 不进 EBO，可用 | 可用 | 可用（原本即不进 EBO；测试覆盖） | 可用 | 无回归 |
| `map/multimap/set/multiset` + 空 `final` 分配器 | `stl_tree.h:594` 直接派生 → 失败 | `stl_tree.h:1304` → 失败 | 失败（`tree.hpp:1341`） | 失败（未改） | **B-1**（与上游一致） |
| `vector/deque/list/forward_list` + 空 `final` 分配器 | `stl_vector.h:80` / `stl_deque.h:548` / `stl_list.h:324` / `forward_list.h:282` → 失败 | 对应 `bits/stl_*.h` 行 → 失败 | 失败（`vector.hpp:609`、`deque.hpp:1122`、`list.hpp:528`、`forward_list.hpp:466`） | 失败（未改） | **B-2**（与上游一致） |
| `stack/queue/priority_queue<int, FinalVec/FinalDeque, FinalLess>`（final 派生容器 + final 比较器） | 容器类非 final，可派生；比较器存成员/无 EBO 派生 | 可用 | 可用 | 可用（cxx14 适配器侧用 FinalVec/FinalDeque；std 对拍侧用 std 容器，见 P2 跨平台说明） | 正向能力锁定 |
| `map/set/multiset` + `final` 比较器（空/非空） | 比较器不参与基类 EBO | 可用 | 可用 | 可用（测试对拍 std） | 正向能力锁定 |

## 3. P0 判定与修复

### 3.1 P0-1 / `A-CONTAINER-1.1.7-001`：`unordered_*` 与空 `final` Hasher/KeyEqual/Allocator 组合触发从 final 基类派生硬错误

- **问题（修复前实测）**：以下最小探针在修复前的 `include/cxx14/detail/container/hashtable_policy.hpp` 下编译失败（g++ 15.2 与 clang++ 22.1 均失败；探针源码在 `/tmp/w3-117c/probe_unord.cpp`，不入库）：
  ```cpp
  struct FinalHash final { std::size_t operator()(int x) const { return static_cast<std::size_t>(x); } };
  struct FinalEq   final { bool operator()(int a, int b) const { return a == b; } };
  template <class T> struct FinalAlloc final { /* 最小分配器 */ };
  cxx14::unordered_set<int, FinalHash, FinalEq, FinalAlloc<int> > s;
  ```
  - g++ 15.2 代表诊断：`include/cxx14/detail/container/hashtable_policy.hpp:155:12: error: cannot derive from 'final' base 'FinalHash' in type '_Hashtable_ebo_helper<1, FinalHash, true>'`（old line；`FinalEq` 同类；`FinalAlloc` 在 `_Hashtable_alloc<FinalAlloc<int> >` 处同因失败）。
  - clang++ 22.1 代表诊断：`include/cxx14/detail/container/hashtable_policy.hpp:156:34: error: base 'FinalHash' is marked 'final'`（`FinalEq`、`FinalAlloc` 同类）。
- **根因**：`_Hashtable_ebo_helper`（`hashtable_policy.hpp`，EBO 辅助模板）默认实参只判断空类型：
  ```cpp
  template<int _Nm, typename _Tp,
           bool __use_ebo = cxx14::is_empty<_Tp>::value>
  struct _Hashtable_ebo_helper;
  ```
  当 `_Tp` 为空且被声明为 `final`（C++11 起用户可用 `final`；C++14 档同样可用）时，`__use_ebo == true` 使 `_Hashtable_ebo_helper<_Nm,_Tp,true>` 以 `private _Tp` 为基类，违反 C++14 [class.derived]/1 → 硬错误。GCC 6.4 原文在默认实参中已用 `!__is_final(_Tp)` 排除（`third_party/gcc-6.4/include/c++/6/bits/hashtable_policy.h:966`）；本库 1.1.6 之前仅保留 `cxx14::is_empty<_Tp>`，未对齐该守卫。
- **修法（最小、跨平台、保持 C++98/严格档）**：
  1. `include/cxx14/detail/container/hashtable_policy.hpp:6` 增加 `#include <cxx14/detail/platform/compiler/override_spec.hpp>`（T0 共享头；不直接使用编译器内建，沿用统一兼容入口）。
  2. `hashtable_policy.hpp:156-157` 默认实参改为与 GCC 6.4 一致的：
     ```cpp
     bool __use_ebo = !CXX14_DETAIL_IS_FINAL(_Tp)
                      && cxx14::is_empty<_Tp>::value>
     ```
     `CXX14_DETAIL_IS_FINAL` 在 C++14/GCC≥4.7 展开 `__is_final(_Tp)`；GCC<4.7 回退 `0`（与 GCC 6.4 之前的旧编译器行为一致）；C++98/C++11 档同样按编译器能力展开，不引入新公开宏、不改变任何非 `final` 类型的模板实参/布局/访问控制。
  3. 更新 `:143-149` 注释：对齐 GCC 6.4 `hashtable_policy.h:966`，说明 1.1.7 起用 `CXX14_DETAIL_IS_FINAL` 排除 final 类型、EBO 访问控制不变（`CXX14_HASHTABLE_EBO_ACCESS`：MSVC `public`，其余 `private`）。
- **影响面**：仅 `_Hashtable_ebo_helper` 默认模板实参；`_Hash_code_base`（`:636-638`、`:717-721`、`:805-809`）、`_Hashtable_alloc`、`_Hashtable_base`、`_Hashtable` 的 EBO 使用自动受益。非 `final` 空类型仍走 EBO（布局/性能不变）；`final` 且非空类型原本即不进 EBO（`is_empty` 为假）；`final` 且空类型改为落入 `false` 特化（成员存储，不派生）。
- **正/负向证据**：
  - 修复后同一探针（g++/clang++，C++14 严格档）编译运行通过；组内 `std::` 对拍结果一致。
  - 新增正向 TU：`tests/cxx14/container/container_cxx14_final_test.cpp`（6 TEST，见 §5）；新增负向 5 条覆盖与上游一致的 B 边界（见 §4）；负向 42/42 两编译器 PASS（§6）。
  - GCC 6.4 源码对照：`hashtable_policy.h:958-998` 的 `_Hashtable_ebo_helper` 与 `!__is_final` 守卫位置一致。

## 4. P1/B 登记

- **B-1 有序关联容器（红黑树）不支持 `final` 分配器**：`include/cxx14/detail/container/tree.hpp:1341` `struct _Rb_tree_impl : public _Node_allocator`；GCC 6.4 `bits/stl_tree.h:594`、宿主 libstdc++ 15 `bits/stl_tree.h:1304` 同样直接派生、未排除 `final`，实测三者均硬错误（C++14 [class.derived]/1）→ **与上游一致，不修**；负向锁定：`tests/negative/container/neg_assoc_tree_final_allocator.cpp`（`// NEG-STD: c++14`，`NEG-LINE: 58`）。
- **B-2 顺序容器不支持 `final` 分配器**：`vector.hpp:608-609`、`deque.hpp:1121-1122`、`list.hpp:527-528`、`forward_list.hpp:465-466`；对应 GCC 6.4 `stl_vector.h:79-80`、`stl_deque.h:547-548`、`stl_list.h:323-324`、`forward_list.h:281-282`，宿主 15 `bits/stl_vector.h:139-140`、`bits/stl_deque.h:545-546`、`bits/stl_list.h:767-768`、`bits/forward_list.h:619-620` 均未排除 `final`，实测一致 → **不修**；负向锁定 4 条：`neg_sequence_{vector,deque,list,forward_list}_final_allocator.cpp`（均 `NEG-STD: c++14`）。登记于 `docs/test-contract/container-sequences.md` §1.7 #126-#129、§3 #12-#15、§11。
- **B-3 公开容器类非 `final`、无虚函数/虚析构**：与 GCC 6.4/宿主一致；不要求、也不提供多态删除。用户可从容器派生（测试以 `FinalVec final : cxx14::vector<int>`、`FinalDeque final : cxx14::deque<int>` 验证派生与适配器能力），但若通过基类指针 `delete` 派生对象（基类无虚析构）属 UB，与 std/GCC 6.4 同一边界；本库不改变继承性。
- **B-4 `CXX14_DETAIL_OVERRIDE/FINAL` 在 C++98/C++11 档为空**（T0 设计；C++11 虽有关键字但库不启用）；`CXX14_DETAIL_IS_FINAL` 在 C++98/C++11 档仍展开编译器 `__is_final`（GCC≥4.7；GCC<4.7 回退 `0`），故 C++11 档的 `final` 用户类型同样不触发 EBO 派生（探针实测 C++11 通过）；C++98 无 `final` 类型，EBO 取值恒真，与 1.1.6 行为一致。未提供公开 `cxx14::is_final`（C 类边界，见 1.1.6/契约）。
- **B-5 C++98 自定义分配器最小接口**：C++98 档 `allocator_traits::max_size` 无 C++11 默认回退，自定义分配器须提供 `max_size()`（`allocator.hpp:1480` `{ return __a.max_size(); }`）；C++14 档测试用的 `FinalAlloc` 故意省略 `max_size`（经 `allocator_traits` 默认回退可用）——非缺陷，属 C++98 分配器最小接口差异；C++98 冒烟分配器补 `max_size()` 后两编译器通过（§6）。
- **B-6 `_Hashtable_ebo_helper` 的 MSVC EBO 访问控制**：`CXX14_HASHTABLE_EBO_ACCESS`（MSVC `public`，其余 `private`）本轮未改；沿用 1.1.6/1.1.5 五机数据，本轮未实机 MSVC。
- **未发现需修的 P1/B**：全模块无虚函数/override/final 误用；`throw_helpers.hpp`（throw 辅助）与异常规范相关面在本轮无 `noexcept`/覆盖契约需改（异常规范 1.1.5 已成体系，见 1.1.5 报告）。

## 5. P2 与测试补充

- 新增正向 TU：`tests/cxx14/container/container_cxx14_final_test.cpp`（508 行，1 TU / 6 TEST / 7 条 `static_assert` / 60 条 `EXPECT_*/ASSERT_*`；`// CONTRACT:` 标记由既有契约行引用，未改契约声明行）：
  1. `UnorderedFinalEmptyTypesBaseline`（`:229`）：`unordered_set<int, FinalHash, FinalEq, FinalAlloc<int>>` 的 insert/count/find/erase/重复插入/拷贝/赋值/tag 移动/`operator==`/`erase(iter)`/`clear`，对拍 `std::unordered_set`（std 侧用等价 `FinalAlloc<std::allocator_traits...>` 的空 final 分配器）；并覆盖 `unordered_multiset`。
  2. `UnorderedStatefulFinalHashVsStd`（`:277`）：空 `FinalHashState`（`seed` 状态）的 `hash_function().seed`、`key_eq()`、find、拷贝/赋值状态与内容对拍 std。
  3. `UnorderedFinalMapAndMultiVsStd`（`:314`）：`unordered_map`/`unordered_multimap`/`unordered_multiset`，`FinalAlloc<cxx14::pair<const int,int>>` 与 std 侧 `FinalAlloc<std::pair<const int,int>>` 对照；`operator[]`/`at`/`erase`/`insert`/`count` 对拍。
  4. `OrderedFinalComparatorVsStd`（`:361`）：`map`/`set` + `FinalLess`、`set` + `FinalLessDesc` 的降序与 `lower_bound`/`upper_bound`/`equal_range`/`key_comp`、`multiset` final 比较器对拍 std。
  5. `AdaptorsFinalContainerAndComparatorVsStd`（`:408`）：cxx14 侧 `stack<int,FinalVec>`、`queue<int,FinalDeque>`、`priority_queue<int,FinalVec,FinalLess/FinalLessDesc>`；std 对拍侧使用 `std::stack<int,std::vector<int>>`、`std::queue<int,std::deque<int>>`、`std::priority_queue<int,std::vector<int>,FinalLess/FinalLessDesc>`（见 P2 跨平台说明），对拍出栈/出队/出堆序列。
  6. `NonFinalEmptyTypesStillWork`（`:490`）：非 `final` 空 `EmptyHash`/`EmptyEq` 的 EBO 路径回归。
  - `static_assert`（`:186-198`）校验 `is_final`/`is_empty` 前置事实（`FinalHash`/`FinalEq`/`FinalAlloc<int>` 必须 `final` 且空；`FinalHashState` final 但非空；`FinalVec`/`FinalDeque` final；`EmptyHash`/`EmptyEq` 非 final 且空）。
- 新增负向 5 条（`tests/negative/container/`，均含 SPDX 头、1.1.7 B 类边界说明、`// NEG-STD: c++14`、`// NEG-EXPECT: cannot derive from .final.|is marked .final.`、`// NEG-LINE` 定位到容器声明行）：
  - `neg_assoc_tree_final_allocator.cpp`（60 行；`NEG-LINE: 58`）；
  - `neg_sequence_vector_final_allocator.cpp`、`neg_sequence_deque_final_allocator.cpp`、`neg_sequence_list_final_allocator.cpp`、`neg_sequence_forward_list_final_allocator.cpp`（各 56 行；`NEG-LINE: 54`）。
- 契约文档更新（task-163 写域内）：
  - `docs/test-contract/container-associative.md`（+33/−5）：§0 行 12 测试计数 `2 TU / 9 TEST`→`3 个 TU / 15 个 TEST`、负向 `37`→`42 条`；行 14 完成状态加 1.1.7 补记（`A-CONTAINER-1.1.7-001`、见 §11）；§3 标题与结果改全模块口径（`11 条；全模块 42 条，g++ 15.2 / clang++ 22.1 PASS`、命令 `--jobs 4`、`总计 42 项，FAIL 0 项`），新增 #11 `neg_assoc_tree_final_allocator.cpp`（`:102`）；新增 **§11 1.1.7 virtual/override/final 复审补记**（`:257` 起：P0 根因/修复/6 TEST 回归、tree final allocator B 边界、C++98/C++11 宏空、无其他改动、`-Wsuggest-override` 0）。
  - `docs/test-contract/container-sequences.md`（+33/−4）：§0 行 12/15/18 同步（3 TU/15 TEST、42 条、1.1.7 补记；契约行数经 task-183 复核修正为 129 行 A104/B18/C7/D0）；§1.7 B 类边界表新增 #126-#129（`:200-203`，实现行 `vector.hpp:609`/`deque.hpp:1122`/`list.hpp:528`/`forward_list.hpp:466`，GCC 6.4 与宿主 15 一致→不修，各自负向用例）；§3 新增 #12-#15 四条（`:256` 起表）并改全模块结果口径；新增 **§11 1.1.7 复审补记**（P0 归属不在本半区；无虚函数/override/final/访问控制变更；4 条 B 边界；final 比较器/派生容器正向能力；C++98/C++11 档；未改 §1 声明行）。
  - 说明：`docs/test-contract/container-adaptors.md` 在 1.1.7 计划/任务写域中列出但工作树中不存在（未创建）；无其他契约计数受影响（`container.md` 等不存在的旧文件）。
- 未改：`tests/unit/container/**`（36 TU / 405 TEST 保持）、既有 `tests/cxx14/container/` 2 个 TU、`tests/negative/container/` 旧 37 条、其他模块头/测试、共享平台/根文档/CMake/tools/version。`docs/验证/1.1.7/` 目录由本报告首建。
- 已知文档滞后（非本轮阻塞）：`docs/API分析`/`api_surface` 等版本快照属 lead/umbrella 范围，1.1.7 未发布版本号仍为 1.1.6（`version.hpp` 未动）。

- **P2 跨平台测试适配（2026-12-22，macOS AppleClang 预验证发现）**：原新 TU 将 cxx14 迭代器容器 `FinalVec` 直接作为 `std::priority_queue` 的底层容器；libc++ 的 `std::push_heap`/`pop_heap` 经 `std::iterator_traits` 取 `difference_type`，而 cxx14 迭代器不保证被宿主 std 的 `iterator_traits` 识别（libstdc++ 可接受，libc++ 报 `no type named 'difference_type'`）。已改为：cxx14 适配器侧仍用 `FinalVec`/`FinalDeque`（覆盖 final 派生容器 + final 比较器），std 对拍侧改用 `std::vector`/`std::deque`；断言与语义不变，6/6 PASS。属测试可移植性修正，不改库 API/行为。

## 6. 验证命令与结果

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认 libstdc++ 15）。独立构建路径 `/tmp/cxx14-117-worker3/`（gtest 对象 `gtest-{gcc,clang}/{gtest-all.o,gtest_main.o}`、`gtest98-gcc/*.o` 为本 worker 独立产物）；未触碰、未并发跑全量 `build-1.1.7`/`build-1.1.6`。
- **新 TU 正向（g++ / clang++，严格档，0 告警）**：
  - 命令：`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/container/container_cxx14_final_test.cpp /tmp/cxx14-117-worker3/gtest-gcc/gtest-all.o /tmp/cxx14-117-worker3/gtest-gcc/gtest_main.o -o /tmp/cxx14-117-worker3/bin/final-gcc -pthread && /tmp/cxx14-117-worker3/bin/final-gcc`（clang++ 同构）→ **6/6 PASS**（`[  PASSED  ] 6 tests.`，exit 0）；clang++ 同 **6/6 PASS**。
- **既有 cxx14 回归（g++ / clang++）**：`container_cxx14_constexpr_test` → **5/5 PASS**；`container_noexcept_cxx14_a_review_test` → **4/4 PASS**；合计 3 TU / 15 TEST 全 PASS（两编译器）。编译命令同严格档。
- **负向门禁**：
  - `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --gate` → **42 项，FAIL 0**（exit 0；新增 5 条全部 PASS，旧 37 条无回归）；
  - 同上换 `--cxx clang++` → **42 项，FAIL 0**（exit 0）。
- **C++98 兼容回归（受影响面）**：关联容器 + 适配器 12 TU（`assoc_map_test`、`assoc_multi_test`、`assoc_set_test`、`assoc_unordered_test`、`assoc_allocator_propagation_test`、`assoc_allocator_extended_ctor_test`、`assoc_allocator_ctor_edges_test`、`assoc_contract_test`、`assoc_emplace_nonconst_test`、`assoc_emplace_return_type_test`、`assoc_transparent_lookup_test`、`adapters_allocator_ctor_test`），`g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include ... /tmp/cxx14-117-worker3/gtest98-gcc/{gtest-all.o,gtest_main.o} -pthread` → **12 TU / 92 TEST 全 PASS，exit 0**（日志在 `/tmp/cxx14-117-worker3/bin98/`）。说明：仅跑受影响面（本任务只改 `hashtable_policy.hpp`，`hashtable_policy` 被关联容器/适配器链路使用）；未重跑完整 36 TU / 405 TEST（留 lead 集成）。
- **C++98 冒烟（两编译器）**：`/tmp/cxx14-117-worker3/smoke98.cpp`（`unordered_set`/`map` 自定义 EBO 分配器 + `Final` 无关路径）`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` → 编译运行 rc=0。
- **C++11 final 探针（两编译器）**：`/tmp/w3-117c/probe_unord.cpp`（C++11 档 `final` 空 Hash/Eq/Alloc）`-std=c++11 -O2 -Wall -Wextra -Werror -pedantic-errors` → 编译运行 rc=0。
- **`-Wsuggest-override` 探针**：新测试 TU（含容器聚合头）g++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`、clang++ 严格档 `-fsyntax-only` → **0 告警**（两编译器）。
- **仓库门禁（真实执行）**：
  - `python3 tools/check_contract_refs.py --repo . --module container` → `小结：6 项，FAIL 0 项`（exit 0；契约标记格式合法，含更新后的 §0/§3/§11 引用）；
  - `python3 tools/test_purity.py --repo . --module container --gate` → 16 项，FAIL 0（R1..R16 违规均 0，exit 0）；
  - `python3 tools/check_test_includes.py --repo .` → PASS（执行时 1237 条 include、允许 21 头、0 条细粒度/detail）；
  - `python3 tools/check_license_headers.py --repo .` → `total=954 derived=68 self=886 bad=0`（并发 worker 增删文件时总数会变动，以执行时输出为准）；
  - `python3 tools/layer_guard.py --repo . --gate` → PASS（执行时头文件 161、include 边 645、违规 0、悬空 0）；
  - `python3 tools/platform_guard.py --repo . --gate` → 10 项，FAIL 0（仅有 R9 警告级既有提示，非本轮引入）；
  - `git diff --check -- include/cxx14/detail/container/hashtable_policy.hpp docs/test-contract/container-associative.md docs/test-contract/container-sequences.md` → rc=0（本任务文件无空白错误）。
- **未执行**：全量 `ctest`/全量 `build-1.1.7`、完整 `tests/unit/container/` 36 TU / 405 TEST 重跑（仅受影响面 12 TU）、MSVC/三机严格验证、GCC 6.4 实机编译（仅源码对照）、`tools/coverage_report.py`/`fake_green_guard.py`/`probe_std_deps.py`、`docs/API分析`/`api_surface` 刷新。

## 7. 跨模块登记

- **T0 共享头依赖**：`include/cxx14/detail/platform/compiler/override_spec.hpp` 为 lead/umbrella 维护的 T0（task-161）产物，本任务只 `#include` 使用，未改 `detail/platform/**`；`CXX14_DETAIL_IS_FINAL` 的 GCC<4.7 回退语义按 T0 实现使用。若集成工作树未包含 T0，`hashtable_policy.hpp:6` 的 include 会失败——合并时须确保 task-161 与 task-163 同批。
- **T1 工具依赖**：5 条负向用例依赖 `tools/run_negative_tests.py` 的 `NEG-STD: c++14` 支持（task-162，已落盘并通过 42/42 两编译器验证）；若工具回退，C++14 负向会被按 C++98 运行而出现不同诊断，合并须确保 task-162 同批。
- **C 组 P0 候选核实结果**（scope §4.4）：
  - hashtable EBO final allocator/`__is_final`：**确认为 P0**（`A-CONTAINER-1.1.7-001`），已修复；`__is_final` 经统一入口 `CXX14_DETAIL_IS_FINAL` 使用，未新增映射/未改平台头；
  - tree final allocator：**非差异项 B**（与 GCC 6.4/宿主一致，不修，负向锁定）；
  - 虚析构/覆盖/异常规范/访问控制：容器公开面与内部实现无虚函数/虚覆盖/虚析构，无 override/final 声明可误用；EBO 访问控制 `CXX14_HASHTABLE_EBO_ACCESS` 未变；`-Wsuggest-override` 0；本组无新增跨模块项。
- **其它模块 P0 候选未触碰**：`tuple __empty_not_final`、`allocate_shared` final allocator（`shared_ptr_base.hpp:282`）、`throw_with_nested` final 类型（`exception.hpp:457`）以及 `__is_final` 在 `detail/platform/support/pre47_compat.hpp` 的入口形态，均不在 container 写域（scope §4.4 分配给对应 owner/lead），本任务未改；本任务只改 `hashtable_policy.hpp` 一行守卫 + include/注释。
- **契约文档**：仅改 `docs/test-contract/container-associative.md`、`container-sequences.md`（task-163 写域）；`container-adaptors.md` 不存在；未触碰 `docs/验证/1.1.6/**`、其它契约文件、README/CHANGELOG/version/tools/CMake。
- **共享工作区并发提示**：执行时全仓 `git diff --check` 出现 `include/cxx14/smart_ptr/shared_ptr_base.hpp:289` 尾随空格（非本任务文件，/smart_ptr worker 进行中）；本任务 3 个已改文件的 `git diff --check` 为 rc=0，未触碰该文件。
- **测试与工具**：新 TU 依赖 GLOB 自动注册，集成前重新 configure 即出现 `cxx14_test_cxx14_container_container_cxx14_final_test` 目标；新负向不依赖 CMake；`tests/unit/container/` 无新增。

## 8. 残余风险与合并注意

1. **三机/编译器矩阵未实测**：`CXX14_DETAIL_IS_FINAL` 在 MSVC、CentOS6 GCC 4.4.7（回退 0）/Clang 3.4.2、macOS 上的行为依赖 T0 与 1.1.5 五机历史数据；本轮仅本机 g++/clang++ 验证。GCC 4.4.7 回退 0 时 `final` 不可用，等价于 1.1.6 行为（无回归）；MSVC 下 `_Hashtable_ebo_helper` 的 EBO 访问控制仍为 `public`（既有 `CXX14_HASHTABLE_EBO_ACCESS`），未实机复测。
2. **负向锁定的是“当前与上游一致的不可用”**：若未来将 tree/顺序容器也改为 `!CXX14_DETAIL_IS_FINAL`（升级兼容策略），需同步删改这 5 条负向与契约 §1.7/#126-129、B-1/B-2 登记；现阶段与 GCC 6.4/宿主 15/契约一致。
3. **C++98 回归范围**：仅跑受影响面 12 TU / 92 TEST + 冒烟；未重跑完整 36 TU / 405 TEST 与旧 cxx14 noexcept TU 以外的单元面（`tests/unit/container/container_noexcept_cxx14_a_review_test.cpp` 归 cxx14 档，未动），lead 集成时全量 `ctest` 覆盖。
4. **新 TU 对拍使用宿主 `std::`**：遵循 `tests/cxx14/README.md`（标准语义对拍用宿主 `std::`，不写宿主实现定义值）；`FinalAlloc` 在 C++14 档省略 `max_size` 依赖 `allocator_traits` 默认回退，C++98 档不适用（B-5）。
5. **契约文档引用行号**：`container-sequences.md` 新增 B 表引用 `vector.hpp:609` 等实现行及 GCC 6.4 行号；若后续其它模块改动导致行号漂移，需随报告/契约复核。
6. **合并顺序**：同批合并 task-161（override_spec.hpp）+ task-162（NEG-STD 工具）+ 本任务；若只合本任务，正/负向与头编译均会受前置缺失影响。

## 9. 整改历史

- 本轮（1.1.7，`task-163`）首次交付：
  - 审计 container 公开头 17 个 + 支撑层 13 个的 virtual/override/final/访问控制/异常规范相关面；确认容器无公开虚函数/override/final，核心风险在内部 EBO；对照 GCC 6.4 与宿主 libstdc++ 15 完成 final 类型模板实参矩阵。
  - 修复 P0-1 `A-CONTAINER-1.1.7-001`：`hashtable_policy.hpp` 引入 `override_spec.hpp` 并以 `!CXX14_DETAIL_IS_FINAL(_Tp) && cxx14::is_empty<_Tp>::value` 对齐 GCC 6.4 `hashtable_policy.h:966`。
  - 新增 `tests/cxx14/container/container_cxx14_final_test.cpp`（6 TEST / 7 `static_assert` / 60 `EXPECT_*/ASSERT_*`）；新增 5 条 `NEG-STD: c++14` 负向；更新 `container-associative.md`/`container-sequences.md`（计数 + §11 补记）；新增本报告。
  - 上述编译、运行、负向与门禁命令均在本机真实执行，结果见 §6；未执行项已在 §6 明列。
