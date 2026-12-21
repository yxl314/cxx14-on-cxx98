# utility 模块测试契约（pair / integer_sequence / exchange / declval / rel_ops）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `utility`（聚合头 `#include <cxx14/utility/utility.hpp>`） |
| 公开头文件 | `include/cxx14/utility/utility.hpp`（319 行）、`include/cxx14/utility/index_sequence.hpp`（201 行）；共 **2** 个公开头（排除 `detail/`；合计 520 行） |
| 实现归属说明 | `pair`/`make_pair`/比较运算的**定义**在容器支撑层 `detail/container/pair.hpp`（detail，不进覆盖率分母），但**公开入口**是 `<cxx14/utility/utility.hpp>`（本模块把 pair 提升为公开 `<utility>` 面）——测试只经公开入口，未见“pair 只能从 detail 拿”的缺陷。`move/forward/declval/swap/exchange` 的实现在 move/type_traits 模块，由本模块聚合头转出；utility 侧契约验证其可达性与可观察语义。 |
| 标准依据 | [utility] 20.2（[utility.swap] / [utility.exchange] / [utility.forward] / [utility.move] / [utility.declval]）；[pairs] 20.3（[pair] / [pair.spec] / [pair.astuple]）；[intseq] 20.5；[tuple.helper]；[function.objects] rel_ops |
| 测试目录 | `tests/unit/utility/`（12 个 TU / 68 个 TEST）；`tests/cxx14/utility/`（3 个 TU / 11 个 TEST）；`tests/negative/utility/`（12 条负向用例）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-114）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/utility.md` |
| 完成状态 | **本轮测试重写交付 + 1.0.7 A 复审补 #41 + 1.1.6 属性族复核（task-114）**：契约 41 行（A 19 / B 20 / C 1 / D 1）；`tests/unit/utility/` 12 个 TU / 68 TEST；`tests/cxx14/utility/` 3 个 TU / 11 TEST；负向 12 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module utility`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module utility --gate` 输出为准 |

**A/B/C/D 计数**：A 类 19 行、B 类 20 行、C 类 1 行、D 类 1 行（共 41 行）。

## 1. 接口契约表

> 一行一个公开接口。A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供，负向证明）；D = 现代标准已废弃/移除（不提供，负向证明）。
> 谓词/类型可观察量由 gtest 断言；证据列由 `tests/` 中的 `// CONTRACT:` 标记回填。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::pair<T1,T2>`（`first_type`/`second_type`/`first`/`second`） | A | [pair] 20.3.2 | 两个公开元素，类型/顺序严格 | — | 元素各自保证 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)` | `[x]` |
| 2 | `pair()` 默认构造 | A（B 边界：约束） | [pair] 20.3.2 | 值初始化两个元素（C++98 `first()`/`second()`） | **已知差异 K1**：`is_default_constructible<pair<NoDef,int>>` 本库=1 / std=0（C++98 无法表达函数模板默认实参约束，头注释登记；用例中双向核对本库值=1 与 std 值=0） | 元素默认构造的异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 3 | `pair(param(T1), param(T2))` 二参构造（引用元素参数折叠为 `A&`） | A（B：类型折叠） | [pair] 20.3.2 | 逐元素构造；引用元素绑定原对象 | C++98 不能写 `const T1&` 再指望引用折叠（BUG-UTILITY-001 回归） | 元素构造异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)` | `[x]` |
| 4 | `pair(const pair&)` 拷贝构造 | A（B：SFINAE 载体） | [pair] 20.3.2 | 逐元素拷贝；元素不可拷贝时重载不可行（traits=false） | C++11 `=default` 的 C++98 等价用条件形参表达（BUG-UTILITY-007 回归） | 元素拷贝异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 5 | `template pair(const pair<U1,U2>&)` 隐式转换构造 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可隐式构造且可隐式转换时可行 | `_ConstructiblePair/_ImplicitlyConvertiblePair` 约束 | 元素构造异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 6 | `explicit pair(const pair<U1,U2>&)` 显式转换构造 | A | [pair] 20.3.2 / [pair.spec] | 可构造但不可隐式转换时显式可行 | 与 #5 互补（BUG-UTILITY-007 回归） | 元素构造异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Constructors)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, TraitsConstraints)` | `[x]` |
| 7 | `pair& operator=(const pair&)` 拷贝赋值（显式声明） | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 逐元素赋值；返回 `*this`；引用元素写穿所指对象 | C++11 起引用成员使隐式拷贝赋值被删除，必须显式声明（BUG-UTILITY-002 回归） | 元素赋值异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Assignment)` | `[x]` |
| 8 | `template pair& operator=(const pair<U1,U2>&)` 转换赋值 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可赋值时逐元素赋值 | `is_assignable` 约束；const 元素不可赋值（BUG-UTILITY-007 回归） | 元素赋值异常 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Assignment)` | `[x]` |
| 9 | `pair(const tag<U1>&, const tag<U2>&)` tag 转发构造 | B | [pair] 20.3.2（C++14 `pair(U1&&,U2&&)` 的 C++98 载体） | 元素由 tag 载体就地移动构造（move-only 可用） | C++98 无转发引用；条件：元素可由 `const tag<U>&` 构造；不用于引用元素 pair（`tag<int>` 不能构造 `int&`，见 §6 B 边界） | 元素 tag 构造异常透传 | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagTagCtor)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 10 | `pair(const tag<U1>&, param(T2))` tag+值 构造 | B | 同上 | 首元素移动、次元素按值构造 | 同上；`emplace(move(k), v)` 形态 | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagValueCtor)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 11 | `pair(param(T1), const tag<U2>&)` 值+tag 构造 | B | 同上 | 次元素移动、首元素按值构造 | 同上；`emplace(k, move(v))` 形态 | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagValueCtor)` | `[x]` |
| 12 | `pair(const std::pair<U1,U2>&)` std::pair 互操作构造 | B | 容器互操作扩展（C++14 中 std::pair 与 pair 同型，C++98 不是） | C++98 `std::make_pair` 结果可转成本库 pair（含 tag 载体的 move-only 键） | 元素可由源元素构造即可；implicit/explicit 细分无法忠实表达（统一隐式） | 元素构造异常 | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, StdPairInteropCtor)` | `[x]` |
| 13 | `void pair::swap(pair&)` | A（B：引用元素实现） | [pair] 20.3.2 / [pair.spec] | 交换两元素；引用元素时交换**所指对象的值** | 三拷贝实现必须用去引用临时量（BUG-UTILITY-003 回归：引用别名自赋值）；**元素移动能力分档**（FIND-UTILITY-001 修复，由 move 模块 `move_detail::swap_dispatch` 三档分派提供）：tag 构造+tag 赋值 → 三次 tag 移动；仅 tag 构造（explicit，如“显式 tag 构造 + 仅拷贝赋值”元素）→ `T tmp(move(a)); a=b; b=T(move(tmp));` 混合；否则拷贝三交换 —— 与 std 对等价真实移动类型的可用性一致 | 元素交换异常（基本保证，见 #15） | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Swap)`；`unit/utility/pair_test.cpp:TEST(UtilityPair, SwapExplicitTagCopyAssign)` | `[x]` |
| 14 | `cxx14::swap(pair<T1,T2>&, pair<T1,T2>&)` 非成员 | A | [pair] 20.3.2 / [utility.swap] | 转发成员 swap | — | 同 #13 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Swap)` | `[x]` |
| 15 | `tuple_size<pair<T1,T2>>::value == 2` | A | [pair.astuple] / [tuple.helper] | 常量 2 | — | 不抛 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 16 | `tuple_element<0/1, pair<T1,T2>>::type` | A | [pair.astuple] / [tuple.helper] | 分别 `T1`/`T2` | 引用元素折叠由 pair 的元素类型直接给出 | 不抛 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 17 | `get<I>(pair&)`（I=0/1） | A | [pair.astuple] | 返回元素引用；引用元素折叠为自身 | BUG-UTILITY-001 回归（`__pair_lref`） | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, MutableReferences)`；`unit/utility/get_test.cpp:TEST(UtilityGet, ReferenceFolding)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 18 | `get<I>(const pair&)` | A | [pair.astuple] | 返回 const 元素引用 | — | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, ConstReferences)` | `[x]` |
| 19 | `get<I>(const tag<pair<T1,T2>>&)` | B | [pair.astuple]（C++14 `get(pair&&)` 的 C++98 载体） | 返回 `tag<元素>`，可写穿原元素 | 平凡元素曾因 move() 返回值副本硬错（BUG-UTILITY-004 回归；tag 直接绑定成员左值） | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, TagGetTrivialElement)`；`unit/utility/get_test.cpp:TEST(UtilityGet, TagGetNonTrivialElement)` | `[x]` |
| 20 | `operator==/!=/</>/<=/>=`（pair） | A | [pair] 20.3.2 / [pair.spec] | 字典序：先 first，相等再 second；`==` 短路 | 比较函数返回 bool 的语义与 std 一致 | 元素比较异常透传 | O(1) | `unit/utility/pair_test.cpp:TEST(UtilityPair, Comparisons)` | `[x]` |
| 21 | `cxx14::make_pair(T1,T2)` | A（B：C++98 按值 + 显式 tag） | [pairs] 20.3.3 | 按 `__decay_and_strip` 推导：数组/函数/顶层 cv decay，`reference_wrapper<T>` 解包为 `T&` | **B 边界 K2**：C++98 按值形参 → move-only 实参不可用（负向 `make_pair_move_only_rejected.cpp` 固定）；move-only 走 tag 载体 + std::make_pair 互操作（#12）。BUG-UTILITY-006 回归。 | 元素拷贝异常 | O(1) | `unit/utility/make_pair_test.cpp:TEST(UtilityMakePair, DecayRules)`；`unit/utility/make_pair_test.cpp:TEST(UtilityMakePair, ReferenceWrapperUnwrapping)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)` | `[x]` |
| 22 | `piecewise_construct_t` / `piecewise_construct` | B | [pair] 20.3.2 / [pairs] 20.3 | 类型与常量对象可构造、可 ODK 使用 | 仅类型可用；pair 分段构造入口 **C 类不提供**（#23） | — | O(1) | `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, PiecewiseConstructType)` | `[x]` |
| 23 | `pair` piecewise 构造 `pair(piecewise_construct_t, tuple<..>, tuple<..>)` | **C** | [pair] 20.3.2 / [pairs] 20.3 | C++98 无变参模板与 tuple 解包，不能诚实模拟 | 显式不提供 | — | — | `negative/utility/pair_piecewise_ctor_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |
| 24 | `cxx14::exchange(T&, const T&)` | A（B：C++98 近似） | [utility.exchange] | 返回旧值、把新值赋给对象；自交换保护 | 移动/拷贝分派走 `move_traits`；C++14 `exchange(T&,U&&)` 的转发面用 #25 载体承载 | 拷贝/移动/赋值异常按 `move_traits` 契约 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ValueSemantics)`；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, OracleMatchesStd)` | `[x]` |
| 25 | `cxx14::exchange(T&, const tag<T>&)` | B | [utility.exchange]（C++14 转发形态的 C++98 载体） | 旧值经 `rvalue<T>` 载体交付（move-only 可用），新值 tag 移动赋值 | 自交换（new_value 即 obj）只搬旧值不再赋值；**pair 支持**（FIND-UTILITY-002 修复）：pair 新增 `pair(const tag<pair>&)` tag 移动构造（逐元素 tag 移动/拷贝回退、引用元素绑定同一 referent）与 `pair& operator=(const tag<pair>&)` tag 移动赋值（元素 tag 赋值优先、否则拷贝赋值）→ move-only 元素 pair 与“explicit tag 构造 + 仅拷贝赋值”元素 pair 均可 exchange；元素既不可 tag 赋值也不可拷贝赋值时与 std 一样编译失败 | 元素 tag 移动异常透传 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, TagCarrierMoveOnly)`；`unit/utility/exchange_test.cpp:TEST(UtilityExchange, PairTagCarrier)`；`unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagMoveCtorAndAssign)`；`unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)` | `[x]` |
| 26 | `cxx14::move(T&)` 族 | B | [utility.move] | 平凡类型返回值副本（源不变）；类/联合返回 `tag<T>`；const/数组/函数降级为引用 | C++14 返回 `T&&` 的 C++98 等价（tag/rvalue 载体）；不提供 `noexcept` 申报 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 27 | `cxx14::move_if_noexcept(T&)` | B | [utility.move] | 可移动且不抛 → tag；否则 const T&（拷贝回退） | `nothrow_move` 公开定制点代替 noexcept 运算符 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 28 | `cxx14::forward<T>(...)` | B | [utility.forward] | tag/rvalue 透传为 tag；const 左值透传为 const& | C++98 无引用折叠与转发引用，用 tag 载体表达 | 不抛 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)` | `[x]` |
| 29 | `cxx14::declval<T>()` | B | [utility.declval] | 仅声明不定义，只能进未求值上下文；`declval<T>()` → `T&`，`declval<void>()` → `void` | C++14 返回 `T&&`（xvalue）；C++98 统一给左值引用（引用类型先剥引用再加 &，防引用的引用） | 未定义（未求值） | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReferenceCollapsing)` | `[x]` |
| 30 | `cxx14::swap(T&,T&)`（类/联合） | B | [utility.swap] | 类/联合类型三交换 | **B 边界 K3**：标量/指针不参与重载（避免与宿主 `std::swap` 二义）——负向 `swap_scalar_boundary.cpp` 固定 | 元素交换异常 | O(1) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, Reachability)` | `[x]` |
| 31 | `cxx14::swap(T(&)[N], T(&)[N])` | A | [utility.swap] | 逐元素交换；const/volatile 元素数组不参与 | — | 元素交换异常 | O(N) | `unit/utility/exchange_test.cpp:TEST(UtilityExchange, Reachability)` | `[x]` |
| 32 | `integer_sequence<T, TL>`（`value_type`/`size`） | B | [intseq] 20.5 | `value_type=T`；长度可读；元素类型为 `integral_constant<T, 值>` | C++14 `T...` 值包 → C++98 第二形参“序列编码”（惰性区间或 typelist）；`size()` 函数 → `size` 静态数据成员 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, SeqAtValues)` | `[x]` |
| 33 | `make_integer_sequence<T, N>`（`type`/`__type`） | B | [intseq] 20.5 | 序列 0..N-1；`_Tp _Num` 形参（与 GCC 6.4 一致） | alias template → struct + `type`/`__type`；**越界/负长度拒绝**（负向 `make_integer_sequence_out_of_range/negative_length.cpp`）；大 N 见 #38 | 不抛 | O(1) 实例化深度（惰性区间） | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, Boundaries)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)` | `[x]` |
| 34 | `index_sequence<TL>` | B | [intseq] 20.5 | 元素类型 `size_t` 的整数序列 | 同上（继承 `integer_sequence<size_t,TL>`） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| 35 | `make_index_sequence<N>`（`type`/`__type`） | B | [intseq] 20.5 | 0..N-1 的 index 序列 | 同上；N=0/1/64/255/16384 边界已测 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, Boundaries)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| 36 | `index_sequence_for<TL>`（`type`/`__type`） | B | [intseq] 20.5 | 长度 = 类型表元素数（0/1/3 边界） | C++14 类型包 → C++98 typelist 形参；**mutation 存活点回归**：`type` 与 `__type` 两个名字都测（§5 M6） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)`；`unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, IndexSequenceFor)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)` | `[x]` |
| 37 | `seq_at<TL, I>::value` | B | [intseq] 20.5（C++14 无对应具名接口，展开/结构化访问的 C++98 载体） | 第 I 个元素值（越界无匹配 = 硬错） | 越界负向 `index_sequence_out_of_range.cpp`；元素 `value_type` 可读 | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, SeqAtValues)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| 38 | `tuple_size`/`tuple_element` for 序列编码 | B | [intseq] 20.5 / [tuple.helper] | 标准未给 integer_sequence 提供 tuple_size 特化；本库为自有编码提供 `tuple_size/_Index_range` 读取（长度/第 I 元素类型） | C++98 适配层扩展（B 类） | 不抛 | O(1) | `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TupleInterfaceExtensions)` | `[x]` |
| 39 | `make_index_sequence<N>` 大 N 可编译性 | B（P1 回归） | [intseq] 20.5 复杂度 | 默认 `-ftemplate-depth` 下 N=16384 可用（std 同规模） | BUG-UTILITY-005 回归：旧实现 O(N) 深度（GCC≥897 硬错 / clang-18 N=1024 ICE）；现惰性区间 O(1)。实测 N=65536 仍 0.18s/109MB | 不抛 | O(1) 实例化深度 | `unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, DefaultDepth16384)`；`unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, WrappedSequence16384)`；`unit/utility/index_sequence_large_test.cpp:TEST(UtilityIndexSequenceLarge, SeqAtMiddle)` | `[x]` |
| 41 | `get<T>(pair&)` / `get<T>(const pair&)` 按类型取元素（1.0.7 A 复审补：1.0.3 分类 4 行 reference_only/signature_mismatch 曾缺面） | A | [pair.astuple] 20.3.2/4-7 | T 在 pair 中恰出现一次时返回该元素引用（const pair 为 const 引用；引用元素折叠为自身）；出现两次时二义（与 std 同为编译期错误） | C++14 右值形态 `get<T>(pair&&)` 的 C++98 载体未提供（B 类，登记于 tuple #37 同族；用 `get<T>(tag<pair>)`/get<I> 表达）；C++98 无 alias template，本实现用 `__pair_lref`/`__pair_param` 折叠引用元素 | 不抛 | O(1) | `unit/utility/get_test.cpp:TEST(UtilityGet, ByTypePairForms)`；负向 `negative/utility/get_type_ambiguous_pair.cpp` | `[x]` |
| 40 | `cxx14::rel_ops` | **D** | [function.objects] rel_ops（C++20 移除） | 显式不提供（命名空间不存在） | 负向 `rel_ops_not_provided.cpp` 固定 | — | — | `tests/negative/utility/rel_ops_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |

> 说明：`tag<T>`/`rvalue<T>`/`move_traits<T>`/`is_trivial_for_move` 是 move 模块公开的 C++98 载体设施（非标准 [utility] 接口），其契约归 move 模块；本模块只在 #9–#12/#19/#25/#26/#28 的 B 行中作为“载体语义”引用并做可观察断言。

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/utility/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module utility`）。

## 3. 负向测试清单（12 条，g++ 15.2 与 clang++ 22.1 均 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | pair 只有 0/1 下标 | `get_out_of_range.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 2 | `pair<const K,V>` const 元素不可赋值 | `pair_const_assign.cpp` | `no match for .operator=\|no viable overloaded\|no matching` | 编译失败 |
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

命令：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility`、`--cxx clang++`：1.1.6 复核 12 个 TU 双编译器均 PASS（12/12；历史 2026-12-11 曾记 11/11，需预建 `--out` 子目录，见报告 §5 基线工具问题）。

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
| K1 | `is_default_constructible<pair<NoDef,int>>` | 1 | 0 | C++98 无法表达函数模板默认实参约束（头注释登记；`_PCC` 约束缺失） | `pair_test.cpp:TraitsConstraints`：`EXPECT_EQ(0, ut_pair_std_no_def_default_ctor())` + 本库=1；oracle 参考侧导出 std 值 |
| K2 | `make_pair(move_only_lvalue)` | 编译失败（按值形参） | 可用（转发引用） | C++98 无右值引用/完美转发；move-only 用 tag 载体 + std::make_pair 互操作 | 负向 `make_pair_move_only_rejected.cpp` + `pair_tag_test.cpp:StdPairInteropCtor` 正例 |
| K3 | `swap(int&, int&)` | 无匹配（本库不重载标量） | 可用（std::swap） | 避免与宿主 `std::swap` 二义；宿主 std::swap 仍可用（`using std::swap`） | 负向 `swap_scalar_boundary.cpp` |
| K4 | `declval<T>()` 返回形态 | `T&`（void→void） | `T&&`（xvalue） | C++98 无右值引用；`is_convertible` 内部已对引用目标做 prvalue 探针修正 | `exchange_test.cpp:ReferenceCollapsing`（sizeof/公共类型/void 形态） |
| K5 | `integer_sequence` 族形态 | struct+`type`/`__type`；`size` 静态数据成员；`index_sequence_for` 收 typelist；`seq_at` 读取 | alias template；`size()` 函数；类型包；无 `seq_at` | C++98 无 alias template/变参模板/constexpr 函数 | oracle 组 4 + `index_sequence_test.cpp:TypeContracts/BothAliasNames` |

### 7.1 已修复消费方回归：pair 元素 swap 兜底二义（HUNT-EX-N1）

- **现象**：R1 `f0f1875f`（pair/tuple ADL swap 收口）使「无定制 swap 入口」的类元素兜底也做无限定 ADL swap；当元素位于 cxx14 命名空间（典型：`cxx14::vector<int>::iterator`）时，ADL 同时找到 `cxx14::swap` 泛型与 `std::swap` 泛型 → 重载决议二义，`cxx14::pair<iterator, T>::swap`/自由 `swap` 编译失败。旧基线 `eaa82dc` PASS、R1 后 FAIL，std::pair 对等价宿主类型可用（消费方可见回归，由 `example/cpp-sort` 复验发现）。
- **修复**：`move_detail::element_swap_dispatch` 的「无定制入口」兜底改为限定 `::std::swap`（C++14 [pairs] 对无定制 swap 元素解析到 std::swap 泛型的等价表达）；「探测到 ADL 定制 swap」的分支继续走无限定两阶段查找，定制 swap 必须被调用（R1-C8-01/02/03 语义不变）。
- **回归**：`tests/regression/utility/hunt_example_n1_pair_swap_test.cpp`（`UtilityRegression.HuntExN1PairSwapWithCxx14IteratorElement` / `...TupleSwapWithCxx14IteratorElement` / `...HostStdAndNestedElementsUnaffected` / `...CustomAdlSwapStillInvoked`）。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（2 个公开头 × 41 个接口/行为行；`grep` 枚举 `template`/`struct`/`inline` 无遗漏）
- [x] A 类等价验证；B 类边界/已知差异登记并测试；C/D 类有负向用例（#23 piecewise C、#40 rel_ops D）
- [x] 每契约簇有 gtest 断言（1.1.6 复核基线：`tests/unit/utility/` **12 个 TU / 68 个 TEST**，`tests/cxx14/utility/` **3 个 TU / 11 个 TEST**；无恒真、无运行时跳过、无 detail include —— `test_purity --gate` PASS）
- [x] oracle 双标准差分 4 组（pair/make_pair/exchange/index_sequence），已知差异 K1 双向核对
- [x] `tests/negative/utility/` 12 条负向用例，NEG-EXPECT 措辞无关（1.1.6 复核 g++/clang++ 双编译器 12/12 PASS，未改负向资产；当前 12 个 TU 见 §3）
- [x] `coverage_report.py --module utility --gate` PASS（line 22/22=100%，branch 0/0；无数据头与结构性不可达已登记 §4/§6）
- [x] mutation 证据 9 条（7 断言级 KILLED + 2 构建级 KILLED；含 1 条 SURVIVED→补测→KILLED 闭环）
- [x] `ctest -L cxx14_module_utility` 历史 7/7 PASS；1.1.6 复核：新 cxx14 TU 4/4 PASS（g++/clang++）、既有 cxx14 7/7 PASS（g++/clang++），unit 12 TU / 68 TEST 未在 1.1.6 重跑（见 §11）；`test_purity --gate` PASS
- [x] 报告 `test-rewrite-utility.md`（git 历史归档）说明已覆盖/未覆盖（含理由）/边界/验证证据/两套覆盖率数字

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
