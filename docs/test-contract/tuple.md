# tuple 模块测试契约（`<cxx14/tuple/tuple.hpp>`）

> 任务：task-59（Phase 1 测试重写，tuple 模块）；分支 `feat/test-tuple`（基线
> `feat/test-rewrite` 最新 tip `181906d`，含 466d933 的 9 条 tuple 缺陷修复）。
> 规范：[`../test-spec.md`](../test-spec.md)；模板 [`_TEMPLATE.md`](_TEMPLATE.md)；
> 覆盖率例外登记：[`tuple.coverage-exceptions`](tuple.coverage-exceptions)。
> 报告：`test-rewrite-tuple.md`（git 历史归档）。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `tuple`（聚合头 `#include <cxx14/tuple/tuple.hpp>`） |
| 公开头文件 | `include/cxx14/tuple/tuple.hpp`（**2752 行**，唯一公开头；实现为 0~8 元定长特化 + EBO 递归继承 + 45 个 `tuple_cat` 重载 + 比较/交换/移动家族） |
| 标准依据 | C++14 **[tuple]** 20.4：`[tuple]`/`[tuple.tuple]` 20.4.2.1（构造/赋值）、`[tuple.elem]` 20.4.2.6（`get`）、`[tuple.helper]` 20.4.2.5（`tuple_size`/`tuple_element`）、`[tuple.creation]` 20.4.2.4（`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`）、`[tuple.rel]` 20.4.2.7（比较六件套）、`[tuple.swap]` 20.4.2.8；`[func.require]`（INVOKE 无关）；`[tuple.apply]` 20.4.2.9 为 **C++17**（D 类）；`[tuple.cnstr]` 的 allocator-extended 构造为 C++11 uses_allocator（C 类）；`[variant]`/structured bindings 不涉及 |
| 参考实现 | GCC 6.4 libstdc++ `third_party/gcc-6.4/include/c++/6/tuple`（C++14 分支），逐段移植：`_Head_base`/`_Tuple_impl`/`tuple`/`tuple<>`/pair 接口/`__tuple_compare`/`tuple_cat` 45 重载 |
| 测试目录 | `tests/unit/tuple/`（**10** 个 gtest TU / **47** 个 gtest 用例 + **2** 组 oracle：组 1 核心 **50** 例、组 2 交换/移动/异常安全 **18** 例 + `tuple_cat` **54 组合矩阵**）；`tests/negative/tuple/`（**19** 条） |
| 负责任务 | task-59（分支 `feat/test-tuple`；沙箱只读 → 交付 patch 由 lead 落盘） |
| 完成状态 | **已完成（2026-12-03；v6 基线 2026-12-04 复核同步）**：`ctest -L cxx14_module_tuple` **11/11 PASS**（x86-64；`-m32` 见平台矩阵）；负向 **21/21 PASS**（`neg_get_type_ambiguous.cpp` 随 TB-TUPLE-01 修复 `6dfe26a` 转绿）；覆盖率门禁 PASS（line **641/641**、branch **216/216**，**4** 条 call-site EH 例外登记）；mutation 7 条证据；**TB-TUPLE-01 已修复**（`__tuple_occurrences` 唯一性 enable_if）；比较家族 A-005/A-007 修复见 `r3/fix-tuple` `ec92d78`；**task-39 修复转换构造 explicit 性（T-01/T-02）与 make_tuple 解包 reference_wrapper（T-03）**，T-04 登记为 B 类边界（负向 `neg_tuple_explicit_element_ctor_not_provided.cpp`） |

构建/验证命令：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -L cxx14_module_tuple
python3 tools/test_purity.py --repo .
python3 tools/test_scope_matrix.py --repo . --gate
python3 tools/check_test_includes.py --repo .
python3 tools/run_negative_tests.py --repo . --module tuple
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2 && ctest --test-dir build-cov -L cxx14_module_tuple
python3 tools/coverage_report.py --build-dir build-cov --module tuple --gate
```

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供）；D = 标准已废弃/更晚版本接口（不提供，负向证明）。
> 「测试用例」列文件均在 `tests/unit/tuple/`（负向在 `tests/negative/tuple/`）。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::tuple<>`（0 元特化：默认/拷贝构造、拷贝赋值、成员 swap、比较） | A | `[tuple]` 20.4.2.1 | 空 tuple 尺寸 1；可默认/拷贝/赋值/交换/比较 | — | 不抛 | O(1) | `tuple_construct_test.cpp:DefaultAndElementwiseArities`、`tuple_layout_test.cpp`、`tuple_swap_compare_test.cpp` | `[x]` |
| 2 | `tuple<T0..T7=null_type>` 默认构造（0~8 元） | A | `[tuple.cnstr]` 20.4.2.1/1 | 元素值初始化（内建为 0）；空元素 EBO | — | 元素默认构造异常传播 | O(n) | `DefaultAndElementwiseArities` | `[x]` |
| 3 | `explicit tuple(const Types&...)` 逐元素构造 1~8 元 | A | `[tuple.cnstr]` 20.4.2.1/2 | 逐元素拷贝构造；`explicit` | 引用元素按引用绑定（`tuple<int&>`）；`tuple<T&>` 不能从右值绑定（负向） | 元素构造异常时已构造元素析构（基础保证） | O(n) | `DefaultAndElementwiseArities`、`ReferenceConstAndEmptyElements`、`ExceptionSafetyDestroysConstructed`、负向 `neg_reference_element_from_rvalue.cpp` | `[x]` |
| 4 | 转发构造 `template<A0..A7> tuple(A0..A7)`（1~8 元；C++14 `_UElements&&...` 的 C++98 入口） | B | `[tuple.cnstr]` 20.4.2.1/3-5 | 实参经 `detail::tuple_forward` 归一：值/const 引用原样、`tag<X>` 载体保留移动入口；可隐式转换（1 元 `tuple<int> t = 1;` 合法） | B 类：形参为**按值**定长形参（C++98 无 forwarding reference），拷贝次数与 std 差异见 §2 已知差异 K5；元数不匹配必须硬错（负向 `neg_elementwise_ctor_not_implicit.cpp`） | 元素构造异常传播 | O(n) | `CopyAndConvertingCopy`、`TagMoveConstructors`、`MoveOnlyElements`、oracle 组 1 | `[x]` |
| 5 | 拷贝构造 / 拷贝赋值 | A | 20.4.2.1/6-7 | 逐元素拷贝；自赋值安全 | 引用元素拷贝后仍绑定同一对象 | 元素拷贝/赋值异常传播 | O(n) | `CopyAndConvertingCopy`、`ReferenceConstAndEmptyElements` | `[x]` |
| 6 | 转换拷贝构造 / 转换拷贝赋值（同元数 1~8 元，元素可转换） | A | 20.4.2.1/8-11 | 逐元素隐式转换构造/赋值；元数不匹配硬错 | **C++14 条件 explicit 在 C++98 用「恒非 explicit」近似**（T-01/T-02，task-39 去 explicit）：`is_convertible` 为真的形态与 std 等价（`tuple<long> t = make_tuple(1);` 合法）；**仅显式可转换的元素形态不可用**（T-04，B 类边界见 §7.2 K6）；引用元素 + 不同值类型（`tuple<int&>` ← `tuple<int>` 等） | 转换/赋值异常传播 | O(n) | `CopyAndConvertingCopy`、oracle 组 1 `convert_*`、`tuple_converting_ctor_test.cpp:CopyInitializationArities/TagMoveCopyInitialization/ConvertingAssignmentUnaffected` | `[x]` |
| 7 | `tuple(const tag<tuple>&)` / `operator=(const tag<tuple>&)`（C++14 移动构造/赋值的 C++98 载体） | B | 20.4.2.1/12-15 | `cxx14::move(t)` 转移元素；moved-from 源元素被搬空（本库契约明确源变 -1/空） | B 类：C++98 无右值引用，用 `tag<tuple>` 载体表达（与 `move` 模块同约定）；引用元素移动构造必须绑定原 referent（BUG-TUPLE-004） | 元素移动入口异常传播 | O(n) | `TagMoveConstructors`、`MoveAssignments`、`ReferenceConstAndEmptyElements`、oracle 组 2 `ref_*_move_identity` | `[x]` |
| 8 | 转换移动构造 / 转换移动赋值（2~8 元；1 元平凡） | A | 20.4.2.1/16-19 | 元素类型可转换时按移动语义构造/赋值（源被搬空） | BUG-TUPLE-005（7 处 `_M_tail` 取错类）、BUG-TUPLE-006（缺转换移动赋值） | 同 #7 | O(n) | `ConvertingMoveConstructors`、`MoveAssignments`、oracle 组 2 `convert_move_*` | `[x]` |
| 9 | `tuple<T1,T2>` 的 pair 互操作（`tuple(const pair<U1,U2>&)`、`tuple(const tag<pair<U1,U2>>&)`、`operator=(const pair<U1,U2>&)`、`operator=(const tag<pair<...>>&)`） | A | `[tuple.cnstr]` 20.4.2.1/20-27（GCC 6.4 2 元偏特化接口） | pair → tuple 构造/赋值；元素可转换；pair 右值经 tag 载体；**拷贝初始化**（`tuple<int,double> t = make_pair(1,2.5);`） | BUG-TUPLE-008（修复前整族缺失）；**T-02（task-39）去 explicit：pair→tuple 拷贝初始化恢复 C++14 语义**；`tie(...) = make_pair(...)` 可用 | 元素构造/赋值异常传播 | O(1) | `PairInterop`、oracle 组 1 `pair_*`、`tuple_converting_ctor_test.cpp:PairCopyInitialization/PairTagMoveCopyInitialization` | `[x]` |
| 10 | `get<I>(tuple&)` / `get<I>(const tuple&)` / `get<I>(const tag<tuple>&)`（I = 0..7） | A | `[tuple.elem]` 20.4.2.6/1-3 | 返回 `tuple_element<I>::type&` / `const&` / 左值（右值形态以 tag 载体返回元素左值，调用点再 move） | I 越界硬错（`neg_get_index_out_of_bounds.cpp`、`neg_get_empty_tuple.cpp`）；引用元素返回引用身份 | `throw()` | O(1) | `tuple_get_traits_test.cpp`（GetByIndex*/GetRvalueTagForm/ReferenceElementIdentity）、oracle 组 1 `get_*` | `[x]` |
| 11 | `get<T>(tuple&)` / `get<T>(const tuple&)`（按类型取元素） | A | `[tuple.elem]` 20.4.2.6/4-5 | 返回唯一该类型元素的引用 | **已修复（TB-TUPLE-01，`6dfe26a`）**：`__tuple_occurrences` 计数 + `__tuple_get_enable` 返回类型 SFINAE 要求“恰出现一次”；重复类型 `get<int>(tuple<int,int>)` 编译期拒绝（std 同），缺失类型仍硬错（`neg_get_type_missing.cpp`）；负向 `neg_get_type_ambiguous.cpp` 绿 | `throw()` | O(1) | `GetByType`、oracle 组 1 `get_type_*`、负向 `neg_get_type_missing.cpp` / `neg_get_type_ambiguous.cpp`（绿） | `[x]` |
| 12 | `cxx14::tuple_size<tuple<...>>`（含 cv 特化，经 variadic 模块） | A | `[tuple.helper]` 20.4.2.5/1-2 | 元数 = 0..8；cv 形式同值 | — | 编译期 | 编译期 | `TupleSizeAndElementTraits`、oracle 组 1 `size_*`/`cv_tuple_size` | `[x]` |
| 13 | `cxx14::tuple_element<I, tuple<...>>`（含 cv/引用保留） | A | `[tuple.helper]` 20.4.2.5/3-4 | 第 I 个元素类型；引用元素保留引用；cv 形式加 cv | I 越界硬错（负向 `neg_tuple_element_out_of_bounds.cpp`） | 编译期 | 编译期 | `TupleSizeAndElementTraits`、oracle 组 1 `elem_*`、负向 | `[x]` |
| 14 | `cxx14::make_tuple(a0..a7)` 0~8 元 | A | `[tuple.creation]` 20.4.2.4/1-3 | 结果元素 `decay`：引用→值、数组/字符串字面量→`T*`/`const T*`（**保留数组元素 const**）、`tag<X>`→`X`（移动）、**`reference_wrapper<X>`→`X&`**（T-03，task-39 补 `__decay_and_strip` 特化） | BUG-TUPLE-002（`const _M0&` 形参丢数组 const → 编译失败/错类型）；>8 元硬错（负向 `neg_make_tuple_arity9.cpp`）；**T-03 修复前 `make_tuple(ref(x))` 误得 `tuple<reference_wrapper<int>>`** | 元素构造异常传播 | O(n) | `tuple_make_tie_test.cpp`（MakeTupleArities/MakeTupleDecayArraysAndLiterals/TagMoveCarrier）、oracle 组 1 `make_*`、`tuple_converting_ctor_test.cpp:ReferenceWrapperUnwrapped/ConstReferenceWrapperUnwrapped/ValueDecayUnaffected` | `[x]` |
| 15 | `cxx14::tie(a0..a7)` 0~8 元 | A | `[tuple.creation]` 20.4.2.4/4 | 返回 `tuple<T0&..T7&>`；赋值写穿实参；支持 `ignore` 占位与跨值类型赋值 | 0 元 `tie()` 返回 `tuple<>` | 赋值异常传播 | O(n) | `TieAritiesAndAssignment`、oracle 组 1 `tie_*` | `[x]` |
| 16 | `cxx14::ignore`（`_Swallow_assign` 常量） | A | `[tuple.creation]` 20.4.2.4/5-6 | 任意右值可赋给 ignore 且无副作用；可作 tie 占位 | — | 不抛 | O(1) | `TieAritiesAndAssignment`、oracle 组 1 `tie_ignore` | `[x]` |
| 17 | `cxx14::forward_as_tuple(a0..a7)` 0~8 元 | B | `[tuple.creation]` 20.4.2.4/7 | 返回 `tuple<T&...>` 转发引用 | **B 类**：C++14 std 为 `tuple<T&&...>`（值类别保留），C++98 无右值引用 → 实参必须左值；右值实参硬错（负向 `neg_forward_as_tuple_rvalue.cpp`，已知差异 K1） | 不抛 | O(n) | `ForwardAsTuple`、oracle 组 1 `forward_tuple_value`、负向 | `[x]` |
| 18 | `cxx14::tuple_cat(t0[,t1])`（0~8 元单源、双源和 ≤ 8；**54 组合矩阵**） | A | `[tuple.creation]` 20.4.2.4/8-10 | 结果元素类型 = 源 tuple 的 `tuple_element`（**不 decay**：引用/顶层 const 保留，写结果即写源）；空源合法 | BUG-TUPLE-001（decay 丢失引用/const）、BUG-TUPLE-007（空源 10 重载缺失）；3 源/总元数 9 硬错（负向 `neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp`）；右值源 C++98 不可表达（负向 `neg_tuple_cat_rvalue_source.cpp`，已知差异 K2） | 元素构造异常传播 | O(n) | `tuple_cat_test.cpp`（Matrix54Combinations 54 组合 + KeepsReferenceAndConstElementTypes + EmptySources + MixedValueTypes）、oracle 组 2 `TupleCatMatrix54` | `[x]` |
| 19 | 成员 `swap(tuple&)`（0~8 元） | A | `[tuple.swap]` 20.4.2.8 | 逐元素交换；引用元素交换被引用对象值；自交换安全 | BUG-TUPLE-003（ADL 定制 swap 必须被调用；move-only 元素可 swap） | 元素 swap 异常传播 | O(n) | `tuple_swap_compare_test.cpp`（MemberSwapArities/AdlCustomSwap/ReferenceElementSwap）、oracle 组 2 `adl_swap`/`move_only_swap` | `[x]` |
| 20 | 自由 `swap(tuple&, tuple&)` | A | `[tuple.swap]` 20.4.2.8/2 | 调成员 swap；可被 ADL 找到 | 0~8 元 | 同 #19 | O(n) | `FreeSwapArities`、oracle 组 2 `swap_values` | `[x]` |
| 21 | 比较六件套 `== != < <= > >=`（tuple × tuple，0~8 元） | A | `[tuple.rel]` 20.4.2.7 | 逐元素字典序；短路（第 k 个元素决定后不再比较后续） | 嵌套自定义类型（`operator<`/`operator==`）；元素比较抛异常正确透传 | 元素比较异常传播 | O(n) | `ComparisonOperators`、`HeterogeneousSameArityComparison`（A-007 回归）、oracle 组 1 `cmp_*`/`nested_compare`、oracle 组 2 `compare_*`、负向 `neg_compare_arity_mismatch.cpp`（A-005，第 20 条负向；`r3/fix-tuple` `ec92d78`） | `[x]` |
| 22 | 布局 / EBO（空元素、同类型空元素地址互异、嵌套 tuple） | A | `[tuple]` 20.4.2（可观察布局） | 空 tuple 尺寸 1；空元素 EBO（`tuple<Empty,int>` == sizeof(int)）；同类型空元素地址互异（GCC 2 字节）；`sizeof(tuple<tuple<>,int>) == sizeof(int)` | BUG-TUPLE-009（空 tuple 元素 EBO）；MSVC 传统布局对同类型空基址合并（1 字节，平台已知差异 K4） | — | — | `tuple_layout_test.cpp`、`EmptyAndElementwiseArities`、oracle 组 2 `ebo_same_type_distinct`/`empty_size` | `[x]` |
| 23 | 引用元素 `tuple<T&...>` | A | `[tuple]` 20.4.2.1 | `get` 返回引用身份；拷贝/移动构造绑定原 referent；赋值写穿 | BUG-TUPLE-004（引用元素移动构造） | 不抛 | O(n) | `ReferenceElementIdentity`、`TagMoveConstructors`、oracle 组 1 `ref_*` | `[x]` |
| 24 | `const` 元素 `tuple<const T...>` | A | `[tuple]` 20.4.2.1 | 元素只读；`get` 返回 `const T&`；`tuple_element` 保留 const | — | 不抛 | O(1) | `ReferenceConstAndEmptyElements`、`tuple_cat_test.cpp:KeepsReferenceAndConstElementTypes`、oracle 组 1 `const_element`/`cat_const` | `[x]` |
| 25 | move-only 元素（仅 tag 移动入口） | B | `[tuple]` + 本库 `tag` 移动约定 | `tuple<MoveOnly>` 可构造/移动/赋值/swap | B 类：C++14 std 接受 `T&&` 构造，本库用 `tag<T>` 载体（语义等价、语法不同） | 不抛 | O(n) | `MoveOnlyElements`、oracle 组 2 `move_only_swap` | `[x]` |
| 26 | 构造异常安全（元素构造抛出时已构造元素析构） | A | `[tuple]` 20.4.2.1（基础异常保证） | 第 k 个元素构造抛异常 → 已构造的 0..k-1 元素全部析构，不泄漏 | 两种抛出位置（尾基类/头基类）都验证 | 异常原样传播 | O(n) | `ExceptionSafetyDestroysConstructed`、oracle 组 2 `exception_constructed`/`exception_destroyed` | `[x]` |
| 27 | pair 的 tuple 接口（`tuple_size<pair>`/`tuple_element<pair>`/`get(pair)`/`swap(pair)`，经 utility 模块聚合头可达） | A | `[tuple.helper]` 20.4.2.5（pair 特化）+ utility 模块契约 | pair 可作为 2 元 tuple 接口使用；`get` 可写 | 属 utility 模块实现，tuple 侧只保证聚合可达性与互操作（BUG-TUPLE-008 关联） | 不抛 | O(1) | `PairTupleInterface`、`PairInterop`、oracle 组 1 `pair_*` | `[x]` |
| 28 | `cxx14::piecewise_construct_t` / `piecewise_construct`（类型可见性） | B | `[pair.piecewise]`（utility 模块） | 类型与常量对象可见、可作标签构造 | **B 类**：pair 的 piecewise 构造属 utility 模块边界，tuple 侧只保证类型可见；`tuple` piecewise 构造不存在（负向 `neg_piecewise_pair_ctor_not_provided.cpp`） | 不抛 | O(1) | `PiecewiseConstructVisible`、负向 | `[x]` |
| 29 | 公开命名空间内的实现辅助名（`tuple_param/tuple_ref/tuple_cref/tuple_trim/tuple_trim_tail/tuple_types/tuple_arity/tuple_sublist/tuple_impl_at/tuple_forward/tuple_move_marker/tuple_swap_impl/tuple_swap_one/_Head_base/_Tuple_impl/__tuple_compare`） | B | 无（GCC 内部名公开化） | 语义同 GCC 6.4 内部设施；被 tuple 公开面使用 | B 类：位于 `cxx14` 命名空间但属**实现的公开可见名**，不承诺跨版本稳定（文档化）；测试只通过 tuple 公开行为间接覆盖（覆盖率计入公开头分母） | — | — | 全部 tuple 用例（间接） | `[x]` |
| 30 | allocator-extended 构造（`tuple(allocator_arg_t, Alloc, ...)` / uses_allocator 分派） | **C** | `[tuple.cnstr]` C++11 uses_allocator 设施 | C++11/14 标准有；本 C++98 移植**不提供**（头注释“本轮跳过并在矩阵记录”） | C 类：C++98 无 `allocator_arg_t`/uses_allocator 构造语义 | — | — | 负向 `neg_allocator_extended_ctor_not_provided.cpp` | `[x]` |
| 31 | `cxx14::apply(f, tuple)` | **D** | `[tuple.apply]` 20.4.2.9（C++17） | C++17 接口；C++14/GCC 6.4 无 | D 类：不提供（docs/cxx14差分-02-STL.md 明确） | — | — | 负向 `neg_apply_not_provided.cpp` | `[x]` |
| 32 | `initializer_list` 构造（`tuple<int> t = {1}`） | **D** | `[tuple.cnstr]` C++11 initializer_list 段 | C++11 设施 | D 类：C++98 侧不提供 | — | — | 负向 `neg_initializer_list_ctor_not_provided.cpp` | `[x]` |
| 33 | 元数 > 8（`tuple<int×9>`、`make_tuple(9 实参)`） | **B** | [tuple] 变参上限（本库 0~8） | 9 元起硬错 | B 类：变参 0~8 上限（docs/cxx14差分-02-STL.md 矩阵记录） | — | — | 负向 `neg_arity9_tuple.cpp`、`neg_make_tuple_arity9.cpp` | `[x]` |
| 34 | `tuple_cat` > 2 个源 / 总元数 > 8 | **B** | [tuple.creation] 20.4.2.4/8-10（本库限 2 源） | 硬错 | B 类：源数上限 2、总元数上限 8 | — | — | 负向 `neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp` | `[x]` |
| 35 | `forward_as_tuple(右值)` | **B** | [tuple.creation] 20.4.2.4/7 | std C++14 返回 `tuple<T&&>`；本库形参 `T&` 拒绝右值 | B 类：C++98 无右值引用（已知差异 K1） | — | — | 负向 `neg_forward_as_tuple_rvalue.cpp` | `[x]` |
| 36 | `tuple_cat(右值源)`（`tuple_cat(move(t))`） | **B** | [tuple.creation] 20.4.2.4/8-10 | std C++14 保留 `T&&` 元素；本库无 tag 载体重载 | B 类：C++98 无右值引用（已知差异 K2） | — | — | 负向 `neg_tuple_cat_rvalue_source.cpp` | `[x]` |
| 37 | `get<T>(tag<tuple>)`（右值 tuple 按类型取） | **B** | [tuple.elem] 20.4.2.6/4（C++14 右值形态） | std C++14 有 `get<T>(tuple&&)`；本库未提供 | B 类：文档化边界（用 `get<I>` + move 表达） | — | — | 负向 `neg_get_type_on_tag_tuple_not_provided.cpp` | `[x]` |
| 38 | `tuple<void>` / 元素为 `void` | **A**（约束） | [tuple] 元素须可存储 | 必须硬错 | — | — | — | 负向 `neg_void_element.cpp` | `[x]` |
| 39 | `tuple<int&>` 从右值构造 | **A**（约束） | 引用绑定规则 | 非 const 左值引用不能绑定临时量 → 硬错 | — | — | — | 负向 `neg_reference_element_from_rvalue.cpp` | `[x]` |
| 40 | 隐式构造元数不匹配（`tuple<int,int> t = 1;`） | **A**（约束） | [tuple.cnstr] | 硬错 | 1 元隐式构造合法（#4 正向） | — | — | 负向 `neg_elementwise_ctor_not_implicit.cpp` | `[x]` |
| 41 | `get<T>` 唯一性（恰出现一次） | **A（已修复）** | [tuple.elem] 20.4.2.6/4 | T 必须恰出现一次，否则编译期错误 | **TB-TUPLE-01 已修（`6dfe26a`）**：`__tuple_occurrences` 计数 + 返回类型 enable_if，重复类型编译期拒绝（std 同为编译期错误） | — | — | `neg_get_type_ambiguous.cpp`（绿）、`GetByType` | `[x]` |
| 42 | 比较短路语义（第 k 元素决定后不再比较） | A | [tuple.rel] 20.4.2.7 | 计数元素验证只比较必要次数 | — | — | O(n) | `ComparisonOperators`、oracle 组 2 `compare_short_circuit`/`compare_second_element` | `[x]` |

**A/B/C/D 总数**：A 类 27 行、B 类 11 行、C 类 1 行、D 类 3 行（共 42 行）。

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（C++14 std） | 被测侧 TU（C++98 cxx14） | 已知差异 |
|---|---|---|---|---|---|
| 1 | 核心值语义（构造/get/引用/const/EBO/make_tuple/tie/tuple_cat/pair/转换/比较/swap） | `oracle/tuple_core_cases.hpp`（**50 用例**：9 size + 3 element + 8 get<I> + 2 get<T> + 引用/const + EBO + make_tuple 3 + tie 2 + cat 5 + pair 2 + 转换 2 + 比较 3 + swap 2 + cv + nested + forward） | `oracle/tuple_core_oracle_stdref.cpp` | `tuple_core_oracle_test.cpp` | 无运行时差异（K1/K2 为 API 边界，负向证明） |
| 2 | 交换/移动/异常安全/ADL/`tuple_cat` 矩阵 | `oracle/tuple_misc_cases.hpp`（**18 用例** + **54 组合矩阵**） | `oracle/tuple_misc_oracle_stdref.cpp` | `tuple_misc_oracle_test.cpp` | 无（move-only 用 tag 载体，两侧语义等价） |

**已知差异（B 类边界；差异消失/扩散都会 FAIL）**：

| 编号 | 差异点 | std C++14 侧 | cxx14 C++98 侧 | 说明 |
|---|---|---|---|---|
| K1 | `forward_as_tuple(x)` 元素类型 | 左值 `T&`；右值 `T&&` | 左值 `T&`；右值**不可用**（形参 `T&`） | C++98 无右值引用；右值形态负向 `neg_forward_as_tuple_rvalue.cpp` |
| K2 | `tuple_cat(右值 tuple)` 元素类型 | 保留 `T&&` | 无 tag 重载 → 编译失败 | C++98 无右值引用；负向 `neg_tuple_cat_rvalue_source.cpp` |
| K3 | `get<T>(右值 tuple)` | C++14 有 `get<T>(tuple&&)` | 未提供 | 文档化边界：用 `get<I>` + move；负向 `neg_get_type_on_tag_tuple_not_provided.cpp` |
| K4 | `sizeof(tuple<Empty,Empty>)` | GCC/Clang = 2（地址互异）；MSVC 传统布局 = 1 | 同 std 平台行为 | 平台布局差异，oracle 用例按 `_MSC_VER` 取期望（两侧同平台） |
| K5 | 转发构造形参 | C++14 `_UElements&&...` | 按值定长形参（C++98 无 forwarding reference） | 拷贝/移动次数与 std 差异属 B 类（语义等价）；oracle 只比较可观察值 |

实际输出：组 1 50/50、组 2 18/18 逐项一致；`tuple_cat` 矩阵 54/54 一致。

## 3. 负向测试清单（21 条；21 PASS）

运行：`python3 tools/run_negative_tests.py --repo . --module tuple` → `总计 21 项：PASS 21`。

| # | 契约点 | 用例文件（`tests/negative/tuple/`） | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | `get<I>` I 越界 | `neg_get_index_out_of_bounds.cpp` | `no matching function|static assertion|...` | 编译失败 |
| 2 | `tuple_element` I 越界 | `neg_tuple_element_out_of_bounds.cpp` | `no type named|static assertion|...` | 编译失败 |
| 3 | 空 tuple `get<0>` | `neg_get_empty_tuple.cpp` | `no matching function|static assertion|...` | 编译失败 |
| 4 | `get<T>` 类型缺失 | `neg_get_type_missing.cpp` | `no matching function|no type named|...` | 编译失败 |
| 5 | **`get<T>` 类型重复（歧义）** | `neg_get_type_ambiguous.cpp` | `no matching function|static assertion|ambiguous|...` | 编译失败（TB-TUPLE-01 已修，用例 PASS） |
| 6 | 元数 9 | `neg_arity9_tuple.cpp` | `wrong number of template arguments|...` | 编译失败 |
| 7 | `make_tuple` 9 实参 | `neg_make_tuple_arity9.cpp` | `no matching function|...` | 编译失败 |
| 8 | `tuple_cat` 3 源 | `neg_tuple_cat_three_sources.cpp` | `no matching function|...` | 编译失败 |
| 9 | `tuple_cat` 总元数 9 | `neg_tuple_cat_total_arity9.cpp` | `no matching function|...` | 编译失败 |
| 10 | `apply` 不提供（D） | `neg_apply_not_provided.cpp` | `is not a member|has not been declared|...` | 编译失败 |
| 11 | `forward_as_tuple` 右值（K1） | `neg_forward_as_tuple_rvalue.cpp` | `cannot bind non-const lvalue reference|...` | 编译失败 |
| 12 | `tuple_cat` 右值源（K2） | `neg_tuple_cat_rvalue_source.cpp` | `no matching function|cannot bind non-const lvalue reference` | 编译失败 |
| 13 | allocator-extended 构造（C） | `neg_allocator_extended_ctor_not_provided.cpp` | `no matching function|no member named|cannot convert` | 编译失败 |
| 14 | 隐式构造元数不匹配 | `neg_elementwise_ctor_not_implicit.cpp` | `cannot convert|no matching function|...` | 编译失败 |
| 15 | `tuple<int&>` 右值绑定 | `neg_reference_element_from_rvalue.cpp` | `cannot bind non-const lvalue reference|...` | 编译失败 |
| 16 | `tuple<void>` | `neg_void_element.cpp` | `forming reference to void|...` | 编译失败 |
| 17 | initializer_list 构造（D） | `neg_initializer_list_ctor_not_provided.cpp` | `must be initialized by constructor|...` | 编译失败 |
| 18 | pair piecewise 构造（B/D） | `neg_piecewise_pair_ctor_not_provided.cpp` | `no matching function|no viable` | 编译失败 |
| 19 | `get<T>(tag<tuple>)`（K3） | `neg_get_type_on_tag_tuple_not_provided.cpp` | `no matching function|no type named` | 编译失败 |
| 20 | 仅显式可转换元素的转换构造（T-04/K6，B 类边界） | `neg_tuple_explicit_element_ctor_not_provided.cpp` | `no matching function|no known conversion|not a function` | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

> 后端：**lcov 2.0（geninfo，`--filter exception`）**；`tuple/tuple.hpp` 为重度模板头（v1.3 分支臂并集归并口径）。

| 头文件 | line 覆盖 | branch 覆盖 | 未覆盖说明 |
|---|---|---|---|
| `cxx14/tuple/tuple.hpp` | **641/641 = 100%** | **216/216 = 100%** | 4 条行级登记（4 条 call-site EH 臂/跨实例化残臂）见下 |

**例外登记分布（`tuple.coverage-exceptions`，共 4 行 / 4 条臂）**：

| 类型 | 条数 | 出处 |
|---|---|---|
| call-site EH 边（逐元素 2 元构造 `_Inherited/_Base` 调用可抛异常） | 1 行 / 1 臂 | `tuple.hpp:587` |
| 跨实例化正常边残臂（2 元转发构造 `_Inherited` 初始化调用；抛异常实例化 TU 中正常边 0） | 1 行 / 1 臂 | `tuple.hpp:1396` |
| call-site EH 边（`__tuple_compare::__eq` 的 get/operator== 调用） | 1 行 / 1 臂 | `tuple.hpp:1869` |
| call-site EH 边（`__tuple_compare::__less` 的 get/operator< 调用 + `&&` 短路块） | 1 行 / 1 臂 | `tuple.hpp:1876` |
| **合计** | **4 行 / 4 臂** | 结构性不可达（仅元素构造/比较抛异常才走；普通条件分支已 100% 测到；元素比较抛异常行为由 `ThrowingCompare` 用例断言） |

实际输出（gate）：

```text
$ python3 tools/coverage_report.py --build-dir build-cov --module tuple --gate
  例外登记：.../docs/test-contract/tuple.coverage-exceptions（4 条，已从分母剔除）
  tuple          100.0%    641/641     100.0%    216/216
覆盖率门禁 PASS：1 个模块 line/branch 均 100%
```

### v8.3（task-65）签名级探针 + 覆盖率复核

- 新增探针 TU：`tests/unit/tuple/api_conformance_test.cpp`（契约 A/B 39 行 × 42 TEST，`// CONFORMANCE-ROW: tuple:<行号>`）。
- 实测（linux/gcc 15.2，gcov，`_cov` 构建）：**line 100.0%（667/667）**、branch 98.71%（230/233）；3 条未覆盖分支均为 EH 清理边，登记见 `_review/tuple-coverage-gaps.md`。
- 复跑命令：`cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF && cmake --build _cov -j4 --target <tuple targets> && ctest --test-dir _cov -L cxx14_module_tuple && python3 tools/coverage_report.py --build-dir _cov --module tuple --gate`。
- 门禁：`python3 tools/conformance_guard.py --repo . --module tuple --gate` **PASS**（契约行 42 / 探针标记 39）；`ctest -L cxx14_module_tuple` **13/13 PASS**。
- 红绿：探针首轮即绿（无新增接口缺陷）；历史 T-01/T-02/T-03 与 TB-TUPLE-01 已由 `CXX14_CONFORMANCE_IMPLICIT`/`get<T>` 等签名锁定，行为测试漏抓路径不再可逃逸（详见 `_review/tuple-probes.md`）。

## 5. 先红后绿（mutation）证据（7 条）

| # | 契约簇 | 注入位置 | 注入内容 | 结果 |
|---|---|---|---|---|
| M-T1 | 成员 `swap`（#19） | `tuple.hpp:1770`（工具 `--kind replace`） | `_Inherited::_M_swap(__other);` → `(void)__other;` | **KILLED-BY-ASSERT**（`TupleSwapCompare` 失败） |
| M-T2 | `get<T>`（#11） | `tuple.hpp:2114`（工具） | `index_of<_M_Types,_Tp>::value` → `0` | **KILLED-BY-BUILD**（返回类型不匹配，编译失败；公开头模板返回值无法只改索引） |
| M-A | `make_tuple` 数组/字面量（BUG-TUPLE-002） | 手工注入 `tuple.hpp` `make_tuple` 2 元重载 | 形参 `_M0 __a0` → `const _M0 &__a0` | **KILLED-BY-BUILD**（字面量/数组路径编译失败） |
| M-B | `tuple_cat` 元素类型保留（BUG-TUPLE-001） | 手工注入 `tuple.hpp` 单源 1 元重载 | 返回类型/构造改 `__decay_and_strip<_A0>::__type` | **KILLED-BY-BUILD**（`tuple<int&>` 的 decay 构造不可编译；回归簇被编译期锁定） |
| M-C | 比较字典序（#21） | 手工注入 `tuple.hpp:1812` `__less` | `<` 左右交换（比较方向翻转） | **KILLED-BY-ASSERT**（`ComparisonOperators` 失败） |
| M-D | EBO（BUG-TUPLE-009） | 手工注入 `__empty_not_final` 定义 | `__is_empty_non_tuple<_Tp>::value` 取反 | **KILLED-BY-BUILD**（大量 `_Head_base` EBO 特化编译失败；EBO 回归簇被编译期锁定） |
| M-E | 自由 `swap`（#20） | 手工注入 `tuple.hpp:2131` 自由 swap | 函数体改为 `(void)__x; (void)__y;` | **KILLED-BY-ASSERT**（`FreeSwapArities`/`AdlCustomSwap` 失败） |

> 手工注入后自动还原并校验 `git diff` 干净（脚本 `/tmp/manual_mut_tuple.py`）；工具基线 v6 复核 10/10 绿（历史 9/9）。

## 6. 平台 / 字长证据

| 平台 | 命令 | 结果 |
|---|---|---|
| x86-64（g++ 15.2，C++98） | `ctest --test-dir build -L cxx14_module_tuple` | **11/11 PASS**（task-39 新增转换构造回归 TU；历史 10/10） |
| `-m32`（g++ 15.2，i386） | `cmake -S . -B build-32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 && cmake --build build-32 -j2 --target <tuple 目标> && ctest --test-dir build-32 -L cxx14_module_tuple` | **9/9 PASS**（历史基线；v6 新增 1 TU 后 `-m32` 待平台矩阵复采，Wave-2） |

## 7. 已知差异、新发现缺陷与未解决项

### 7.1 已修复缺陷（**TB-TUPLE-01**，P2，B6 编译期 / A 类一致性；v6 `6dfe26a` 已修）

> 以下为修复前缺陷记录（保留作历史）；当前状态见本节末条与 §0/§1 row 11/41。

- **位置**：`include/cxx14/tuple/tuple.hpp:2109-2116`（`get<T>(tuple&)`）、`:2120-2127`（`get<T>(const tuple&)`）。
- **缺陷**：`get<T>` 用 `cxx14::index_of<_M_Types,_Tp>::value` 取**第一个**匹配元素，**未校验 T 在元素类型中恰出现一次**。标准 `[tuple.elem]` 20.4.2.6/4 要求“T 恰出现一次”，否则程序 ill-formed；GCC 6.4 用 `__find_exactly_one_t` + `static_assert` 硬错。
- **复现**：`tests/negative/tuple/neg_get_type_ambiguous.cpp`：`cxx14::tuple<int,int> t(1,2); cxx14::get<int>(t);` → **编译通过**（std 侧 `static_assert` 失败）；`run_negative_tests.py --module tuple` 报 `COMPILED`。
- **期望 vs 实际**：期望编译期错误（歧义拒绝）；实际静默返回第 0 个元素（`int&`）。
- **根因**：移植时用 `index_of` 近似 `__find_exactly_one_t`，只实现“找到第一个”未实现“唯一性检查”。
- **修复建议（未改实现，按铁律只登记）**：`get<T>` 增加 `static_assert`/`enable_if` 唯一性检查（可复用 `variadic` 模块的计数设施）；或将 `index_of` 换成“恰好一个”的实现；同时补 `tuple_element` 唯一性无关注释。
- **置信度**：高（GCC 6.4 参考实现 + 本地实测）。
- **修复状态（v6 复核同步）**：`get<T>` 已用 `__tuple_occurrences` 计数 + `__tuple_get_enable` 返回类型 SFINAE 实现“恰出现一次”；负向 `neg_get_type_ambiguous.cpp` **转 PASS**（`run_negative_tests.py --module tuple` 19/19）。修复提交 `6dfe26a`，历史见 `fix-tb-tuple-01.md`（git 历史归档）。

### 7.2 已知差异（B 类边界，非缺陷）

K1 `forward_as_tuple` 右值 / K2 `tuple_cat` 右值源 / K3 `get<T>(右值 tuple)`：C++98 无右值引用，均为文档化 API 边界（§2，负向证明）；K4 MSVC 空基址布局；K5 定长按值形参（语义等价）。

K6 **仅显式可转换元素的转换构造**（T-04，task-39 登记，P3）：`tuple<E> t(make_tuple(1))`（`E::E(int)` 为 explicit）在 C++14 std 合法（`is_constructible` 语义 + 直接初始化），本库转换构造经基类 `_Head_base(const int&)` 逐元素初始化，要求隐式转换 → 硬错。C++98 无法诚实表达条件 explicit/is_constructible，登记为 B 类边界；负向 `neg_tuple_explicit_element_ctor_not_provided.cpp` 锁定"不可用"，不写正向回归。

### 7.3 未解决项 / 风险

1. **TB-TUPLE-01**：已修（`6dfe26a`），负向转 PASS；若后续回归需保持 `neg_get_type_ambiguous.cpp` 绿。
2. **MSVC / macOS / ARM** 六机验收：本机仅 g++15.2 x86-64/-m32；MSVC 的 `tuple<Empty,Empty>` 布局按 K4 平台守卫；oracle 参考侧在无 C++14 编译器时由 CMake 自动 SKIP。
3. **实现辅助名公开**（§1 #29）：`cxx14::tuple_param/...` 等 GCC 内部名位于公开命名空间，属 B 类「不承诺稳定」；若后续要求迁入 `detail`，会改变公开面（不在本任务范围）。
4. **覆盖率例外**（§4）：4 条 call-site EH 边为结构性不可达（lcov 2.0 `--filter exception` 对 call-site 边未全剔除，基建待办 task-95）；普通条件分支已 100%。
5. **pair piecewise 构造**属 utility 模块边界（§1 #28），tuple 侧只保证类型可见。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（1 个公开头、42 行契约覆盖全部公开名字；实现辅助名与 0~8 元上限已登记）
- [x] A 类全部等价验证；B 类边界与已知差异 K1~K6 已登记并测试；C/D 类有负向用例（21 项 PASS）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include；purity/scope/includes 门禁 PASS）
- [x] oracle 双标准差分 2 组（50 + 18 用例） + `tuple_cat` **54 组合矩阵**（单源 9 + 双源 45），逐项一致
- [x] 引用写穿证据（`tuple_cat(tuple<int&>)` 写结果即写源，x=42）与 const 保留证据
- [x] 负向 21 条（**21 PASS**；TB-TUPLE-01 已修 `6dfe26a`；task-39 新增 T-04 边界负向）
- [x] `coverage_report.py --module tuple --gate` PASS（line **641/641**、branch **216/216**；**4** 条 call-site EH 例外）
- [x] mutation 7 条证据（**3 KILLED-BY-ASSERT**：M-T1 成员 swap / M-C 比较方向 / M-E 自由 swap；**4 KILLED-BY-BUILD**：M-T2 get<T> / M-A make_tuple / M-B tuple_cat / M-D EBO——模板公开头的返回值/类型回归簇以编译失败形式被锁定）
- [x] `ctest -L cxx14_module_tuple` x86-64 **11/11**（task-39 复核；`-m32` 见平台矩阵）；purity/scope/includes 全绿
- [x] 报告 `test-rewrite-tuple.md`（git 历史归档）：契约数/测试数/覆盖率两套（含例外分布）/mutation/新缺陷/未解决项
