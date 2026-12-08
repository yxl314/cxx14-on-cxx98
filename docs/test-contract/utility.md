# utility 模块测试契约（pair / integer_sequence / exchange / declval / rel_ops）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `utility`（聚合头 `#include <cxx14/utility/utility.hpp>`） |
| 公开头文件 | `include/cxx14/utility/utility.hpp`（196 行）、`include/cxx14/utility/index_sequence.hpp`（218 行），共 **2** 个公开头（无 `detail/` 子目录） |
| 实现归属说明 | `pair`/`make_pair`/比较运算的**定义**在容器支撑层 `detail/container/pair.hpp`（detail，不进覆盖率分母），但**公开入口**是 `<cxx14/utility/utility.hpp>`（本模块把 pair 提升为公开 `<utility>` 面）——测试只经公开入口，未见“pair 只能从 detail 拿”的缺陷。`move/forward/declval/swap/exchange` 的实现在 move/type_traits 模块，由本模块聚合头转出；utility 侧契约验证其可达性与可观察语义。 |
| 标准依据 | [utility] 20.2（[utility.swap] / [utility.exchange] / [utility.forward] / [utility.move] / [utility.declval]）；[pairs] 20.3（[pair] / [pair.spec] / [pair.astuple]）；[intseq] 20.5；[tuple.helper]；[function.objects] rel_ops |
| 测试目录 | `tests/unit/utility/`（7 个 gtest TU + 4 组 oracle）、`tests/negative/utility/`（11 个负向用例） |
| 负责任务 | task-51 / 分支 `feat/test-utility-2`（基于 `feat/test-rewrite` 基线 `01cf718`+tools `7ef9522`） |
| 完成状态 | **已完成（2026-12-03）**：覆盖率门禁 PASS；purity/scope 门禁 PASS；负向 11/11 PASS（g++ 15.2 与 clang++ 22.1 双编译器）；mutation 证据 9 条（7 KILLED-by-assert + 2 KILLED-by-build） |

**A/B/C/D 总数**：A 类 15 行、B 类 20 行、C 类 2 行、D 类 1 行（共 38 行）。

## 1. 接口契约表

> 一行一个公开接口。A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供，负向证明）；D = 现代标准已废弃/移除（不提供，负向证明）。
> 谓词/类型可观察量由 gtest 断言；可运行语义同时进 oracle 双标准差分（§2）。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::pair<T1,T2>`（`first_type`/`second_type`/`first`/`second`） | A | [pair] 20.3.2 | 两个公开元素，类型/顺序严格 | — | 元素各自保证 | O(1) | `pair_test.cpp:TEST(UtilityPair, TypesAndTupleInterface)` | `[x]` |
| 2 | `pair()` 默认构造 | A（B 边界：约束） | [pair] 20.3.2 | 值初始化两个元素（C++98 `first()`/`second()`） | **已知差异 K1**：`is_default_constructible<pair<NoDef,int>>` 本库=1 / std=0（C++98 无法表达函数模板默认实参约束，头注释登记；oracle 参考侧导出 std 值双向核对，见 §2） | 元素默认构造的异常透传 | O(1) | `pair_test.cpp:Constructors/TraitsConstraints` | `[x]` |
| 3 | `pair(param(T1), param(T2))` 二参构造（引用元素参数折叠为 `A&`） | A（B：类型折叠） | [pair] 20.3.2 | 逐元素构造；引用元素绑定原对象 | C++98 不能写 `const T1&` 再指望引用折叠（BUG-UTILITY-001 回归） | 元素构造异常透传 | O(1) | `pair_test.cpp:Constructors` + oracle `pair_two_arg_*` | `[x]` |
| 4 | `pair(const pair&)` 拷贝构造 | A（B：SFINAE 载体） | [pair] 20.3.2 | 逐元素拷贝；元素不可拷贝时重载不可行（traits=false） | C++11 `=default` 的 C++98 等价用条件形参表达（BUG-UTILITY-007 回归） | 元素拷贝异常透传 | O(1) | `pair_test.cpp:Constructors/TraitsConstraints` + oracle `pair_copy_first/pair_noncopy_copy` | `[x]` |
| 5 | `template pair(const pair<U1,U2>&)` 隐式转换构造 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可隐式构造且可隐式转换时可行 | `_ConstructiblePair/_ImplicitlyConvertiblePair` 约束 | 元素构造异常 | O(1) | `pair_test.cpp:Constructors` + oracle `pair_convert_*` | `[x]` |
| 6 | `explicit pair(const pair<U1,U2>&)` 显式转换构造 | A | [pair] 20.3.2 / [pair.spec] | 可构造但不可隐式转换时显式可行 | 与 #5 互补（BUG-UTILITY-007 回归） | 元素构造异常 | O(1) | `pair_test.cpp:Constructors` + oracle `pair_conv_expl/pair_conv_impl` | `[x]` |
| 7 | `pair& operator=(const pair&)` 拷贝赋值（显式声明） | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 逐元素赋值；返回 `*this`；引用元素写穿所指对象 | C++11 起引用成员使隐式拷贝赋值被删除，必须显式声明（BUG-UTILITY-002 回归） | 元素赋值异常透传 | O(1) | `pair_test.cpp:Assignment` + oracle `pair_assign_*` | `[x]` |
| 8 | `template pair& operator=(const pair<U1,U2>&)` 转换赋值 | A（B：SFINAE） | [pair] 20.3.2 / [pair.spec] | 元素可赋值时逐元素赋值 | `is_assignable` 约束；const 元素不可赋值（BUG-UTILITY-007 回归） | 元素赋值异常 | O(1) | `pair_test.cpp:Assignment` + oracle `pair_conv_assign_second` | `[x]` |
| 9 | `pair(const tag<U1>&, const tag<U2>&)` tag 转发构造 | B | [pair] 20.3.2（C++14 `pair(U1&&,U2&&)` 的 C++98 载体） | 元素由 tag 载体就地移动构造（move-only 可用） | C++98 无转发引用；条件：元素可由 `const tag<U>&` 构造；不用于引用元素 pair（`tag<int>` 不能构造 `int&`，见 §6 B 边界） | 元素 tag 构造异常透传 | O(1) | `pair_tag_test.cpp:TagTagCtor` + `MapMoveOnlyKeyWitness` | `[x]` |
| 10 | `pair(const tag<U1>&, param(T2))` tag+值 构造 | B | 同上 | 首元素移动、次元素按值构造 | 同上；`emplace(move(k), v)` 形态 | — | O(1) | `pair_tag_test.cpp:TagValueCtor` | `[x]` |
| 11 | `pair(param(T1), const tag<U2>&)` 值+tag 构造 | B | 同上 | 次元素移动、首元素按值构造 | 同上；`emplace(k, move(v))` 形态 | — | O(1) | `pair_tag_test.cpp:TagValueCtor` | `[x]` |
| 12 | `pair(const std::pair<U1,U2>&)` std::pair 互操作构造 | B | 容器互操作扩展（C++14 中 std::pair 与 pair 同型，C++98 不是） | C++98 `std::make_pair` 结果可转成本库 pair（含 tag 载体的 move-only 键） | 元素可由源元素构造即可；implicit/explicit 细分无法忠实表达（统一隐式） | 元素构造异常 | O(1) | `pair_tag_test.cpp:StdPairInteropCtor` + oracle `pair_std_interop_*` | `[x]` |
| 13 | `void pair::swap(pair&)` | A（B：引用元素实现） | [pair] 20.3.2 / [pair.spec] | 交换两元素；引用元素时交换**所指对象的值** | 三拷贝实现必须用去引用临时量（BUG-UTILITY-003 回归：引用别名自赋值）；**元素移动能力分档**（FIND-UTILITY-001 修复，由 move 模块 `move_detail::swap_dispatch` 三档分派提供）：tag 构造+tag 赋值 → 三次 tag 移动；仅 tag 构造（explicit，如“显式 tag 构造 + 仅拷贝赋值”元素）→ `T tmp(move(a)); a=b; b=T(move(tmp));` 混合；否则拷贝三交换 —— 与 std 对等价真实移动类型的可用性一致 | 元素交换异常（基本保证，见 #15） | O(1) | `pair_test.cpp:Swap` + oracle `pair_swap_*/pair_ref_swap_*` + `pair_test.cpp:SwapExplicitTagCopyAssign`（move 修复合并后交叉回归） | `[x]` |
| 14 | `cxx14::swap(pair<T1,T2>&, pair<T1,T2>&)` 非成员 | A | [pair] 20.3.2 / [utility.swap] | 转发成员 swap | — | 同 #13 | O(1) | `pair_test.cpp:Swap` + oracle `pair_free_swap_second` | `[x]` |
| 15 | `tuple_size<pair<T1,T2>>::value == 2` | A | [pair.astuple] / [tuple.helper] | 常量 2 | — | 不抛 | O(1) | `pair_test.cpp:TypesAndTupleInterface` + oracle `pair_tuple_size` | `[x]` |
| 16 | `tuple_element<0/1, pair<T1,T2>>::type` | A | [pair.astuple] / [tuple.helper] | 分别 `T1`/`T2` | 引用元素折叠由 pair 的元素类型直接给出 | 不抛 | O(1) | `pair_test.cpp:TypesAndTupleInterface` + oracle `pair_element_type_second` | `[x]` |
| 17 | `get<I>(pair&)`（I=0/1） | A | [pair.astuple] | 返回元素引用；引用元素折叠为自身 | BUG-UTILITY-001 回归（`__pair_lref`） | 不抛 | O(1) | `get_test.cpp:MutableReferences/ReferenceFolding` + oracle `pair_get0/1` | `[x]` |
| 18 | `get<I>(const pair&)` | A | [pair.astuple] | 返回 const 元素引用 | — | 不抛 | O(1) | `get_test.cpp:ConstReferences` + oracle `pair_get1` | `[x]` |
| 19 | `get<I>(const tag<pair<T1,T2>>&)` | B | [pair.astuple]（C++14 `get(pair&&)` 的 C++98 载体） | 返回 `tag<元素>`，可写穿原元素 | 平凡元素曾因 move() 返回值副本硬错（BUG-UTILITY-004 回归；tag 直接绑定成员左值） | 不抛 | O(1) | `get_test.cpp:TagGetTrivialElement/TagGetNonTrivialElement` | `[x]` |
| 20 | `operator==/!=/</>/<=/>=`（pair） | A | [pair] 20.3.2 / [pair.spec] | 字典序：先 first，相等再 second；`==` 短路 | 比较函数返回 bool 的语义与 std 一致 | 元素比较异常透传 | O(1) | `pair_test.cpp:Comparisons` + oracle `pair_eq_*/pair_lt_*/pair_gt/pair_le/pair_ge` | `[x]` |
| 21 | `cxx14::make_pair(T1,T2)` | A（B：C++98 按值 + 显式 tag） | [pairs] 20.3.3 | 按 `__decay_and_strip` 推导：数组/函数/顶层 cv decay，`reference_wrapper<T>` 解包为 `T&` | **B 边界 K2**：C++98 按值形参 → move-only 实参不可用（负向 `make_pair_move_only_rejected.cpp` 固定）；move-only 走 tag 载体 + std::make_pair 互操作（#12）。BUG-UTILITY-006 回归。 | 元素拷贝异常 | O(1) | `make_pair_test.cpp` 全部 + oracle `make_pair_*` | `[x]` |
| 22 | `piecewise_construct_t` / `piecewise_construct` | B | [pair] 20.3.2 / [pairs] 20.3 | 类型与常量对象可构造、可 ODK 使用 | 仅类型可用；pair 分段构造入口 **C 类不提供**（#23） | — | O(1) | `pair_test.cpp`（间接：piecewise 静态对象初始化执行）+ 负向 #23 | `[x]` |
| 23 | `pair` piecewise 构造 `pair(piecewise_construct_t, tuple<..>, tuple<..>)` | **C** | [pair] 20.3.2 / [pairs] 20.3 | C++98 无变参模板与 tuple 解包，不能诚实模拟 | 显式不提供 | — | — | `negative/utility/pair_piecewise_ctor_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |
| 24 | `cxx14::exchange(T&, const T&)` | A（B：C++98 近似） | [utility.exchange] | 返回旧值、把新值赋给对象；自交换保护 | 移动/拷贝分派走 `move_traits`；C++14 `exchange(T&,U&&)` 的转发面用 #25 载体承载 | 拷贝/移动/赋值异常按 `move_traits` 契约 | O(1) | `exchange_test.cpp:OracleMatchesStd/ValueSemantics` | `[x]` |
| 25 | `cxx14::exchange(T&, const tag<T>&)` | B | [utility.exchange]（C++14 转发形态的 C++98 载体） | 旧值经 `rvalue<T>` 载体交付（move-only 可用），新值 tag 移动赋值 | 自交换（new_value 即 obj）只搬旧值不再赋值；**pair 支持**（FIND-UTILITY-002 修复）：pair 新增 `pair(const tag<pair>&)` tag 移动构造（逐元素 tag 移动/拷贝回退、引用元素绑定同一 referent）与 `pair& operator=(const tag<pair>&)` tag 移动赋值（元素 tag 赋值优先、否则拷贝赋值）→ move-only 元素 pair 与“explicit tag 构造 + 仅拷贝赋值”元素 pair 均可 exchange；元素既不可 tag 赋值也不可拷贝赋值时与 std 一样编译失败 | 元素 tag 移动异常透传 | O(1) | `exchange_test.cpp:TagCarrierMoveOnly`、`exchange_test.cpp:PairTagCarrier`、`pair_tag_test.cpp:TagMoveCtorAndAssign` | `[x]` |
| 26 | `cxx14::move(T&)` 族 | B | [utility.move] | 平凡类型返回值副本（源不变）；类/联合返回 `tag<T>`；const/数组/函数降级为引用 | C++14 返回 `T&&` 的 C++98 等价（tag/rvalue 载体）；不提供 `noexcept` 申报 | 不抛 | O(1) | `exchange_test.cpp:ReachabilityAndForms` | `[x]` |
| 27 | `cxx14::move_if_noexcept(T&)` | B | [utility.move] | 可移动且不抛 → tag；否则 const T&（拷贝回退） | `nothrow_move` 公开定制点代替 noexcept 运算符 | 不抛 | O(1) | `exchange_test.cpp`（经 exchange 分派）+ `pair_tag_test.cpp` 间接 | `[x]` |
| 28 | `cxx14::forward<T>(...)` | B | [utility.forward] | tag/rvalue 透传为 tag；const 左值透传为 const& | C++98 无引用折叠与转发引用，用 tag 载体表达 | 不抛 | O(1) | `exchange_test.cpp:ReachabilityAndForms` | `[x]` |
| 29 | `cxx14::declval<T>()` | B | [utility.declval] | 仅声明不定义，只能进未求值上下文；`declval<T>()` → `T&`，`declval<void>()` → `void` | C++14 返回 `T&&`（xvalue）；C++98 统一给左值引用（引用类型先剥引用再加 &，防引用的引用） | 未定义（未求值） | O(1) | `exchange_test.cpp:ReferenceCollapsing` | `[x]` |
| 30 | `cxx14::swap(T&,T&)`（类/联合） | B | [utility.swap] | 类/联合类型三交换 | **B 边界 K3**：标量/指针不参与重载（避免与宿主 `std::swap` 二义）——负向 `swap_scalar_boundary.cpp` 固定 | 元素交换异常 | O(1) | `exchange_test.cpp:Reachability` | `[x]` |
| 31 | `cxx14::swap(T(&)[N], T(&)[N])` | A | [utility.swap] | 逐元素交换；const/volatile 元素数组不参与 | — | 元素交换异常 | O(N) | `exchange_test.cpp:Reachability` | `[x]` |
| 32 | `integer_sequence<T, TL>`（`value_type`/`size`） | B | [intseq] 20.5 | `value_type=T`；长度可读；元素类型为 `integral_constant<T, 值>` | C++14 `T...` 值包 → C++98 第二形参“序列编码”（惰性区间或 typelist）；`size()` 函数 → `size` 静态数据成员 | 不抛 | O(1) | `index_sequence_test.cpp:TypeContracts` + oracle `value_type_*/size_*` | `[x]` |
| 33 | `make_integer_sequence<T, N>`（`type`/`__type`） | B | [intseq] 20.5 | 序列 0..N-1；`_Tp _Num` 形参（与 GCC 6.4 一致） | alias template → struct + `type`/`__type`；**越界/负长度拒绝**（负向 `make_integer_sequence_out_of_range/negative_length.cpp`）；大 N 见 #38 | 不抛 | O(1) 实例化深度（惰性区间） | `index_sequence_test.cpp:BothAliasNames` + oracle `int_seq_*` | `[x]` |
| 34 | `index_sequence<TL>` | B | [intseq] 20.5 | 元素类型 `size_t` 的整数序列 | 同上（继承 `integer_sequence<size_t,TL>`） | 不抛 | O(1) | `index_sequence_test.cpp:SeqAtValues/TypeContracts` | `[x]` |
| 35 | `make_index_sequence<N>`（`type`/`__type`） | B | [intseq] 20.5 | 0..N-1 的 index 序列 | 同上；N=0/1/64/255/16384 边界已测 | 不抛 | O(1) | `index_sequence_test.cpp` + `index_sequence_large_test.cpp` | `[x]` |
| 36 | `index_sequence_for<TL>`（`type`/`__type`） | B | [intseq] 20.5 | 长度 = 类型表元素数（0/1/3 边界） | C++14 类型包 → C++98 typelist 形参；**mutation 存活点回归**：`type` 与 `__type` 两个名字都测（§5 M6） | 不抛 | O(1) | `index_sequence_test.cpp:IndexSequenceFor/BothAliasNames` + oracle `index_seq_for_*` | `[x]` |
| 37 | `seq_at<TL, I>::value` | B | [intseq] 20.5（C++14 无对应具名接口，展开/结构化访问的 C++98 载体） | 第 I 个元素值（越界无匹配 = 硬错） | 越界负向 `index_sequence_out_of_range.cpp`；元素 `value_type` 可读 | 不抛 | O(1) | `index_sequence_test.cpp:SeqAtValues` + `large` | `[x]` |
| 38 | `tuple_size`/`tuple_element` for 序列编码 | B | [intseq] 20.5 / [tuple.helper] | 标准未给 integer_sequence 提供 tuple_size 特化；本库为自有编码提供 `tuple_size/_Index_range` 读取（长度/第 I 元素类型） | C++98 适配层扩展（B 类） | 不抛 | O(1) | `index_sequence_test.cpp` + oracle `size_*/seq_at_*` | `[x]` |
| 39 | `make_index_sequence<N>` 大 N 可编译性 | B（P1 回归） | [intseq] 20.5 复杂度 | 默认 `-ftemplate-depth` 下 N=16384 可用（std 同规模） | BUG-UTILITY-005 回归：旧实现 O(N) 深度（GCC≥897 硬错 / clang-18 N=1024 ICE）；现惰性区间 O(1)。实测 N=65536 仍 0.18s/109MB | 不抛 | O(1) 实例化深度 | `index_sequence_large_test.cpp`（3 用例） | `[x]` |
| 40 | `cxx14::rel_ops` | **D** | [function.objects] rel_ops（C++20 移除） | 显式不提供（命名空间不存在） | 负向 `rel_ops_not_provided.cpp` 固定 | — | — | `tests/negative/utility/rel_ops_not_provided.cpp`（NEG-EXPECT 命中） | `[x]` |

> 说明：`tag<T>`/`rvalue<T>`/`move_traits<T>`/`is_trivial_for_move` 是 move 模块公开的 C++98 载体设施（非标准 [utility] 接口），其契约归 move 模块；本模块只在 #9–#12/#19/#25/#26/#28 的 B 行中作为“载体语义”引用并做可观察断言。

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（C++14 std） | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | pair 构造/转换/赋值/swap/比较/get/tuple 接口/SFINAE traits | `oracle/pair_cases.hpp` | `oracle/pair_stdref.cpp` | `pair_test.cpp` | **K1**：`is_default_constructible<pair<NoDef,int>>` std=0 / 本库=1（C++98 语言边界）。双向核对：`ut_pair_std_no_def_default_ctor()` 导出 std 期望值 0，测试断言 std=0 且本库=1；差异消失/扩散都会 FAIL。其余 35 项用例两侧逐名逐值一致。 |
| 2 | make_pair：decay（数组/函数/const）+ `reference_wrapper` 解包（BUG-006） | `oracle/make_pair_cases.hpp` | `oracle/make_pair_stdref.cpp` | `make_pair_test.cpp` | 无：8 项两侧一致（类型契约用模板实参推导探测函数精确判定，不经隐式转换）。**K2**（move-only 实参不可用）不在差分表（std 侧可用、C++98 侧不可用，属登记 B 边界，负向用例固定）。 |
| 3 | exchange 值语义 + 自交换（[utility.exchange]，BUG 交叉） | `oracle/exchange_cases.hpp` | `oracle/exchange_stdref.cpp` | `exchange_test.cpp` | 无：5 项一致；tag 载体形态（#25）标准无对应签名，不进差分表，单元测试覆盖。 |
| 4 | integer_sequence 族可观察量：`size()`/`value_type`/元素值/0 长/64/255/`index_sequence_for` | `oracle/index_sequence_cases.hpp` | `oracle/index_sequence_stdref.cpp` | `index_sequence_test.cpp` | 无：20 项一致。标准**没有** `tuple_size<integer_sequence>` 特化 → 元素值经包展开 `nth_value` 取；本库 `tuple_size/seq_at` 读取接口（#38）属 B 类扩展，单元测试另行断言。 |

**合计：4 组 / 68 条差分用例**（pair 35、make_pair 8、exchange 5、index_sequence 20），全部两侧逐名逐值一致（K1 为表外双向核对的已知差异）。

**FIND-UTILITY-001/002 修复记录（task-45）**：两条 P2 可用性缺陷同根于 move 模块的 tag 分派探测，utility 侧修复为 pair 的 tag 转发入口：
1) `pair(const tag<pair>&)`（C++14 `pair(pair&&)` 载体）：逐元素 tag 移动构造、无 tag 构造时拷贝回退、引用元素绑定同一 referent；使 `exchange` 的旧值 `rvalue<pair>` 载体对 move-only 元素 pair 可用；
2) `pair& operator=(const tag<pair>&)`（C++14 `pair& operator=(pair&&)` 载体）：逐元素 tag 赋值优先、否则拷贝赋值；
3) #13 的 swap 分档由 move 模块修复提供（`has_tag_assign` 三档分派），pair 的 `__pair_swap_one` 自动受益；交叉回归 `pair_test.cpp:SwapExplicitTagCopyAssign`（move 修复合并后启用）。

**差分实现纪律**：参考侧只 include 标准库头 + oracle 目录资产（`test_purity.py` 检查通过）；用例表为纯 C++98 声明；名字/顺序/数量在两侧写死，`ASSERT_EQ(std_count, local_count)` + 逐项 `EXPECT_STREQ(name)` + `EXPECT_EQ(value)`，任一侧漏项/顺序漂移都会 FAIL。

## 3. 负向测试清单（11 条，g++ 15.2 与 clang++ 22.1 均 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | pair 只有 0/1 下标 | `get_out_of_range.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 2 | `pair<const K,V>` const 元素不可赋值 | `pair_const_assign.cpp` | `no match for .operator=\|no viable overloaded\|no matching` | 编译失败 |
| 3 | piecewise 构造 C 类不提供 | `pair_piecewise_ctor_not_provided.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 4 | 元素不可拷贝 → pair 拷贝构造不参与重载（SFINAE） | `pair_noncopy_copy_ctor.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 5 | tag 转发构造要求元素可由 tag 就地构造 | `pair_tag_ctor_requires_constructible.cpp` | `no matching (function\|constructor)\|no match for` | 编译失败 |
| 6 | make_pair move-only 实参（登记 B 边界 K2） | `make_pair_move_only_rejected.cpp` | `(is private\|private within this context\|deleted\|no matching)` | 编译失败 |
| 7 | 序列越界元素无匹配 | `index_sequence_out_of_range.cpp` | `incomplete (type\|template)\|undefined template\|no type named` | 编译失败 |
| 8 | `make_integer_sequence<char,200>` 越界（_Tp 形参，BUG-008） | `make_integer_sequence_out_of_range.cpp` | 同上 | 编译失败 |
| 9 | 负长度序列拒绝（对应 static_assert(_Num>=0)） | `make_integer_sequence_negative_length.cpp` | 同上 | 编译失败 |
| 10 | `rel_ops` D 类不提供 | `rel_ops_not_provided.cpp` | `has not been declared\|is not a member\|no member named` | 编译失败 |
| 11 | 标量 swap 不在本库重载（登记 B 边界 K3） | `swap_scalar_boundary.cpp` | `no matching function\|no match for` | 编译失败 |

命令：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility`（11/11 PASS），`--cxx clang++`（11/11 PASS，需预建 `--out` 子目录，见报告 §5 基线工具问题）。

## 4. 覆盖率记录（公开接口口径，v1.1 结构化例外口径）

| 头文件 | line 覆盖（剔除前=剔除后） | branch 覆盖 | 未覆盖行/分支说明 |
|---|---|---|---|
| `cxx14/utility/utility.hpp` | **22/22 = 100%** | 0/0（无运行时分枝） | 无未覆盖行；该头的可执行行为：6 个 `__pair_get` 返回、6 个 `get` 转发、自由 `swap`、`piecewise_construct` 静态初始化 |
| `cxx14/utility/index_sequence.hpp` | 0/0（无 gcov 执行行） | 0/0 | **结构性无数据头**（登记见 §6）：全文件为模板偏特化/typedef/静态数据成员/占位定义，无任何运行时执行语句；正确性由 oracle 差分 + 编译期断言 + 大 N 编译 + mutation 证据承担 |

**两套数字（v1.1 要求）**：剔除前（原始 lcov/gcov，不滤异常边/无登记）line 22/22、branch 0/0；剔除后（`utility.coverage-exceptions` 0 条有效登记）line 22/22、branch 0/0 —— **完全一致**（本模块没有需要剔除的异常边/cleanup/防御行）。
**结构性不可达条数分布**：异常边 0、cleanup landing-pad 0、防御 abort/terminate 0、无数据头 1（`index_sequence.hpp`，见 §6）。
**例外登记文件**：`docs/test-contract/utility.coverage-exceptions`（0 条有效行，注释说明本模块无结构性不可达行；工具输出「例外登记 0 条，已从分母剔除」）。

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON && cmake --build build-cov -j2
ctest --test-dir build-cov -L cxx14_module_utility          # 7/7 PASSED
python3 tools/coverage_report.py --build-dir build-cov --module utility --gate
# 结果：utility line 22/22 = 100%，branch 0/0；覆盖率门禁 PASS
```

### 4.1 v8.3 签名级接口探针（接口级防逃逸）

- 文件：`tests/unit/utility/api_conformance_test.cpp`（560 行 / 38 TEST / 38 条标记），
  锁定 §1 的 **38/38** 条 A/B 行：pair 构造族（默认/二参/拷贝/隐式/显式/tag×3/std::pair 互操作）、
  赋值（拷贝/转换）、`tuple_size/tuple_element/get` 三形态、比较六件套、`make_pair`、
  `piecewise_construct_t`、成员/非成员 `swap`、`exchange` 两入口（含 pair move-only）、
  `move/move_if_noexcept/forward`、`declval`、`integer_sequence` 全族（含 N=16384）、
  `seq_at`、序列 tuple 接口。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module utility --gate
    utility        契约行= 40  探针标记= 38  探针文件=1
  PASS
  ```
- 覆盖率（`_cov`）：`utility` line **100.0%（22/22）** branch 0/0 → gate PASS；
  探针补测未新增未覆盖行（`_review/utility-coverage-gaps.md` 无锚点）。
- 运行证据：`_b`/`_cov` 均 `[  PASSED  ] 38 tests.`。
- **新发现缺陷（文档级，已修）**：#40（`rel_ops`，D 类）证据列原仅写“负向用例”，
  无可解析路径 → 门禁 FAIL；改为显式引用
  `tests/negative/utility/rel_ops_not_provided.cpp`（NEG-EXPECT 命中）。

## 5. 先红后绿（mutation）证据

> 工具：`tools/test_mutation_smoke.py --repo . --build-dir build-cov --module utility`。
> 全部变异自动备份/还原；`git status --porcelain include` 在每次后为 0 行（手工注入项同样还原）。
> 结果汇总：**7 条 KILLED-by-assertion（断言失败）+ 2 条 KILLED-by-build**；另有 1 条首轮 **SURVIVED**（M6），据此补测后杀死 —— 该过程本身是“测试有效性”的直接证据。

| # | 契约点 | 注入位置 | 注入内容 | 结果 | 备注 |
|---|---|---|---|---|---|
| M1 | pair get<0>/get<1>（#17/#19） | `include/cxx14/utility/utility.hpp:115` | `replace: __pair.first → __pair.second`（`__pair_get<0>::__get` 体） | `MUTATION KILLED-BY-BUILD` | 混合元素类型实例化导致返回类型不匹配（弱于断言，已由 M2/M8 覆盖断言面） |
| M2 | pair 非成员 swap（#14） | `include/cxx14/utility/utility.hpp:191` | `replace: __x.swap(__y) → __x.swap(__x)` | `MUTATION KILLED`（`UtilityPair.Swap` 等 2 个测试 FAIL） | 断言级 |
| M3 | integer_sequence 长度（#32/#38） | `include/cxx14/utility/index_sequence.hpp:143` | `replace: ::std::size_t, _Num → ::std::size_t, 0`（tuple_size 基类） | `MUTATION KILLED`（3 个 large 测试 FAIL） | 断言级 |
| M4 | seq_at 元素值（#37） | `include/cxx14/utility/index_sequence.hpp:210` | `replace: integral_constant_type::value → 0` | `MUTATION KILLED`（3 个测试 FAIL） | 断言级 |
| M5 | integer_sequence::size 成员（#32，audit 存活点） | `include/cxx14/utility/index_sequence.hpp:162` | `replace: tuple_size<_TL>::value → 0` | `MUTATION KILLED`（`WrappedSequence16384` 等 FAIL） | 断言级 |
| M6 | index_sequence_for 的 `__type`（#36，audit 存活点） | `include/cxx14/utility/index_sequence.hpp:200` | `replace: tuple_size<_TL>::value → 0`（仅 `__type` 行） | **首轮 SURVIVED → 补 `BothAliasNames` 用例后 KILLED-BY-BUILD** | 记录“存活→补测→杀死”闭环；`type` 行 M6' 同类 |
| M7 | exchange 自交换保护（#24） | `include/cxx14/move/move.hpp:996` | `flip-comparison: != → ==` | `MUTATION KILLED`（`OracleMatchesStd`/`ValueSemantics` FAIL） | 实现属 move 模块，临时注入后还原；跨模块契约证据 |
| M8 | pair 字典序比较（#20） | `include/cxx14/detail/container/pair.hpp:438` | `replace: __x.second < __y.second → __y.second < __x.second`（手工注入，工具禁 detail） | `MUTATION KILLED`（`OracleMatchesStd`/`Comparisons` FAIL） | 手工注入+`git checkout` 还原，`git status` 确认无残留 |
| M9 | make_pair reference_wrapper 解包（#21，BUG-006） | `include/cxx14/detail/container/pair.hpp:216-219` | `replace: typedef _Tp &__type → typedef reference_wrapper<_Tp> __type`（手工注入） | `MUTATION KILLED`（`OracleMatchesStd` 类型探测断言 FAIL） | 手工注入+还原；证明类型契约测试有效（同类变异会被旧测试漏掉） |

命令行（节选，完整输出见 `probe/utility-test/mutation_evidence.txt`）：
```bash
python3 tools/test_mutation_smoke.py --repo . --build-dir build-cov --module utility \
  --file include/cxx14/utility/index_sequence.hpp --line 143 \
  --kind replace --old "::std::size_t, _Num" --new "::std::size_t, 0"
# baseline PASS → MUTATION KILLED → restore OK
```

### 5.1 v8.3 签名变异红绿证据（探针有效性）

把 `pair::swap` 返回类型 `void` 临时改为 `int`：

```text
$ g++ -std=c++98 -I include -I tests -isystem third_party/googletest/include \
      -fsyntax-only tests/unit/utility/api_conformance_test.cpp
tests/unit/utility/api_conformance_test.cpp: In member function ‘...PairMemberSwap_Test...’:
tests/api_probe/conformance.hpp:77:9: error: invalid ‘static_cast’ from type
  ‘int (cxx14::pair<int,std::string>::*)(pair&)’ to type ‘void (...)(pair&)’
→ 红（rc=1）
$ git checkout -- include/cxx14/detail/container/pair.hpp && g++ ... → 绿（rc=0）
```

日志：`_review/gen/red-green-utility.log`。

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

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（2 个公开头 × 40 个接口/行为行；`grep` 枚举 `template`/`struct`/`inline` 无遗漏）
- [x] A 类等价验证；B 类边界/已知差异登记并测试；C/D 类有负向用例（#23 piecewise C、#40 rel_ops D）
- [x] 每契约簇有 gtest 断言（7 TU / 38 用例；无恒真、无运行时跳过、无 detail include —— `test_purity --gate` PASS）
- [x] oracle 双标准差分 4 组（pair/make_pair/exchange/index_sequence），已知差异 K1 双向核对
- [x] `tests/negative/utility/` 11 条负向用例，NEG-EXPECT 措辞无关（g++/clang++ 双编译器 PASS）
- [x] `coverage_report.py --module utility --gate` PASS（line 22/22=100%，branch 0/0；无数据头与结构性不可达已登记 §4/§6）
- [x] mutation 证据 9 条（7 断言级 KILLED + 2 构建级 KILLED；含 1 条 SURVIVED→补测→KILLED 闭环）
- [x] `ctest -L cxx14_module_utility` 7/7 PASS；`test_scope_matrix --gate` PASS；`test_purity --gate` PASS
- [x] 报告 `test-rewrite-utility.md`（git 历史归档）说明已覆盖/未覆盖（含理由）/边界/验证证据/两套覆盖率数字
