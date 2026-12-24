# tuple 模块测试契约（`<cxx14/tuple/tuple.hpp>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `tuple`（聚合头 `#include <cxx14/tuple/tuple.hpp>`） |
| 公开头文件 | `include/cxx14/tuple/tuple.hpp`（4572 行）；共 **1** 个公开头（排除 `detail/`；合计 4572 行） |
| 标准依据 | C++14 **[tuple]** 20.4：`[tuple]`/`[tuple.tuple]` 20.4.2.1（构造/赋值）、`[tuple.elem]` 20.4.2.6（`get`）、`[tuple.helper]` 20.4.2.5（`tuple_size`/`tuple_element`）、`[tuple.creation]` 20.4.2.4（`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`）、`[tuple.rel]` 20.4.2.7（比较六件套）、`[tuple.swap]` 20.4.2.8；`[func.require]`（INVOKE 无关）；`[tuple.apply]` 20.4.2.9 为 **C++17**（D 类）；`[tuple.cnstr]` 的 allocator-extended 构造为 C++11 uses_allocator（C 类）；`[variant]`/structured bindings 不涉及 |
| 参考实现 | GCC 6.4 libstdc++ `third_party/gcc-6.4/include/c++/6/tuple`（C++14 分支），逐段移植：`_Head_base`/`_Tuple_impl`/`tuple`/`tuple<>`/pair 接口/`__tuple_compare`/`tuple_cat` 45 重载 |
| 测试目录 | `tests/unit/tuple/`（14 个 TU / 92 个 TEST，含 1.1.9 新增 2-TU ODR 链接测试 `odr_link_test.cpp` + 辅助 TU `odr_link_test_tu2.cpp`）；`tests/cxx14/tuple/`（10 个测试 TU / 42 个 TEST，另 2 个辅助 TU；C++14 标准模式对拍；含 1.1.7 新增 `tuple_cxx14_final_test.cpp`、1.1.8 新增 `tuple_cxx14_attr_align_tls_test.cpp`、1.1.9 新增 2-TU ODR 链接测试 `tuple_cxx14_odr_link_test.cpp` + `_tu2.cpp`、**1.1.10 新增 `tuple_cxx14_attr_ctor_test.cpp` + 辅助 TU `tuple_cxx14_attr_ctor_test_tu2.cpp`**）；`tests/regression/tuple/`（4 个 TU / 15 个 TEST）；`tests/negative/tuple/`（30 条负向用例，含 1.1.7 新增 `neg_final_class_inheritance_rejected.cpp`、1.1.8 新增 2 条 `NEG-STD: c++14` 对齐/EBO 守卫、1.1.9 新增 2 条 `NEG-STD: c++14` 只读静态成员守卫、**1.1.10 新增 4 条 `NEG-STD: c++14` 默认构造约束/`{}` 旁路守卫**）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **1.1.10 模板 / 成员属性与默认构造参与约束交付（§15）**：契约 53 行（A 31 / B 19 / C 1 / D 2；1.1.10 新增 T1–T4 共 4 行：A 3 + B 1，及 K16 1 行 B）；公开头 4572 行（`tuple.hpp` +123/-9，4450→4572）；`tests/unit/tuple/` 14 个 TU / 92 TEST（含 1 个辅助 TU）；`tests/cxx14/tuple/` 10 个测试 TU / 42 TEST（另 2 个辅助 TU）；`tests/regression/tuple/` 4 个 TU / 15 TEST；负向 30 条；**P0 = 2**（P0-1 尾部 `__tuple_ctor_pass` 空类吸收 `{}`；P0-2 默认构造缺元素 `is_default_constructible`/隐式可默认构造参与约束）、**P1 = 0**、**B 新增 2 项**（T4：默认构造 noexcept/平凡性锁 GCC 6.4；K16：定长空源 `tuple_cat(t, {})` 载体近似）、**P2 = 3**（新 C++14 正测 5 TEST/2 TU、4 条 C++14 负向、契约/报告）；契约对账 `python3 tools/check_contract_refs.py --repo . --module tuple`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module tuple --gate` 输出为准。**历史 1.1.9（§14）**：契约 48 行（A 28 / B 17 / C 1 / D 2；K14–K15 共 2 条 B 类边界行）；1.1.9 复核 F1：`piecewise_construct_t` C++11+ 默认构造 `explicit piecewise_construct_t() = default`，`tuple_cxx14_odr_link_test.cpp` 先包含 tuple 后新增 2 个 `static_assert`（301 行）；公开头 4450 行；unit 14 TU / 92 TEST、cxx14 9 TU / 37 TEST、regression 4 TU / 15 TEST、负向 26 条。**历史 1.1.8（§13）**：契约 46 行（A 28 / B 15 / C 1 / D 2）、公开头 4440 行、unit 13 TU / 88 TEST、cxx14 8 TU / 33 TEST、负向 24 条。**历史 1.1.7（§12）**：契约 42 行（A 28 / B 11 / C 1 / D 2）、cxx14 7 TU / 28 TEST、负向 22 条 |
| 1.1.6 变更 | **P0**：292 处 `CXX14_DETAIL_CONSTEXPR`（291 处既有声明补标 + 1 处新增 `make_tuple` 转发 helper 的 `get`）、`make_tuple` 8 个元数体转发重写（`__make_tuple_forward`）、`ignore` 按 LWG 2773 补 `constexpr`（2 处）、`piecewise_construct_t`/`piecewise_construct` 常量化；新增 `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（5 TEST / 97 `static_assert`）；**B-1**：非平凡可复制类实参经 `tag`/move 载体不可常量求值（与 `move` 模块同源，排入 1.2.0 总收口评估）；详见 `docs/验证/1.1.6/tuple.md` |
| 1.1.7 变更 | **P0**：`__empty_not_final` 增 `!CXX14_DETAIL_IS_FINAL(_Tp)` 守卫（`tuple.hpp:884`；经 T0 `override_spec.hpp` 的 `CXX14_DETAIL_IS_FINAL`，C++11+ 走 `__is_final`，C++98/GCC<4.7 回退 0），修复用户 final 空类作 tuple 元素时的库头硬错误（`_Head_base<...,true>` 继承 final 类）；final 空元素按成员存储（不 EBO），非 final 空元素 EBO 不变；新增 `tests/cxx14/tuple/tuple_cxx14_final_test.cpp`（4 TEST）与 `tests/negative/tuple/neg_final_class_inheritance_rejected.cpp`（`NEG-STD: c++14`）；**B-2**：C++98 无 final 关键字（`CXX14_DETAIL_IS_FINAL` 回退 0 时 EBO 仍按非 final 处理）；tuple 无公开多态类/无 override 缺口/无内部 final 候选；详见 `docs/验证/1.1.7/tuple.md` |
| 1.1.8 变更 | 标准属性 / 对齐 / TLS 只读审计（`docs/验证/1.1.8/tuple.md`）：`include/cxx14/tuple/**` **未改**（1.1.6 constexpr 与 1.1.7 final EBO 修复保持）；标准属性零消费点（K12）、over-aligned/`operator new` 对齐边界（K11）、cv 空元素布局边界（K10）、TLS 载体边界（K13）登记为 B 类；新增 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`（5 TEST / 4 标记 K10–K13）与 2 条 C++14 负向（§3 #23–#24）；负向 22→24、cxx14 7 TU/28 TEST→8 TU/33 TEST、契约 42→46 行 |
| 1.1.9 变更 | 声明与链接 / ODR 复核（`docs/验证/1.1.9/tuple.md`，task-226）：**P0=0**（公开 API 2-TU ODR 探针 16/16 PASS：`tuple_size<tuple<...>>::value` 取址/`const&` 绑定与 `make_tuple`/`tie` 实例跨 TU 唯一）；**P1=1**（`BUG-TUPLE-010`：`cxx14::detail::__tuple_occurrences<...>::value` 两内部探针仅类内初始化、缺类外定义，直接 odr-use 8/8 LINKFAIL → 模块内补 2 条类外定义（`tuple.hpp` +10 行，4440→4450），修后 8/8 PASS；残留 B 边界 K14）；**P2=2**：新增 2-TU ODR 测试 2 组 4 TU（cxx14 `tuple_cxx14_odr_link_test.cpp` + `_tu2.cpp`、unit `odr_link_test.cpp` + `_tu2.cpp`；各 4 TEST / 20 标记）、2 条 `NEG-STD: c++14` 只读静态成员负向（§3 #25–#26）；契约 46→48 行（K14/K15）、unit 13→14 TU/88→92 TEST、cxx14 8→9 TU/33→37 TEST、负向 24→26；`__tuple_occurrences` 定义与 K14/K15 边界见 §14 |
| 1.1.10 变更 | 模板 / 成员属性与默认构造参与约束审查（`docs/验证/1.1.10/tuple.md`，task-246）：**P0-1** 尾部 `detail::__tuple_ctor_pass` 空类默认构造公开使 C++14 `{}` 被吸收（`tuple<int>(1, {})`、`tuple_cat(t1, t2, {})` 等）→ `explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass()`（`tuple.hpp:167-170`）；**P0-2** `tuple` 主模板默认构造缺 `_TC2` 式参与约束（`tuple<NoDef>`/`tuple<int&>` 假阳可默认构造；`tuple<ExplDef> t = {}` 非显式）→ `CXX14_TT_CXX11` 档双约束零参构造（`tuple.hpp:172-262` helper + `:2133-2150` ctor；隐式/显式两版，依赖 `_Dummy` 延迟 `enable_if`；C++98 档保持无约束，K7-B 保留 C++98 分档）；新增 `tests/cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp`（5 TEST，T1–T4）+ `_tu2.cpp`（辅助 TU），4 条 C++14 负向（§3 #27–#30）；契约 48→53 行（A31/B19/C1/D2；含 K16 空源 `tuple_cat(t, {})` B 边界）、公开头 4450→4572 行、cxx14 9→10 测试 TU/37→42 TEST（+2 辅助 TU）、负向 26→30；详见 §15 |

**A/B/C/D 计数**：A 类 31 行、B 类 19 行、C 类 1 行、D 类 2 行（共 53 行；其中 T1–T4 为 1.1.10 新增 4 行（A 3 + B 1）、K16 为 1.1.10 新增 B 类边界行 1 条、K10–K13 为 1.1.8 新增 B 类边界行 4 条、K14–K15 为 1.1.9 新增 B 类边界行 2 条；A/B 契约行 50 条）。

构建/验证命令：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -L cxx14_module_tuple
python3 tools/test_purity.py --repo .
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
| 1 | `cxx14::tuple<>`（0 元特化：默认/拷贝构造、拷贝赋值、成员 swap、比较） | A | `[tuple]` 20.4.2.1 | 空 tuple 尺寸 1；可默认/拷贝/赋值/交换/比较 | — | 不抛 | O(1) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, ZeroArityValueSemantics)` | `[x]` |
| 2 | `tuple<T0..T7=null_type>` 默认构造（0~8 元） | A | `[tuple.cnstr]` 20.4.2.1/1 | 元素值初始化（内建为 0）；空元素 EBO | **K7-B（R2 已定档 B，未修）**：默认构造不受 `is_default_constructible<Ti>` 约束（C++98 无法表达零参 ctor 的参与约束，见 §7.2 K7-B），`is_default_constructible<tuple<NoDef>>` 本库=1 / std=0 | 元素默认构造异常传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, DefaultAndElementwiseArities)` | `[x]` |
| 3 | `explicit tuple(const Types&...)` 逐元素构造 1~8 元 | A | `[tuple.cnstr]` 20.4.2.1/2 | 逐元素拷贝构造；`explicit` | 引用元素按引用绑定（`tuple<int&>`）；`tuple<T&>` 不能从右值绑定（负向） | 元素构造异常时已构造元素析构（基础保证） | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, DefaultAndElementwiseArities)` | `[x]` |
| 4 | 转发构造 `template<A0..A7> tuple(A0..A7)`（1~8 元；C++14 `_UElements&&...` 的 C++98 入口） | B | `[tuple.cnstr]` 20.4.2.1/3-5 | 实参经 `detail::tuple_forward` 归一：值/const 引用原样、`tag<X>` 载体保留移动入口；可隐式转换（1 元 `tuple<int> t = 1;` 合法） | B 类：形参为**按值**定长形参（C++98 无 forwarding reference），拷贝次数与 std 差异见 §2 已知差异 K5；元数不匹配必须硬错（负向 `neg_elementwise_ctor_not_implicit.cpp`）；**1~8 元转发构造已按 [tuple.cnstr] 加逐元素 `is_constructible` 参与约束（`HUNT-R2-E-02`，已修复 `c05a58a`，见 §7.2 K7；老编译器档为宽松近似 K7-A）** | 元素构造异常传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, ForwardingConstructorBoundary)` | `[x]` |
| 5 | 拷贝构造 / 拷贝赋值 | A | 20.4.2.1/6-7 | 逐元素拷贝；自赋值安全 | 引用元素拷贝后仍绑定同一对象 | 元素拷贝/赋值异常传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, CopyConstructionAndAssignment)` | `[x]` |
| 6 | 转换拷贝构造 / 转换拷贝赋值（同元数 1~8 元，元素可转换） | A | 20.4.2.1/8-11 | 逐元素隐式转换构造/赋值；元数不匹配硬错 | **C++14 条件 explicit 在 C++98 用「恒非 explicit」近似**（T-01/T-02，task-39 去 explicit）：`is_convertible` 为真的形态与 std 等价（`tuple<long> t = make_tuple(1);` 合法）；**仅显式可转换的元素形态不可用**（T-04，B 类边界见 §7.2 K6）；引用元素 + 不同值类型（`tuple<int&>` ← `tuple<int>` 等）；**K7（`HUNT-R2-E-02`，转换 copy/tag 构造与转换 copy/tag 赋值已修复 `c05a58a`）**：按 [tuple.cnstr]/8-19 加逐元素 `is_constructible`/`is_assignable` **SFINAE 参与约束**——现代编译器档 traits 与 std 对齐、SFINAE 分派同选路；老编译器档宽松近似（K7-A）、同型短路残留（K7-C）见 §7.2 | 转换/赋值异常传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, ConvertingCopyAndAssignment)` | `[x]` |
| 7 | `tuple(const tag<tuple>&)` / `operator=(const tag<tuple>&)`（C++14 移动构造/赋值的 C++98 载体） | B | 20.4.2.1/12-15 | `cxx14::move(t)` 转移元素；moved-from 源元素被搬空（本库契约明确源变 -1/空） | B 类：C++98 无右值引用，用 `tag<tuple>` 载体表达（与 `move` 模块同约定）；引用元素移动构造必须绑定原 referent（BUG-TUPLE-004） | 元素移动入口异常传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, TagMoveConstructors)` | `[x]` |
| 8 | 转换移动构造 / 转换移动赋值（2~8 元；1 元平凡） | A | 20.4.2.1/16-19 | 元素类型可转换时按移动语义构造/赋值（源被搬空） | BUG-TUPLE-005（7 处 `_M_tail` 取错类）、BUG-TUPLE-006（缺转换移动赋值） | 同 #7 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, ConvertingMoveConstructors)` | `[x]` |
| 9 | `tuple<T1,T2>` 的 pair 互操作（`tuple(const pair<U1,U2>&)`、`tuple(const tag<pair<U1,U2>>&)`、`operator=(const pair<U1,U2>&)`、`operator=(const tag<pair<...>>&)`） | A | `[tuple.cnstr]` 20.4.2.1/20-27（GCC 6.4 2 元偏特化接口） | pair → tuple 构造/赋值；元素可转换；pair 右值经 tag 载体；**拷贝初始化**（`tuple<int,double> t = make_pair(1,2.5);`） | BUG-TUPLE-008（修复前整族缺失）；**T-02（task-39）去 explicit：pair→tuple 拷贝初始化恢复 C++14 语义**；`tie(...) = make_pair(...)` 可用；**K7（已修复 `c05a58a`）**：pair copy/tag 构造与 pair copy/tag 赋值已加 `is_constructible`/`is_assignable` 参与约束（`is_constructible<tuple<int,int>, pair<int*,int*>>` 现代档与 std 同为 0）；**R2-E-01（已修复 `c05a58a`）**：pair 引用元素经 tag 载体转 tuple 引用元素绑定原 referent 并可写穿（`tuple<int&,int&> t(cxx14::move(pair<int&,int&>))`、`make_pair(ref(x),ref(y))` 族可用）；回归 `tests/regression/tuple/hunt_r2_e_01_test.cpp`（`TupleRegression.HuntR2E01PairRefElementsBindAndWriteThrough` / `...MakePairRefToTupleRef` / `...MixedRefAndConstRefElements` / `...PairCopyCtorRefElementsStillWork` / `...ValuePairTagCtorStillWorks`） | 元素构造/赋值异常传播 | O(1) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, PairInteroperability)` | `[x]` |
| 10 | `get<I>(tuple&)` / `get<I>(const tuple&)` / `get<I>(const tag<tuple>&)`（I = 0..7） | A | `[tuple.elem]` 20.4.2.6/1-3 | 返回 `tuple_element<I>::type&` / `const&` / 左值（右值形态以 tag 载体返回元素左值，调用点再 move） | I 越界硬错（`neg_get_index_out_of_bounds.cpp`、`neg_get_empty_tuple.cpp`）；引用元素返回引用身份 | `throw()` | O(1) | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, GetByIndexLvalueConstAndTag)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 11 | `get<T>(tuple&)` / `get<T>(const tuple&)`（按类型取元素） | A | `[tuple.elem]` 20.4.2.6/4-5 | 返回唯一该类型元素的引用 | **已修复（TB-TUPLE-01，`6dfe26a`）**：`__tuple_occurrences` 计数 + `__tuple_get_enable` 返回类型 SFINAE 要求“恰出现一次”；重复类型 `get<int>(tuple<int,int>)` 编译期拒绝（std 同），缺失类型仍硬错（`neg_get_type_missing.cpp`）；负向 `neg_get_type_ambiguous.cpp` 绿 | `throw()` | O(1) | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, GetByType)` | `[x]` |
| 12 | `cxx14::tuple_size<tuple<...>>`（含 cv 特化，经 variadic 模块） | A | `[tuple.helper]` 20.4.2.5/1-2 | 元数 = 0..8；cv 形式同值 | — | 编译期 | 编译期 | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)`、`...ConstReferenceBindingsLinkToSingleDefinition`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 3 TEST | `[x]` |
| 13 | `cxx14::tuple_element<I, tuple<...>>`（含 cv/引用保留） | A | `[tuple.helper]` 20.4.2.5/3-4 | 第 I 个元素类型；引用元素保留引用；cv 形式加 cv | I 越界硬错（负向 `neg_tuple_element_out_of_bounds.cpp`） | 编译期 | 编译期 | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`；`unit/tuple/odr_link_test.cpp` 同名 1 TEST | `[x]` |
| 14 | `cxx14::make_tuple(a0..a7)` 0~8 元 | A | `[tuple.creation]` 20.4.2.4/1-3 | 结果元素 `decay`：引用→值、数组/字符串字面量→`T*`/`const T*`（**保留数组元素 const**）、`tag<X>`→`X`（移动）、**`reference_wrapper<X>`→`X&`**（T-03，task-39 补 `__decay_and_strip` 特化） | BUG-TUPLE-002（`const _M0&` 形参丢数组 const → 编译失败/错类型）；>8 元硬错（负向 `neg_make_tuple_arity9.cpp`）；**T-03 修复前 `make_tuple(ref(x))` 误得 `tuple<reference_wrapper<int>>`** | 元素构造异常传播 | O(n) | `unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, MakeTupleArities)`；`unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, MakeTupleDecayArraysLiteralsAndReferenceWrapper)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`；`unit/tuple/odr_link_test.cpp` 同名 1 TEST | `[x]` |
| 15 | `cxx14::tie(a0..a7)` 0~8 元 | A | `[tuple.creation]` 20.4.2.4/4 | 返回 `tuple<T0&..T7&>`；赋值写穿实参；支持 `ignore` 占位与跨值类型赋值 | 0 元 `tie()` 返回 `tuple<>` | 赋值异常传播 | O(n) | `unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, TieAritiesAndAssignment)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`；`unit/tuple/odr_link_test.cpp` 同名 1 TEST | `[x]` |
| 16 | `cxx14::ignore`（`_Swallow_assign` 常量） | A | `[tuple.creation]` 20.4.2.4/5-6 | 任意右值可赋给 ignore 且无副作用；可作 tie 占位 | — | 不抛 | O(1) | `unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, IgnorePlaceholder)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST | `[x]` |
| 17 | `cxx14::forward_as_tuple(a0..a7)` 0~8 元 | B | `[tuple.creation]` 20.4.2.4/7 | 返回 `tuple<T&...>` 转发引用 | **B 类**：C++14 std 为 `tuple<T&&...>`（值类别保留），C++98 无右值引用 → 实参必须左值；右值实参硬错（负向 `neg_forward_as_tuple_rvalue.cpp`，已知差异 K1） | 不抛 | O(n) | `unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, ForwardAsTuple)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`；`unit/tuple/odr_link_test.cpp` 同名 1 TEST | `[x]` |
| 18 | `cxx14::tuple_cat(t0[,t1])`（0~8 元单源、双源和 ≤ 8；**54 组合矩阵**） | A | `[tuple.creation]` 20.4.2.4/8-10 | 结果元素类型 = 源 tuple 的 `tuple_element`（**不 decay**：引用/顶层 const 保留，写结果即写源）；空源合法 | BUG-TUPLE-001（decay 丢失引用/const）、BUG-TUPLE-007（空源 10 重载缺失）；3 源/总元数 9 硬错（负向 `neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp`）；右值源 C++98 不可表达（负向 `neg_tuple_cat_rvalue_source.cpp`，已知差异 K2） | 元素构造异常传播 | O(n) | `unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, SingleSourceArities)`；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, EmptyFirstSource)`；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, NonEmptySourcePairs)`；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, EmptySecondSource)`；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, KeepsReferenceAndConstElementTypes)`；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, EmptySourcesAndMixedValueTypes)` | `[x]` |
| 19 | 成员 `swap(tuple&)`（0~8 元） | A | `[tuple.swap]` 20.4.2.8 | 逐元素交换；引用元素交换被引用对象值；自交换安全 | BUG-TUPLE-003（ADL 定制 swap 必须被调用；move-only 元素可 swap） | 元素 swap 异常传播 | O(n) | `unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, MemberSwapArities)`；`unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, AdlCustomSwap)`；`unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, ReferenceElementSwap)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST | `[x]` |
| 20 | 自由 `swap(tuple&, tuple&)` | A | `[tuple.swap]` 20.4.2.8/2 | 调成员 swap；可被 ADL 找到 | 0~8 元 | 同 #19 | O(n) | `unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, FreeSwapArities)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST | `[x]` |
| 21 | 比较六件套 `== != < <= > >=`（tuple × tuple，0~8 元） | A | `[tuple.rel]` 20.4.2.7 | 逐元素字典序；短路（第 k 个元素决定后不再比较后续） | 嵌套自定义类型（`operator<`/`operator==`）；元素比较抛异常正确透传 | 元素比较异常传播 | O(n) | `unit/tuple/tuple_compare_test.cpp:TEST(TupleCompare, SixOperatorsAllArities)`；`unit/tuple/tuple_compare_test.cpp:TEST(TupleCompare, HeterogeneousSameArityComparison)`；`unit/tuple/tuple_compare_test.cpp:TEST(TupleCompare, NestedAndCustomTypes)`；`unit/tuple/tuple_compare_test.cpp:TEST(TupleCompare, ThrowingComparisonPropagates)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST | `[x]` |
| 22 | 布局 / EBO（空元素、同类型空元素地址互异、嵌套 tuple、1.1.7 final 空元素） | A | `[tuple]` 20.4.2（可观察布局） | 空 tuple 尺寸 1；空元素 EBO（`tuple<Empty,int>` == sizeof(int)）；同类型空元素地址互异（GCC 2 字节）；`sizeof(tuple<tuple<>,int>) == sizeof(int)`；**1.1.7**：final 空元素不参与 EBO（按成员存储；`tuple<FinalEmpty,int>` 尺寸 > sizeof(int)），非 final 空元素 EBO 不变 | BUG-TUPLE-009（空 tuple 元素 EBO）；MSVC 传统布局对同类型空基址合并（1 字节，平台已知差异 K4）；跨平台测试只断可移植 EBO 形态（空 tuple 尺寸、空元素 EBO、嵌套空 tuple EBO），「同类型空元素地址互异」属 GNU/Itanium 布局细节，不在跨平台测试硬断言（见 §7.2 K4）；**1.1.7 补**：final 空元素不 EBO（`CXX14_DETAIL_IS_FINAL` 守卫，B-2/K9：C++98 无 final 关键字，回退 0 时仍按非 final 处理；不写具体字节数、不拿宿主 std 布局字节数当基准） | — | — | `unit/tuple/tuple_layout_test.cpp:TEST(TupleLayout, EmptyTupleSize)`；`unit/tuple/tuple_layout_test.cpp:TEST(TupleLayout, EmptyElementEbo)`；`unit/tuple/tuple_layout_test.cpp:TEST(TupleLayout, NestedEmptyTupleEbo)`；`unit/tuple/tuple_layout_test.cpp:TEST(TupleLayout, SameTypeEmptyElementsAreUsable)`；`unit/tuple/tuple_layout_test.cpp:TEST(TupleLayout, NestedTupleComposition)`；`cxx14/tuple/tuple_cxx14_final_test.cpp:TEST(TupleCxx14Final, FinalEmptyElementsDisableEbo)`；`cxx14/tuple/tuple_cxx14_final_test.cpp:TEST(TupleCxx14Final, FinalElementPositionsCopyAndAssign)` | `[x]` |
| 23 | 引用元素 `tuple<T&...>` | A | `[tuple]` 20.4.2.1 | `get` 返回引用身份；拷贝/移动构造绑定原 referent；赋值写穿 | BUG-TUPLE-004（引用元素移动构造） | 不抛 | O(n) | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, ReferenceElementIdentity)` | `[x]` |
| 24 | `const` 元素 `tuple<const T...>` | A | `[tuple]` 20.4.2.1 | 元素只读；`get` 返回 `const T&`；`tuple_element` 保留 const | — | 不抛 | O(1) | `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, ConstElement)` | `[x]` |
| 25 | move-only 元素（仅 tag 移动入口） | B | `[tuple]` + 本库 `tag` 移动约定 | `tuple<MoveOnly>` 可构造/移动/赋值/swap | B 类：C++14 std 接受 `T&&` 构造，本库用 `tag<T>` 载体（语义等价、语法不同） | 不抛 | O(n) | `unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, MoveOnlyElements)` | `[x]` |
| 26 | 构造异常安全（元素构造抛出时已构造元素析构） | A | `[tuple]` 20.4.2.1（基础异常保证） | 第 k 个元素构造抛异常 → 已构造的 0..k-1 元素全部析构，不泄漏 | 两种抛出位置（尾基类/头基类）都验证 | 异常原样传播 | O(n) | `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, ExceptionSafetyDestroysConstructedElements)` | `[x]` |
| 27 | pair 的 tuple 接口（`tuple_size<pair>`/`tuple_element<pair>`/`get(pair)`/`swap(pair)`，经 utility 模块聚合头可达） | A | `[tuple.helper]` 20.4.2.5（pair 特化）+ utility 模块契约 | pair 可作为 2 元 tuple 接口使用；`get` 可写 | 属 utility 模块实现，tuple 侧只保证聚合可达性与互操作（BUG-TUPLE-008 关联） | 不抛 | O(1) | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, PairTupleInterface)` | `[x]` |
| 28 | `cxx14::piecewise_construct_t` / `piecewise_construct`（类型可见性） | B | `[pair.piecewise]`（utility 模块） | 类型与常量对象可见、可作标签构造 | **B 类**：pair 的 piecewise 构造属 utility 模块边界，tuple 侧只保证类型可见；**1.1.9 F1**：C++11+ 默认构造 `explicit piecewise_construct_t() = default` 平凡（与 utility 同一宏守卫与定义，先包含 tuple 亦成立，测试先包含 tuple 断言锁定）；`tuple` piecewise 构造不存在（负向 `neg_piecewise_pair_ctor_not_provided.cpp`） | 不抛 | O(1) | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, PiecewiseConstructTypeVisible)`；2-TU ODR：`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST | `[x]` |
| 29 | 公开命名空间内的实现辅助名（`tuple_param/tuple_ref/tuple_cref/tuple_trim/tuple_trim_tail/tuple_types/tuple_arity/tuple_sublist/tuple_impl_at/tuple_forward/tuple_move_marker/tuple_swap_impl/tuple_swap_one/_Head_base/_Tuple_impl/__tuple_compare`） | B | 无（GCC 内部名公开化） | 语义同 GCC 6.4 内部设施；被 tuple 公开面使用 | B 类：位于 `cxx14` 命名空间但属**实现的公开可见名**，不承诺跨版本稳定（文档化）；测试只通过 tuple 公开行为间接覆盖（覆盖率计入公开头分母） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, ImplementationHelpersReachedThroughPublicBehavior)` | `[x]` |
| 30 | allocator-extended 构造（`tuple(allocator_arg_t, Alloc, ...)` / uses_allocator 分派） | **C** | `[tuple.cnstr]` C++11 uses_allocator 设施 | C++11/14 标准有；本 C++98 移植**不提供**（头注释“本轮跳过并在矩阵记录”） | C 类：C++98 无 `allocator_arg_t`/uses_allocator 构造语义 | — | — | 负向 `neg_allocator_extended_ctor_not_provided.cpp` | `[x]` |
| 31 | `cxx14::apply(f, tuple)` | **D** | `[tuple.apply]` 20.4.2.9（C++17） | C++17 接口；C++14/GCC 6.4 无 | D 类：不提供（docs/API分析/16-tuple.md 明确） | — | — | 负向 `neg_apply_not_provided.cpp` | `[x]` |
| 32 | `initializer_list` 构造（`tuple<int> t = {1}`） | **D** | `[tuple.cnstr]` C++11 initializer_list 段 | C++11 设施 | D 类：C++98 侧不提供 | — | — | 负向 `neg_initializer_list_ctor_not_provided.cpp` | `[x]` |
| 33 | 元数 > 8（`tuple<int×9>`、`make_tuple(9 实参)`） | **B** | [tuple] 变参上限（本库 0~8） | 9 元起硬错 | B 类：变参 0~8 上限（docs/API分析/16-tuple.md 矩阵记录） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, ArityEightIsSupportedMaximum)` | `[x]` |
| 34 | `tuple_cat` > 2 个源 / 总元数 > 8 | **B** | [tuple.creation] 20.4.2.4/8-10（本库限 2 源） | 硬错 | B 类：源数上限 2、总元数上限 8 | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, TupleCatSourceAndArityLimits)` | `[x]` |
| 35 | `forward_as_tuple(右值)` | **B** | [tuple.creation] 20.4.2.4/7 | std C++14 返回 `tuple<T&&>`；本库形参 `T&` 拒绝右值 | B 类：C++98 无右值引用（已知差异 K1） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, ForwardAsTupleLvalueOnly)` | `[x]` |
| 36 | `tuple_cat(右值源)`（`tuple_cat(move(t))`） | **B** | [tuple.creation] 20.4.2.4/8-10 | std C++14 保留 `T&&` 元素；本库无 tag 载体重载 | B 类：C++98 无右值引用（已知差异 K2） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, TupleCatLvalueSources)` | `[x]` |
| 37 | `get<T>(tag<tuple>)`（右值 tuple 按类型取） | **B** | [tuple.elem] 20.4.2.6/4（C++14 右值形态） | std C++14 有 `get<T>(tuple&&)`；本库未提供 | B 类：文档化边界（用 `get<I>` + move 表达） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, GetTypeLvalueForm)` | `[x]` |
| 38 | `tuple<void>` / 元素为 `void` | **A**（约束） | [tuple] 元素须可存储 | 必须硬错 | — | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, ElementTypesMustBeStorable)` | `[x]` |
| 39 | `tuple<int&>` 从右值构造 | **A**（约束） | 引用绑定规则 | 非 const 左值引用不能绑定临时量 → 硬错 | — | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, ReferenceElementBindsLvalue)` | `[x]` |
| 40 | 隐式构造元数不匹配（`tuple<int,int> t = 1;`） | **A**（约束） | [tuple.cnstr] | 硬错 | 1 元隐式构造合法（#4 正向） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, SingleElementImplicitConstruction)` | `[x]` |
| 41 | `get<T>` 唯一性（恰出现一次） | **A（已修复）** | [tuple.elem] 20.4.2.6/4 | T 必须恰出现一次，否则编译期错误 | **TB-TUPLE-01 已修（`6dfe26a`）**：`__tuple_occurrences` 计数 + 返回类型 enable_if，重复类型编译期拒绝（std 同为编译期错误） | — | — | `unit/tuple/tuple_boundary_test.cpp:TEST(TupleBoundary, GetTypeRequiresUniqueOccurrence)` | `[x]` |
| 42 | 比较短路语义（第 k 元素决定后不再比较） | A | [tuple.rel] 20.4.2.7 | 计数元素验证只比较必要次数 | — | — | O(n) | `unit/tuple/tuple_compare_test.cpp:TEST(TupleCompare, ShortCircuitSemantics)` | `[x]` |
| K10 | cv 空元素 `tuple<const Empty,int>` / `tuple<volatile Empty,int>` 布局 | **B** | `[tuple]` 20.4.2.1 + `[meta.unary.prop]` | 类型/traits 可实例化；const 空元素 tuple 可构造、`get`、比较；本库按成员存储（不 EBO） | **B/K10 边界**：cv 空类不能作 GCC 6.4 `_Head_base<...,true>` 的基类（源码对照：`_Head_base<Idx,_Head,true> : public _Head` 无 cv 排除）；本库将 cv 空元素按成员存储（只断 `sizeof(tuple<const Empty,int>) > sizeof(int)` 可移植形态，不写具体字节数、不拿宿主 std 布局当基准）；`tuple<volatile Empty,int>` 类型/尺寸/`tuple_element` 可用，逐元素构造因 C++14 `[tuple.cnstr]` 前置条件 `is_copy_constructible<volatile E>` 不成立被 SFINAE 拒绝（不硬错） | 构造/比较异常传播 | O(n) | `cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp:TEST(TupleCxx14AttrAlignTls, EboAndCvEmptyBoundary)` | `[x]` |
| K11 | over-aligned 元素对齐（`alignas(16/32/64)`）与 `operator new` 边界 | **B** | `[basic.align]` / `[expr.new]` / `[tuple]` 20.4.2 | 元素对齐自然传递到 tuple：`alignof(tuple<AlignedN,int>) == N`、`sizeof` 为 N 的倍数、多元素取最大；栈/数组/`alignas` 缓冲 placement new 满足；自然对齐 tuple 普通堆分配满足 | **B/K11 边界**：C++14 无 aligned-new（`operator new(size_t, align_val_t)` 为 C++17）；over-aligned tuple 普通 `operator new` 仅保证 `max_align_t`（g++ 严格档报 `-Waligned-new=`，`-Werror` 编译失败；clang++ 无告警但仅偶然对齐、非库保证），库不伪造/不提供 aligned `operator new`；`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 tuple 公开头 0 使用 | 分配异常传播 | O(n) | `cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp:TEST(TupleCxx14AttrAlignTls, OverAlignedTupleLayoutAndPlacement)`、`...StdOracleParityForOverAlignedAndEbo)`；负向 `neg_tuple_overaligned_not_weakened.cpp`（§3 #23） | `[x]` |
| K12 | 标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）公开消费点 | **B** | `[dcl.attr.noreturn]` / `[dcl.attr.deprecated]` / `[dcl.attr.depend]` | 公开头 0 消费点；tuple 公开 API 全为正常返回的值/平凡操作（无 noreturn 声明点）、无 deprecated 公开名、无 `memory_order_consume`/依赖顺序消费点 | **B/K12 边界**：标准属性在 tuple 无适用项（不伪造可选设施）；T0 `attributes.hpp` 将 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN` 在 C++14 映射标准拼写（平台层消费、tuple 不引用内部宏）；`-Werror` 完整消费公开面作编译期哨兵（误加 `[[deprecated]]`/`[[noreturn]]` 将编译失败） | — | — | `cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp:TEST(TupleCxx14AttrAlignTls, StandardAttributeSurfaceIsClean)` | `[x]` |
| K13 | TLS 公开 API 与内部载体边界 | **B** | `[basic.stc.thread]` / `[dcl.stc]` | 标准 tuple 无 TLS 公开 API；模块内 0 个 `thread_local`/`__thread`/内部 TLS 载体；C++11+ 用户可 `thread_local cxx14::tuple<...>` 自建每线程独立实例；C++98 无 `thread_local` | **B/K13 边界**：库不新增公开 TLS API（无缺口——标准无此接口）；用户 `thread_local cxx14::tuple<int,long long>` 每线程状态独立、地址互异、对齐满足（新 TU 实测）；C++98 无 `thread_local`，不伪造载体 | — | — | `cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp:TEST(TupleCxx14AttrAlignTls, TlsPerThreadTupleIndependence)` | `[x]` |
| K14 | 公开静态数据成员 / 函数模板实例 ODR 与内部探针 `__tuple_occurrences::value` 类外定义（`BUG-TUPLE-010`） | **B** | `[basic.def.odr]` / `[tuple.helper]` 20.4.2.5 | `tuple_size<tuple<...>>::value`（含 cv 转发）落到 `type_traits.hpp` 的 `integral_constant<T,V>::value` 唯一类外定义实体；`make_tuple`/`tie` 等函数模板实例 inline 外部链接跨 TU 唯一；内部探针 `__tuple_occurrences<null_type,_Tp>::value` 与 `<typelist<_H,_Tail>,_Tp>::value` 补类外定义后可 odr-use（直接取址/`const&` 绑定） | **B/K14 边界**：内部探针位于 `cxx14::detail` 不属公开契约面（R14 禁止测试引用，仓库内以公开 2-TU 测试 + 外部探针锁定；链接期负向不可表达）；MSVC 分支与旧工具链未实机；GCC 6.4 `tuple_size` 经 `integral_constant` 载体（源码对照） | — | — | `cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)`、`...ConstReferenceBindingsLinkToSingleDefinition`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 3 TEST；`cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)` | `[x]` |
| K15 | `ignore` / `piecewise_construct` 内部链接（TU-local）边界 | **B** | `[tuple.creation]` 20.4.2.4/5-6 + `[basic.link]` | `static CXX14_DETAIL_CONSTEXPR const` 命名空间作用域常量对象每 TU 一份（C++14 无 inline variable；GCC 6.4 `const _Swallow_assign ignore{};`（`tuple:1564`）/`piecewise_construct`（`bits/stl_pair.h:79`）同为内部链接）；同 TU 值/类型/身份可用 | **B/K15 边界**：跨 TU 地址不同是标准强制可观察语义（宿主 `std::ignore`/`std::piecewise_construct` 探针同形 `ignore_same_tu=0 piecewise_same_tu=0`），2-TU 测试只断“每 TU 独立”可移植形态、不承诺跨 TU 同一地址；用户不得取地址跨 TU 比较 | — | — | `cxx14/tuple/tuple_cxx14_odr_link_test.cpp:TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)`、`...DistinctEntitiesAndInternalLinkageObjectsStayDistinct`；`unit/tuple/odr_link_test.cpp` 同名 2 TEST；负向 §3 #26 | `[x]` |
| T1 | `tuple` 主模板默认构造参与约束（C++14 `_TC2` 等价；`CXX14_TT_CXX11` 档） | **A** | `[tuple.cnstr]` 20.4.2.1/1-2；`[meta.unary.prop]` | 零参构造仅在全部元素 `is_default_constructible` 时参与：`tuple<NoDef>`/`tuple<NoDef,int>`/`tuple<int&>`/`tuple<const int&>` 不可默认构造（`is_default_constructible`=0）；`tuple<int>`/`tuple<ImplDef>`/`tuple<ExplDef>`/`tuple<int,ImplDef>`/`tuple<>`=1；整体显式性按「有元素显式」分流（见 T2）；修复前 `tuple<NoDef>`/`tuple<int&>` 假阳（P0-2） | **B/T4 边界**：默认构造 noexcept/平凡性锁 GCC 6.4（`is_trivially_default_constructible<tuple<int>>`=1、`is_nothrow_default_constructible<tuple<int>>`=0；宿主 std C++17 起变 1，不写等值）；**C++98 档保留 K7-B 无约束默认构造**（`is_default_constructible<tuple<NoDef>>`=1/0，`_TC2` 依赖 C++11 函数模板默认模板实参/`__is_default_constructible`，B 分档不修） | — | O(1) | `cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp:TEST(TupleCxx14AttrCtor, DefaultConstructibilityConstraintsMatchStd)`、`...DefaultCtorNoexceptAndTrivialityLockGcc64`、`...DefaultCtorConstraintsAndImplicitConversionAcrossTUs`；负向 §3 #28 | `[x]` |
| T2 | 全元素显式可默认构造时零参构造为 `explicit`（GCC 6.4 `tuple:582-598`） | **A** | `[tuple.cnstr]` 20.4.2.1/1-2；`[over.match.list]` | `tuple<ExplDef> t;`、`tuple<ExplDef>{}`（直接初始化）可用；`tuple<ExplDef> t = {};`（复制列表初始化）被拒；`tuple<ExplDef,ImplDef>`、`tuple<ImplDef,ExplDef>` 同；混合 `ExplDef` 使整体显式；`tuple<ImplDef>` 零参构造非显式（`= {}` 可用） | — | — | O(1) | `cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp:TEST(TupleCxx14AttrCtor, ExplicitDefaultCtorIsDirectInitOnly)`、`...DefaultCtorConstraintsAndImplicitConversionAcrossTUs`；负向 §3 #30 | `[x]` |
| T3 | 尾部 `detail::__tuple_ctor_pass` 形参零参构造显式（P0-1）：阻断 `{}` 被尾部默认实参吸收 | **A** | `[tuple.cnstr]` 20.4.2.1；`[over.match.list]`/默认实参可观察语义（GCC 6.4 `tuple:572-576` `__tuple_ctor_pass` 零参非公开默认实参） | 8 元内直接/隐式构造与 `tuple_cat` 尾部 pass 默认实参不能再由 `{}` 填充：`tuple<int>(1, {})`、`tuple<int,int>(1,2,{})`、`tuple_cat(t1,t2,{})` 均被拒；合法 `tuple<int>(1)`、8 元构造、`tuple_cat(t)`/`tuple_cat(t1,t2)`/`tuple_cat(t1, tuple<>())` 保持可用；修复前空类默认构造公开使 `{}` 静默吸收（P0-1） | **B/K16 边界**：空源第二参数为重载 `const tuple<>&` 具体形参，`tuple_cat(t, {})` 以 `{}` 绑定空源仍可用（显式 `tuple_cat(t, tuple<>())` 两侧可；见 K16） | — | O(1)/O(n) | `cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp:TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)`；负向 §3 #27/#29 | `[x]` |
| T4 | 默认构造 noexcept / 平凡性与隐式转换约束对齐 GCC 6.4（1.1.10 新 B 边界） | **B** | `[tuple.cnstr]` 20.4.2.1/1-2；`[meta.unary.prop]`（平凡性/noexcept 为实现定义细节） | `is_trivially_default_constructible<tuple<int>>`=1、`is_nothrow_default_constructible<tuple<int>>`=0、`is_trivially_default_constructible<tuple<ImplDef>>`=0（`ImplDef` 用户提供 ctor）；对 `tuple<int,long>` 同；与 GCC 6.4 零参 ctor 用户提供、未标 `noexcept` 一致 | **B/T4 边界**：GCC 6.4 仅源码对照未实机；宿主 std C++17 后 `tuple<int>` 非抛/平凡 trait 变 1（`is_nothrow_default_constructible`、`is_trivially_default_constructible`），不写 std 等值断言；C++98 档同 K7-B | 不抛（初值构造本身） | O(1) | `cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp:TEST(TupleCxx14AttrCtor, DefaultCtorNoexceptAndTrivialityLockGcc64)`、`...DefaultCtorConstraintsAndImplicitConversionAcrossTUs` | `[x]` |
| K16 | 定长空源 `tuple_cat(t, {})` 载体边界（1.1.10 新 B 边界） | **B** | `[tuple.creation]` 20.4.2.4/3-4；`[over.match.list]` | 本库 `tuple_cat` 为 0–8 元定长重载，第二源为空 tuple 的 10 个重载取具体 `const tuple<>&`，`{}` 可绑定 → `tuple_cat(t, {})` 可用且结果等于 `tuple_cat(t, tuple<>())`；C++14 std/GCC 6.4 变参 `_Tpls&&...` 无法从 `{}` 推导 → `tuple_cat(t, {})`、`tuple_cat(t1,t2,{})` 均硬错（显式 `tuple_cat(t, tuple<>())` 合法） | **B/K16 边界**：`{}` 是显式空 tuple 源的口语化载体；C++98 定长重载/变参载体近似，不为 `{}` 改签名、不修；`tuple_cat(t1,t2,{})` 属尾部 pass 旁路，已由 P0-1 拒绝（§3 #29） | 依元素 | O(n+m) | `cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp:TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)`（正锁 `tuple_cat(t1,{})` 可用）；负向 §3 #29 | `[x]` |


## 2. oracle 双标准差分清单


## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/tuple/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module tuple`）。

## 3. 负向测试清单（30 条；30 PASS）

运行：`python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++` / `--cxx clang++` → `小结：30 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）`（1.1.10 实测两编译器各 30/30 PASS；1.1.9 历史 26/26；1.1.8 历史 24/24）。

| # | 契约点 | 用例文件（`tests/negative/tuple/`） | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | `get<I>` I 越界 | `neg_get_index_out_of_bounds.cpp` | `no matching function\|static assertion\|...` | 编译失败 |
| 2 | `tuple_element` I 越界 | `neg_tuple_element_out_of_bounds.cpp` | `no type named\|static assertion\|...` | 编译失败 |
| 3 | 空 tuple `get<0>` | `neg_get_empty_tuple.cpp` | `no matching function\|static assertion\|...` | 编译失败 |
| 4 | `get<T>` 类型缺失 | `neg_get_type_missing.cpp` | `no matching function\|no type named\|...` | 编译失败 |
| 5 | **`get<T>` 类型重复（歧义）** | `neg_get_type_ambiguous.cpp` | `no matching function\|static assertion\|ambiguous\|...` | 编译失败（TB-TUPLE-01 已修，用例 PASS） |
| 6 | 元数 9 | `neg_arity9_tuple.cpp` | `wrong number of template arguments\|...` | 编译失败 |
| 7 | `make_tuple` 9 实参 | `neg_make_tuple_arity9.cpp` | `no matching function\|...` | 编译失败 |
| 8 | `tuple_cat` 3 源 | `neg_tuple_cat_three_sources.cpp` | `no matching function\|...` | 编译失败 |
| 9 | `tuple_cat` 总元数 9 | `neg_tuple_cat_total_arity9.cpp` | `no matching function\|...` | 编译失败 |
| 10 | `apply` 不提供（D） | `neg_apply_not_provided.cpp` | `is not a member\|has not been declared\|...` | 编译失败 |
| 11 | `forward_as_tuple` 右值（K1） | `neg_forward_as_tuple_rvalue.cpp` | `cannot bind non-const lvalue reference\|...` | 编译失败 |
| 12 | `tuple_cat` 右值源（K2） | `neg_tuple_cat_rvalue_source.cpp` | `no matching function\|cannot bind non-const lvalue reference` | 编译失败 |
| 13 | allocator-extended 构造（C） | `neg_allocator_extended_ctor_not_provided.cpp` | `no matching function\|no member named\|cannot convert` | 编译失败 |
| 14 | 隐式构造元数不匹配 | `neg_elementwise_ctor_not_implicit.cpp` | `cannot convert\|conversion from\|no matching function\|...`（R2 增补 `conversion from`：转发构造改按元数 SFINAE 移除后 GCC 诊断措辞变化，规格不变） | 编译失败 |
| 15 | `tuple<int&>` 右值绑定 | `neg_reference_element_from_rvalue.cpp` | `cannot bind non-const lvalue reference\|...` | 编译失败 |
| 16 | `tuple<void>` | `neg_void_element.cpp` | `forming reference to void\|...` | 编译失败 |
| 17 | initializer_list 构造（D） | `neg_initializer_list_ctor_not_provided.cpp` | `must be initialized by constructor\|...` | 编译失败 |
| 18 | pair piecewise 构造（B/D） | `neg_piecewise_pair_ctor_not_provided.cpp` | `no matching function\|no viable` | 编译失败 |
| 19 | `get<T>(tag<tuple>)`（K3） | `neg_get_type_on_tag_tuple_not_provided.cpp` | `no matching function\|no type named` | 编译失败 |
| 20 | 仅显式可转换元素的转换构造（T-04/K6，B 类边界） | `neg_tuple_explicit_element_ctor_not_provided.cpp` | `no matching function\|no known conversion\|not a function` | 编译失败 |
| 21 | 比较元数不匹配（`[tuple.rel]`，A 类约束） | `neg_compare_arity_mismatch.cpp` | `no match\|no matching function\|static assertion\|ambiguous\|not a function template\|invalid operands` | 编译失败 |
| 22 | 1.1.7：final 类不可作基类（C++14 语言语义；与 tuple EBO `__is_final` 守卫同源） | `neg_final_class_inheritance_rejected.cpp`（`NEG-STD: c++14`） | `cannot derive from .final.\|is marked .final.` | 编译失败（C++14 档；T0/T1 机制） |
| 23 | 1.1.8 对齐（K11）：tuple 必须保留 over-aligned 元素对齐（alignas(32)）；弱化即断言失败 | `neg_tuple_overaligned_not_weakened.cpp`（`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 24 | 1.1.8 对齐回退守卫（K9/K11）：非 final 空元素 EBO 保持（`sizeof(tuple<Empty,int>) <= sizeof(int)`）；退化即断言失败 | `neg_tuple_ebo_regressed.cpp`（`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 25 | 1.1.9 声明与链接（K14/K15）：`tuple_size<tuple<...>>::value` 为只读静态成员（唯一类外定义实体），赋值必须编译失败 | `neg_cxx14_tuple_size_value_read_only.cpp`（`NEG-STD: c++14`） | `assignment of read-only\|cannot assign to variable\|read-only variable` | 编译失败 |

| 26 | 1.1.9 声明与链接（K15）：`piecewise_construct` 为命名空间作用域 `const` 常量对象（内部链接），赋值必须编译失败 | `neg_cxx14_piecewise_construct_read_only.cpp`（`NEG-STD: c++14`） | `discards qualifiers\|no viable overloaded\|assignment of read-only` | 编译失败 |
| 27 | 1.1.10 P0-1（T3）：尾部 pass 零参构造显式化后，`tuple<int>(1, {})` 的 `{}` 不得被吸收为 `__tuple_ctor_pass` 默认实参 | `neg_cxx14_tuple_empty_brace_ctor_pass.cpp`（`NEG-STD: c++14`） | `explicit constructor\|initializer list\|no matching constructor\|no matching function\|converting to` | 编译失败 |
| 28 | 1.1.10 P0-2（T1）：`tuple<NoDef>` 默认构造须按元素 `is_default_constructible` 约束参与（GCC 6.4 `_TC2`） | `neg_cxx14_tuple_default_ctor_unconstrained.cpp`（`NEG-STD: c++14`） | `no matching constructor\|no matching function\|use of deleted function\|deleted\|no default constructor\|not viable` | 编译失败 |
| 29 | 1.1.10 P0-1（T3）：`tuple_cat(t1, t2, {})` 的尾部 `{}` 不得填入单/双源重载尾部 `__tuple_ctor_pass` | `neg_cxx14_tuple_cat_empty_brace_ctor_pass.cpp`（`NEG-STD: c++14`） | `explicit constructor\|initializer list\|no matching function\|no matching constructor\|converting to` | 编译失败 |
| 30 | 1.1.10 P0-2（T2）：仅显式默认可构造元素时 `tuple<ExplDef> t = {}` 复制列表初始化用显式构造须被拒 | `neg_cxx14_tuple_explicit_default_ctor_copy_init.cpp`（`NEG-STD: c++14`） | `explicit constructor\|explicit in copy-initialization\|chosen constructor is explicit\|converting to` | 编译失败 |
## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module tuple --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据（7 条）

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 平台 / 字长证据

| 平台 | 命令 | 结果 |
|---|---|---|
| x86-64（g++ 15.2 / clang++ 22.1.2，C++98/C++14） | 1.1.7 直跑（`/tmp/cxx14-117-worker5`）：unit 13 TU/88 TEST、cxx14 7 TU/28 TEST、regression 4 TU/15 TEST 全 PASS（g++ 与 clang++ 严格档）；负向 22/22（g++/clang++）；`ctest -L cxx14_module_tuple` 1.1.7 当前清单 = unit 13 + regression 4 + cxx14 7 = **24 项**（全量 ctest 由集成统一执行） | **1.1.7 当前 24 项预期全绿**（1.1.6 历史 23 项；历史 11/11） |
| x86-64（g++ 15.2 / clang++ 22.1.2，1.1.8 审查） | 直跑 `/tmp/w118b-2-tuple/final_tests.out`：unit 13 TU/88 TEST、cxx14 8 TU/33 TEST、regression 4 TU/15 TEST 全 PASS（两编译器严格档 `-std=c++14`/`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 1.11.0 静态库自建）；负向 24/24（g++/clang++）；`ctest -L cxx14_module_tuple` 1.1.8 当前清单 = unit 13 + regression 4 + cxx14 8 = **25 项**（全量 ctest 由集成统一执行） | **1.1.8 当前 25 项预期全绿**（直跑 50 PASS = 25 TU × 2 编译器，136 TEST/编译器；1.1.7 历史 24 项） |
| x86-64（g++ 15.2 / clang++ 22.1.2，1.1.9 声明与链接审查） | 独立 build `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/build`（Debug，只构建 tuple 相关 27 目标）：`ctest -L cxx14_module_tuple -j2` → **27/27 PASS**（unit 14 + regression 4 + cxx14 9；含 1.1.9 新增 2 个 2-TU 目标，自动 GLOB 注册）；新 2-TU 测试严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）g++/clang++ 各 4/4 PASS（cxx14 与 unit 共 4 个 TU，0 告警）；负向 26/26（g++/clang++）；2-TU ODR 探针公开面 16/16 PASS、内部 `__tuple_occurrences` pre 8/8 LINKFAIL→post 8/8 PASS（`det=20 bad=0`）；`-m32 -fsyntax-only` 4/4 rc=0 | **1.1.9 当前 27 项预期全绿**（1.1.8 历史 25 项） |
| x86-64（g++ 15.2 / clang++ 22.1.2，1.1.10 模板/成员属性与默认构造参与约束审查） | 直跑严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 静态库 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-2/`）：`tests/cxx14/tuple/` 10 个 `_test.cpp` 目标（含新 2-TU `tuple_cxx14_attr_ctor_test.cpp` + `_tu2.cpp`）g++ 10/10、clang++ 10/10 PASS；`tests/unit/tuple/` 14 TU + `tests/regression/tuple/` 4 TU（C++98）两编译器各 18/18 PASS；负向 30/30（g++/clang++）；`check_contract_refs.py --module tuple` 5/5 PASS（50 条 A/B 行、147 标记/17 文件）；`test_purity.py --gate` 16/16 PASS；`check_test_includes.py` PASS；独立 build `/home/wpx/桌面/tmp/cxx14-1110-tuple-w118b-2`（Debug，tuple 相关 30 目标）`ctest -L cxx14_module_tuple -j2` **28/28 PASS**（unit 14 + regression 4 + cxx14 10）；`git diff --check` rc=0 | **1.1.10 当前 28 项全绿**（unit 14 + regression 4 + cxx14 10；1.1.9 历史 27 项）；`-m32` 本轮未实跑 |
| `-m32`（g++ 15.2，i386） | `cmake -S . -B build-32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 && cmake --build build-32 -j2 --target <tuple 目标> && ctest --test-dir build-32 -L cxx14_module_tuple` | **9/9 PASS**（历史基线；1.1.8 `probe_align` g++/clang++ `-m32`、`probe_cv_empty` g++ `-m32` 实跑一致，新 TU 两编译器 `-m32 -fsyntax-only` rc=0；`-m32` 全量 ctest 待 Wave-2 平台矩阵） |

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

### 7.1.1 HUNT-EX-N1（pair/tuple 元素 swap 兜底二义，已修复）

- **现象**：R1 `f0f1875f` 后，`tuple` 成员/自由 swap 对「无定制 swap 入口」的 cxx14 命名空间类元素（如 `cxx14::vector<int>::iterator`）走无限定 ADL 兜底时与 `std::swap` 泛型二义 → 编译失败；由 `example/cpp-sort` 移植复验发现（旧基线 `eaa82dc` PASS）。
- **修复**：`move_detail::element_swap_dispatch` 全 false 兜底改为限定 `::std::swap`；ADL 定制 swap 分支不变（C8-02/03 语义保持）。
- **回归**：`tests/regression/utility/hunt_example_n1_pair_swap_test.cpp` 中 `...TupleSwapWithCxx14IteratorElement`（同文件覆盖 pair 与 tuple 两个复合入口）。

### 7.2 已知差异（B 类边界，非缺陷）

K1 `forward_as_tuple` 右值 / K2 `tuple_cat` 右值源 / K3 `get<T>(右值 tuple)`：C++98 无右值引用，均为文档化 API 边界（§2，负向证明）；K4 MSVC 空基址布局（同类型空元素地址互异仅 GNU/Itanium 布局承诺，跨平台测试不断言，只断可移植 EBO 形态）；K5 定长按值形参（语义等价）。

K6 **仅显式可转换元素的转换构造**（T-04，task-39 登记，P3）：`tuple<E> t(make_tuple(1))`（`E::E(int)` 为 explicit）在 C++14 std 合法（`is_constructible` 语义 + 直接初始化），本库转换构造经基类 `_Head_base(const int&)` 逐元素初始化，要求隐式转换 → 硬错。C++98 无法诚实表达条件 explicit/is_constructible，登记为 B 类边界；负向 `neg_tuple_explicit_element_ctor_not_provided.cpp` 锁定"不可用"，不写正向回归。

K7 **转换构造/赋值/转发构造的 SFINAE 参与约束（已修复）与默认构造 B 分档**（`HUNT-R2-E-02`，P3；R2 修复 commit `c05a58a` 收口）：

- **标准要求**：C++14 `[tuple.cnstr]` 20.4.2.1/3-11、16-19 要求转换构造/转换赋值等成员「**shall not participate in overload resolution unless**」逐元素 `is_constructible<...>`/`is_assignable<...>` 为真（GCC 6.4 参考实现用 `_TC`/`_ImplicitlyConvertiblePair` 等约束承载）。
- **已修复面（`c05a58a`）**：转换 copy/tag 构造、pair copy/tag 构造、转换 copy/tag 赋值、pair copy/tag 赋值、1~8 元转发构造均按 [tuple.cnstr] 加逐元素 `is_constructible`/`is_assignable` 参与约束（typelist 递归）。现代编译器档（有 `__is_constructible`/`__is_assignable` 内建）与 std 对齐：
  `is_constructible<tuple<int,int>, pair<int*,int*>>` / `tuple<int*,int*>` 源 = 0；`is_convertible`（pair/tuple 源）= 0；`is_assignable`（pair/tuple 源）= 0；`pick(pair<int*,int*>)` SFINAE 分派回退 = 2（与 std 同选路）；合法形态仍为 1 且可运行。
- **K7-A 老编译器档 B 近似（头内注释）**：无内建 trait 的档（GCC 4.4–9 / 老 Clang）逐元素约束对**类/联合目标、引用目标、tag 赋值**退化为宽松（假阳性优先）；非类目标仍精确。属 type_traits 近似档的已登记方向，不判缺陷。
- **K7-B 默认构造 trait B 分档（1.1.10 C++14 档已修；C++98 档保留 B 分档）**：1.1.10 在 `CXX14_TT_CXX11` 档以 `_Dummy` 延迟 `enable_if` + 隐式/显式两版零参构造实现 `_TC2` 等价参与约束（T1/T2），C++14 双编译器与 std 对齐；**C++98 档仍无约束默认构造**（`is_default_constructible<tuple<NoDef>>` 本库 = 1 / std = 0；C++98 无函数模板默认模板实参、无 `=delete`，`enable_if` 条件不依赖模板形参会在类模板实例化时硬错，`_Dummy` 手法依赖默认模板实参亦不可用）。消费者不得依赖 C++98 档 tuple 默认构造 trait 做重载分派。
- **K7-C 修复前既有假阳性（未扩大、未修，B 登记）**：`is_constructible<tuple<int,int>, int>` = 1（同型「短路」ctor 不约束元数；std = 0）。属修复前既有形态，本轮未扩大也未修复，契约按 B 边界登记。
- **回归用例（已随修复提交）**：`tests/regression/tuple/hunt_r2_e_02_test.cpp`：
  `TupleRegression.HuntR2E02ConversionConstructTraitsMatchStd`、
  `TupleRegression.HuntR2E02ConversionAssignTraitsMatchStd`、
  `TupleRegression.HuntR2E02ForwardConstructTraitsMatchStd`、
  `TupleRegression.HuntR2E02SfinaeDispatchMatchesStd`、
  `TupleRegression.HuntR2E02ReferenceElementConstructibility`。
- **验证（修复分支）**：默认 ctest **198/198**（195 基线 + 3 条新回归 TU）；gcc15/clang22 严格档 ×64/m32 各 198/198（`-Werror` ⇒ 0 告警）；ASan+UBSan 回归 28/28；负向 248/248（g++/clang++，含 `neg_elementwise_ctor_not_implicit.cpp` 的 NEG-EXPECT 增补 `conversion from`，规格不变）；g++4.4.7/9.5 上三条新回归编译并运行通过。
- **狩猎证据（修复前）**：R2 簇 E `exp/repro/tuple_sfinae_trait_fp.cpp`（`logs/repro_evidence.txt`）。

K8 **常量表达式载体边界（1.1.6 B-1，`task-106` 登记）**：C++14 常量求值中涉及**非平凡可复制类**元素/实参的移动与转发（`make_tuple(make_tuple(...), ...)` 右值嵌套、`pair` 实参、`cxx14::move`/`forward` 的 `tag`/`rvalue` 载体）依赖 `move` 模块的载体类型；当前 `tag`/`rvalue` 非字面类型（`mutable` 指针 + `cxx14::addressof` 的 `reinterpret_cast` 链），故此类形态不参与常量表达式求值（std/GCC 6.4 对 `std::make_tuple(std::pair(1,2L))` 与嵌套 `std::make_tuple` 可常量求值）。本库 `tuple` 内标量/平凡可复制类/引用/数组/字面量元素及 `get`/比较/`tie`/`forward_as_tuple`/`tuple_cat`/`ignore` 等常量表达式形态已支持，用 `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp` 锁定；与 `move` 模块 B-1 同源，1.1.6 记为已登记 B 边界，排入 1.2.0 总收口评估（不阻塞 1.1.6）。详见 `docs/验证/1.1.6/tuple.md` §5 B-1。

K9 **final/EBO 与 C++98 载体边界（1.1.7 B-2，`task-172` 登记）**：C++14 下 `__empty_not_final` 经 T0 `CXX14_DETAIL_IS_FINAL`（`override_spec.hpp`）排除 `__is_final(_Tp)` 的空类——tuple 不继承 final 类（修复 P0 硬错误），final 空元素按成员存储，非 final 空元素 EBO 语义不变；**C++98 无 `final` 关键字**，GCC<4.7 回退 0（现代 GCC/Clang 的 C++98 模式 `__is_final` 仍可探测带 final 属性的类，但对普通空类恒为 0），C++98 档与 1.1.6 行为一致。布局断言只写可移植形态（`sizeof(tuple<FinalEmpty,int>) > sizeof(int)`、非 final `== sizeof(int)`），不写具体字节数、不拿宿主 std 布局字节数当基准。详见 `docs/验证/1.1.7/tuple.md` §5。

K10 **cv 空元素布局边界（1.1.8，`task-200` 登记）**：`tuple<const Empty,int>` / `tuple<volatile Empty,int>` 在本库按成员存储、不参与 EBO（`sizeof` 大于 `sizeof(int)`，只断可移植形态；本机探针 x86-64/-m32 观察 `sizeof=8 align=4`，不写具体字节数、不拿宿主 std 4 字节当基准）。GCC 6.4 源码对照：`_Head_base<Idx,_Head,true> : public _Head` 不排除 cv 空类，属其实现硬错边界（未实机运行 GCC 6.4）；本库 `tuple<const Empty,int>` 可构造/get/比较，`tuple<volatile Empty,int>` 类型/尺寸/`tuple_element` 可用，逐元素构造因 C++14 `[tuple.cnstr]` 前置条件 `is_copy_constructible<volatile E>` 不成立被 SFINAE 拒绝（不硬错）；C++98 同形态由探针确认可实例化。

K11 **对齐 / over-aligned / `operator new` 边界（1.1.8，`task-200` 登记）**：tuple 对 `alignas(16/32/64)` 元素自然传递对齐与尺寸取整（`alignof(tuple<Over32,int>) == 32`、`sizeof == 64`；`Over64,char` 128/64；与宿主 `std::tuple` 对拍一致），栈/数组/`alignas` 缓冲 placement new 均满足对齐（探针与负向锁定）；**C++14 无 aligned-new**：over-aligned tuple 普通 `operator new` 仅保证 `max_align_t`（16）——g++ 严格档报 `-Waligned-new=`（`-Werror` 失败），clang++ 无告警但仅偶然对齐、非保证；自然对齐 tuple（对齐 ≤ `max_align_t`）的普通堆分配满足对齐；库不伪造/不提供 aligned `operator new`；`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 tuple 公开头 0 使用（对齐由成员/基类自然布局保证）。

K12 **标准属性零消费点（1.1.8，`task-200` 登记）**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`（含 `CXX14_NORETURN`/`CXX14_DEPRECATED` 等内部拼写）在 tuple 公开头 0 命中；tuple 公开面全部正常返回（构造/赋值/swap/get/比较/工厂/`ignore`），无 `[[noreturn]]` 适用声明点、无 deprecated 公开名、无 `memory_order_consume`/`kill_dependency` 依赖顺序消费点；不伪造可选设施；T0 `attributes.hpp` 的 C++14 标准拼写映射由平台层/其它模块消费，tuple 不引用内部宏；新 TU 以 `-Werror` 完整消费公开面作编译期哨兵。

K13 **TLS 载体边界（1.1.8，`task-200` 登记）**：tuple 公开头 0 个 `thread_local`/`__thread`/内部 TLS 载体，标准 `[tuple]` 无 TLS 公开 API（无缺口，不新增公开 TLS API）；C++11+ 用户可 `thread_local cxx14::tuple<...>` 自建每线程实例（新 TU 两 `std::thread` 实测值/地址互异、主线程状态不串扰、对齐满足）；C++98 无 `thread_local` 不新增/不伪造载体（C++98 严格档编译通过）。
K14 **公开静态成员 ODR 与内部探针 `value` 类外定义（1.1.9，`task-226` 登记；`BUG-TUPLE-010` 已修）**：2-TU ODR 探针（公开面 g++/clang++ × c++98/c++14 × `-O0`/`-O2` × pre/post = 16/16 PASS）证实 `tuple_size<tuple<...>>::value`（经 `variadic/typelist.hpp` cv 转发）取址与 `const&` 绑定跨 TU 落到 `type_traits.hpp:158` 的 `integral_constant<T,V>::value` 唯一类外定义实体；`make_tuple<i,c>`/`tie<i,c>` 函数模板实例跨 TU 地址一致；`tuple_size<const/volatile>` 与基础形式同实体；不同值/不同实体地址互异。内部 `cxx14::detail::__tuple_occurrences<null_type,_Tp>::value`（原 `:796`）与 `<typelist<_H,_Tail>,_Tp>::value`（原 `:802`）原缺类外定义：直接 odr-use（取址）在 8 配置（g++/clang++ × c++98/c++14 × `-O0`/`-O2`）全部 LINKFAIL（`undefined reference to cxx14::detail::__tuple_occurrences<...>::value`，每链接 4 条）；公开 API 仅以之作常量表达式/`enable_if` 默认模板实参（非 odr-use），故公开面 16/16 PASS、无 P0；按 `BUG-TT-017`（`c7709755`）同口径补 2 条类外定义（`tuple.hpp:829-832`，+10 行，4440→4450）后 8/8 PASS（`det=20 bad=0`）。B 边界：内部名不属公开契约面（R14 禁止测试引用，仓库内以公开 2-TU 测试 + 外部探针锁定）；链接期负向不可表达；MSVC 分支/旧工具链未实机；GCC 6.4 `std::tuple_size<tuple<...>>` 经 `integral_constant`（`tuple:1242-1244`），无同类 `__tuple_occurrences` 探针。
K15 **`ignore`/`piecewise_construct` 内部链接边界（1.1.9，`task-226` 登记）**：两者为 `static CXX14_DETAIL_CONSTEXPR const` 命名空间作用域常量（`tuple.hpp:118` `piecewise_construct`、`:3475` `ignore`），C++14 无 inline variable → 每 TU 一份；2-TU 测试断言两 TU 地址互异（`ignore`/`piecewise_construct` 均 != tu2 取址）、同 TU 值/类型/身份可用；与 GCC 6.4 `const _Swallow_assign ignore{};`（`tuple:1564`）、`constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();`（`bits/stl_pair.h:75-79`）及宿主 `std` 探针（`ignore_same_tu=0 piecewise_same_tu=0`）同形。跨 TU 地址同一性不是契约（标准强制每 TU 独立）；并发只读安全（`const` 对象）。

K16 **定长空源 `tuple_cat(t, {})` 载体边界（1.1.10，`task-246` 登记）**：本库 `tuple_cat` 为 0–8 元定长重载（`tuple.hpp:4340-4535`），第二源为空 tuple 的 10 个重载使用具体 `const tuple<>&` 形参，故 `{}` 可绑定 → `tuple_cat(t, {})` 可用且返回 `tuple_cat(t, tuple<>())` 同结果；C++14 std/GCC 6.4 变参 `_Tpls&&...` 无法从 `{}` 推导而拒（`std::tuple_cat(t, {})` 硬错；显式 `tuple_cat(t, tuple<>())` 合法）。属 C++98 定长/变参载体近似（B 类），不为 `{}` 改签名、不修；与 P0-1 的 `tuple_cat(t1,t2,{})`（第三参 `{}` 被 `__tuple_ctor_pass` 吸收）不同，后者已由显式零参构造堵住（§3 #29）。

### 7.3 未解决项 / 风险

1. **TB-TUPLE-01**：已修（`6dfe26a`），负向转 PASS；若后续回归需保持 `neg_get_type_ambiguous.cpp` 绿。
2. **MSVC / macOS / ARM** 六机验收：本机仅 g++15.2 x86-64/-m32；MSVC 的 `tuple<Empty,Empty>` 布局按 K4 平台守卫；oracle 参考侧在无 C++14 编译器时由 CMake 自动 SKIP。
3. **实现辅助名公开**（§1 #29）：`cxx14::tuple_param/...` 等 GCC 内部名位于公开命名空间，属 B 类「不承诺稳定」；若后续要求迁入 `detail`，会改变公开面（不在本任务范围）。
4. **覆盖率例外**（§4）：4 条 call-site EH 边为结构性不可达（lcov 2.0 `--filter exception` 对 call-site 边未全剔除，基建待办 task-95）；普通条件分支已 100%。
5. **pair piecewise 构造**属 utility 模块边界（§1 #28），tuple 侧只保证类型可见。
6. **K7（`HUNT-R2-E-02`，已修复 `c05a58a`）**：转换构造/赋值/1~8 元转发构造已按 [tuple.cnstr] 加逐元素 `is_constructible`/`is_assignable` 参与约束（现代档 traits 与 SFINAE 分派同 std）；**K7-B 默认构造 trait 保持 B 分档**（`is_default_constructible<tuple<NoDef>>` = 1/0）、**K7-C 同型短路残留 = 1/0**、**K7-A 老编译器档宽松近似**，均见 §7.2 K7。
7. **E-01（`HUNT-R2-E-01`，已修复 `c05a58a`）**：`tuple(const tag<pair<U1,U2>>&)` 对非 const 引用元素曾硬错（`cxx14::move` 把平凡引用搬成副本）；现改用 `detail::tuple_move_marker` 路径，pair 引用元素 → tuple 引用元素绑定并写穿 referent（`make_pair(ref,ref)` 族可用），回归 `tests/regression/tuple/hunt_r2_e_01_test.cpp`。该形态不再有边界（A）。
8. **1.1.6 B-1 载体常量求值边界**：非平凡可复制类实参 `make_tuple` / 右值载体形态不可常量求值（§7.2 K8），与 `move` 模块同源，1.2.0 收口评估；`docs/test-contract/tuple.md` 行数/测试计数/旧 ctest 数字已在 task-126 同步（§11）。
9. **1.1.7 final/EBO 边界（B-2/K9）与 T0 依赖**：`CXX14_DETAIL_IS_FINAL` 由共享平台头 `override_spec.hpp`（T0，lead 维护）提供；`tuple.hpp:7` 仅 include 使用。T0 的 `CXX14_DETAIL_FINAL` 在 1.1.7 收尾已由 smart_ptr/future 内部 final 使用（tuple 无 `final` 标注站点），`platform_guard.py` 实测 10/10 PASS（FAIL 0）；历史：worker 阶段曾报 `R7 dead_macro`/平台层分层约束 FAIL，已闭环。`-Wsuggest-override` 伞头 TU 实测 0 条（1.1.7 收尾；收尾前 9 条已由 functional/concurrency 修复，tuple 0 条）；C++98 无 final 关键字、`is_final` C 类不提供（§12）。`docs/验证/1.1.7/tuple.md` §8。
10. **1.1.8 标准属性/对齐/TLS B 边界（K10–K13）**：标准属性在 tuple 零消费点（K12）、cv 空元素不 EBO 且 `volatile` 空元素逐元素构造被 SFINAE 拒绝（K10）、over-aligned tuple 普通 `operator new` 仅保证 `max_align_t` 且库不伪造 aligned-new（K11）、TLS 无公开 API/无内部载体（K13）；GCC 6.4 仅仓库源码对照未实机运行；新 TU `-m32` 为语法检查而非 32 位 gtest 链接运行；MSVC/ARM 未测。`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 tuple 公开头 0 使用，T0 `attributes.hpp` 映射仅平台层/其它模块消费。`docs/验证/1.1.8/tuple.md`。
11. **1.1.9 声明与链接 / ODR 边界（K14–K15）**：内部探针 `__tuple_occurrences::value` 已补类外定义（`BUG-TUPLE-010`）；B 边界：detail 内部名不属公开契约面（R14 禁止测试引用，detail 链接行为仅外部探针锁定）、链接期负向不可表达、`ignore`/`piecewise_construct` 跨 TU 地址不同为标准语义；GCC 6.4 仅源码对照未实机；MSVC/ARM/`-m32` 全量 ctest 未实机；全量 ctest 由集成统一执行。`docs/验证/1.1.9/tuple.md`。
12. **1.1.10 模板 / 成员属性与默认构造参与约束（T1–T4、K16）**：P0-1（尾部 `__tuple_ctor_pass` 显式零参构造）与 P0-2（`CXX14_TT_CXX11` 档默认构造双约束，含 `explicit` 分流）已修；T4 为 B 边界（默认构造 noexcept/平凡性锁 GCC 6.4：`tuple<int>` 平凡=1、非抛=0；host std C++17 起可变，不写 std 等值）；C++98 档保留 K7-B 无约束默认构造；K16 为定长空源 `tuple_cat(t, {})` B 边界；K10 按既有 B 不重开（1.1.8 报告 "cv 空类不能作基类" 表述由 `B<const E>` 合法证伪，本轮仅记录、不改行为/旧测试）；GCC 6.4 仅源码对照未实机；MSVC/ARM/`-m32` 全量 ctest 未实机；`-m32` 仅 `-fsyntax-only`（若跑）；全量 ctest 由集成统一执行。`docs/验证/1.1.10/tuple.md`。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（1 个公开头、53 行契约覆盖全部公开名字；实现辅助名与 0~8 元上限已登记；1.1.9 新增 BUG-TUPLE-010 与 K14/K15 边界；1.1.10 新增 T1–T4 与 K16 边界）
- [x] A 类全部等价验证；B 类边界与已知差异 K1~K16 已登记并测试（K7 转换/赋值/转发构造已修复 `c05a58a`；K7-A 老编译器宽松近似 / K7-B 默认构造 trait C++98 分档（1.1.10 C++14 档已修） / K7-C 同型短路残留为 B 分档；K8 = 1.1.6 常量求值载体边界，见 §7.2/§11；K9 = 1.1.7 final/EBO 与 C++98 载体边界，见 §7.2/§12；K10–K13 = 1.1.8 cv 空元素/对齐/标准属性/TLS 边界，见 §7.2/§13；K14–K15 = 1.1.9 内部探针 value 类外定义/内部链接边界，见 §7.2/§14；T1–T4/K16 = 1.1.10 默认构造参与约束/显式分流/尾部 pass/平凡非抛边界/空源 `{}` 边界，见 §7.2/§15）；C/D 类有负向用例（30 项 PASS）
- [x] 每契约簇有 gtest 断言（unit 14 TU / 92 TEST + cxx14 10 测试 TU / 42 TEST（+2 辅助 TU）；1.1.8 新增 `tuple_cxx14_attr_align_tls_test.cpp` 5 TEST / 4 标记 K10–K13；无恒真、无运行时跳过、无 detail include；purity/scope/includes 门禁 PASS；1.1.9 新增 2-TU ODR 测试 `tuple_cxx14_odr_link_test.cpp`（4 TEST / 20 标记 K14/K15）与 `tests/unit/tuple/odr_link_test.cpp`（4 TEST / 20 标记 K14/K15）；1.1.10 新增 `tests/cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp` + `_tu2.cpp`（2-TU，5 TEST，9 标记 T1–T4/K16））
- [x] oracle 双标准差分 2 组（50 + 18 用例） + `tuple_cat` **54 组合矩阵**（单源 9 + 双源 45），逐项一致
- [x] 引用写穿证据（`tuple_cat(tuple<int&>)` 写结果即写源，x=42）与 const 保留证据
- [x] 负向 30 条（**30 PASS**；TB-TUPLE-01 已修 `6dfe26a`；task-39 新增 T-04 边界负向；1.1.7 新增 final 派生负向 `neg_final_class_inheritance_rejected.cpp`；1.1.8 新增 `neg_tuple_overaligned_not_weakened.cpp` 与 `neg_tuple_ebo_regressed.cpp`，均 `NEG-STD: c++14`；1.1.9 新增 `neg_cxx14_tuple_size_value_read_only.cpp` 与 `neg_cxx14_piecewise_construct_read_only.cpp`，均 `NEG-STD: c++14`；1.1.10 新增 4 条 `NEG-STD: c++14` 默认构造约束/`{}` 旁路负向，见 §3 #27–#30）
- [x] `coverage_report.py --module tuple --gate` PASS（line **641/641**、branch **216/216**；**4** 条 call-site EH 例外；1.1.9 未重跑——仅增 10 行类外定义、无新增分支，已列未执行项）
- [x] mutation 7 条证据（**3 KILLED-BY-ASSERT**：M-T1 成员 swap / M-C 比较方向 / M-E 自由 swap；**4 KILLED-BY-BUILD**：M-T2 get<T> / M-A make_tuple / M-B tuple_cat / M-D EBO——模板公开头的返回值/类型回归簇以编译失败形式被锁定）
- [x] `ctest -L cxx14_module_tuple` 全绿（历史 11/11；1.1.9 当前：unit 14 + regression 4 + cxx14 9 = **27 项**；1.1.10 当前：unit 14 + regression 4 + cxx14 10 = **28 项**，直跑 g++/clang++ 各 56 PASS = 28 TU（92 + 15 + 42 = 149 TEST），全量以集成实际输出为准；`-m32` 见平台矩阵）；purity/scope/includes 全绿
- [x] 报告 `test-rewrite-tuple.md`（git 历史归档）：契约数/测试数/覆盖率两套（含例外分布）/mutation/新缺陷/未解决项
- [x] 1.1.6 constexpr/auto/返回类型审查：报告 `docs/验证/1.1.6/tuple.md`（§11）；新增 `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（5 TEST / 97 `static_assert`）；292 处 `constexpr` + `make_tuple` 转发 + `ignore` LWG 2773 已交付
- [x] 1.1.7 virtual/override/final 审查（§12）：P0 final EBO 守卫（`CXX14_DETAIL_IS_FINAL`）+ 正向/负向 C++14 证据；报告 `docs/验证/1.1.7/tuple.md`；契约/计数同步
- [x] 1.1.8 标准属性 / 对齐 / TLS 审查（§13）：`include/cxx14/tuple/**` 未改（1.1.6 constexpr、1.1.7 final/EBO 保持）；K10–K13 四条 B 类边界 + 新 TU `tuple_cxx14_attr_align_tls_test.cpp`（5 TEST）+ 2 条 C++14 负向；契约 42→46 行、cxx14 7→8 TU/28→33 TEST、负向 22→24；报告 `docs/验证/1.1.8/tuple.md`（9 节）
- [x] 1.1.9 声明与链接 / ODR 审查（§14）：`include/cxx14/tuple/tuple.hpp` 补 `__tuple_occurrences::value` 两条类外定义（+10 行，`BUG-TUPLE-010`）；2-TU ODR 正向测试 x2（4+4 TEST、20+20 标记 K14/K15）、C++14 只读赋值负向 2 条；契约 46→48 行（A28/B17/C1/D2）、cxx14 8→9 TU/33→37 TEST、unit 13→14 TU/88→92 TEST、负向 24→26；报告 `docs/验证/1.1.9/tuple.md`（9 节）
- [x] 1.1.10 模板 / 成员属性与默认构造参与约束审查（§15）：`include/cxx14/tuple/tuple.hpp` 修 P0-1（`__tuple_ctor_pass` 零参显式）与 P0-2（`CXX14_TT_CXX11` 档默认构造双约束 + `explicit` 分流，`_Dummy` 延迟 `enable_if`；+123/-9 行，4450→4572）；新增 `tuple_cxx14_attr_ctor_test.cpp` + `_tu2.cpp`（2-TU，5 TEST）、4 条 C++14 负向（§3 #27–#30）；契约 48→53 行（A31/B19/C1/D2；T1–T4/K16）、cxx14 9→10 测试 TU/37→42 TEST（+2 辅助 TU）、负向 26→30；报告 `docs/验证/1.1.10/tuple.md`（9 节）

## 9. 1.0.5 B 类边界复核（task-26）

> 输入：`docs/API分析/api-surface/classification/core.csv` tuple 模块 B 行 **193** 条（arity 75 / tag-move 17 / cat 55 / creation 27 / pair-rvalue 12 / element 2 / swap 2 / get-rvalue 2 / size 1）；逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。
> 口径：B = 可复现边界（C++98 语言限制），**不得当 A 等价**；1.0.5 全部保留 B（无低风险可升级项），逐组补齐边界与负向锚点。

| 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `tuple-arity-b` | 75 | keep-B | tuple 类/构造/赋值/swap/比较的 C++14 变参模板 → **0~8 元定长展开**（C++98 无变参/转发引用）：0~8 内逐元素语义与标准一致，9+ 元硬错 | #2-#9/#33；`unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, DefaultAndElementwiseArities)/(ForwardingConstructorBoundary)/(TagMoveConstructors)`；负向 `neg_arity9_tuple.cpp` |
| `tuple-tag-move-b` | 17 | keep-B | 移动/转发构造/赋值以 `cxx14::tag<tuple>` 载体提供（C++98 无右值引用）：moved-from 源元素被搬空、引用元素须绑定原 referent；语义等价、语法不同 | #7/#8；`unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, TagMoveConstructors)/(ConvertingMoveConstructors)`；负向 `neg_reference_element_from_rvalue.cpp` |
| `tuple-cat-arity-b` | 55 | keep-B | `tuple_cat`：C++14 变参模板 → 0~8 元单/双源 54 组合定长展开；**源数 ≤2、总元数 ≤8**，>2 源或 >8 元硬错；右值源无 tag 载体重载 | #18/#34；`unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, SingleSourceArities)/(EmptyFirstSource)/(NonEmptySourcePairs)/(KeepsReferenceAndConstElementTypes)`；负向 `neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp`、`neg_tuple_cat_rvalue_source.cpp` |
| `tuple-creation-arity-b` | 27 | keep-B | `make_tuple`/`tie`/`forward_as_tuple` 0~8 元；`forward_as_tuple` **仅左值**、返回 `tuple<T&>` 而非 C++14 `tuple<T&&>`，右值实参硬错 | #14/#15/#17/#33/#35；`unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, MakeTupleArities)/(TieAritiesAndAssignment)/(ForwardAsTuple)`；负向 `neg_forward_as_tuple_rvalue.cpp`、`neg_make_tuple_arity9.cpp` |
| `tuple-pair-rvalue-b` | 12 | keep-B | pair 的 C++14 右值/转发入口以 tag 转发三段形态覆盖（不伪造 `T&&`）；`make_pair` 按值形参（move-only 走 tag，负向锁定） | #9/#28 + utility #9-#12/#21；`unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagMoveCtorAndAssign)`；`unit/utility/make_pair_test.cpp`；负向 `neg_make_pair_move_only_rejected.cpp` |
| `tuple-element-arity-b` | 2 | keep-B | `tuple_element` 变参偏特化 → 0~8 元定长特化（C++98 无变参模板）：固定索引语义一致，9+ 元硬错 | #13/#33；`unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)`；负向 `neg_tuple_element_out_of_bounds.cpp` |
| `tuple-swap-arity-b` | 2 | keep-B | tuple 自由 `swap` 的 C++14 变参形态 → 0~8 元定长（C++98 无变参模板）；ADL/成员 swap 语义一致 | #20/#33；`unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, FreeSwapArities)/(AdlCustomSwap)` |
| `tuple-get-rvalue-b` | 2 | keep-B | 右值 `get`（`get<I>(tuple&&)`、`get<T>(tuple&&)`）以 `get(const tag<tuple>&)` 载体返回元素左值；`get<T>(tuple&&)` 形态不提供（用 `get<I>`+move 表达） | #10/#37；`unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, GetByIndexLvalueConstAndTag)`；负向 `neg_get_type_on_tag_tuple_not_provided.cpp` |
| `tuple-size-arity-b` | 1 | keep-B | `tuple_size` 变参偏特化 → 0~8 元定长特化；9+ 元硬错 | #12/#33；`unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)` |

> 不破坏声明：未改 `include/` 源码；193 条 B 行均由既有正向/负向用例覆盖（1 个契约族聚合多差异行）；1.0.5 只做逐组边界与锚点固化。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本组 **193** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `tuple-arity-b` | 75 | keep-B 75 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-tag-move-b` | 17 | keep-B 17 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-element-arity-b` | 2 | keep-B 2 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-pair-rvalue-b` | 12 | keep-B 12 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-swap-arity-b` | 2 | keep-B 2 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-cat-arity-b` | 55 | keep-B 55 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-creation-arity-b` | 27 | keep-B 27 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-get-rvalue-b` | 2 | keep-B 2 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `tuple-size-arity-b` | 1 | keep-B 1 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。0~8 元定长、tuple_cat 源数/总元数、forward_as_tuple 仅左值、右值 get tag 载体 均为 C++98 语言/载体/元数限制，1.0.5 已把纯抽取 artifact（同族 `min`/`max` 两值、`default_delete`）升级，本组剩余项无诚实升级依据。
- **修复（fix）：0 行**；B 类 bug 复核：本组未发现实现缺陷，边界描述/证据与1.0.5 登记一致（`0~8 元定长、tuple_cat 源数/总元数、forward_as_tuple 仅左值、右值 get tag 载体`）。
- **边界可复现**：0~8 元定长、tuple_cat 源数/总元数、forward_as_tuple 仅左值、右值 get tag 载体；对应正向探针 key：`tuple:arity`、`tuple:tag_move`、`tuple:cat_arity`、`tuple:creation_arity`、`tuple:element`、`tuple:get_tag`、`tuple:pair_rvalue`、`tuple:size`、`tuple:swap`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.6 constexpr / auto / 返回类型审查（task-106 / task-126，worker-5）

审查对象：`include/cxx14/tuple/tuple.hpp`（4437 行）；参照 GCC 6.4 `third_party/gcc-6.4/include/c++/6/tuple`（C++14 分支）、`bits/stl_pair.h`（piecewise）、`bits/utility.h`（ignore/LWG 2773）与 N4140 `[tuple]`；方法为逐接口常量表达式探针/对拍 + `static_assert`（详见 `docs/验证/1.1.6/tuple.md`）。契约 42 行/39 A/B 行与实现一致，`check_contract_refs.py --module tuple` 5 项 PASS、FAIL 0。

### 11.1 P0（1 文件、3 类根因；292 处 `constexpr` + 转发 + ignore）

- **P0-1 常量语义缺失（292 处 `CXX14_DETAIL_CONSTEXPR`）**：基线中 C++14 `[tuple]` 要求 `constexpr` 的构造/赋值、`get`、`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`、比较六件套、`piecewise_construct`、`ignore` 全部未标 `constexpr`；修复为逐站补标（291 处既有声明 + 1 处新增 `make_tuple` 转发 helper 的 `get`）。`swap`/`operator=` 等标准非 `constexpr` 项保持不标。
- **P0-2 `make_tuple` 常量求值转发**：即使补标，`make_tuple` 经 `cxx14::move` 的 `tag<_M>` 载体对全部实参都不可常量求值；新增 `detail::__make_tuple_forward<_M, _Trivial>`（`is_trivially_copyable` 且非 `tag` 载体时返回 `const _M&`，否则仍 `tag`/move），重写 0–8 元 8 处元数体；标量/指针/枚举/平凡类实参可常量求值。
- **P0-3 `ignore` 的 LWG 2773**：`_Swallow_assign::operator=` 与 `ignore` 常量对象补 `constexpr`（不加 `noexcept`，保持 1.1.5 契约与测试）；GCC 6.4 尚未实现 LWG 2773，本库按 C++14 DR 对齐 libstdc++ 15。
- **验证（真实执行，自有构建 `/tmp/cxx14-116-worker5`）**：基线探针 `before.cpp` g++ 29 errors / clang++ 7 errors → 修复后 0/0；新增 `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（5 TEST / 97 `static_assert` / 148 断言）g++ 15.2.0 与 clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 均 5/5 PASS；`tests/unit/tuple` 13 TU / 88 TEST（g++ C++98 严格档）PASS；`tests/cxx14/tuple` 6 TU / 24 TEST（g++ 与 clang++ C++14）PASS；`tests/regression/tuple` 4 TU / 15 TEST（g++ C++98 严格档）PASS；header-only 8/8 组合（g++/clang++ × C++98/11/14/17）PASS；负向 21/21 PASS；purity 16/16、契约 5/5、test_includes/license/platform/layer 门禁全绿；`git diff --check` rc=0。

### 11.2 测试与文档同步（task-126）

- 本文件：公开头行数 3309→**4437**；`tests/unit/tuple/` 8 TU/52 TEST→**13 TU/88 TEST**；补 `tests/cxx14/tuple/`（6 TU/24 TEST）与 `tests/regression/tuple/`（4 TU/15 TEST）；负向 21 条（补 §3 表缺 `neg_compare_arity_mismatch.cpp` 一行）；§6/§8 的旧 ctest 11/11 更正为 1.1.6 当前 23 项清单口径（全量 ctest 由集成统一执行）。
- 新增 1.1.6 报告 `docs/验证/1.1.6/tuple.md`；`docs/验证/1.1.5/tuple.md` 行号引用为历史快照，不回改。
- 负向 21 条（未增删）；`tests/negative/tuple/` 仍 21 条 PASS。
- §4 覆盖率与 §8 中 mutation/覆盖率数字为 test-rewrite 历史记录，1.1.6 未复采；本次同步只更正公开头行数、测试计数与 ctest 清单口径。

### 11.3 B 类边界（1.1.6 新增 B-1，不改 A/C/D 行）

- **B-1 载体常量求值边界**（§7.2 K8）：非平凡可复制类实参（`pair`、嵌套 `tuple`、用户非平凡类）经 `tag`/move 载体，在常量表达式中不可用（std/GCC 6.4 可用）；1.1.6 记为已登记 B 边界，与 `move` 模块 B-1 同源，排入 1.2.0 总收口评估，不阻塞 1.1.6；未改 `move.hpp`。
- 既有 B 类边界（K1–K7、`forward_as_tuple` 仅左值、`tuple_cat` 右值源、`get<T>(tag)`、>8 元、allocator-extended 构造等）不变；P1 残留 = 0。
- 审查限制：GCC 6.4 仅仓库源码对照、未实机运行；跨平台 6 机矩阵、`-m32` 未在本轮重跑；全量 ctest 未由 worker 运行（由集成统一执行）；C++11 模式不做常量表达式承诺（`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 为空）。

## 12. 1.1.7 virtual/override/final 审查章节（task-172）

### 12.1 口径与结论

- 范围：`接口属性审查范围.md` §4.2 tuple 项；`docs/1.1.7计划书.md` §1（`tuple` 任务行）/§5 报告模板。审查基线：分支 `ver117/integration` @ e282d19b + T0/T1（`override_spec.hpp`/`NEG-STD: c++14` 已落盘）；工作树含 1.1.6 已发布内容（tuple.hpp 4437 行 → 4440 行）。
- 结论：**P0 × 1 已修复**（`__empty_not_final` 未识别 final 空元素，导致用户 final 空类作 tuple 元素时库头硬错误）；**P1-B × 0**；**P2 × 0**；**B 类边界 × 1 新增**（B-2/K9：final/EBO 与 C++98 载体边界）；C/D 类：tuple 无公开多态类、无 override 缺口、无内部 final 候选（`is_final` 维持 C 类明确不提供，由 T0 入口提供 `CXX14_DETAIL_IS_FINAL` 供布局/类型特征使用）。
- tuple 内部类（`_Tuple_impl`、`_Head_base`、`_Tuple_alloc` 等）均非公开多态类，无虚函数/虚析构/override 站点；`grep -nE 'virtual|override|final' include/cxx14/tuple/tuple.hpp` 为空（1.1.7 前亦为空）。

### 12.2 P0 修复（final 空元素 EBO 守卫）

- 现象：`struct FEmpty final {};` 作 tuple 元素（C++14 关键字 `final`）时，`_Head_base<Idx, T, true> : public T`（EBO 空基类）尝试继承 final 类；g++ 报 `cannot derive from 'final' base`、clang++ 报 `base ... is marked 'final'`。修复前复现：历史 `tuple.hpp:1025`（现 :1025 附近）`_Head_base<0, FEmpty, true>` 派生报错（`/tmp/cxx14-117-worker5/before/include` 复现，P0 真实硬错误）。
- 修复（`include/cxx14/tuple/tuple.hpp`，净 +3 行）：`#include <cxx14/detail/platform/compiler/override_spec.hpp>`（:7）；`__empty_not_final` 条件增 `!CXX14_DETAIL_IS_FINAL(_Tp) &&`（:884，T0 入口，C++11+ 走 `__is_final`，C++98/GCC<4.7 回退 0）；`_Head_base<Idx,T,true>` 仅对非 final 空类启用 EBO（final 空元素按成员存储）；`_Tuple_impl` 8 个元数特化经 `__empty_not_final<_T0>` 自动生效，无额外改动；未改 `functional`/`future`/`memory`/共享平台头。
- 语义保持：D1（默认/拷贝/移动/转换/透传构造）、`get`/`tie`/`make_tuple`/`forward_as_tuple`/`tuple_cat`/比较/`ignore`、1.1.6 常量表达式与 LWG 2773 口径不变（既有测试全绿）；非 final 空元素 EBO 不变；`std::tuple` 对拍一致（`sizeof(tuple<FinalEmpty,int>) > sizeof(int)`、`sizeof(tuple<Empty,int>) == sizeof(int)`、`sizeof(tuple<FinalEmpty>) > 1`、`tuple<FinalEmpty,FinalEmpty>` 可构造/比较/`get`）。
- 用户 final 元素分类：final 空类（禁 EBO）、final 带数据类（正常成员存储）、final 且 deleted 默认构造且非空（不要求默认构造）、final 多态类（`virtual` 析构 + `override` 可作元素/`get` 引用）、final 派生自 `tuple<>` 的类（空但不可 EBO）、`tuple<FinalEmpty&, int>` 引用元素、`const FinalEmpty` 元素。

### 12.3 正向/负向证据与验证

- 正向：新增 `tests/cxx14/tuple/tuple_cxx14_final_test.cpp`（4 TEST：`TupleCxx14Final.FinalEmptyElementsDisableEbo`、`FinalElementPositionsCopyAndAssign`、`FinalElementComparisonAndFactory`、`FinalPolymorphicAndReferenceElement`；`#include <cxx14/tuple/tuple.hpp>` 公开头 + 宿主 `std::tuple` 对拍；布局只断可移植形态，不写具体字节数/不拿宿主 std 布局字节当基准；严格档 g++/clang++ 均无告警）。
- 负向：新增 `tests/negative/tuple/neg_final_class_inheritance_rejected.cpp`（`NEG-STD: c++14`；`NEG-EXPECT: cannot derive from .final.|is marked .final.`；`NEG-LINE` 指向派生行）；`run_negative_tests.py --cxx g++/clang++ --module tuple` → **22 项 PASS、FAIL 0**（`--selftest` 10/10 PASS；无 T1 机制改动）。
- 既有回归：unit 13 TU/88 TEST、cxx14 7 TU/28 TEST、regression 4 TU/15 TEST 在 `/tmp/cxx14-117-worker5` 直跑 g++ 15.2 与 clang++ 22.1.2 严格档全 PASS；header-only 仅 include tuple.hpp × g++/clang++ × {c++98,11,14,17,20} 共 10/10 rc=0；`git diff --check` rc=0；`test_purity.py --module tuple` 16/16 PASS；`check_test_includes.py` PASS；`check_license_headers.py` bad=0；`check_contract_refs.py --module tuple` 5 PASS、39 行、97 标记/13 文件（以命令输出为准）。
- `-Wsuggest-override`（g++ 15.2 C++14，严格档不 `-Werror` 计数）：tuple-only TU **0 条**；umbrella `#include <cxx14/cxx14.hpp>` 收尾实测 **0 条**（收尾前 9 条均非 tuple，已由 functional/concurrency 修复）；未进全局 flags。tuple 自身严格档 `-Wsuggest-override -Werror` rc=0。
- 负向红证据：修复前 `tuple_final_probe`（C++14 严格档）g++ `error: cannot derive from 'final' base 'FEmpty'` / clang++ `error: base 'FEmpty' is marked 'final'`；修复后同探针 rc=0；通用 final 派生负向 `struct D : F final...` 在修复前后均被编译器拒绝（非 tuple 引入）。

### 12.4 B 类边界与跨模块事项

- **B-2/K9（新登记）**：C++14 下 final 空元素不参与 EBO（正确且必要，避免硬错误）；C++98 无 `final` 关键字，`CXX14_DETAIL_IS_FINAL` 在 GCC<4.7 回退 0、现代 GCC/Clang 的 C++98 模式下 `__is_final` 对普通空类恒 0（无 final 属性可探测），行为与 1.1.6 一致；C++11 档 `CXX14_DETAIL_FINAL` 空（B-8 宏口径：仅 C++14+ 展开），`__is_final` 在 C++11+ 可用。不写宿主 std 布局字节数为基准的断言。
- **T0 共享事项（1.1.7 收尾已闭环）**：worker 阶段 `platform_guard.py --repo .` 曾报 2 项 FAIL —— `R7 dead_macro`：`override_spec.hpp:32 CXX14_DETAIL_FINAL` 定义后零引用；并连带“平台层分层约束 FAIL <- override_spec.hpp:32 CXX14_DETAIL_FINAL”。收尾时 smart_ptr/future 内部 final 标定已落盘（`CXX14_DETAIL_FINAL` 被 `shared_ptr_base.hpp`、`future.hpp` 使用），`platform_guard.py` 实测 **10/10 PASS（FAIL 0）**；tuple 无引用点、未越界修改。
- **跨模块**：Other workers' 内部 final 标定（smart_ptr `_Sp_*`、future `__future_base::*` 等）不在 tuple 写域；functional/concurrency `-Wsuggest-override` 缺口由其模块 worker 处理；范围 §4.4 的 `is_final` C 类不提供结论由 lead 确认；T1 `NEG-STD: c++14` 机制已由 lead 落地（task-162），tuple 为唯一使用方之一。
- **未执行/残余风险**：GCC 6.4 仅仓库源码对照（未实机）；MSVC/多机矩阵、`-m32`、全量 ctest 由集成统一执行；`make_tuple`/`ignore` 的非平凡载体常量求值 B-1 与 `move` 模块同源（1.1.6 B-1，`tuple.hpp` 未变）；tuple 内 T0 依赖仅 `CXX14_DETAIL_IS_FINAL` 一处；若平台头 `override_spec.hpp` 不可用（C++98 无 `__is_final` 且编译器 <4.7），`CXX14_DETAIL_IS_FINAL` 回退 0 不破坏编译（回退为非 final 处理，C++98 无 final 语义）。
- 报告：`docs/验证/1.1.7/tuple.md`（P0/P1/P2、真实证据、文件清单、残余风险）；1.1.6 历史报告 `docs/验证/1.1.6/tuple.md` 保留不回改。

## 13. 1.1.8 标准属性 / 对齐 / TLS 审查（task-200）

> 口径：C++14 参照唯一基准为 `third_party/gcc-6.4/include/c++/6/tuple`（GCC 6.4 libstdc++）；宿主 `std::tuple` 仅作标准强制可观察语义的补充对拍。`include/cxx14/tuple/**` 本轮**零改动**（1.1.6 constexpr 与 1.1.7 final/EBO 修复保持）；审计证据见 `docs/验证/1.1.8/tuple.md`。

### 13.1 结论（P0/P1/P2）

- **P0 代码修复：0 项**。tuple 模块内未发现本范围缺陷，`include/cxx14/tuple/**` 不改。
- **P1 登记：4 条 B 类边界**（§1 K10–K13、§7.2）：K10 cv 空元素布局、K11 对齐/over-aligned/`operator new`、K12 标准属性零消费点、K13 TLS 载体边界。
- **P2 同步**：新增 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`（5 TEST，`CONTRACT: tuple:K10`–`K13`）；新增 2 条 `NEG-STD: c++14` 负向（§3 #23–#24）；本契约计数/清单/§6/§7.2/§7.3/§8/§13 同步；报告 `docs/验证/1.1.8/tuple.md`。

### 13.2 标准属性（K12）：零消费点

- grep 证据（公开头 `include/cxx14/tuple/tuple.hpp`，静态检索 `attributes/tls/align/operator new` 四组均 rc=1 = 0 命中）：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 以及 `CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES_DEPENDENCY` 均 0 处；无 `memory_order_consume`/`kill_dependency`/依赖顺序消费点。
- 适用性：tuple 公开 API 全部正常返回（构造/赋值/`get`/`tie`/`make_tuple`/`forward_as_tuple`/`tuple_cat`/比较六件套/`swap`/`ignore`/`tuple_size`/`tuple_element`），无 `[[noreturn]]` 适用声明点、无 deprecated 公开名；不伪造可选设施。
- 哨兵：新 TU `StandardAttributeSurfaceIsClean` 以 `-Werror` 完整消费公开面；若误加 `[[deprecated]]`（调用告警转错）或对正常返回函数误加 `[[noreturn]]`（clang 诊断），编译即失败。T0 `attributes.hpp` 的 C++14 标准拼写映射由平台层/其它模块消费，tuple 不引用内部属性宏。

### 13.3 对齐与 `operator new`（K10/K11）

- 对齐：`alignas(16/32/64)` 元素对齐自然传递（`alignof(tuple<Over32,int>) == 32`、`sizeof == 64`；`tuple<Over64,char>` 128/64），栈、数组、`alignas` 缓冲 placement new 均满足；`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 tuple 公开头 0 使用（由成员/基类自然布局保证）。`-m32` 探针与 x86-64 结果一致。
- over-aligned 堆分配边界：C++14 无 aligned-new（`operator new(size_t, align_val_t)` 属 C++17）；g++ 15.2 严格档对 `new tuple<Over32,int>` 报 `-Waligned-new=` 并因 `-Werror` 失败（提示 `use '-faligned-new'` / `operator new(std::size_t)` 无对齐形参）；clang++ 22.1.2 无告警但实测 `addr_mod32=0` 属偶然、非库保证（g++ 去 `-Werror` 运行 `addr_mod32=16` 即未对齐）。库不伪造/不提供 aligned `operator new`；自然对齐 tuple（对齐 ≤ `max_align_t`）普通堆分配满足对齐。负向 `neg_tuple_overaligned_not_weakened.cpp` 守卫"对齐不被 tuple 弱化"（`alignof(tuple<Over32,int>) < 32` 时 `static_assert` 失败）。
- 与宿主 `std::tuple` 对拍：元素对齐/尺寸/EBO/placement 语义一致；不写具体字节数、不拿宿主 std 布局字节数当基准。

### 13.4 cv 空元素（K10）

- `tuple<const Empty,int>` / `tuple<volatile Empty,int>` 本库按成员存储（不参与 EBO）：本机探针（g++/clang++ × x86-64，g++ `-m32`）`sizeof=8 align=4`，只断可移植形态 `sizeof > sizeof(int)`；宿主 `std::tuple` 观察 `sizeof=4 align=4`，不当基准。
- 对照 GCC 6.4 源码：`_Head_base<Idx,_Head,true> : public _Head` 无 cv 空类排除，cv 空元素属其实现硬错边界（仅源码对照，未实机运行 GCC 6.4）。本库 `tuple<const Empty,int>` 可构造/`get`/比较；`tuple<volatile Empty,int>` 类型/尺寸/`tuple_element` 可用，逐元素构造因 C++14 `[tuple.cnstr]` 前置条件 `is_copy_constructible<volatile E>` 不成立被 SFINAE 拒绝（不硬错）；C++98 同形态由探针确认可实例化。

### 13.5 TLS（K13）

- 公开头 0 个 `thread_local`/`__thread`/内部 TLS 载体；标准 `[tuple]` 无 TLS 公开 API（无缺口，不新增公开 TLS API）。
- C++11+ 用户侧可 `thread_local cxx14::tuple<int,long long>` 自建每线程实例：新 TU `TlsPerThreadTupleIndependence` 以两个 `std::thread` 实测每线程值独立、地址互异、对齐满足（`reinterpret_cast<std::uintptr_t>(&t) % alignof(...) == 0`）、线程结束主线程状态不串扰；C++98 无 `thread_local`，不新增/不伪造载体，C++98 严格档编译通过。

### 13.6 验证记录（真实执行）

- 直跑全量（`/tmp/w118b-2-tuple/final_tests.out`，g++ 15.2.0 / clang++ 22.1.2，`-std=c++14`/`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：**50 PASS = 25 TU × 2 编译器**，`ALL_RC=0`；g++/clang++ 各 136 TEST（unit 13/88、cxx14 8/33、regression 4/15）。新 TU g++/clang++ 各 5/5 通过。
- 负向：`run_negative_tests.py --module tuple --cxx g++` 与 `--cxx clang++` 各 **24 项 PASS、FAIL 0**；新负向两编译器均按期望编译失败（`static assertion failed`）。
- 探针：`probe_align` 四变体（g++/clang++ × x86-64/`-m32`）输出一致：`tuple<Over32,int> sizeof=64 align=32 storage=64 addr_mod32=0`、`tuple<Empty,int> sizeof=4`、`tuple<Empty,Empty> sizeof=2`、`tuple<Over64,char> sizeof=128 align=64`；`probe_cv_empty` 三变体如上；`probe_overaligned_new` g++ 严格档 rc=1 / 去 `-Werror` 运行 `addr_mod32=16`、clang++ 严格档 rc=0 / 运行 `addr_mod32=0`；`probe_cxx98_no_tls` rc=0。
- 新 TU `-m32`：`g++ -m32`、`clang++ -m32` 严格档 `-fsyntax-only` 均 rc=0（未链接 32 位 gtest 运行）。
- 门禁：`check_contract_refs.py --module tuple`、`test_purity.py --module tuple --gate`、`check_test_includes.py --module tuple`、`check_license_headers.py`、`check_layer_edges.py`、`platform_guard.py` 以实际输出为准；`coverage_report.py --module tuple --gate` 以集成环境为准（新 TU 行号未纳入旧覆盖率基线，未改历史覆盖数字）。
- 未执行：GCC 6.4 实机运行、MSVC/macOS/ARM、`-m32` 全量 ctest、集成全量 ctest；`docs/验证/1.1.8/tuple.md` 逐条声明。

## 14. 1.1.9 声明与链接 / ODR 审查（task-226）

### 14.1 审查范围与基线

- 基线：`ver119/integration` @ `1df01f22`（1.1.8 收口后）；公开头 `include/cxx14/tuple/tuple.hpp` 1 个（4440 → 4450 行，+10 行）。
- 审计项：静态数据成员类外定义（`value` / `ignore` / `piecewise_construct`）、内部探针 `__tuple_occurrences::value` 的 ODR、公开 `value` 实体与内部链接、`using` 别名泄漏、hidden friend、`extern` / `extern "C"` / `extern template` / 显式实例化、匿名 namespace、默认实参、C++14 属性消费点、`tuple_size`/`tuple_element` 的 cv 特化、GCC 6.4 对照。
- 结论：P0 = 0；P1 = 1（`BUG-TUPLE-010`，模块内已修）；P2 = 2 类（2-TU ODR 测试 + C++14 负向；契约/报告同步）；B 边界 K14/K15；C/D 不变。

### 14.2 P1 修复：`__tuple_occurrences` 两特化 `value` 缺类外定义（BUG-TUPLE-010）

- 缺陷：`cxx14::detail::__tuple_occurrences<null_type, _Tp>::value`（:794 类内声明）与 `<typelist<_H, _Tail>, _Tp>::value`（:800）原本只有类内 `static const ::std::size_t value = ...;`，无类外定义；对它们取址/绑定 `const&` 等 odr-use 在链接期未定义。
- 证据（2-TU detail 探针，外部探针不落仓内测试——R14 禁止 tests 引用 `cxx14::detail`；探针位于 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/scratch/probes`）：修复前 g++ 15.2.0 / clang++ 22.1.2 × `-std=c++98`/`-std=c++14` × `-O0`/`-O2` = **8/8 链接失败**（每链接 2 个 `undefined reference to cxx14::detail::__tuple_occurrences<...>::value`）；修复后 **8/8 PASS**（输出 `det=20 bad=0`）。
- 公开 API 对照：公开 2-TU ODR 探针（`tuple_size<tuple<int,char,long>>::value` 取址/`const&` 绑定、0 元 `tuple<>`、`make_tuple<int,char>` 实例跨 TU、`ignore`/`piecewise_construct` 同 TU 同址与跨 TU 互异）修复前已 **16/16 PASS**（g++/clang++ × c++98/c++14 × -O0/-O2 × pre/post），无公开 ODR/链接缺口 → P0 = 0。
- 修复：`tuple.hpp:829`（null_type）与 `:832`（typelist）补类外定义（含 `:826-828` 说明注释，+10 行）；不改变公开行为、布局与 ABI；`__tuple_occurrences` 仍为 detail 内部名。
- 判定：P1（模块内最小修复，同 1.1.8 `BUG-TT-016` 口径）。B 边界 K14：detail 内部名不属公开契约面（R14 禁止测试引用，故仓内 2-TU 测试只锁公开面；detail 链接行为由外部探针/本报告锁定）；链接期负向不可表达（负向脚本只做 `-c` 编译失败）。

### 14.3 公开静态成员与实体边界（K15）

- `tuple_size<tuple<...>>` 与 `tuple_element` 由 `variadic/typelist.hpp` 提供；`tuple_size<tuple<...>>` 经继承 `integral_constant<::std::size_t, N>` 暴露 `value`，其类外定义由 `type_traits/type_traits.hpp` 提供（GCC 6.4 `tuple:1242-1244` 同为 `integral_constant` 载体）。
- `piecewise_construct`（:118）与 `ignore`（:3475）为命名空间作用域 `static ... const` 常量（内部链接），每 TU 各一份；2-TU 探针与宿主 std 对照（g++/clang++ `-std=c++14 -O2`：`ignore_same_tu=0 piecewise_same_tu=0`）形状一致；仓内 2-TU 正向测试锁定"取址跨 TU 一致实体"与"内部链接对象两 TU 地址互异"。
- K15：`ignore`/`piecewise_construct` 跨 TU 地址不同属内部链接语义（GCC 6.4 同形），不要求跨 TU 同址；`tuple_size` 的 `value` 跨 TU 同址（经 `integral_constant` 类外定义）。

### 14.4 审计通过项（无改动）

- 静态成员清单：`__tuple_occurrences` 2 特化（本次修复）；`piecewise_construct`、`ignore` 内部链接；`integral_constant::value` 由 type_traits 提供；无其它公开 static data member。
- friend 0、`inline` 0、`extern` 0、`extern "C"` 0、`extern template` 0、匿名 namespace 0；`using` 别名无泄漏（tuple 内无公开 using 声明）；默认实参均为标准可见默认；C++14 属性消费点 0（1.1.8 K12 保持）。
- GCC 6.4 对照：`ignore` 为 `const _Swallow_assign ignore{};`（tuple:1564）、`piecewise_construct` 为 `constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();`（`bits/stl_pair.h:75-79`）；`tuple_element` 越界负向 `neg_tuple_element_out_of_bounds.cpp` 既有；0~8 元上限（K5/K6）不变。

### 14.5 测试与门禁（真实执行）

- 新增：`tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp`（301 行；4 TEST；2 个 tuple-first 平凡/可默认构造 `static_assert`（1.1.9 F1）；20 标记 K14/K15；79 EXPECT/ASSERT）+ `_tu2.cpp`（122 行）；`tests/unit/tuple/odr_link_test.cpp`（276 行；4 TEST；20 标记 K14/K15；77 EXPECT/ASSERT）+ `odr_link_test_tu2.cpp`（118 行）；负向 `neg_cxx14_tuple_size_value_read_only.cpp`、`neg_cxx14_piecewise_construct_read_only.cpp`（均 `NEG-STD: c++14`；#25/#26）。
- 结果：g++ 15.2.0 / clang++ 22.1.2 严格档（`-std=c++14` / `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）新 2-TU 测试各 4/4 PASS（cxx14 与 unit 共 4 目标）；负向 `run_negative_tests.py --module tuple --cxx g++` 与 `--cxx clang++` 各 **26/26 PASS、FAIL 0**；`ctest -L cxx14_module_tuple` **27/27 PASS**（集成构建目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/build`；unit 14 + regression 4 + cxx14 9）；`check_contract_refs.py --module tuple` PASS（45 条 A/B 行、**141 标记/16 文件**）；`test_purity.py --module tuple --gate` 16/16 PASS；`check_test_includes.py --module tuple` PASS；`platform_guard.py` 10 项 FAIL 0；`layer_guard.py` / `api_guard.py` / `install_export_guard.py` PASS；`git diff --check` rc=0。
- 未执行：GCC 6.4 实机运行、MSVC/macOS/ARM、`-m32` 链接运行（仅 `-fsyntax-only` rc=0）、coverage 重跑（需覆盖率构建；本轮仅 +10 行类外定义、无新增分支，历史 1.1.8 基线 641/641、216/216）、全量 ctest（本机只跑 `cxx14_module_tuple` 27 项）、TSan/ASan（无并发/库内存语义改动）。
- 跨模块：无新增共享头改动；`value` 实体由 type_traits（`integral_constant`，1.1.9 修 `BUG-TT-017`）与 variadic/typelist（cv 转发）提供，已核对；`docs/验证/1.1.9/tuple.md` 记录逐条未执行声明。

## 15. 1.1.10 模板 / 成员属性与默认构造参与约束审查（task-246）

### 15.1 口径与结论

- 基准：GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/{tuple,bits/stl_pair.h}`（`_TC2` 默认构造约束 `tuple:555-598`、`__tuple_ctor_pass` 局部默认实参 `tuple:572-576`）；宿主 std（g++ 15.2 / clang++ 22.1.2）仅作标准强制可观察语义补充；实现定义项（默认构造 noexcept/平凡性、布局）锁 GCC 6.4。
- **P0 = 2**（模块内已修）：
  - P0-1：`detail::__tuple_ctor_pass` 原为空类、隐式零参构造公开，导致 `tuple<int>(1, {})`、`tuple<int,int>(1,2,{})`、`tuple_cat(t1, t2, {})` 中尾部 `{}` 被默认实参吸收而静默编译（GCC 6.4/std 硬错）；修 `explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass()`（`tuple.hpp:167-170`）。
  - P0-2：`tuple` 主模板零参构造原无元素参与约束（`_TC2` 等价），`tuple<NoDef>`/`tuple<int&>` 假阳可默认构造（std `is_default_constructible`=0），且 `tuple<ExplDef>` 未整体 explicit（`tuple<ExplDef> t = {}` 未被拒）；修 `CXX14_TT_CXX11` 档双约束零参构造（`tuple.hpp:172-262` helper + `:2133-2150` ctor；`_Dummy` 延迟 `enable_if` 防类模板实例化即求值硬错；C++98 档保留无约束单版本，K7-B 分档保持）。
- **P1 = 0**；**B 新增 2 项**：T4 默认构造 noexcept/平凡性锁 GCC 6.4（`is_trivially_default_constructible<tuple<int>>`=1、`is_nothrow_default_constructible<tuple<int>>`=0；宿主 std C++17 起变 1，不写等值）；K16 定长空源 `tuple_cat(t, {})` 载体边界（`const tuple<>&` 具体形参可绑定 `{}`，std 变参包不能推导而拒；显式 `tuple_cat(t, tuple<>())` 两侧合法）。
- **P2 = 3**：新 C++14 2-TU 正测 1 个目标（`tuple_cxx14_attr_ctor_test.cpp` 5 TEST + `_tu2.cpp`）；4 条 C++14 负向（§3 #27–#30）；契约/报告同步。
- 审计通过项：类型/成员/模板属性面（`tuple`/`tuple<>`/`pair` 接口/`get`/`tuple_size`/`tuple_element`/`make_tuple`/`tuple_cat`/比较/`swap`）与 GCC 6.4 声明形态一致；非 final 空元素 EBO、final 空元素成员存储、cv 空元素成员存储、对齐与 1.1.6/1.1.7/1.1.8/1.1.9 既有结论保持。
- K10 记录（不重开）：1.1.8 报告 K10 中「cv 空类不能作 GCC 6.4 `_Head_base` 基类」表述被本机探针证伪（`template<class T> struct B : public T {}; B<const Empty>` C++14 g++/clang++ 合法；宿主 `std::tuple<const Empty>` `is_empty`=1）；但 1.1.8 已按 B 登记 `tuple<const Empty,int>` 成员存储行为，本库保持与既有 1.1.8 测试/断言，不改行为、不重开 K10（B 边界继续有效，仅报告措辞修正）。

### 15.2 改动清单（写域内）

- `include/cxx14/tuple/tuple.hpp`：+123/-9 行（4450→4572 行）；无公开 API 增删、无布局/ABI 改动（helper 位于 `cxx14::detail`，`__tuple_ctor_pass` 仍 detail 名）。
  - `__tuple_ctor_pass`：`struct` → 显式 `explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass() {}`（`tuple.hpp:167-170`）。
  - `CXX14_TT_CXX11` 档新增 `detail::__tuple_implicit_default_probe`（`__helper`+`__test` SFINAE，`tuple.hpp:185-207`）、`__tuple_implicitly_default_constructible`（:198/:203）、`__tuple_all_default_constructible`（:210）、`__tuple_all_implicitly_default_constructible`（:225）、`__tuple_default_ctor_implicit_ok`/`__tuple_default_ctor_explicit_ok`（:244/:253，`_Dummy` 包装）。
  - `tuple` 主模板零参构造（`tuple.hpp:2133-2150`）：`#if CXX14_TT_CXX11` 两个模板 ctor——隐式 `enable_if<__tuple_default_ctor_implicit_ok<_Dummy,...>::value, bool>::type = true`；显式 `enable_if<__tuple_default_ctor_explicit_ok<_Dummy,...>::value, bool>::type = false>` + `explicit`；`#else` 保留 `CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}`。
- 新测试：`tests/cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp`（227 行；5 TEST；`// CONTRACT: tuple:T1/T4/T2/T3/K16/T1` 共 9 标记）+ `tests/cxx14/tuple/tuple_cxx14_attr_ctor_test_tu2.cpp`（55 行；辅助 TU；跨 TU 构造 `tuple<int>`/`tuple<tu2_explicit_default>`/`tuple<tu2_implicit_default> = {}`/`tuple_cat`）；只包含公开头 `<cxx14/tuple/tuple.hpp>`，无 detail/平台宏/条件编译。
- 新负向（`tests/negative/tuple/`，均 `NEG-STD: c++14`）：`neg_cxx14_tuple_empty_brace_ctor_pass.cpp`（`tuple<int> t(1, {})`）、`neg_cxx14_tuple_default_ctor_unconstrained.cpp`（`tuple<no_default> t`）、`neg_cxx14_tuple_cat_empty_brace_ctor_pass.cpp`（`tuple_cat(t1, t2, {})`）、`neg_cxx14_tuple_explicit_default_ctor_copy_init.cpp`（`tuple<explicit_default> t = {}`）。
- 契约本文件：§0/§1（T1–T4、K16）/§3（#27–#30）/§6/§7.2/§7.3/§8/§15。报告：`docs/验证/1.1.10/tuple.md`（9 节）。

### 15.3 验证记录（真实执行）

- 严格档直跑（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 静态库 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-2/{libgtest.a,gtest_main.o}`）：`tests/cxx14/tuple/` 10 个 `_test.cpp` 目标（含新 2-TU）g++ 10/10 PASS、clang++ 10/10 PASS；`tests/unit/tuple/` 14 TU + `tests/regression/tuple/` 4 TU（C++98）g++ 18/18、clang++ 18/18 PASS；新 TU 5/5 TEST PASS（两编译器）。
- 负向：`python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++` 与 `--cxx clang++` 各 **30/30 PASS、FAIL 0**（A 真实违规 0、C 客观未验证 0、B 已收口 0）。
- 契约：`python3 tools/check_contract_refs.py --repo . --module tuple` → **5/5 PASS**（50 条 A/B 行、147 标记/17 文件；K16 由 `// CONTRACT: tuple:K16` 锁定）。
- 纯度/包含：`python3 tools/test_purity.py --repo . --module tuple --gate` → **16/16 PASS**；`python3 tools/check_test_includes.py --repo .` → PASS（0 细粒度/detail include）。
- 独立构建 + ctest：`/home/wpx/桌面/tmp/cxx14-1110-tuple-w118b-2`（CMake Debug；只构建 tuple 相关 30 目标）→ `ctest -L cxx14_module_tuple -j2` **28/28 PASS**（unit 14 + regression 4 + cxx14 10；含新 `tuple_cxx14_attr_ctor_test`）。
- 探针（`/tmp/w118b-2-tuple/`，外部、不落仓）：默认构造矩阵 ours/std 一致（`is_default_constructible`/`is_trivially_default_constructible`）；`!is_constructible<tuple<int>, int, __tuple_ctor_pass>` 修复前假/修复后真；`tuple<int> t(1, {})`、`tuple_cat(t1,t2,{})` 修复前可编译/修复后两编译器硬错；`tuple<ExplDef> t = {}` 稳定被拒；`tuple_cat(t, {})` 修复前后均可用、std 拒；C++98 档 probe 确认 `is_default_constructible<tuple<NoDef>>`=1（K7-B 保留）。
- 既有 1.1.6 constexpr / 1.1.7 final / 1.1.8 对齐属性 TLS / 1.1.9 2-TU ODR 测试全数保持 PASS（`tuple_cxx14_constexpr_test` 5/5、`tuple_cxx14_attr_align_tls_test` 5/5、`tuple_cxx14_odr_link_test` 4/4 等）。

### 15.4 未执行与跨模块

- 未执行：GCC 6.4 实机（仅源码对照）、MSVC/macOS/ARM、`-m32` 实跑（本轮仅 g++/clang++ C++14/C++98 严格档；未做 `-m32 -fsyntax-only`）、coverage 重跑（历史 1.1.8 基线 641/641、216/216；本轮新增分支未重新采集）、全量 ctest/三机验收、ASan/UBSan/TSan（无并发/内存语义改动）。
- 跨模块：未改共享头/CMake/其它模块；`CXX14_DETAIL_CONSTEXPR`/`CXX14_TT_CXX11` 由平台层（T0 `attributes.hpp`/type_traits）提供，tuple 现有消费点保持；`tuple_cat` 定长/变参近似属 tuple 模块内部实现选择（K16，B）；无跨模块阻断项。

## 18. 1.1.11 负向测试修订（lead 接续）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 30 条。详细分类/依据/验证见 `docs/验证/1.1.11/tuple.md`。

- **结论**：30 条 → **30 条**（无删除）；分类 **N1 19 / N2 11 / N3 0**；N3 清零。库源码、正测、CMake 0 改动。
- **N2 11 条**：C++11/17 设施或 C++98 变参/右值边界——`neg_allocator_extended_ctor_not_provided.cpp`、`neg_apply_not_provided.cpp`、`neg_initializer_list_ctor_not_provided.cpp`、`neg_piecewise_pair_ctor_not_provided.cpp`、`neg_arity9_tuple.cpp`、`neg_make_tuple_arity9.cpp`、`neg_forward_as_tuple_rvalue.cpp`、`neg_tuple_cat_rvalue_source.cpp`、`neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp`、`neg_get_type_on_tag_tuple_not_provided.cpp`；均写替代/边界。
- **N1 19 条**：`get` 越界/歧义/缺失/空 tuple、`tuple` 元数/引用元素/void/显式构造、`compare` 元数不匹配、`tuple_element` 越界、`final` 继承、EBO 回归、over-aligned 保留、`piecewise_construct`/`tuple_size::value` 只读、`tuple_cat`/默认构造/`{}` 约束 P0 回归等。
- **N3 0**：逐条核对未发现锁内部名/私有访问/本应支持的合法接口缺口；原 30 条均为标准/载体边界。
- **验证**：`run_negative_tests.py --module tuple --cxx g++` **30/30 PASS**、clang++ **30/30 PASS**；`check_contract_refs.py --module tuple` 5/5 PASS；`test_purity.py --module tuple --gate` 16/16 PASS；`ctest -R tuple` **30/30 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（发布口径统一）；1.1.0–1.1.10 历史轮次；库源码/正测/CMake 零改动。
