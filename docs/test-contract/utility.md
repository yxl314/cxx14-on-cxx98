# utility 模块测试契约（pair / integer_sequence / exchange / declval / rel_ops）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `utility`（聚合头 `#include <cxx14/utility/utility.hpp>`） |
| 公开头文件 | `include/cxx14/utility/utility.hpp`（330 行）、`include/cxx14/utility/index_sequence.hpp`（201 行）；共 **2** 个公开头（排除 `detail/`；合计 531 行）；`pair` 实体 `include/cxx14/detail/container/pair.hpp`（835 行，detail 不计公开头） |
| 实现归属说明 | `pair`/`make_pair`/比较运算的**定义**在容器支撑层 `detail/container/pair.hpp`（detail，不进覆盖率分母），但**公开入口**是 `<cxx14/utility/utility.hpp>`（本模块把 pair 提升为公开 `<utility>` 面）——测试只经公开入口，未见“pair 只能从 detail 拿”的缺陷。`move/forward/declval/swap/exchange` 的实现在 move/type_traits 模块，由本模块聚合头转出；utility 侧契约验证其可达性与可观察语义。 |
| 标准依据 | [utility] 20.2（[utility.swap] / [utility.exchange] / [utility.forward] / [utility.move] / [utility.declval]）；[pairs] 20.3（[pair] / [pair.spec] / [pair.astuple]）；[intseq] 20.5；[tuple.helper]；[function.objects] rel_ops |
| 测试目录 | `tests/unit/utility/`（12 个 TU / 68 个 TEST）；`tests/cxx14/utility/`（7 个 TU / 30 个 TEST：1.1.5 noexcept + 1.1.6 constexpr/auto/返回类型 + 1.1.7 virtual/override/final 复核 + 1.1.8 属性/对齐/TLS 复核 + 1.1.9 声明与链接 2-TU 复核 + 1.1.10 类型属性/默认构造约束矩阵）；`tests/negative/utility/`（24 条负向用例；1.1.11 删除 2 条非 `neg_` 旧形状用例后由 26→24）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-114）+ 1.1.7 接口属性族复核（task-180）+ 1.1.8 标准属性/对齐/TLS 复核（task-204）+ 1.1.9 声明与链接复核（task-234）+ 1.1.10 T0-属性复核（task-254）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6/1.1.7/1.1.8/1.1.9/1.1.10 复核报告见 `docs/验证/1.1.6/utility.md`、`docs/验证/1.1.7/utility.md`、`docs/验证/1.1.8/utility.md`、`docs/验证/1.1.9/utility.md`、`docs/验证/1.1.10/utility.md` |
| 完成状态 | **1.1.11 负向测试修订（lead 接续，26→24）**：删 2 条非 `neg_` N3 用例（`pair_piecewise_ctor_not_provided.cpp`、`rel_ops_not_provided.cpp`）；24 条保留项补 N1/N2 依据，N3 清零；负向 24/24×2、ctest 23/23、契约/纯度 PASS（§16）。**1.1.10 T0-属性复核（task-254，P0 = 1）**：`pair()` 默认构造在 C++11+ 恢复 GCC 6.4 `stl_pair.h:211-230` 式隐式/显式双约束模板（元素不可默认构造时 `pair()` 不可用；修复前无约束 `pair()` 使 g++ 经 `type_traits::construct_probe` 硬错误、clang 误判 `is_default_constructible=1`，BUG-UTILITY-009），C++98 档保留无条件 `pair()`（K1 收窄为 C++98 残留）；新增 `tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（1 TU / 3 TEST：pair 默认构造约束矩阵 BUG-UTILITY-009 回归、类型属性对拍矩阵、B5/B6 边界）+ 3 条负向（`neg_cxx14_pair_default_ctor_no_default_element.cpp`、`neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`、`neg_cxx98_pair_default_ctor_no_default_element.cpp`）+ `tests/unit/utility/pair_test.cpp` K1 残留断言；边界登记 B6（B5 派生 `trivially_copyable` 编译器分歧）；`tests/cxx14/utility/` 6 TU/27 TEST → 7 TU/30 TEST；负向 23→26；报告 `docs/验证/1.1.10/utility.md`；契约 §1 #2、§1.5 B6、§3 #24–#26、§7 K1/K5、§8、§15。**1.1.9 声明与链接复核（task-234，P0 = 3）**：`piecewise_construct_t` 默认构造 C++11+ 改为 `explicit ... = default`（平凡默认构造，对齐 C++14 [pair.piecewise] / GCC 6.4 `stl_pair.h:76`）；**1.1.9 复核 F1（发布前）**：`tuple` 侧同名类型 `include/cxx14/tuple/tuple.hpp:111-124` 同步 `= default`（先包含 tuple/聚合头不再使默认构造非平凡），`tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp` 加 tuple-first 平凡/可默认构造 `static_assert` 2 个（301 行，不新增 TU/目标）；C++11+ 两份定义完全一致、C++98 两边均保留 `{}`（B4）；utility 头无新改动、P0/P1/P2/计数不变；`pair` 拷贝构造 C++11+ 恢复 `constexpr pair(const pair&) = default`（平凡/不抛可观察、不可拷贝元素隐式删除，对齐 GCC 6.4 `stl_pair.h:288`）；`pair` 拷贝赋值保持显式条件形参载体（与 GCC 6.4 用户提供条件 `operator=` 一致，TCA/NCA=false），不可赋值回退形参由 `pair&` 改 `const __pair_unusable&`（对齐 deleted 分支，`is_assignable`/`pair<const K,V>` 同型赋值诊断对齐 std）；新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `_tu2.cpp`（2-TU，6 TEST / 12 条契约标记）+ 3 条 `NEG-STD: c++14` 负向（`neg_cxx14_pair_copy_assign_deleted.cpp`、`neg_cxx14_pair_copy_ctor_deleted.cpp`、`neg_cxx14_pair_piecewise_default_ctor_explicit.cpp`）并更新 `pair_const_assign.cpp`；`tests/cxx14/utility/` 合计 6 TU / 27 TEST；负向 23 条；报告 `docs/验证/1.1.9/utility.md`；契约 §1.5 B4–B5、§3 #21–#23、§14。**1.1.8 标准属性 / 对齐 / TLS 复核（task-204）**：公开头 2 个（`utility.hpp`/`index_sequence.hpp`）与 `pair` 实体 `pair.hpp` 的 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 零消费点、无对齐指示符、无内部 TLS 载体，库实现头 0 改动，P0 = 0；新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（1 TU / 5 TEST / 3 条契约标记 B1–B3）+ 2 条 `NEG-STD: c++14` 负向（`neg_utility_not_overaligned.cpp`、`neg_utility_thread_local_no_default_ctor.cpp`）；`tests/cxx14/utility/` 合计 5 TU / 21 TEST；负向 20 条；报告 `docs/验证/1.1.8/utility.md`；契约 §1.4 B1–B3、§3 #19/#20、§13。**1.1.7 接口属性族复核（task-180）**：`virtual`/`override`/`final` 审计 P0 = 0、库实现头 0 改动（无虚函数/用户声明析构/`override`/`final` 关键字；继承边仅非多态 trait/接口：`index_sequence→integer_sequence`、`tuple_size<pair>`/`tuple_size<_Index_range>`→`integral_constant`，均公开继承且非多态；`pair` 非多态、非 final；用户 final 类型与 pair/序列/tuple 互操作正常）；新增 `tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp`（1 TU / 5 TEST / 104 处静态断言文本（103 可执行断言 + 1 处注释）/ 14 条契约标记）+ 6 条负向（`NEG-STD: c++14`）；`tests/cxx14/utility/` 合计 4 TU / 16 TEST；负向 18 条；报告 `docs/验证/1.1.7/utility.md`。**本轮测试重写交付 + 1.0.7 A 复审补 #41 + 1.1.6 属性族复核（task-114）**：契约 41 行（A 19 / B 20 / C 1 / D 1）；`tests/unit/utility/` 12 个 TU / 68 TEST；`tests/cxx14/utility/` 4 个 TU / 16 TEST；负向 18 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module utility`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module utility --gate` 输出为准 |

**A/B/C/D 计数**：A 类 19 行、B 类 20 行（A/B 契约行 39 条）、C 类 1 行、D 类 1 行（共 41 行）；另 §1.4 1.1.8 新增 B 类边界 3 条（B1–B3）、§1.5 1.1.9 新增 B 类边界 2 条（B4–B5）与 1.1.10 新增 1 条（B6），B 边界行合计 6 条；逻辑总计 47 行。

## 1. 接口契约表

> 一行一个公开接口。A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供，负向证明）；D = 现代标准已废弃/移除（不提供，负向证明）。
> 谓词/类型可观察量由 gtest 断言；证据列由 `tests/` 中的 `// CONTRACT:` 标记回填。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::pair<T1,T2>`（`first_type`/`second_type`/`first`/`second`） | A | [pair] 20.3.2 | 两个公开元素，类型/顺序严格 | — | 元素各自保证 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)` | `[x]` |
| 2 | `pair()` 默认构造 | A（B 边界：C++98 约束） | [pair] 20.3.2 / GCC 6.4 `stl_pair.h:211-230` | 值初始化两个元素（C++98 `first()`/`second()`）；C++14 档按元素约束：元素均可隐式默认构造 → 隐式默认构造，仅可显式默认构造 → `explicit` 默认构造，任一元素不可默认构造/为引用 → 默认构造不参与（元素默认构造异常透传） | **1.1.10 修复 BUG-UTILITY-009**：C++11+ 由无约束 `pair()` 改为 GCC 6.4 式隐式/显式双约束模板（`pair.hpp`），`is_default_constructible<pair<NoDef,int>>`/`pair<int&,int>` 本库=0（std=0）；**K1 收窄为 C++98 档残留**：C++98 无法表达函数模板默认实参约束，`pair()` 仍无条件声明（本库=1 / std=0，B 边界） | 元素默认构造的异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)`；`cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp:TEST(UtilityTypeAttrMatrix, PairDefaultCtorConstraintParity)`；负向 `negative/utility/neg_cxx14_pair_default_ctor_no_default_element.cpp`、`negative/utility/neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`、`negative/utility/neg_cxx98_pair_default_ctor_no_default_element.cpp` | `[x]` |
| 3 | `pair(param(T1), param(T2))` 二参构造（引用元素参数折叠为 `A&`） | A（B：类型折叠） | [pair] 20.3.2 | 逐元素构造；引用元素绑定原对象 | C++98 不能写 `const T1&` 再指望引用折叠（BUG-UTILITY-001 回归） | 元素构造异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)` | `[x]` |
| 4 | `pair(const pair&)` 拷贝构造 | A（B：C++98 载体） | [pair] 20.3.2 | 逐元素拷贝；元素不可拷贝时重载不可行（traits=false）；平凡元素平凡拷贝、`const` 首元素平凡拷贝 | 1.1.9：C++11+ 为 `constexpr pair(const pair&) = default`（对齐 GCC 6.4 `stl_pair.h:288`，`is_trivially_copy_constructible`/`is_nothrow_copy_constructible` 可观察）；C++98 无 `= default`，条件形参 `const pair&`/`const __pair_unusable&` 等价（BUG-UTILITY-007 回归；边界 B4） | 元素拷贝异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)`；`cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PiecewiseConstructTypeTraitsMatchStd)`；`cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PairCopyConstructionAndAssignmentRuntime)` | `[x]` |
| 5 | `template pair(const pair<U1,U2>&)` 隐式转换构造 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可隐式构造且可隐式转换时可行 | `_ConstructiblePair/_ImplicitlyConvertiblePair` 约束 | 元素构造异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 6 | `explicit pair(const pair<U1,U2>&)` 显式转换构造 | A | [pair] 20.3.2 / [pair.spec] | 可构造但不可隐式转换时显式可行 | 与 #5 互补（BUG-UTILITY-007 回归） | 元素构造异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 7 | `pair& operator=(const pair&)` 拷贝赋值（显式声明） | A（B：C++98 条件形参载体） | [pair] 20.3.2 / [pair.spec] | 逐元素赋值；返回 `*this`；引用元素写穿所指对象；不可赋值元素（含 `pair<const K,V>` 同型赋值）不可赋值（traits=false） | C++11 起引用成员使隐式拷贝赋值被删除，必须显式声明（BUG-UTILITY-002 回归）；不可赋值时条件形参退化为 `const __pair_unusable&`、同型 `pair<const K,V>` 赋值由编译器隐式删除的拷贝赋值拒绝（对齐 GCC 6.4 `stl_pair.h:362-378` deleted `__wrap_nonesuch` 分支与 `is_trivially_copy_assignable`/`is_nothrow_copy_assignable`=false；1.1.9 复核确认保持用户提供条件 `operator=`，不改为 `= default`） | 元素赋值异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Assignment)`；`cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PairCopyConstructionAndAssignmentRuntime)`；负向 `negative/utility/pair_const_assign.cpp`、`negative/utility/neg_cxx14_pair_copy_assign_deleted.cpp` | `[x]` |
| 8 | `template pair& operator=(const pair<U1,U2>&)` 转换赋值 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可赋值时逐元素赋值 | `is_assignable` 约束；const 元素不可赋值（BUG-UTILITY-007 回归） | 元素赋值异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Assignment)` | `[x]` |
| 9 | `pair(const tag<U1>&, const tag<U2>&)` tag 转发构造 | B | [pair] 20.3.2（C++14 `pair(U1&&,U2&&)` 的 C++98 载体） | 元素由 tag 载体就地移动构造（move-only 可用） | C++98 无转发引用；条件：元素可由 `const tag<U>&` 构造；不用于引用元素 pair（`tag<int>` 不能构造 `int&`，见 §6 B 边界） | 元素 tag 构造异常透传 | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagTagCtor)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 10 | `pair(const tag<U1>&, param(T2))` tag+值 构造 | B | 同上 | 首元素移动、次元素按值构造 | 同上；`emplace(move(k), v)` 形态 | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagValueCtor)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 11 | `pair(param(T1), const tag<U2>&)` 值+tag 构造 | B | 同上 | 次元素移动、首元素按值构造 | 同上；`emplace(k, move(v))` 形态 | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagValueCtor)` | `[x]` |
| 12 | `pair(const std::pair<U1,U2>&)` std::pair 互操作构造 | B | 容器互操作扩展（C++14 中 std::pair 与 pair 同型，C++98 不是） | C++98 `std::make_pair` 结果可转成本库 pair（含 tag 载体的 move-only 键） | 元素可由源元素构造即可；implicit/explicit 细分无法忠实表达（统一隐式） | 元素构造异常 | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, StdPairInteropCtor)` | `[x]` |
| 13 | `void pair::swap(pair&)` | A（B：引用元素实现） | [pair] 20.3.2 / [pair.spec] | 交换两元素；引用元素时交换**所指对象的值** | 三拷贝实现必须用去引用临时量（BUG-UTILITY-003 回归：引用别名自赋值）；**元素移动能力分档**（FIND-UTILITY-001 修复，由 move 模块 `move_detail::swap_dispatch` 三档分派提供）：tag 构造+tag 赋值 → 三次 tag 移动；仅 tag 构造（explicit，如“显式 tag 构造 + 仅拷贝赋值”元素）→ `T tmp(move(a)); a=b; b=T(move(tmp));` 混合；否则拷贝三交换 —— 与 std 对等价真实移动类型的可用性一致 | 元素交换异常（基本保证，见 #15） | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Swap)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, SwapExplicitTagCopyAssign)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)` | `[x]` |
| 14 | `cxx14::swap(pair<T1,T2>&, pair<T1,T2>&)` 非成员 | A | [pair] 20.3.2 / [utility.swap] | 转发成员 swap | — | 同 #13 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Swap)` | `[x]` |
| 15 | `tuple_size<pair<T1,T2>>::value == 2` | A | [pair.astuple] / [tuple.helper] | 常量 2 | — | 不抛 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)` | `[x]` |
| 16 | `tuple_element<0/1, pair<T1,T2>>::type` | A | [pair.astuple] / [tuple.helper] | 分别 `T1`/`T2` | 引用元素折叠由 pair 的元素类型直接给出 | 不抛 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)` | `[x]` |
| 17 | `get<I>(pair&)`（I=0/1） | A | [pair.astuple] | 返回元素引用；引用元素折叠为自身 | BUG-UTILITY-001 回归（`__pair_lref`） | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, MutableReferences)`；`unit/utility/get_test.cpp:TEST(UtilityGet, ReferenceFolding)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 18 | `get<I>(const pair&)` | A | [pair.astuple] | 返回 const 元素引用 | — | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, ConstReferences)` | `[x]` |
| 19 | `get<I>(const tag<pair<T1,T2>>&)` | B | [pair.astuple]（C++14 `get(pair&&)` 的 C++98 载体） | 返回 `tag<元素>`，可写穿原元素 | 平凡元素曾因 move() 返回值副本硬错（BUG-UTILITY-004 回归；tag 直接绑定成员左值） | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, TagGetTrivialElement)`；`unit/utility/get_test.cpp:TEST(UtilityGet, TagGetNonTrivialElement)` | `[x]` |
| 20 | `operator==/!=/</>/<=/>=`（pair） | A | [pair] 20.3.2 / [pair.spec] | 字典序：先 first，相等再 second；`==` 短路 | 比较函数返回 bool 的语义与 std 一致 | 元素比较异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Comparisons)` | `[x]` |
| 21 | `cxx14::make_pair(T1,T2)` | A（B：C++98 按值 + 显式 tag） | [pairs] 20.3.3 | 按 `__decay_and_strip` 推导：数组/函数/顶层 cv decay，`reference_wrapper<T>` 解包为 `T&` | **B 边界 K2**：C++98 按值形参 → move-only 实参不可用（负向 `make_pair_move_only_rejected.cpp` 固定）；move-only 走 tag 载体 + std::make_pair 互操作（#12）。BUG-UTILITY-006 回归。 | 元素拷贝异常 | O(1) | `unit/utility/make_pair_test.cpp:TEST(UtilityMakePair, DecayRules)`；`unit/utility/make_pair_test.cpp:TEST(UtilityMakePair, ReferenceWrapperUnwrapping)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)` | `[x]` |
| 22 | `piecewise_construct_t` / `piecewise_construct` | B | [pair] 20.3.2 / [pairs] 20.3 | 类型与常量对象可构造（`explicit`、C++11+ 平凡默认构造、隐式 constexpr、noexcept） | 1.1.9：C++11+ 默认构造为 `explicit piecewise_construct_t() = default`（对齐 C++14 [pair.piecewise] / GCC 6.4 `stl_pair.h:76`）；**1.1.9 F1 复核**：tuple 侧同口径（`tuple.hpp:111-124` 亦为 `= default`，C++11+ 同一份定义，先包含 tuple 仍平凡）；C++98 无 `= default`，保留用户提供 `explicit ... {}`（非平凡，边界 B4）；`piecewise_construct` 为命名空间级 `static constexpr const` 常量（C++14 内部链接，每 TU 一份，与 GCC 6.4 一致）；仅类型可用，pair 分段构造入口 **C 类不提供**（#23） | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, PiecewiseConstructType)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)`；`cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PiecewiseConstructTypeTraitsMatchStd)`；`cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PiecewiseConstantCrossTuTypeAndLinkage)`；负向 `negative/utility/neg_cxx14_pair_piecewise_default_ctor_explicit.cpp` | `[x]` |
| 23 | `pair` piecewise 构造 `pair(piecewise_construct_t, tuple<..>, tuple<..>)` | **C** | [pair] 20.3.2 / [pairs] 20.3 | C++98 无变参模板与 tuple 解包，不能诚实模拟 | 显式不提供 | — | — | `negative/utility/pair_piecewise_ctor_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |
| 24 | `cxx14::exchange(T&, const T&)` | A（B：C++98 近似） | [utility.exchange] | 返回旧值、把新值赋给对象；自交换保护 | 移动/拷贝分派走 `move_traits`；C++14 `exchange(T&,U&&)` 的转发面用 #25 载体承载 | 拷贝/移动/赋值异常按 `move_traits` 契约 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ValueSemantics)`；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, OracleMatchesStd)` | `[x]` |
| 25 | `cxx14::exchange(T&, const tag<T>&)` | B | [utility.exchange]（C++14 转发形态的 C++98 载体） | 旧值经 `rvalue<T>` 载体交付（move-only 可用），新值 tag 移动赋值 | 自交换（new_value 即 obj）只搬旧值不再赋值；**pair 支持**（FIND-UTILITY-002 修复）：pair 新增 `pair(const tag<pair>&)` tag 移动构造（逐元素 tag 移动/拷贝回退、引用元素绑定同一 referent）与 `pair& operator=(const tag<pair>&)` tag 移动赋值（元素 tag 赋值优先、否则拷贝赋值）→ move-only 元素 pair 与“explicit tag 构造 + 仅拷贝赋值”元素 pair 均可 exchange；元素既不可 tag 赋值也不可拷贝赋值时与 std 一样编译失败 | 元素 tag 移动异常透传 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, TagCarrierMoveOnly)`；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, PairTagCarrier)`；`unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagMoveCtorAndAssign)`；`unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)` | `[x]` |
| 26 | `cxx14::move(T&)` 族 | B | [utility.move] | 平凡类型返回值副本（源不变）；类/联合返回 `tag<T>`；const/数组/函数降级为引用 | C++14 返回 `T&&` 的 C++98 等价（tag/rvalue 载体）；不提供 `noexcept` 申报 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 27 | `cxx14::move_if_noexcept(T&)` | B | [utility.move] | 可移动且不抛 → tag；否则 const T&（拷贝回退） | `nothrow_move` 公开定制点代替 noexcept 运算符 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 28 | `cxx14::forward<T>(...)` | B | [utility.forward] | tag/rvalue 透传为 tag；const 左值透传为 const& | C++98 无引用折叠与转发引用，用 tag 载体表达 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 29 | `cxx14::declval<T>()` | B | [utility.declval] | 仅声明不定义，只能进未求值上下文；`declval<T>()` → `T&`，`declval<void>()` → `void` | C++14 返回 `T&&`（xvalue）；C++98 统一给左值引用（引用类型先剥引用再加 &，防引用的引用） | 未定义（未求值） | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReferenceCollapsing)` | `[x]` |
| 30 | `cxx14::swap(T&,T&)`（类/联合） | B | [utility.swap] | 类/联合类型三交换 | **B 边界 K3**：标量/指针不参与重载（避免与宿主 `std::swap` 二义）——负向 `swap_scalar_boundary.cpp` 固定 | 元素交换异常 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, Reachability)` | `[x]` |
| 31 | `cxx14::swap(T(&)[N], T(&)[N])` | A | [utility.swap] | 逐元素交换；const/volatile 元素数组不参与 | — | 元素交换异常 | O(N) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, Reachability)` | `[x]` |
| 32 | `integer_sequence<T, TL>`（`value_type`/`size`） | B | [intseq] 20.5 | `value_type=T`；长度可读；元素类型为 `integral_constant<T, 值>` | C++14 `T...` 值包 → C++98 第二形参“序列编码”（惰性区间或 typelist）；`size()` 函数 → `size` 静态数据成员 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, SeqAtValues)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)` | `[x]` |
| 33 | `make_integer_sequence<T, N>`（`type`/`__type`） | B | [intseq] 20.5 | 序列 0..N-1；`_Tp _Num` 形参（与 GCC 6.4 一致） | alias template → struct + `type`/`__type`；**越界/负长度拒绝**（负向 `make_integer_sequence_out_of_range/negative_length.cpp`）；大 N 见 #38 | 不抛 | O(1) 实例化深度（惰性区间） | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, Boundaries)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)` | `[x]` |
| 34 | `index_sequence<TL>` | B | [intseq] 20.5 | 元素类型 `size_t` 的整数序列 | 同上（继承 `integer_sequence<size_t,TL>`） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)` | `[x]` |
| 35 | `make_index_sequence<N>`（`type`/`__type`） | B | [intseq] 20.5 | 0..N-1 的 index 序列 | 同上；N=0/1/64/255/16384 边界已测 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, Boundaries)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)` | `[x]` |
| 36 | `index_sequence_for<TL>`（`type`/`__type`） | B | [intseq] 20.5 | 长度 = 类型表元素数（0/1/3 边界） | C++14 类型包 → C++98 typelist 形参；**mutation 存活点回归**：`type` 与 `__type` 两个名字都测（§5 M6） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, IndexSequenceFor)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)` | `[x]` |
| 37 | `seq_at<TL, I>::value` | B | [intseq] 20.5（C++14 无对应具名接口，展开/结构化访问的 C++98 载体） | 第 I 个元素值（越界无匹配 = 硬错） | 越界负向 `index_sequence_out_of_range.cpp`；元素 `value_type` 可读 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, SeqAtValues)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| 38 | `tuple_size`/`tuple_element` for 序列编码 | B | [intseq] 20.5 / [tuple.helper] | 标准未给 integer_sequence 提供 tuple_size 特化；本库为自有编码提供 `tuple_size/_Index_range` 读取（长度/第 I 元素类型） | C++98 适配层扩展（B 类） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TupleInterfaceExtensions)` | `[x]` |
| 39 | `make_index_sequence<N>` 大 N 可编译性 | B（P1 回归） | [intseq] 20.5 复杂度 | 默认 `-ftemplate-depth` 下 N=16384 可用（std 同规模） | BUG-UTILITY-005 回归：旧实现 O(N) 深度（GCC≥897 硬错 / clang-18 N=1024 ICE）；现惰性区间 O(1)。实测 N=65536 仍 0.18s/109MB | 不抛 | O(1) 实例化深度 | `unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, DefaultDepth16384)`；`unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, WrappedSequence16384)`；`unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, SeqAtMiddle)` | `[x]` |
| 41 | `get<T>(pair&)` / `get<T>(const pair&)` 按类型取元素（1.0.7 A 复审补：1.0.3 分类 4 行 reference_only/signature_mismatch 曾缺面） | A | [pair.astuple] 20.3.2/4-7 | T 在 pair 中恰出现一次时返回该元素引用（const pair 为 const 引用；引用元素折叠为自身）；出现两次时二义（与 std 同为编译期错误） | C++14 右值形态 `get<T>(pair&&)` 的 C++98 载体未提供（B 类，登记于 tuple #37 同族；用 `get<T>(tag<pair>)`/get<I> 表达）；C++98 无 alias template，本实现用 `__pair_lref`/`__pair_param` 折叠引用元素 | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, ByTypePairForms)`；负向 `negative/utility/get_type_ambiguous_pair.cpp`；`cxx14/utility/utility_cxx14_virtual_final_test.cpp:TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)` | `[x]` |
| 40 | `cxx14::rel_ops` | **D** | [function.objects] rel_ops（C++20 移除） | 显式不提供（命名空间不存在） | 负向 `rel_ops_not_provided.cpp` 固定 | — | — | `tests/negative/utility/rel_ops_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |

> 说明：`tag<T>`/`rvalue<T>`/`move_traits<T>`/`is_trivial_for_move` 是 move 模块公开的 C++98 载体设施（非标准 [utility] 接口），其契约归 move 模块；本模块只在 #9–#12/#19/#25/#26/#28 的 B 行中作为“载体语义”引用并做可观察断言。

### 1.4 1.1.8 标准属性 / 对齐 / TLS B 类边界（task-204）

以下 3 条为 1.1.8「标准属性 / 对齐 / TLS」族复核新增的 B 类边界登记（详见 `docs/验证/1.1.8/utility.md` 与 §13）。`pair` 实体由 `include/cxx14/detail/container/pair.hpp` 提供，按范围 §5 语义归 utility 审计，本轮 0 改动。

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B1 | `pair`/序列/trait 载体对标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）的消费边界 | B | [dcl.attr] | 公开头与 `pair` 实体零消费点、不新增属性；标准属性属实现/标注层，非可观察语义；宿主/GCC 6.4 的 `-Werror` 哨兵与编译错误探针一致 | `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp:TEST(UtilityCxx14AttrAlignTls, PublicSurfaceIsUsableWithoutStandardAttributeConsumption)`；报告 §2 |
| B2 | `pair<T1,T2>` 自然对齐与 C++14 over-aligned 堆分配边界 | B | [basic.align] / [expr.new] | `pair` 仅两数据成员、无基类/vptr/对齐指示符，自然对齐 = max(元素对齐) 且与宿主 `std::pair` 对拍；C++14 无 aligned-new，over-aligned 元素 pair 的 `new` 不保证对齐（GCC 6.4 无 `operator new(size_t, align_val_t)`）；`alignas`/`aligned_storage`/普通 `operator new`（自然对齐）可用 | `utility_cxx14_attr_align_tls_test.cpp:TEST(UtilityCxx14AttrAlignTls, PairNaturalAlignmentMatchesElementAndHostLayout)`、`...:TEST(UtilityCxx14AttrAlignTls, AlignedStorageAlignasAndOperatorNewRespectAlignment)`、`...:TEST(UtilityCxx14AttrAlignTls, OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage)`；负向 `neg_utility_not_overaligned.cpp`（`NEG-STD: c++14`）；报告 §2/§5 |
| B3 | TLS 公开 API 缺口与 `thread_local pair` 元素默认构造边界 | B | [basic.stc.thread] / [utility] | 本模块不新增公开 TLS API、头文件无内部 TLS 载体（`piecewise_construct` 为命名空间级常量非 TLS）；C++11+ 用户可自建 `thread_local cxx14::pair` 且各线程独立；C++98 无 `thread_local`/`__thread` 动态初始化 pair；`thread_local` 不豁免元素默认构造要求（K1） | `utility_cxx14_attr_align_tls_test.cpp:TEST(UtilityCxx14AttrAlignTls, ThreadLocalStorageCarriesIndependentPairPerThread)`；负向 `neg_utility_thread_local_no_default_ctor.cpp`（`NEG-STD: c++14`）；报告 §2/§5 |

### 1.5 1.1.9 声明与链接对齐 B 类边界（task-234）与 1.1.10 派生边界（task-254）

以下 3 条为 1.1.9「声明与链接」族复核新增的 B 类边界登记（B4–B5，详见 `docs/验证/1.1.9/utility.md` 与 §14），以及 1.1.10 T0-属性复核新增的 B5 派生边界 B6（详见 `docs/验证/1.1.10/utility.md` 与 §15）。C++11+ 声明面已向 GCC 6.4 / C++14 标准对齐（P0-1/P0-2）；C++98 载体与 1.1.5 既定 tag 移动模型保留为可复现边界。

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B4 | C++98 档声明面边界：`piecewise_construct_t` 默认构造与 `pair` 拷贝构造/拷贝赋值 | B | [pair.piecewise] / [pairs.pair] / [class.copy] | C++98 无 `= default`：`piecewise_construct_t` 默认构造为用户提供 `explicit ... {}`（非平凡默认构造；1.1.9 F1：tuple 侧同口径，C++11+ 两边均 `= default`、C++98 两边均 `{}`）；`pair` 拷贝构造为条件形参载体（非平凡、`noexcept` 不可观察）；`pair` 拷贝赋值在 C++98 同为显式条件形参载体（TCA/NCA=false，与 C++11+ GCC 6.4 一致）。C++11+ 档由 `CXX14_TT_CXX11` 切至 `= default` 或保持条件形参，均与 GCC 6.4 声明面对齐 | `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, PiecewiseConstructTypeTraitsMatchStd)`、`...:TEST(UtilityCxx14DeclLink, PairCopyConstructionAndAssignmentRuntime)`；`tests/unit/utility/pair_test.cpp`（C++98 档 68 TEST）；报告 §2/§3 |
| B5 | `pair` 移动构造/移动赋值保持 tag 载体（1.1.5 B-2，不回退） | B | [pairs.pair]（C++14 `pair(pair&&) = default`） | C++11+ `pair(pair&&) = default` 未恢复：移动走 `pair(const tag<pair>&)`/`operator=(const tag<pair>&)`（元素 tag 构造/赋值优先、拷贝回退；引用元素绑定同一 referent）。因此 native move-only 元素的 `pair<M,int>` 的 `is_move_constructible`/`is_move_assignable` 本库=0、std=1（tag 载体移动仍可用；`make_pair(move_only)` K2 不适用）；GCC 6.4 `stl_pair.h:289` 为 `= default`，属既定 C++98 载体模型（1.1.5 B-2 登记、1.1.9 P0-2 只修拷贝构造不牵动移动） | `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp:TEST(UtilityCxx14DeclLink, TagMoveCarrierNotRegressedByDefaultedCopy)`；`cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp:TEST(UtilityTypeAttrMatrix, BoundaryMoveOnlyTagCarrier)`；报告 §5 |
| B6 | B5 派生边界：`pair<move_only,int>`（元素仅可移动不可拷贝）的 `is_trivially_copyable` 宿主编译器分歧 | B | [class.prop] / [pairs.pair] | 因 B5 无真实 `pair(pair&&)`：本库 pair 仅有被删除的拷贝构造与 tag 移动模板，C++14 无“合格特殊成员”口径下 `is_trivially_copyable` 在 clang++ 22.1 上=1、g++ 15.2 上=0；`std::pair<move_only,int>`（真实 `= default` 移动构造）两编译器与 GCC 6.4 参考值均=0。C++14 标准字面（无合格特殊成员）与 GCC 实现口径存在分歧；不重开 B5、不在测试中固化本库值（仅锁定 std/GCC 6.4=0 与 B5 前提） | `cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp:TEST(UtilityTypeAttrMatrix, BoundaryMoveOnlyTagCarrier)`；报告 §2/§5 |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/utility/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module utility`）。

## 3. 负向测试清单（1.1.10 基线 26 条，1.1.11 删 2 条后 24 条；g++ 15.2 与 clang++ 22.1 均 PASS）

> 1.1.11 说明：旧 `pair_piecewise_ctor_not_provided.cpp`、`rel_ops_not_provided.cpp` 两条非 `neg_` 用例已按 N3 删除（锁本应支持的 C++14 合法接口）；其余 24 条逐条分类 N1 20 / N2 4、N3 0；表内编号为 1.1.10 基线，删除项见 `docs/验证/1.1.11/utility.md`。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | pair 只有 0/1 下标 | `get_out_of_range.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 2 | `pair<const K,V>` const 元素不可赋值（1.1.9：条件形参退化 + 隐式删除的拷贝赋值诊断） | `pair_const_assign.cpp` | `non-static const member .* cannot use default assignment operator\|cannot define the implicit copy assignment operator\|use of deleted function\|implicitly deleted\|implicitly-deleted\|cannot be assigned because its copy assignment operator\|no match for .operator=\|no viable overloaded\|no matching` | 编译失败 |
| 3 | piecewise 构造 C 类不提供 | `pair_piecewise_ctor_not_provided.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 4 | 元素不可拷贝 → pair 拷贝构造不参与重载（SFINAE） | `pair_noncopy_copy_ctor.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 5 | tag 转发构造要求元素可由 tag 就地构造 | `pair_tag_ctor_requires_constructible.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 6 | make_pair move-only 实参（登记 B 边界 K2） | `make_pair_move_only_rejected.cpp` | `(is private\|private within this context\|deleted\|no matching)` | 编译失败 |
| 7 | 序列越界元素无匹配 | `index_sequence_out_of_range.cpp` | `incomplete (type\|template)\|undefined template\|no type named` | 编译失败 |
| 8 | `make_integer_sequence<signed char,200>` 越界（_Tp 形参，BUG-008） | `make_integer_sequence_out_of_range.cpp` | 同上 | 编译失败 |
| 9 | 负长度序列拒绝（对应 static_assert(_Num>=0)） | `make_integer_sequence_negative_length.cpp` | 同上 | 编译失败 |
| 10 | `rel_ops` D 类不提供 | `rel_ops_not_provided.cpp` | `has not been declared\|is not a member\|no member named` | 编译失败 |
| 11 | 标量 swap 不在本库重载（登记 B 边界 K3） | `swap_scalar_boundary.cpp` | `no matching function\|no match for` | 编译失败 |
| 12 | 按类型 `get<T>(pair)` 的 T 出现两次 → 二义（C++14 同） | `get_type_ambiguous_pair.cpp` | `ambiguous\|no matching (function\|constructor)\|no match for` | 编译失败 |
| 13 | 1.1.7：`override` 只能标虚函数；`cxx14::pair` 无虚函数（A 类非多态契约） | `neg_cxx14_pair_override_not_virtual.cpp`（`NEG-STD: c++14`） | `marked .override.\|does not override\|did not override\|override specifier\|only virtual member functions can be marked` | 编译失败（C++14 档） |
| 14 | 1.1.7：`pair` 非多态——元素为 final 多态类也不使 `pair` 成为多态类型（`dynamic_cast` 源类型须多态） | `neg_cxx14_pair_polymorphic_with_final_element.cpp`（`NEG-STD: c++14`） | `not polymorphic` | 编译失败（C++14 档） |
| 15 | 1.1.7：`piecewise_construct_t` 非多态（`dynamic_cast` 边界） | `neg_cxx14_piecewise_construct_tag_polymorphic.cpp`（`NEG-STD: c++14`） | `not polymorphic` | 编译失败（C++14 档） |
| 16 | 1.1.7：`integer_sequence` 非多态（`dynamic_cast` 边界） | `neg_cxx14_integer_sequence_polymorphic.cpp`（`NEG-STD: c++14`） | `not polymorphic` | 编译失败（C++14 档） |
| 17 | 1.1.7：`index_sequence` 非多态（`dynamic_cast` 边界） | `neg_cxx14_index_sequence_polymorphic.cpp`（`NEG-STD: c++14`） | `not polymorphic` | 编译失败（C++14 档） |
| 18 | 1.1.7：`tuple_size<pair>` 非多态（`dynamic_cast` 边界） | `neg_cxx14_tuple_size_pair_polymorphic.cpp`（`NEG-STD: c++14`） | `not polymorphic` | 编译失败（C++14 档） |
| 19 | 1.1.8：`pair` 自然对齐/非 over-aligned（B2） | `neg_utility_not_overaligned.cpp`（`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败（C++14 档） |
| 20 | 1.1.8：`thread_local` pair 不豁免元素默认构造（B3/K1） | `neg_utility_thread_local_no_default_ctor.cpp`（`NEG-STD: c++14`） | `no matching function for call\|no matching constructor\|no default constructor\|use of deleted function` | 编译失败（C++14 档） |
| 21 | 1.1.9 P0-3：`pair<const K,V>` 同型拷贝赋值必须被删除（与 `std::pair` 一致，C++14 档诊断落在隐式删除的拷贝赋值） | `neg_cxx14_pair_copy_assign_deleted.cpp`（`NEG-STD: c++14`） | `use of deleted function\|implicitly deleted\|implicitly-deleted\|cannot be assigned because its copy assignment operator\|no match for .operator=\|no viable overloaded\|no matching` | 编译失败（C++14 档） |
| 22 | 1.1.9 P0-2：含不可拷贝元素的 `pair` 拷贝构造必须隐式删除（`= default` 语义） | `neg_cxx14_pair_copy_ctor_deleted.cpp`（`NEG-STD: c++14`） | `use of deleted function\|implicitly-deleted copy constructor\|call to deleted constructor\|implicitly deleted\|no matching\|no match` | 编译失败（C++14 档） |
| 23 | 1.1.9 P0-1：`piecewise_construct_t` 默认构造为 `explicit`，拷贝列表初始化拒绝 | `neg_cxx14_pair_piecewise_default_ctor_explicit.cpp`（`NEG-STD: c++14`） | `explicit constructor\|explicit in copy-initialization\|converting to .*piecewise_construct_t` | 编译失败（C++14 档） |
| 24 | 1.1.10 BUG-UTILITY-009：`pair<no_default,int>` 默认构造须被约束禁用（C++14 档） | `neg_cxx14_pair_default_ctor_no_default_element.cpp`（`NEG-STD: c++14`） | `no matching (function\|constructor)\|no default constructor\|use of deleted function` | 编译失败（C++14 档） |
| 25 | 1.1.10：元素默认构造为 `explicit` → pair 默认构造为 explicit，copy-list-init 被拒 | `neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`（`NEG-STD: c++14`） | `explicit constructor\|explicit in copy-initialization\|converting to` | 编译失败（C++14 档） |
| 26 | 1.1.10 K1 残留：C++98 档 `pair()` 无条件声明，实例化要求元素可默认构造 | `neg_cxx98_pair_default_ctor_no_default_element.cpp`（`NEG-STD: c++98`） | `no matching function for call\|no matching constructor\|no default constructor` | 编译失败（C++98 档） |

命令：`python3 tools/run_negative_tests.py --repo . --module utility --cxx g++`、`--module utility --cxx clang++`：1.1.10 复核 **26 个 TU 双编译器均 PASS（26/26**，含 1.1.10 新增 3 条 + 更新的 `neg_utility_thread_local_no_default_ctor.cpp` 注释；1.1.9 时 23/23；1.1.8 时 20/20；1.1.7 时 18/18；1.1.6 时 12/12；历史 2026-12-11 曾记 11/11，需预建 `--out` 子目录，见报告 §5 基线工具问题）。

## 4. 覆盖率记录（公开接口口径，v1.1 结构化例外口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module utility --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 结构性不可达 / 无数据头登记（v1.1）

| 类型 | 位置 | 条数 | 说明 | 验证 |
|---|---|---|---|---|
| 异常边（gcov `throw:true`） | — | **0** | 本模块公开头无 try/catch/异常清理路径 | 工具自动 `--filter exception`，剔除前/后 branch 分母相同 |
| cleanup landing-pad 分支 | — | **0** | 公开头无“返回非平凡对象”的函数（`get` 返回引用/tag，`swap` 返回 void） | 同上 |
| 防御性 abort/terminate | — | **0** | 无防御性终止代码 | 同上 |
| 无数据头（结构性无执行行） | `cxx14/utility/index_sequence.hpp`（整文件 218 行） | **1 个头** | 全文件为类模板偏特化、typedef、静态数据成员/占位定义（`integer_sequence::size`、`seq_at::value` 的 out-of-class 定义是数据定义，无运行时语句）→ gcov 无 DA/BRDA 记录 → 0/0。**不是漏测**：可观察量全部经 oracle 差分（§2 组 4，20 项）、编译期断言（类型/traits）、大 N 编译、mutation M3–M6 覆盖 | `coverage_report.py --format json` 中 `has_data:false`；`gcov` 对任一包含该头的 TU 不产生 `index_sequence.hpp.gcov` |

**登记纪律自查**：①本模块没有“懒得写测试”的普通分支被登记（0 条登记）；②无数据头的替代验证手段与证据列于上表；③异常边过滤是工具统一行为，非本模块白名单。

## 7. 已知差异清单（双向核对）

| # | 差异 | 本库（C++98）期望 | std（C++14）期望 | 原因/边界 | 核对方式 |
|---|---|---|---|---|---|
| K1 | `is_default_constructible<pair<NoDef,int>>`（**1.1.10 起收窄为 C++98 档残留**） | C++98=1 / C++14=0 | 0 | C++14 档已由约束化默认构造对齐 std（BUG-UTILITY-009 修复，`pair.hpp`）；C++98 无函数模板默认实参约束，`pair()` 保持无条件声明（头注释登记） | `pair_test.cpp:TraitsConstraints`（C++98 档断言本库=1）；`cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp:PairDefaultCtorConstraintParity`（C++14 档与 std 逐值对拍=0）；负向 `neg_cxx14_pair_default_ctor_no_default_element.cpp`、`neg_cxx98_pair_default_ctor_no_default_element.cpp` |
| K2 | `make_pair(move_only_lvalue)` | 编译失败（按值形参） | 可用（转发引用） | C++98 无右值引用/完美转发；move-only 用 tag 载体 + std::make_pair 互操作 | 负向 `make_pair_move_only_rejected.cpp` + `pair_tag_test.cpp:StdPairInteropCtor` 正例 |
| K3 | `swap(int&, int&)` | 无匹配（本库不重载标量） | 可用（std::swap） | 避免与宿主 `std::swap` 二义；宿主 std::swap 仍可用（`using std::swap`） | 负向 `swap_scalar_boundary.cpp` |
| K4 | `declval<T>()` 返回形态 | `T&`（void→void） | `T&&`（xvalue） | C++98 无右值引用；`is_convertible` 内部已对引用目标做 prvalue 探针修正 | `exchange_test.cpp:ReferenceCollapsing`（sizeof/公共类型/void 形态） |
| K5 | `integer_sequence` 族形态 | struct+`type`/`__type`；`size` 静态数据成员；`index_sequence_for` 收 typelist；`seq_at` 读取；`index_sequence` 为派生类（`integer_sequence` 的 `__is_aggregate` 下=0，std alias 为聚合=1） | alias template；`size()` 函数；类型包；无 `seq_at`；`index_sequence` 是聚合 | C++98 无 alias template/变参模板/constexpr 函数；C++14 无标准 aggregate trait（仅 C++17 `__is_aggregate` 可见；1.1.10 探针 94 项仅此 1 项差异，登记延伸） | oracle 组 4 + `index_sequence_test.cpp:TypeContracts/BothAliasNames`；`cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（非 aggregate 属性对拍） |

### 7.1 已修复消费方回归：pair 元素 swap 兜底二义（HUNT-EX-N1）

- **现象**：R1 `f0f1875f`（pair/tuple ADL swap 收口）使「无定制 swap 入口」的类元素兜底也做无限定 ADL swap；当元素位于 cxx14 命名空间（典型：`cxx14::vector<int>::iterator`）时，ADL 同时找到 `cxx14::swap` 泛型与 `std::swap` 泛型 → 重载决议二义，`cxx14::pair<iterator, T>::swap`/自由 `swap` 编译失败。旧基线 `eaa82dc` PASS、R1 后 FAIL，std::pair 对等价宿主类型可用（消费方可见回归，由 `example/cpp-sort` 复验发现）。
- **修复**：`move_detail::element_swap_dispatch` 的「无定制入口」兜底改为限定 `::std::swap`（C++14 [pairs] 对无定制 swap 元素解析到 std::swap 泛型的等价表达）；「探测到 ADL 定制 swap」的分支继续走无限定两阶段查找，定制 swap 必须被调用（R1-C8-01/02/03 语义不变）。
- **回归**：`tests/regression/utility/hunt_example_n1_pair_swap_test.cpp`（`UtilityRegression.HuntExN1PairSwapWithCxx14IteratorElement` / `...TupleSwapWithCxx14IteratorElement` / `...HostStdAndNestedElementsUnaffected` / `...CustomAdlSwapStillInvoked`）。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（2 个公开头 × 41 个接口/行为行；`grep` 枚举 `template`/`struct`/`inline` 无遗漏）
- [x] A 类等价验证；B 类边界/已知差异登记并测试；C/D 类有负向用例（#23 piecewise C、#40 rel_ops D）
- [x] 每契约簇有 gtest 断言（1.1.10 复核基线：`tests/unit/utility/` **12 个 TU / 68 个 TEST**，`tests/cxx14/utility/` **7 个 TU / 30 个 TEST**；无恒真、无运行时跳过、无 detail include —— `test_purity --gate` PASS）
- [x] oracle 双标准差分 4 组（pair/make_pair/exchange/index_sequence），已知差异 K1 双向核对
- [x] `tests/negative/utility/` 26 条负向用例（1.1.7 新增 6 条、1.1.8 新增 2 条、1.1.9 新增 3 条 `NEG-STD: c++14`、1.1.10 新增 3 条 `NEG-STD: c++14`/`c++98`），NEG-EXPECT 措辞无关（1.1.10 复核 g++/clang++ 双编译器 26/26 PASS；当前 26 个 TU 见 §3）
- [x] `coverage_report.py --module utility --gate` PASS（line 22/22=100%，branch 0/0；无数据头与结构性不可达已登记 §4/§6）
- [x] mutation 证据 9 条（7 断言级 KILLED + 2 构建级 KILLED；含 1 条 SURVIVED→补测→KILLED 闭环）
- [x] `ctest -L cxx14_module_utility` 历史 7/7 PASS；1.1.7 复核（`/tmp/cxx14-117-worker1` 严格档）：`ctest -R utility` **20/20 PASS**（unit 12 + cxx14 4 + regression 3 + integration 1；新 cxx14 TU 5/5 PASS，g++ 与 clang++ 均 PASS）；`test_purity --gate` PASS。1.1.8 复核（`/tmp/cxx14-118b-worker8/build`，Release/Ninja）：`ctest -R utility` **21/21 PASS**（unit 12 + cxx14 5 + regression 3 + integration 1），构建 0 告警；`test_purity --gate` 16/16 PASS。1.1.9 复核（`/tmp/w118b7-9/build`，Debug/Ninja，g++ 15.2.0）：`ctest -R utility` **22/22 PASS**（unit 12 + cxx14 6 + regression 3 + integration 1）；新 2-TU 测试 g++/clang++ 严格档 6/6 PASS；负向 23/23 双编译器 PASS。1.1.10 复核（`/home/wpx/桌面/tmp/cxx14-1110b4/build`，Ninja，g++ 15.2.0）：`ctest -R utility` **23/23 PASS**（unit 12 + cxx14 7 + regression 3 + integration 1），构建 0 告警；新矩阵测试 g++/clang++ 严格档 3/3 PASS；负向 26/26 双编译器 PASS
- [x] 报告 `test-rewrite-utility.md`（git 历史归档）说明已覆盖/未覆盖（含理由）/边界/验证证据/两套覆盖率数字
- [x] 1.1.7 接口属性族（task-180）：`tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp`（5 TEST / 104 处静态断言 / 14 条契约标记）锁定非多态/非 final trait 对拍、final 类型与 `pair`/序列/tuple 互操作、`piecewise_construct`、用户派生 `override`/`final` 语义；负向 6 条锁定 `override` 非虚函数与 `dynamic_cast` 非多态边界（`NEG-STD: c++14`）；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.7/utility.md`
- [x] 1.1.8 标准属性 / 对齐 / TLS（task-204）：`tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（1 TU / 5 TEST / 3 条契约标记 B1–B3）锁定标准属性零消费哨兵、`pair` 自然对齐与宿主对拍、`alignas`/`aligned_storage`/普通 `operator new` 对齐、over-aligned 栈/静态存储、`thread_local` pair 每线程独立；负向 2 条（`neg_utility_not_overaligned.cpp`、`neg_utility_thread_local_no_default_ctor.cpp`，`NEG-STD: c++14`）锁定非过对齐与 TLS 不豁免 K1；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.8/utility.md`
- [x] 1.1.10 T0-属性（task-254）：`tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（1 TU / 3 TEST / 10 条契约标记）锁定 pair 默认构造隐式/显式约束对拍（BUG-UTILITY-009 回归）、pair 元素形态与 utility 设施类型属性对拍（is_empty/is_polymorphic/is_abstract/has_virtual_destructor/is_standard_layout/is_trivial/is_trivially_copyable/is_destructible/...）、B5/B6 边界；负向 3 条（`neg_cxx14_pair_default_ctor_no_default_element.cpp`、`neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`、`neg_cxx98_pair_default_ctor_no_default_element.cpp`）；`pair_test.cpp:TraitsConstraints` 增 K1 C++98 残留断言；库实现头 `pair.hpp` +19/−5 行，P0 = 1（BUG-UTILITY-009），报告 `docs/验证/1.1.10/utility.md`
- [x] 1.1.9 声明与链接（task-234）：`tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `utility_cxx14_decl_link_test_tu2.cpp`（2-TU，6 TEST / 12 条契约标记）锁定 `piecewise_construct_t` 平凡/explicit 声明面、`piecewise_construct` 跨 TU 类型/链接、`pair` 拷贝构造 `= default` 与拷贝赋值条件形参载体、`pair` tag 移动不回归、`integer_sequence` 静态成员 ODR-use、`get`/`make_pair` 跨 TU 地址与类型一致；**1.1.9 复核 F1（发布前）**：`tuple.hpp` 默认构造同步 `= default`，`tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp` 补 tuple-first 平凡/可默认构造 `static_assert` 2 个（该文件 301 行，不新增 TU/目标）；utility 头无新改动；负向 3 条（`neg_cxx14_pair_copy_assign_deleted.cpp`、`neg_cxx14_pair_copy_ctor_deleted.cpp`、`neg_cxx14_pair_piecewise_default_ctor_explicit.cpp`，`NEG-STD: c++14`）+ 更新 `pair_const_assign.cpp`；库实现头改动 `utility.hpp`（+11 行）、`pair.hpp`（+25/−8 行），P0 = 3（P0-1 `piecewise_construct_t` 平凡显式默认构造、P0-2 `pair` 拷贝构造 `= default`、P0-3 拷贝赋值回退形参 `const __pair_unusable&` 使不可赋值元素 trait/诊断对齐 std 与 GCC 6.4，保留用户提供条件 `operator=`），报告 `docs/验证/1.1.9/utility.md`

## 9. 1.0.5 B 类边界复核（task-26）

> 输入：`docs/API分析/api-surface/classification/core.csv` utility 模块 B 行 **14** 条（exchange 1 / forward 4 / get-tag 3 / intseq 1 / intseq-carrier 5）；逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。
> 口径：B = 可复现边界（C++98 语言限制），**不得当 A 等价**；1.0.5 全部保留 B。

| 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `utility-exchange-b` | 1 | keep-B | `exchange` 的 C++14 转发形态 `exchange(T&,U&&)` 以 tag/rvalue 载体两入口提供（C++98 无转发引用）；值语义/自交换保护等价、语法不同 | #24/#25；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, ValueSemantics)/(TagCarrierMoveOnly)/(PairTagCarrier)` |
| `utility-forward-b` | 4 | keep-B | `move`/`forward`/`move_if_noexcept`：C++14 右值引用/引用折叠 → C++98 `tag<T>`/`rvalue<T>` 载体与单跳转发；平凡类型 move 为拷贝、无 `noexcept` 申报 | #26-#28；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` |
| `utility-get-tag-b` | 3 | keep-B | pair 右值 `get(pair&&)` 以 `get(const tag<pair<...>>&)` 载体提供（C++98 无右值引用）；左值/const 形态 A | #19；`unit/utility/get_test.cpp:TEST(UtilityGet, TagGetTrivialElement)/(TagGetNonTrivialElement)` |
| `utility-intseq-b` | 1 | keep-B | `integer_sequence`：C++14 值包模板 + `constexpr size()` → C++98 惰性区间编码 struct + `static const size`（O(1) 实例化深度）；类型/长度语义等价、载体与 size 读取形态不同 | #32；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`；`unit/utility/index_sequence_large_test.cpp`（16384 深度） |
| `utility-intseq-carrier-b` | 5 | keep-B | `make_*/index_sequence*`：C++14 alias template → C++98 struct 载体（`type`/`__type`），越界/负长度硬错；类型语义等价、语法/成员载体不同 | #33-#37；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)/(Boundaries)/(SeqAtValues)`；负向 `index_sequence_out_of_range.cpp`、`make_integer_sequence_negative_length.cpp`、`make_integer_sequence_out_of_range.cpp` |

> 不破坏声明：未改 `include/` 源码；14 条 B 行均由既有正向/负向用例覆盖，1.0.5 只做边界与锚点固化。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本组 **14** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `utility-intseq-carrier-b` | 5 | keep-B 5 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `utility-exchange-b` | 1 | keep-B 1 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `utility-forward-b` | 4 | keep-B 4 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `utility-get-tag-b` | 3 | keep-B 3 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `utility-intseq-b` | 1 | keep-B 1 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。exchange/forward/get 的 tag 载体与 integer_sequence 惰性区间编码 均为 C++98 语言/载体/元数限制，1.0.5 已把纯抽取 artifact（同族 `min`/`max` 两值、`default_delete`）升级，本组剩余项无诚实升级依据。
- **修复（fix）：0 行**；B 类 bug 复核：本组未发现实现缺陷，边界描述/证据与1.0.5 登记一致（`exchange/forward/get 的 tag 载体与 integer_sequence 惰性区间编码`）。
- **边界可复现**：exchange/forward/get 的 tag 载体与 integer_sequence 惰性区间编码；对应正向探针 key：`utility:exchange`、`utility:forward`、`utility:get_tag`、`utility:intseq`、`utility:intseq_carrier`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.6 属性族复核（task-114）

> 输入：1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计；本模块写域为 `include/cxx14/utility/utility.hpp`、`include/cxx14/utility/index_sequence.hpp`、`tests/cxx14/utility/**`、本契约与 `docs/验证/1.1.6/utility.md`（`pair` 定义位于 `detail/container/pair.hpp`，与 worker-7 跨模块协作）。完整报告见 `docs/验证/1.1.6/utility.md`。

### 11.1 审计结论与改动

- **P0：0 项**（公开头无 P0 级 constexpr/返回类型缺陷；constexpr 能力补齐集中在跨写域 `detail/container/pair.hpp` + `include/cxx14/utility/utility.hpp`）。
- **1.1.6 实际改动**：`detail/container/pair.hpp`（+73/−59 行）与 `include/cxx14/utility/utility.hpp`（+34/−23 行）共 **42 处常量表达式位点**补 `CXX14_DETAIL_CONSTEXPR`：pair 10 个构造、`make_pair`、6 个比较、2 个帮助函数、9 个 `get` 重载、6 个右值帮助函数、6 个 `__pair_get`、`piecewise_construct_t` 构造与 `piecewise_construct` 常量；跨模块边界（`detail/container/functional.hpp` 等）由对应写域负责。
- **B 类（4 类边界登记，行为不变）**：`get<pair&&>` 载体、`exchange(T&,U&&)` tag/rvalue 两入口、`move_if_noexcept` 申报位、`integer_sequence` 惰性区间编码与 struct 载体；`size()` 仍为 `static const size`（C++98 无 constexpr 成员函数）。
- **auto / 返回类型**：公开头 0 处 `auto`/尾置返回；逐接口返回类型对照无 P0。
- 1.1.6 复核未改 §1 契约行、CONTRACT 标记与历史段落；`docs/test-contract/utility.md` 计数同步见上表。

### 11.2 测试与验证（摘要）

- 新增 `tests/cxx14/utility/utility_cxx14_constexpr_test.cpp`（332 行；4 TEST / 45 `static_assert`）；`tests/cxx14/utility/` 合计 3 TU / 11 TEST。
- 修复后 g++ 15.2.0 / clang++ 22.1.2 严格档 0 告警：新 TU 4/4 PASS、既有 cxx14 7/7 PASS；C++98 严格档探针（含运行期冒烟）与 C++11 冒烟探针 PASS；purity/contract/includes/license/layout/platform 门禁 PASS。
- 既有 `tests/unit/utility/` 12 TU / 68 TEST 双编译器 C++98 全 PASS；负向 12/12 双编译器 PASS；未跑全量 `build-1.1.6`/ctest（遵守不与其他 worker 并发全量构建约束）；GCC 6.4 实机未跑（仅源码对拍）。

## 12. 1.1.7 接口属性族复核（task-180）

> 范围依据：`接口属性审查范围.md` §4（属性族 `virtual`/`override`/`final`；§4.2 utility 行：`无 virtual/override/final 代码；pair 实体 detail/container/pair.hpp:563 无继承用户类型`；§4.4 内部 final 候选、§4.5 共享拆分）；`docs/1.1.7计划书.md` utility 行（`契约/门禁/审计；报告；确认 pair 与 tuple 的 final 互操作不回归（pair 非多态） | N/A | 0.25`）；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。基线：`ver117/integration`（自 `main e282d19b` 切出；`1.1.6` 已发布）；T0 `override_spec.hpp`（`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`，task-161）与 T1 `NEG-STD: c++14`（task-162）已落地。

### 12.1 审计结论（P0 / P1 / P1-B / P2）

| 类别 | 结论 | 说明 |
|---|---|---|
| P0 | **0 项** | utility 无 `virtual`/`override`/`final` 关键字、无用户声明析构、无公开多态类；`include/cxx14/utility/**` 与 `detail/container/pair.hpp` 均 0 改动；无需修复 |
| P1 / P1-B | **0 项** | 无公开多态类/虚析构/覆盖/异常规范新增；无新增 B 边界 |
| P2 | **2 项（本轮已闭环）** | ① 用户 final 类型与 `pair`/序列/tuple 互操作、非多态编译期边界：新增 1 个正向 TU（5 TEST / 104 `static_assert`）与 6 条 `NEG-STD: c++14` 负向；② 契约计数/§3/§8/§12 与 `docs/验证/1.1.7/utility.md` 同步 |
| B 类 | 0 新增 | 1.1.6 既有 B 边界（#13/#19/#21/#22/#25/#26/#28/#29/#30/#32–#39 及 K1–K5）全部保持 |
| C 类 | 0 变更 | `is_final` 维持不提供（C 类，type_traits C25）；utility 不新增公开 `is_final`；piecewise 构造 C 类（#23）、rel_ops D 类（#40）不变 |

### 12.2 审计证据（文件:行）

- 关键字扫描：`grep -rnE "virtual|override|final|__is_final|CXX14_DETAIL_IS_FINAL" include/cxx14/utility/ include/cxx14/detail/container/pair.hpp` → **0 行**。
- 公开类与继承边（全部非多态、无用户声明析构、无虚函数）：
  - `include/cxx14/utility/utility.hpp:80` `tuple_size<pair<_Tp1,_Tp2>> : public integral_constant<size_t,2>`（#15；公开继承边）。
  - `include/cxx14/utility/index_sequence.hpp:164` `index_sequence<_TL> : integer_sequence<size_t,_TL>`（#34；公开继承边）。
  - `include/cxx14/utility/index_sequence.hpp:125-126` `tuple_size<detail::_Index_range<...>> : integral_constant<size_t,_Num>`（#38；detail 编码）。
  - `include/cxx14/utility/index_sequence.hpp:88` `_Seq_negative : integral_constant<bool,...>` 与 `include/cxx14/detail/container/pair.hpp:530-550` 等 trait 辅助结构继承 `integral_constant`/`true_type`/`false_type`（非多态 trait，非公开接口）。
  - `include/cxx14/detail/container/pair.hpp:563` `struct pair` 无基类、无虚函数；`make_pair`/比较六件套/`get` 为自由函数或非虚成员；`pair::swap` 非虚；`piecewise_construct_t`（`include/cxx14/utility/utility.hpp:69-72`）空标签、无虚函数、非 final。
  - 用户 final 类型互操作：`pair<final_value, final_poly>` 可构造/移动/赋值/`swap`/`cx::swap`/`exchange`/比较/`get<I>`/`get<T>`；`pair` 自身仍非多态、无虚析构；`tuple_size<pair>` 非多态；`integer_sequence`/`index_sequence` 非多态；`final_derived_pair final : derived_pair` 覆盖 `kind()` 正常（C++14 `override`/`final` 语言语义；utility 头 0 使用 `CXX14_DETAIL_*`）。
- `-Wsuggest-override`：utility-only TU（含 `pair`/序列/final 夹具与用户派生覆盖）在 g++ 15.2 与 clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override` 下 **0 条告警、rc=0**。
- 内部 final 候选（范围 §4.4）：utility 0 个；不涉及 smart_ptr/future 内部类 final 标定。
- `is_final`：utility 不提供公开 `is_final`（C 类）；头内不引用 `__is_final`/`CXX14_DETAIL_IS_FINAL`（0 处）；由 type_traits 契约 C25 与本报告 §5 边界覆盖。
- 跨模块：`pair` 定义位于 `detail/container/pair.hpp`（1.1.6 起 utility 负责其公开语义；范围 §5 列 utility 拥有 pair 语义）；本轮 0 改动；`tuple.hpp` 的 final 空元素 EBO 修复（task-172，`include/cxx14/tuple/tuple.hpp:884`）不改变 pair 互操作——新 TU 覆盖 `pair<final_value, final_poly>` ↔ `tuple<final_poly, final_value>` 的构造/`get` 互操作。

### 12.3 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp`（559 行；5 TEST / 104 `static_assert` / 95 EXPECT-ASSERT / 14 `CONTRACT` 标记）：
  - `TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)`：`pair`/`piecewise_construct_t`/`integer_sequence`/`index_sequence`/`tuple_size<pair>` 的 `is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final`/`is_empty`/`is_standard_layout` 与 std 逐值对拍；`!is_final<pair>` 实现选择断言。
  - `TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)`：`pair<final_value,final_poly>`/`pair<final_value,final_value>` 构造、拷贝/移动、赋值、`swap`/`cx::swap`/`exchange`、比较、`get<I>`/`get<T>`、`std::pair` 互操作。
  - `TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)`：`pair<final_value,final_poly>` 与 `tuple<final_poly,final_value>` 互转/构造/`get`；`tuple_size`/`tuple_element`。
  - `TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)`：`piecewise_construct_t` 与 `piecewise_construct` 常量对象；`make_integer_sequence<int,3>`/`integer_sequence`/`make_index_sequence`/`index_sequence`/`index_sequence_for<typelist<final...>>`/`seq_at`；final 类型编码。
  - `TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)`：`derived_pair : pair<int,long>`（虚析构 + `virtual int kind()`）与 `final_derived_pair final : derived_pair`（`override`）；`final` 类不可作基类由负向锁定；`pair` 仍非多态。
  - 断言口径：`is_standard_layout`/`is_empty`/`is_final` 与宿主 `std` 对拍；不写宿主实现定义字节数；`pair` 自身 `!is_polymorphic`/`!has_virtual_destructor`/`!is_abstract`/`!is_final` 为实现选择断言（与 GCC 6.4 对齐）；`final_value_pair` 的 standard-layout 与 std 对拍。
- 新增 6 条负向（`tests/negative/utility/`，全部 `NEG-STD: c++14`、`NEG-EXPECT` 措辞无关）：
  - `neg_cxx14_pair_override_not_virtual.cpp`（`pair` 非虚成员不能 `override`）
  - `neg_cxx14_pair_polymorphic_with_final_element.cpp`（final 多态元素不使 `pair` 多态）
  - `neg_cxx14_piecewise_construct_tag_polymorphic.cpp`
  - `neg_cxx14_integer_sequence_polymorphic.cpp`
  - `neg_cxx14_index_sequence_polymorphic.cpp`
  - `neg_cxx14_tuple_size_pair_polymorphic.cpp`
- 既有测试未删/未弱化/未跳过：`tests/cxx14/utility/` 既有 3 TU/11 TEST、`tests/unit/utility/` 12 TU/68 TEST、`tests/regression/utility/` 3 TU、`tests/integration/xintegration_utility_traits_variadic_test` 全部 PASS（§12.5）。

### 12.4 B 类 / C 类边界

- 本轮无新增 B 类边界；1.1.6 的 B 边界（K1–K5 与 #13/#19/#21/#22/#25/#26/#28/#29/#30/#32–#39）不变。
- C 类：`is_final` 明确不提供（lead 确认，type_traits C25 登记）；utility 不新增公开 `is_final`、不伪装 `false_type`；负向用 `dynamic_cast` 语义（非多态）而非 `is_final`，避免依赖不提供的特征。
- C++98/C++11 档：utility 头 0 使用 `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`，T0 宏变化不影响本模块；header-only 10/10（§12.5）。C++98 无 `final`/`override` 关键字，1.1.7 正向/负向用例均 C++14 档（`tests/cxx14` 与 `NEG-STD: c++14`）；C++98 既有 unit 68 TEST 保持 PASS。
- `pair` 与 `tuple` final 互操作：`pair` 非多态、无基类继承用户类型；`pair<final_value, final_poly>` 的 `pair` 自身非多态且非 final；`tuple` 侧 EBO 修复（`tuple.hpp:884`）与 `pair` 的 `tuple_size`/`tuple_element`/`get` 无冲突；新 TU 锁互操作。

### 12.5 验证命令与真实结果

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver117/integration`），独立目录 `/tmp/cxx14-117-worker1`；g++ 15.2.0 / clang++ 22.1.2；gtest 1.8.1 源编译（`-isystem`）；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`。

| # | 命令/探针 | 结果 |
|---|---|---|
| 1 | `cmake -S . -B /tmp/cxx14-117-worker1 -G Ninja -DCMAKE_BUILD_TYPE= -DCMAKE_CXX_FLAGS="-O2 -Wall -Wextra -Werror -pedantic-errors -g"` | rc=0（1.7s configure；纳入新增 TU 与负向目录） |
| 2 | `ninja` 构建 utility 相关 20 目标（unit 12 + cxx14 4 + regression 3 + integration 1） | 全编译 0 告警 rc=0 |
| 3 | `ctest -R "utility" --output-on-failure`（严格档构建目录） | **20/20 PASS**（`cxx14_module_utility` 19 项 + integration 1 项；4 cxx14 TU 全 PASS，含新 TU 5/5） |
| 4 | 新 TU 直编译 g++/clang++ `-std=c++14` 严格档 + gtest | 两编译器 0 告警 rc=0；运行 **5/5 PASS**（各 5 tests） |
| 5 | 负向：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility --jobs 2`；同 `--cxx clang++` | 两编译器均 **18 项 PASS、FAIL 0**（12 既有 + 6 新 `NEG-STD: c++14`） |
| 6 | header-only：仅 `#include <cxx14/utility/utility.hpp>` × g++/clang++ × `{c++98,c++11,c++14,c++17,c++20}` 严格档 | **10/10 PASS** |
| 7 | `-Wsuggest-override` 探针（utility-only TU 含 final/override 夹具，g++/clang++ `-std=c++14`，另加 `-Werror`） | **0 条告警**；`-Werror` rc=0（两编译器） |
| 8 | 门禁：`python3 tools/test_purity.py --module utility`；`check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`check_contract_refs.py --repo . --module utility`；`platform_guard.py --repo .`；`git diff --check`（utility 写域） | purity **16/16 PASS**；includes PASS（1305 条 cxx14 include，0 细粒度/detail）；license bad=0（total=1016）；契约 **5/5 PASS**（39 条 A/B 行、172 标记/18 文件）；platform **10 项 FAIL 0**；diff --check rc=0 |
| 9 | 审计扫描：`grep -rnE "virtual|override|final|__is_final|CXX14_DETAIL_IS_FINAL" include/cxx14/utility/ include/cxx14/detail/container/pair.hpp`；继承边枚举 | 0 行；继承边仅 §12.2 所列非多态 trait/接口 |
| 10 | 写域 diff：`git status --short` / `git diff --stat` | 库实现头 **0 改动**；新增 `utility_cxx14_virtual_final_test.cpp` 559 行 + 6 负向；`docs/test-contract/utility.md` 同步；`docs/验证/1.1.7/utility.md` 新增 |

未执行/未覆盖：GCC 6.4 实机（仅源码对照）、MSVC/多机矩阵、`-m32`、全量 `build-1.1.7`/ctest（由集成统一执行）、覆盖率门禁（本任务不改实现，覆盖率口径沿用 1.1.6；`coverage_report.py` 未在本轮重跑）。

### 12.6 跨模块登记与残余风险

- 无共享平台/根文档/CMake/tools/version 改动；无越界写域；未 commit/未切分支/未建 worktree。
- 与 tuple 的互操作：`tuple` 1.1.7 EBO 修复（task-172）在 `include/cxx14/tuple/tuple.hpp:884`；本模块只读引用，不改 tuple 写域；新 TU 以公开 `pair`/`tuple` 互操作锁定不回归。
- 与 container 的写域：`pair` 实体在 `detail/container/pair.hpp`（1.1.6 起 utility 公开语义；范围 §5 列 utility 拥有 pair 语义）；本轮 0 改动，无冲突。
- 残余风险：（a）`pair` 非多态/非 final 为库实现选择（与 GCC 6.4 对齐），非 C++ 标准强制；测试以 `!is_polymorphic` 等实现选择断言 + `-Wsuggest-override`/负向锁定，若未来库引入虚函数需同步本契约；（b）GCC 6.4/MSVC 未实机；（c）全量 ctest 由集成执行；（d）`is_final` 不提供（C 类）沿用既有决定。

## 13. 1.1.8 标准属性 / 对齐 / TLS 复核（task-204）

### 13.1 审计结论（P0 / P1 / P2）

- **P0 = 0**：公开头 2 个（`include/cxx14/utility/utility.hpp` 319 行、`include/cxx14/utility/index_sequence.hpp` 201 行）与 `pair` 实体 `include/cxx14/detail/container/pair.hpp` 818 行均无标准属性消费/对齐指示符/内部 TLS 载体；无布局回归、无错误属性误用、无对齐/线程存储违规；库实现头 **0 改动**。
- **P1 = 0**：无既有可观察缺陷需登记；本轮新增 3 条 B 类边界（B1 标准属性零消费、B2 `pair` 自然对齐 + C++14 over-aligned 堆分配、B3 TLS 公开 API 缺口 + K1，见 §1.4）。
- **P2 = 2（已做）**：新增 1 个 C++14 正测 TU（5 TEST / 3 条契约标记 B1–B3）+ 2 条 `NEG-STD: c++14` 负向；同步契约 §0/§1.4/§3/§8/§13 与报告 `docs/验证/1.1.8/utility.md`。
- 保持：1.1.7 P0=0 / 18 负向 / `pair` 非多态与非 final 结论不回退；1.1.6 属性族与计数不回退；本模块负向由 18 增至 20、`tests/cxx14/utility/` 由 4 TU/16 TEST 增至 5 TU/21 TEST。

### 13.2 审计证据（文件:行）

| 项 | 证据 |
|---|---|
| 标准属性零消费 | 3 头逐关键词 grep：`[[noreturn`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN` 均 0；全仓 `include/cxx14` 的 `[[...]]` 仅 `attributes.hpp:39,57,61`（T0 定义/注释）与 `error/exception.hpp:17`、`concurrency/future.hpp:602`（注释）；`utility.hpp` `CXX14_DETAIL_NOEXCEPT` 22 处（行 71,109,116,123,137,144,151,178,186,194,201,208,215,226,234,242,262,269,276,283,293,302），`index_sequence.hpp` noexcept/throw 0；`pair.hpp` 无异常规格关键字（noexcept/throw 0）、无 `CXX14_NORETURN`/对齐/TLS。 |
| 对齐 | 3 头 `alignas`/`alignof`/`__attribute__`/`__declspec`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNED` 0；`pair` 仅 `_T1 first; _T2 second;`（`pair.hpp:568-569`，宿主/GCC 6.4 `stl_pair.h:199-200` 一致），无基类/虚函数（`pair.hpp:563` / `stl_pair.h:194`）；探针（`/tmp/cxx14-118b-worker8/utility/probe_align_new.cpp`）实测自然对齐与宿主对拍、over-aligned 栈/静态/aligned_storage 满足、C++14 堆不保证（B2）；负向 `neg_utility_not_overaligned.cpp` 锁定无过对齐包装。 |
| TLS | 3 头 `thread_local`/`__thread` 0；`piecewise_construct`（`utility.hpp:73`）为命名空间级 `static const`，非 TLS；探针 `probe_tls.cpp` 两编译器 `thread_local cxx14::pair` 独立、`probe_tls98.cpp`/`probe_tls98_gnu.cpp` 在 C++98 档均编译失败（无 `thread_local`/`__thread` 动态初始化 pair）；负向 `neg_utility_thread_local_no_default_ctor.cpp` 锁定 TLS 不豁免 K1 元素默认构造。 |
| 基准对照 | GCC 6.4 `third_party/gcc-6.4/include/c++/6/utility`（338 行）与 `.../include/c++/6/bits/stl_pair.h`（516 行）：标准属性/对齐/TLS 关键词均 0；只读引用未改。 |

### 13.3 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（381 行，C++14）：`UtilityCxx14AttrAlignTls` 5 TEST —— `PairNaturalAlignmentMatchesElementAndHostLayout`、`AlignedStorageAlignasAndOperatorNewRespectAlignment`、`OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage`、`ThreadLocalStorageCarriesIndependentPairPerThread`、`PublicSurfaceIsUsableWithoutStandardAttributeConsumption`；`// CONTRACT: utility:B1/B2/B3` 3 条；只 include 公开聚合头/标准头/gtest，不引用内部实现。
- 新增负向 2 条（`NEG-STD: c++14`）：`tests/negative/utility/neg_utility_not_overaligned.cpp`、`tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp`；`tests/negative/utility/` 合计 20 条。
- `tests/cxx14/utility/` 合计 5 TU / 21 TEST；`tests/unit/utility/` 12 TU / 68 TEST 未改。

### 13.4 验证命令与真实结果

| # | 命令/项 | 结果 |
|---|---|---|
| 1 | `g++`/`clang++` 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + 自建 gtest）：`tests/cxx14/utility/*_test.cpp` 5 TU | 两编译器 5/5 目标 PASS（21 TEST/编译器），无告警；新 TU 5/5 PASS |
| 2 | 同上严格档（`-std=c++98`）+ `tests/unit/utility/*_test.cpp` 12 TU | 两编译器 12/12 目标 PASS（68 TEST/编译器），无告警 |
| 3 | `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++` 与 `--module utility --cxx clang++` | 各 20/20 PASS、FAIL 0（含新 2 条） |
| 4 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 PASS、FAIL 0（契约 1 文件；A/B 39 条；B 边界 3 条；标记 175 个/19 文件） |
| 5 | `python3 tools/test_purity.py --repo . --module utility --gate` | 16/16 PASS、FAIL 0（R1–R16 计数全 0） |
| 6 | `check_test_includes.py` / `check_license_headers.py` / `layer_guard.py` / `platform_guard.py` | PASS（1333 include/21 头）/ `bad=0`（total=1043 derived=68 self=975）/ PASS（161 头、647 边、违规 0）/ 10 项 FAIL 0 |
| 7 | CMake/Ninja 独立构建 `/tmp/cxx14-118b-worker8/build` + `ctest -R utility` | 21/21 PASS（5 cxx14 + 12 unit + 3 regression + 1 integration），构建 0 告警 |
| 8 | `git diff --check`；`git status --short` | rc=0；库实现头 0 改动；仅写域内变更（见 §13.6） |

注：第 1/2 项由 `/tmp/cxx14-118b-worker8/run_utility.sh` 执行（`SUMMARY gcc/clang total_tests=89 failed_targets=0`）；探针与日志位于 `/tmp/cxx14-118b-worker8/utility/`。

### 13.5 未执行声明

GCC 6.4 实机（仅源码对照）、MSVC/其它平台矩阵、`-m32`、全量 3 机 ctest、覆盖率门禁（本轮未改实现，覆盖率口径沿用 1.1.6）、`-fsanitize=address/undefined` 矩阵均未执行；全量构建/集成 ctest 由 lead/集成统一执行。

### 13.6 跨模块登记与残余风险

- 写域：仅 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`、`tests/negative/utility/neg_utility_not_overaligned.cpp`、`tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp`、`docs/test-contract/utility.md`、`docs/验证/1.1.8/utility.md`；库实现头（含 `pair.hpp`）0 改动；无共享平台/根文档/CMake/tools/version 改动；未 commit/未切分支/未建 worktree。
- 与 container 的写域：`pair` 实体在 `include/cxx14/detail/container/pair.hpp`（1.1.6 起 utility 公开语义；范围 §5 列 utility 拥有 pair 语义）；本轮 0 改动，无冲突。
- 与 move 的接口：`cxx14::exchange` 载体在 `include/cxx14/detail/move/`，本轮只在 B1 测试调用公开 `cxx14::exchange` 验证，不改 move 写域；move 模块 1.1.8（task-198）另有审查。
- 残余风险：（a）C++14 无 aligned-new，over-aligned 元素 `pair` 堆分配不保证对齐（B2 已登记 + 负向/探针固定）；（b）`thread_local` 仅 C++11+ 可用，C++98 档不提供（B3）；（c）TLS 不豁免元素默认构造（K1）为 C++98 能力限制；（d）GCC 6.4/MSVC 未实机。

## 14. 1.1.9 声明与链接复核（task-234）

### 14.1 审计结论（P0 / P1 / P2）

- **P0 = 3（均已修）**：
  - **P0-1** `piecewise_construct_t` 默认构造在 C++11+ 由用户提供 `explicit ... {}` 改为 `explicit piecewise_construct_t() = default;`（`include/cxx14/utility/utility.hpp:74-82`）：平凡默认构造/平凡可拷贝/隐式 constexpr/noexcept，对齐 C++14 [pair.piecewise] 与 GCC 6.4 `stl_pair.h:76`；修复前 `is_trivially_default_constructible`/`is_trivially_constructible` 本库=0（std=1）。
  - **P0-2** `pair` 拷贝构造在 C++11+ 由条件形参载体改为 `constexpr pair(const pair &) = default;`（`include/cxx14/detail/container/pair.hpp:635-649`）：平凡/不抛拷贝可观察、不可拷贝元素隐式删除，对齐 GCC 6.4 `stl_pair.h:288`；修复前 `pair<int,int>`/`pair<const int,int>` 等 `is_trivially_copy_constructible`/`is_nothrow_copy_constructible` 本库=0（std=1）；C++98 档保留条件形参（`const pair&`/`const detail::__pair_unusable&`，B4）。
  - **P0-3** `pair` 拷贝赋值保持显式条件形参用户提供 `operator=`（对齐 GCC 6.4 `stl_pair.h:362-378` 用户提供条件 `operator=`，非 `= default`，`TCA/NCA=false` 可观察），不可赋值回退形参由 `pair&` 改为 `const detail::__pair_unusable&`（`pair.hpp:700-716`）：`is_assignable<pair&, const pair&>`/`is_assignable<pair&, pair&>` 同为 false，`pair<const K,V>` 同型拷贝赋值由隐式删除的拷贝赋值拒绝（GCC：`use of deleted function`；Clang：`implicitly deleted ... cannot be assigned because its copy assignment operator`）。
- **P1 = 0**：无其它既有可观察缺陷。1.1.5 B-1（条件 noexcept）、B-2（tag 移动）、K1（默认构造元素约束）、K2（`make_pair(move_only)`）按既有登记保留不回退；`piecewise_construct` 在 C++14 档为命名空间级 `static constexpr const` 常量（内部链接，每 TU 一份，与 GCC 6.4 `stl_pair.h:79` 一致，未改为外部链接）；`integer_sequence::size` 静态数据成员（`index_sequence.hpp:145,149`）与 `seq_at::value`（`:189-197`）类外定义已正确，本轮 0 改动。
- **P2 = 3（已做）**：① 新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `utility_cxx14_decl_link_test_tu2.cpp`（2-TU，6 TEST / 12 条契约标记）；② 新增 3 条 `NEG-STD: c++14` 负向并更新 `pair_const_assign.cpp`（负向 20→23）；③ 同步契约 §0/§1.5/§3/§8/§14 与报告 `docs/验证/1.1.9/utility.md`。
- 保持：1.1.7 P0=0（`pair` 非多态/非 final、18 负向）与 1.1.8 P0=0（属性/对齐/TLS 零消费、20 负向）结论不回退；`tests/cxx14/utility/` 5 TU/21 TEST → 6 TU/27 TEST；`tests/unit/utility/` 12 TU/68 TEST 未改。

### 14.2 审计证据（文件:行 / 探针）

| 项 | 证据 |
|---|---|
| `piecewise_construct_t` 声明面 | `utility.hpp:70-82`：`#if CXX14_TT_CXX11` 下 `explicit piecewise_construct_t() = default;`（`:78`）；`#else` 保留 `explicit CXX14_DETAIL_CONSTEXPR piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}`（`:81`）；`piecewise_construct` 为 `static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t` 常量（`:84-85`）。GCC 6.4 对照：`stl_pair.h:76` `struct piecewise_construct_t { explicit piecewise_construct_t() = default; };`、`:79` `constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();`。 |
| `pair` 拷贝构造 | `pair.hpp:632-649`：C++11+ `constexpr pair(const pair &) = default;`（`:639`）；C++98 `conditional<__pair_constructible<...>, const pair&, const detail::__pair_unusable&>` 条件形参（`:643-646`）；`__pair_unusable` 为仅声明私有无定义构造的不可绑定载体（`pair.hpp:112-115`）。GCC 6.4：`stl_pair.h:288` `constexpr pair(const pair&) = default;`。 |
| `pair` 拷贝赋值 | `pair.hpp:700-716`：C++11+ 仍为用户提供显式条件形参 `pair& operator=(conditional<__pair_assignable<...>, const pair&, const detail::__pair_unusable&>::type)`（`:706-716`，`:712` 回退形参）；GCC 6.4 `stl_pair.h:362-378` 用户提供条件 `operator=` + deleted `__wrap_nonesuch` 分支（`:181-182` `__wrap_nonesuch`）。`is_trivially_copy_assignable`/`is_nothrow_copy_assignable` 两者同为 false。 |
| `pair` 移动载体 | 未改：`pair(pair&&)`/`operator=(pair&&)` 的 `= default` 未恢复（移动走 `tag<pair>` 载体，1.1.5 B-2 / 本条 B5）；GCC 6.4 `stl_pair.h:289` 为 `constexpr pair(pair&&) = default;`。 |
| ODR / 类外定义 | `index_sequence.hpp:145,149`：`static const std::size_t size = tuple_size<_TL>::value;` + 类外定义 `template<...> const std::size_t integer_sequence<...>::size;`；`:189-197` `seq_at<...>::value` 声明与类外定义；C++14 档 `piecewise_construct` 内部链接每 TU 一份（跨 TU 仅类型同一、地址不要求相同；与 GCC 6.4 一致）。 |
| trait 对拍探针 | `/tmp/w118b7-9/final_probe2.cpp`（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`，两编译器输出逐字节一致）：15 位 trait 矩阵（DC/CC/MC/CA/MA + TDC/TCC/TMC/TCA/TMA + NDC/NCC/NMC/NCA/NMA）逐类型对拍——`pair<int,int>` 仅 NMA 差（std=1/cxx=0，B-1）；`pair<const int,int>` 15 位全同；`pair<int&,int>` 仅 DC（std=0/cxx=1，K1 家族）与 NMA 差；`pair<NonCopyable,int>`、`pair<NonAssignable,int>` 15 位全同；`pair<NativeMoveOnly,int>` 仅 MC/MA 差（std=1/cxx=0，B-2/B5）；`pair<NoDefault,int>` 仅 DC 差（std=0/cxx=1，K1）；`piecewise_construct_t` 15 位全同（全 1）。 |
| 修复前对照 | 修复前探针：`pair<int,int>`/`pair<const int,int>` 的 `TCC`/`NCC`=0（std=1）；`piecewise_construct_t` `TDC/TCC`=0（std=1）；修复后 `final_probe2` 全量对齐（仅上述 B 类既有差异）。 |
| 头文件自足（C++98/11/14） | `/tmp/w118b7-9/min_u.cpp` 仅 `#include <cxx14/utility/utility.hpp>`，g++/clang++ × `{c++98,c++11,c++14}` 严格档 6/6 编译 PASS 且运行 rc=0。 |

### 14.3 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp`（503 行，6 TEST，12 条 `// CONTRACT: utility:<行>` 标记）与 `utility_cxx14_decl_link_test_tu2.cpp`（128 行，跨 TU 声明/夹具），只 include 公开聚合头 `cxx14/utility/utility.hpp`、`cxx14/type_traits/type_traits.hpp`、gtest 与标准头；2-TU 由 CMake `<stem>_*.cpp` 规则自动链入。6 TEST：`PiecewiseConstructTypeTraitsMatchStd`（`piecewise_construct_t` 平凡/explicit/noexcept/布局与 std 对拍，C++14 档）、`PiecewiseConstantCrossTuTypeAndLinkage`（跨 TU 类型同一、常量对象形态、内部链接语义）、`PairCopyConstructionAndAssignmentRuntime`（拷贝构造/赋值运行期语义、六类元素 trait 与 std 对拍）、`TagMoveCarrierNotRegressedByDefaultedCopy`（`= default` 拷贝构造不牵动 tag 移动）、`IntegerSequenceStaticMembersOdrUnits`（`integer_sequence::size`/`seq_at::value` 类外定义 ODR-use）、`GetAndMakePairCrossTuAddressesAndTypes`（`get`/`make_pair` 跨 TU 函数地址、类型/typeinfo 与返回语义一致）。
- 新增负向 3 条（`NEG-STD: c++14`，恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`）：`neg_cxx14_pair_copy_assign_deleted.cpp`（`pair<const int,int>` 同型赋值）、`neg_cxx14_pair_copy_ctor_deleted.cpp`（含不可拷贝元素 pair 拷贝构造）、`neg_cxx14_pair_piecewise_default_ctor_explicit.cpp`（`piecewise_construct_t t = {};` 显式构造拒绝）；更新 `pair_const_assign.cpp` 的 `NEG-EXPECT` 以覆盖隐式删除诊断（g++/clang++、C++98/C++14 档）。
- 负向清单 20→23（§3 #21–#23），`tests/cxx14/utility/` 5 TU/21 TEST → 6 TU/27 TEST；`tests/unit/utility/` 12 TU/68 TEST 未改。

### 14.4 验证命令与真实结果

| # | 命令/项 | 结果 |
|---|---|---|
| 1 | g++/clang++ 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + 自建 gtest）：`tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `_tu2.cpp` | 两编译器 6/6 TEST PASS；0 告警 |
| 2 | 同严格档：`tests/cxx14/utility/` 既有 5 TU | 两编译器 21/21 TEST PASS（合计 6 TU/27 TEST） |
| 3 | header 自足：`min_u.cpp` g++/clang++ × `{c++98,c++11,c++14}` | 6/6 编译 PASS、运行 rc=0 |
| 4 | `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++`；同 `--cxx clang++` | 各 **23/23 PASS、FAIL 0**（含新 3 条与更新后的 `pair_const_assign.cpp`） |
| 5 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 PASS、FAIL 0（A/B 39 条、B 边界 5 条、标记 187 个/20 文件） |
| 6 | `python3 tools/test_purity.py --repo . --module utility --gate` | 16/16 PASS、FAIL 0（R1–R16 计数全 0） |
| 7 | `check_test_includes.py` / `check_license_headers.py` / 独立 Ninja 构建 `/tmp/w118b7-9/build` + `ctest -R utility` | includes PASS（1517 条/21 允许头/0 detail）；license `bad=0`（total=1209 derived=68 self=1141）；utility 相关目标构建 0 告警；`ctest -R utility` **22/22 PASS**（unit 12 + cxx14 6 + regression 3 + integration 1）。注：11:28 全量 `ninja` 在其它模块目标 `tests/cxx14_test_unit_error_error_linkage_odr_test`（error worker 并发改动中）链接失败，非本模块 |
| 8 | `git diff --check`；写域 diff | rc=0；库实现头 `utility.hpp` +11/−0、`pair.hpp` +25/−8；负向 `pair_const_assign.cpp` +4/−1；契约 +27/−14；无越界 |

### 14.5 未执行声明

GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照）、MSVC/其它平台矩阵、`-m32`、全量 3 机 ctest、覆盖率门禁（本轮改动为声明面/模板元编程，未重跑 coverage；覆盖率口径沿用 1.1.6）、`-fsanitize=address/undefined` 矩阵均未执行；全量构建/集成 ctest 由 lead/集成统一执行。

### 14.6 跨模块登记与残余风险

- 写域：`include/cxx14/utility/utility.hpp`（+11）、`include/cxx14/detail/container/pair.hpp`（+25/−8，`pair` 语义实体按范围 §5 归 utility）、`tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `_tu2.cpp`、`tests/negative/utility/pair_const_assign.cpp`、3 条新负向、`docs/test-contract/utility.md`、`docs/验证/1.1.9/utility.md`；无共享平台/根文档/CMake/tools/version 改动；未 commit/未切分支/未建 worktree。
- 与 container 的写域：`pair` 实体在 `include/cxx14/detail/container/pair.hpp`，按 1.1.6 起约定归 utility 公开语义；本轮改 `pair` 拷贝构造/赋值回退形参，未触碰 container 其它实现。1.1.9 期间 container 正在并发修改 `include/cxx14/container/**`（曾短暂观察到 `allocator.hpp` 编译错误，随后由该 worker 修复）；本模块独立构建与 ctest 在修复后全通过。
- 与 move 的接口：`tag<T>`/`rvalue<T>`/`__tag_ctor_pass` 载体在 `include/cxx14/detail/move/`（只读引用）；`pair` tag 移动语义未改；`make_pair`/`get`/`exchange` 跨模块调用经公开头验证。
- 残余风险：（a）C++14 `pair(pair&&)` 的 `= default` 与 native move-only 的 `MC/MA` 差异按 1.1.5 B-2 / B5 保留（若未来恢复 `= default` 需同步 B5 与 tag 移动测试）；（b）K1 家族（`pair<int&,int>`/`pair<NoDefault,int>` 的 `is_default_constructible` 本库=1 vs std=0）沿用既有 C++98 载体约束，1.1.9 不重开；（c）C++98 档 `piecewise_construct_t` 默认构造仍非平凡（B4）；（d）GCC 6.4/MSVC 未实机；（e）1.1.9 期间其它 worker 并发修改共享头（`detail/platform/**`、`detail/move/**`、`detail/container/**`）可能造成瞬时编译波动，本报告结果基于 2026-12-23 11:20–11:25 的最终实测。

## 15. 1.1.10 T0-属性复核（task-254）

### 15.1 审计结论

- **P0 = 1（已修复，BUG-UTILITY-009）**：`pair()` 默认构造在 C++11+ 档原为无约束成员函数，元素不可默认构造/引用元素时仍"声明可用"：g++ 15.2 下 `cxx14::is_default_constructible<pair<NoDef,int>>`（及 `pair<int&,int>`/`pair<int,int&>`/`pair<int&,int&>`）经 `type_traits::construct_probe`（`sizeof(new U)`）**硬错误**（合法 C++14 查询失败），clang++ 22.1 下误判 `is_default_constructible=1`（std/GCC 6.4=0）。已按 GCC 6.4 `stl_pair.h:211-230` 的隐式/显式双约束模板修复（`pair.hpp` C++11+ 档；C++98 档保留无条件 `pair()`）；C++14 档 `is_default_constructible<pair<NoDef,int>>`/`pair<int&,int>` 本库=0=std。
- **P1（B 边界登记）= 1 新增**：**B6**（B5 派生）`pair<move_only,int>` 的 `is_trivially_copyable` 宿主编译器分歧（clang++ 22.1=1 / g++ 15.2=0；`std::pair` 与 GCC 6.4 参考值=0），不重开 B5；**K1 收窄**为 C++98 档残留；**K5 延伸**记录 `index_sequence` 非聚合（本库 `index_sequence` 派生自 `integer_sequence`，`__is_aggregate` 下=0；std alias 为 `integer_sequence`，=1；C++14 无标准 aggregate trait，仅探针可见）。
- **P2 = 4**：新增 C++14 类型属性/默认构造矩阵测试 1 TU/3 TEST；负向 +3（23→26）；契约 §1 #2 改写 + §1.5 B6 + §3 #24–#26 + §7 K1/K5 + §8 + §15；`tests/unit/utility/pair_test.cpp:TraitsConstraints` 补 K1 残留断言并修正过期注释。
- **其余保持**：无新增公开 API/TLS 载体/标准属性消费点；`include/cxx14/utility/utility.hpp` 与 `index_sequence.hpp` 零改动；`pair` 移动 tag 载体（1.1.5 B-2/B5）、C++98 档声明面（B4）不回退。

### 15.2 审计证据

| # | 项 | 证据 |
|---|---|---|
| 1 | 约束缺口定位 | 1.1.9 版本 `include/cxx14/detail/container/pair.hpp` 默认构造为无条件 `CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}`；GCC 6.4 `stl_pair.h:211-230` 为隐式/显式两条约束模板（依赖 `type_traits:1372-1399` 的 `__is_implicitly_default_constructible`）。探针 `/home/wpx/桌面/tmp/cxx14-1110b4/utility/probe_pair_def.cpp`：g++ 15.2 直接查询即硬错误（`value-initialization of reference type 'int&'`、`no matching function for call to 'ND::ND()'`，经 `type_traits.hpp:4473` 的 `sizeof(new U)`）；clang++ 无 0 参默认构造探针，不硬错但 `is_default_constructible<pair<NoDef,int>>=1`（std=0）。 |
| 2 | 修复后对拍 | 修复：`pair.hpp` C++11+ 档两条约束模板（非 explicit：两元素均 `__pair_implicitly_default_constructible`；explicit：两元素均可默认构造且至少一个非隐式），C++98 档保留无条件 `pair()`。探针 `probe_pair_matrix.cpp`（14 类型 × 15 trait：is_empty/is_standard_layout/is_trivial/is_trivially_copyable/is_polymorphic/is_abstract/has_virtual_destructor/is_destructible/is_trivially_destructible/is_nothrow_destructible/is_default_constructible/is_nothrow_default_constructible/is_copy_constructible/is_copy_assignable/is_move_constructible）g++/clang++ 下 cxx14==std 全等；`probe_imp.cpp`（隐式默认构造探针复刻 GCC 6.4）10 组 pair 类型 imp/DC/CC/CA 全等（`pair<ED,int>` imp=0/DC=1；`pair<ND,int>` 0/0；`pair<ID,int>` 1/1；`pair<DD,int>` 1/1；`pair<int&,int>` 0/0；`pair<int&,int&>` 0/0；`pair<MO,int>` 1/1、CC=0/CA=0；`pair<const int,int>` 1/1、CA=0；`pair<ED,ND>` 0/0）。 |
| 3 | C++98 档残留（K1） | `probe_k1_98.cpp`（`-std=c++98`，g++/clang++）：`is_default_constructible<pair<ND,int>>`、`pair<int&,int>` 本库=1（std=0），与 K1 收窄一致；负向 `neg_cxx98_pair_default_ctor_no_default_element.cpp` 在 C++98 档编译失败（诊断落在 `pair.hpp` 元素初始化处）。 |
| 4 | 类型属性矩阵（pair 元素/设施） | 矩阵测试覆盖 15 个 pair 型（`pair<int,int>`、`pair<const int,int>`、`pair<volatile int,int>`、`pair<const volatile int,int>`、`pair<int&,int>`、`pair<int,int&>`、`pair<int&,int&>`、`pair<no_default,int>`、`pair<explicit_default,int>`、`pair<implicit_default,int>`、`pair<defaulted_default,int>`、`pair<aggregate,aggregate>`、`pair<polymorphic,int>`、`pair<final,int>`、`pair<pair<no_default,int>,int>`）与设施（`piecewise_construct_t`、`make_integer_sequence`/`integer_sequence`/`make_index_sequence`/`index_sequence`/`tuple_size`/`tuple_element`/`seq_at`、`make_pair` 返回型）；`type_attr_parity<C,S>` 10 项属性与 std 全等；B5/B6 单独锁定（本库 `pair<move_only,int>` 的 `is_move_constructible`=0；std pair 非 trivially copyable；本库 tc 值不固化）。 |
| 5 | 无新增属性/对齐/TLS 消费点 | 1.1.8 审计结论（`utility_cxx14_attr_align_tls_test.cpp` 5 TEST/3 标记 B1–B3）保持；本轮未新增 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点、对齐指示符、TLS 载体或公开 API；`utility.hpp`/`index_sequence.hpp` 零改动。 |

### 15.3 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（429 行，3 TEST，9 条 `// CONTRACT: utility:<行>` 标记：1、2、22、32、34、35、37、B5、B6）：`PairDefaultCtorConstraintParity`（BUG-UTILITY-009 回归：15 组 pair 型 `default_ctor_parity<C,S>` 对拍 is_default_constructible/is_nothrow_default_constructible/is_constructible/is_copy_constructible/is_copy_assignable + 隐式默认构造探针复刻 GCC 6.4 + 运行期默认初始化/引用绑定/copy-list-init 拒绝）、`TypeAttributeParityMatrix`（10 项类型属性矩阵 + 设施类型 + 序列/tuple 接口值）、`BoundaryMoveOnlyTagCarrier`（B5/B6 边界，不固化本库 tc 值）。
- 负向 +3（`NEG-STD: c++14`/`c++98`，各恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`）：`neg_cxx14_pair_default_ctor_no_default_element.cpp`、`neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`、`neg_cxx98_pair_default_ctor_no_default_element.cpp`；更新 `neg_utility_thread_local_no_default_ctor.cpp` 说明注释（C++14 档已约束化）。
- `tests/unit/utility/pair_test.cpp:TraitsConstraints` 增 K1 C++98 残留断言（`pair<no_default,int>`/`pair<int&,int>` 本库=1），并修过期注释指向；`tests/unit/utility/support_utility.hpp` 注释更新。
- 计数：`tests/cxx14/utility/` 6 TU/27 TEST → **7 TU/30 TEST**；`tests/negative/utility/` 23 → **26**；`tests/unit/utility/` 12 TU/68 TEST 不变。

### 15.4 验证命令与真实结果

| # | 命令/项 | 结果 |
|---|---|---|
| 1 | g++/clang++ 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include` + 自建 gtest）：`tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp` | 两编译器 3/3 TEST PASS；0 告警 |
| 2 | g++/clang++ 严格档（`-std=c++98 ... -Iinclude -Itests`）：`tests/unit/utility/pair_test.cpp` | 两编译器 7/7 TEST PASS；0 告警 |
| 3 | `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++`；同 `--cxx clang++` | 各 **26/26 PASS、FAIL 0**（含新增 3 条与更新注释后的 TLS 负向） |
| 4 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 PASS、FAIL 0（A/B 39 条、B 边界 6 条、标记 187 个/20 文件） |
| 5 | `python3 tools/test_purity.py --repo . --module utility --gate` | 16/16 PASS、FAIL 0（R1–R16 计数全 0） |
| 6 | `check_test_includes.py` / `check_license_headers.py` / `platform_guard.py` / `layer_guard.py` / `install_export_guard.py` | includes PASS（1638 条/21 允许头/0 detail）；license `total=1314 derived=68 self=1246 bad=0`；platform 10/0；layer PASS（162 头/0 违规）；install_export 41/0 |
| 7 | 独立 Ninja 构建 `/home/wpx/桌面/tmp/cxx14-1110b4/build`（g++ 15.2.0）+ `ctest -R utility` | 23 目标构建 20 步 0 告警；**23/23 PASS**（unit 12 + cxx14 7 + regression 3 + integration 1） |
| 8 | `git diff --check`；写域 diff | rc=0；`pair.hpp` +64/−6、`pair_test.cpp` +11/−1、`support_utility.hpp` +1/−1、`neg_utility_thread_local_no_default_ctor.cpp` +6/−6、契约 +19/−14；新增矩阵测试 429 行 + 负向 3 文件；无越界 |

### 15.5 未执行声明

GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照）、MSVC/其它平台矩阵、本模块 `-m32` 探针、`-fsanitize=address/undefined` 矩阵、覆盖率门禁（本轮未改公开头非模板逻辑，沿用既有覆盖率口径）、全量 3 机 ctest 均未执行；全量构建/集成 ctest 由 lead/集成统一执行。

### 15.6 跨模块登记与残余风险

- 写域：`include/cxx14/detail/container/pair.hpp`（`pair` 语义实体按范围 §8 归 utility）、`tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`、`tests/negative/utility/`（3 新 + 1 注释）、`tests/unit/utility/pair_test.cpp`、`tests/unit/utility/support_utility.hpp`、`docs/test-contract/utility.md`、`docs/验证/1.1.10/utility.md`；无共享平台头/根文档/CMake/tools/version 改动；未 commit/未切分支。
- 与 container：`pair` 实体在 `include/cxx14/detail/container/pair.hpp`；本轮仅改 C++11+ 档默认构造约束，未触碰其它 pair 语义与 container 其它实现；1.1.10 期间其它 worker 并发改动其它模块头（`atomic`/`mutex`/`functional`/`iterator`/`move`/`tuple` 等），本报告结果基于 2026-12-24 14:40 的最终实测。
- 与 type_traits：复用其 `is_default_constructible`/`declval`/`integral_constant`/`enable_if`；修复后 `pair()` 约束模板在 g++ 上不再触发 `construct_probe` 硬错误，与 type_traits 侧 1.1.10 修复（`CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE || CXX14_TT_CXX11`）互不影响。
- 残余风险：（a）B5/B6：`pair(pair&&) = default` 未恢复（1.1.5 B-2 既定），`pair<move_only,int>` 的 `is_trivially_copyable` 随宿主编译器分歧，若未来恢复真实移动构造需同步 B5/B6 与矩阵测试；（b）K1 C++98 档残留（`pair<NoDef,int>`/`pair<int&,int>` `is_default_constructible=1`）；（c）默认构造约束化后，依赖"无元素默认构造也可声明 pair 默认构造"的非标准用法（若存在）会转为编译失败，符合 C++14 标准；（d）GCC 6.4/MSVC 未实机。

## 16. 1.1.11 负向测试修订（lead 接续）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 26 条。详细分类/依据/验证见 `docs/验证/1.1.11/utility.md`。

- **结论**：26 条 → **24 条**；分类 **N1 20 / N2 4 / N3 0**（N3 由删除 2 条非 `neg_` 旧形状用例清零）。库源码、正测、CMake 0 改动。
- **N3 删除 2 条（worker 已落盘）**：`pair_piecewise_ctor_not_provided.cpp`（锁 `pair` 不提供 C++14 `[pair.piecewise]` 合法构造，1.1.9 已实现 `piecewise_construct`，用例过时）、`rel_ops_not_provided.cpp`（锁 `cxx14` 不导出 `rel_ops`，公开面/政策项，非 C++14 要求）。二者本就不在 `neg_*` 命名集内；删除后目录 24 文件。
- **N2 4 条**：`neg_cxx98_pair_default_ctor_no_default_element.cpp`（C++98 语言边界）、`neg_utility_not_overaligned.cpp`（B2 对齐边界）、`neg_utility_thread_local_no_default_ctor.cpp`（B3/K1 TLS 载体边界）、`swap_scalar_boundary.cpp`（B 类：本库刻意不重载标量 `swap`）。
- **N1 20 条**：`get` 越界/歧义、`index_sequence`/`make_integer_sequence` 越界/负长度、`make_pair` move-only 拒绝、`pair` 拷贝构造/拷贝赋值删除、默认构造约束/显式元素、`override` 非虚、`piecewise` 显式、五个非多态形状锁定、`pair_const_assign`、`pair_noncopy_copy_ctor`、`pair_tag_ctor_requires_constructible`。
- **验证**：`run_negative_tests.py --module utility --cxx g++` **24/24 PASS**、clang++ **24/24 PASS**；`check_contract_refs.py --module utility` 5/5 PASS；`test_purity.py --module utility --gate` 16/16 PASS；`ctest -R utility` **23/23 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（发布口径统一）；1.1.0–1.1.10 历史轮次；库源码/正测/CMake 零改动。
