# variadic 模块测试契约（`cxx14::typelist` / `cxx14::variadic::construct` / 元数宏族）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `variadic`（聚合头 `#include <cxx14/variadic/variadic.hpp>`；`typelist.hpp` 为模块内细头，黑盒测试经聚合头使用） |
| 公开头文件 | `include/cxx14/variadic/variadic.hpp`（928 行）、`include/cxx14/variadic/typelist.hpp`（376 行）；共 **2** 个公开头（排除 `detail/`；合计 1304 行） |
| 标准依据 | **[temp.variadic] 14.5.3**（本模块是 C++98 下对"一次调用的实参类型序列"的 scoped 模拟）+ **[meta] 20.15**（类型表算法的标准语义参照：tuple_size/tuple_element）+ 本库 scoped 承诺（`docs/cxx14兼容说明.md §5.1/§5.3/§5.4` 与头注释 §4/§6） |
| 测试目录 | `tests/unit/variadic/`（15 个 TU / 82 个 TEST）；`tests/cxx14/variadic/`（6 个 TU / 24 个 TEST：1.1.5 noexcept + 1.1.6 constexpr/auto/返回类型 + 1.1.7 virtual/override/final 复核 + 1.1.8 标准属性/对齐/TLS 复核 + 1.1.9 声明/链接/ODR 跨 TU + 1.1.10 类型/成员/模板属性）；`tests/negative/variadic/`（**10 条负向用例**——1.1.11 修订 14→10：N1 6 / N2 4 / N3 0，见 §13；7 条 C++98 档 + 3 条 C++14 档 `NEG-STD: c++14`）；跨模块断言见 `tests/integration/` |
| 历史缺陷 | `variadic.md`（git 历史归档）的 **VARIADIC-001**（P2/B1 文档契约与实现不一致）：`CXX14_TYPELIST((pair<int,int>))` 的"加括号 workaround"语言层不成立；逐条映射见 §1.1 |
| 完成状态 | **1.1.11 负向测试修订（task-277）**：N1/N2/N3 重分类 14→10（N1 6 / N2 4 / N3 0）：删 4 条 N3（原 #8/#9 锁内部判定器 `_M_lvalue_ok` 私有名、原 #10 锁载体自然对齐 ABI、原 #13 锁 B8 value-only 成员形状）；保留 10 条逐条补 C++14 依据/替代写法（§3 重编号、§13）；库实现头 0 改动（`variadic.hpp` 928 / `typelist.hpp` 376 行），P0 = 0；负向 10 条（7 C++98 + 3 C++14），`tests/cxx14/variadic/` 6 TU / 24 TEST（未改）、`tests/unit/variadic/` 15 TU / 82 TEST（未改）；报告 `docs/验证/1.1.11/variadic.md`。**1.1.10 类型 / 成员 / 模板属性审查（task-255）**：P0 = 0、库实现头 0 改动（两公开头仍 928 / 376 行）；逐公开类型/成员面/模板层对照 GCC 6.4 与 C++14 强制语义：`tuple_size`/`tuple_element`/`contains`/`index_of` 值/类型面与 `std::tuple` 对拍一致、`construct` 0~8 元成员面（`value_type`/`typelist_type`/`arity`/`paramN`/`lparamN`）与运行期一致；新登记 B 边界 3 条（B8 value-only 常量载体/非聚合 cv 转发、B9 `extern template` C++98 不可用、B10 内部 `detail` 静态常量无类外定义，§1.6）；新增 C++14 类型/成员/模板对拍测试 1 组 2 TU（6 TEST / 43 标记）、C++98 单元测试 1 TU（3 TEST / 20 标记）、负向 2 条（12→14）；`tests/cxx14/variadic/` 合计 6 TU / 24 TEST，`tests/unit/variadic/` 合计 15 TU / 82 TEST；报告 `docs/验证/1.1.10/variadic.md`。**1.1.9 声明与链接审查（task-235）**：P0 = 0、库实现头 0 改动（两公开头仍 928 / 376 行）；逐行审计声明修饰、类外定义、默认实参、取址与 ODR、友元/using/匿名命名空间/`extern`：`using` 0、`extern` 0、`friend` 0、`inline` 0、匿名命名空间 0、非内联函数定义 0；模板静态成员 `value`/`npos` 在部分特化均有类外定义（`typelist.hpp` :225、:236–:237、:247–:249、:354–:372 等），全特化 `tuple_size<null_type>::value` 无类外定义属既有 B 边界（只读值可用、不可 odr-use，§1.5 B4）；`typelist<H, T = null_type>` 默认实参是唯一一处（B5）；`tag` 前向声明与 `move.hpp` 定义包含顺序无关（B6）；`construct` 1~8 元 `apply`/`in_place` 双族同名重载取址须函数指针类型消歧（B7，负向固化）；新增 2-TU 链接/ODR 测试 `tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp`（1 TU / 5 TEST / 27 条 `// CONTRACT:` 标记，含 `_tu2.cpp` 与 `_shared.hpp`）与负向 1 条，共 12 条；`tests/cxx14/variadic/` 合计 5 TU / 18 TEST；报告 `docs/验证/1.1.9/variadic.md`。**1.1.8 标准属性 / 对齐 / TLS 审查（task-205）**：P0 = 0、库实现头 0 改动；两公开头（`variadic.hpp` 928 行、`typelist.hpp` 376 行）标准属性/对齐/TLS 语法消费 0 命中（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`alignas`/`alignof`/`thread_local`/`__thread`/`CXX14_NORETURN`/`CXX14_ALIGN*` 均 0；`noexcept`/`CXX14_DETAIL_NOEXCEPT` 仅 `:11` 头文件路径与 `:40/:42/:43` 头注释，代码行 0 消费）；元载体（`null_type`/`typelist`/`tuple_size`/`tuple_element`/`contains`/`index_of`/`push_front`/`push_back`/`concat`/`construct`）为空类型自然对齐 1、无 over-aligned 包装；`construct::in_place` 对 `alignas(32/64)` 目标与 `aligned_storage` 按目标对齐落位、`apply` 对基本对齐目标自然对齐；over-aligned 目标堆 `new` 为 C++14 环境/实现定义边界（g++ 严格档 `-Werror=aligned-new=` 报错、clang 无告警）；库无公开/内部 TLS 载体，`thread_local` 为 C++11 关键字（C++98 档不可用），TLS 不豁免 0 元 `apply()` 对目标默认构造的要求；新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp` 1 TU / 5 TEST / 77 处静态断言 + 3 条契约标记（B1–B3）；负向 2 条，共 11 条；`tests/cxx14/variadic/` 合计 4 TU / 13 TEST；报告 `docs/验证/1.1.8/variadic.md`。**1.1.7 接口属性族复核（task-181）**：`virtual`/`override`/`final` 审计 P0 = 0、库实现头 0 改动（无虚函数/用户声明析构/`override`/`final` 关键字；继承面仅 9 处 `typelist` cv 转发公开继承，非多态 trait；`construct` 只做 `new`/placement new 构造，final 与多态 final 派生目标均成立；`_M_lvalue_ok` 私有访问控制由双档负向锁定；`-Wsuggest-override` 0 告警）；新增 `tests/cxx14/variadic/variadic_cxx14_final_test.cpp` 1 TU / 4 TEST / 62 处静态断言 + 20 条契约标记；`tests/cxx14/variadic/` 合计 3 TU / 8 TEST；负向 9 条；报告 `docs/验证/1.1.7/variadic.md`。**1.1.6 属性族轮交付**：审计 `typelist` / `variadic::construct` / 元数宏族的 constexpr、auto/decltype(auto) 与返回类型（P0 = 0；`apply`/`in_place` 含 `new` 不可 constexpr、`tuple_size<null_type>::value` 不可 odr-use 均为既有 B 边界，报告 `docs/验证/1.1.6/variadic.md`）；新增 `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp` 1 TU / 3 TEST / 83 处静态断言（51 直接 + 32 经断言助手宏展开），对拍类型表常量的常量表达式可用性/声明类型、`tuple_size`/`contains`/`index_of` 与 cv 转发、`tuple_element` cv 并集、`apply`/`in_place` 0~8 元右值族/左值族精确返回 `T*`、左值族函数指针类型与 `auto`/`decltype(auto)` 调用侧推导；`tests/cxx14/variadic/` 合计 2 TU / 4 TEST。**1.1.5 异常规范轮**：契约 34 行（A 10 / B 22 / C 2 / D 0）；`tests/unit/variadic/` 14 个 TU / 79 TEST；负向 7 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module variadic`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module variadic --gate` 输出为准 |

**A/B/C/D 计数**：A 类 10 行、B 类 22 行（A/B 契约行 32 条）、C 类 2 行、D 类 0 行（共 34 行）；另 §1.4 1.1.8 B 类边界 3 条（B1–B3）、§1.5 1.1.9 B 类边界 4 条（B4–B7）与 §1.6 1.1.10 B 类边界 3 条（B8–B10），B 边界行共 10 条；逻辑总计 44 行。
A 类 = 与 C++14 真变参模板/标准类型表语义等价；B 类 = C++98
载体边界（0~8 元、`const A&` 转发、tag 透传、宏扩展依赖 C99）；C 类 = 不可诚实
模拟、显式不提供（可变参模板语法/参数包/引用折叠/完美转发；含裸逗号宏实参的
"括号 workaround"承诺不成立，必须 typedef 中转）。

> **1.1.6 属性族审计**：`typelist.hpp` 与 `variadic.hpp` 均无 `constexpr` / `auto` / `decltype(auto)` / 尾置返回（`grep` 0 命中，唯一命中是头注释里的 `CXX14_DETAIL_NOEXCEPT` 字样）；`construct::apply`/`in_place` 函数体含动态/placement `new`，C++14 [expr.const] 与 g++/clang++ 的 `-Winvalid-constexpr` 均禁止在 constexpr 函数体调用 `operator new`，故不标注 constexpr（B 边界，非 P0）；`tuple_size<null_type>::value` 无类外定义、不可 odr-use（既有 B 边界，常量表达式/`static_assert` 仍可用，测试用一元 `+` 只做运行期读取）；`tuple_size`/`contains`/`index_of::value`/`index_of::npos` 的声明类型与 std 的 `const std::size_t` / `const bool` 常量成员同形，可作 C++14 常量表达式。`construct` 的 `apply`/`in_place` 0~8 元（右值族与左值族重载）返回类型逐项精确为 `T*`，左值族是函数模板（显式模板实参后函数指针类型为 `T*(...)`），`auto`/`decltype(auto)` 调用侧推导均为 `T*`；无 P0、无库改动。对拍测试见 `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`（覆盖 #3~#6、#17~#19 标记），报告见 `docs/验证/1.1.6/variadic.md`。

## 1. 接口契约表

> 一行一个公开接口/语义承诺。A = 语义等价（与 C++14 真变参模板语义对齐）；
> B = 有边界近似（边界已写并测）；C = 不可诚实模拟（未提供，负向固化）；D = 现代标准已废弃/移除（本模块无）。
> 每行"测试证据"给出 gtest 用例或负向文件名。

| # | 接口签名 | A/B/C/D | 标准依据 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试证据 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::null_type` 类型表终结符 | B | [temp.variadic] 14.5.3 的 C++98 编码 | 空表；所有尾递归算法的基例 | 本库扩展名（标准无此名） | — | — | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, BasicStructure)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 2 | `cxx14::typelist<H, T=null_type>`（`head`/`tail`） | B | 同上 | 尾递归类型序列；单元素表可写 `typelist<int>` | 本库扩展名；类型表本身**无元数上限** | — | — | `unit/variadic/variadic_typelist_boundary_test.cpp:TEST(VariadicTypelistBoundary, DeepTableQueries)`；`unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, BasicStructure)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)` | `[x]` |
| 3 | `tuple_size<TL>::value` | A | [meta] 20.15.1（参照） | 空表 0；N 元 = N | 无 std 同名设施可对照，语义按 tuple_size 定义 | — | O(N) 模板递归 | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, TupleSize)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 4 | `tuple_size<cv TL>::value` 转发 | A | [meta] 20.15.1 cv 转发 | `const/volatile/const volatile` 表长度不变 | — | — | O(N) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, TupleSize)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 5 | `tuple_element<I, TL>::type` | A | [meta] 20.15.2（参照） | 第 I 元类型（0 计）；越界无特化 → 编译失败 | I 必须 `< tuple_size`；深表 64 元可编译 | — | O(I) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, TupleElement)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 6 | `tuple_element<I, cv TL>::type` | A | [meta] 20.15.2 cv 语义 | cv 表元素加相同顶层 cv；元素已带 cv 时幂等 | 函数类型元素不做 cv（C++98 限制，见 §6） | — | O(I) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, TupleElement)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 7 | `contains<TL, T>::value` | B | 本库 scoped 承诺 | TL 是否包含 T（恒等匹配，不忽略 cv） | 命中即止（头部匹配偏特化）；重复类型为真 | — | O(命中位置) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, Contains)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 8 | `contains<cv TL, T>::value` 转发 | B | 本库 scoped 承诺 | 表级 cv 不改结果（元素恒等匹配） | 与 tuple_size 的 cv 转发口径一致 | — | O(命中位置) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, Contains)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 9 | `index_of<TL, T>::value` | B | 本库 scoped 承诺 | 首次出现下标；未命中 = 表长（**哨兵不是 -1**） | 命中即止；重复类型取首个；空表 0 | — | O(命中位置)/O(N) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, IndexOf)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 10 | `index_of<TL, T>::npos` | B | 本库 scoped 承诺 | 恒等于表长（命中/未命中两种特化都定义） | **声明不初始化、延迟定义**：只读 value 不实例化 tuple_size（首元命中深表 O(1)） | — | 命中即止 | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, IndexOf)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 11 | `index_of<cv TL, T>::value` 转发 | B | 本库 scoped 承诺 | 表级 cv 不改结果 | 同上 | — | — | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, IndexOf)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 12 | `push_front<TL, T>::type` | B | 本库 scoped 承诺（std::tuple 无对应） | 插到表首；空表 → 单元素表 | 8+8 深表可用 | — | O(N) | `unit/variadic/variadic_typelist_boundary_test.cpp:TEST(VariadicTypelistBoundary, DeepTableTransforms)`；`unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, Transforms)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 13 | `push_back<TL, T>::type` | B | 本库 scoped 承诺 | 追加表尾；空表 → 单元素表 | 64 元深表尾插 = 65 元 | — | O(N) | `unit/variadic/variadic_typelist_boundary_test.cpp:TEST(VariadicTypelistBoundary, DeepTableTransforms)`；`unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, Transforms)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 14 | `concat<TL1, TL2>::type` | B | 本库 scoped 承诺 | TL2 接在 TL1 后；空+空/空+表/表+空/表+表 | 8+8=16 元（类型表无上限） | — | O(N1) | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelist, Transforms)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)` | `[x]` |
| 15 | 类型表深表查询（64/96 元） | B | 本库 scoped 承诺 | 递归算法受编译器模板深度限制，不设人为上限 | 64 元 tuple_size/element、96 元首元 index_of 命中 | — | O(N) | `unit/variadic/variadic_typelist_boundary_test.cpp:TEST(VariadicTypelistBoundary, DeepTableQueries)`；`unit/variadic/variadic_typelist_boundary_test.cpp:TEST(VariadicTypelistBoundary, DeepTableTransforms)` | `[x]` |
| 16 | `variadic::construct<T, TL>` 主模板 | B | [temp.variadic] 14.5.3 的 C++98 编码 | 以 T + 类型表为键分派到 0~8 元特化；**9 元以上无特化 → 编译失败**（诚实不可用，不静默截断） | 元数上限 8 与全库变参 API 统一（兼容说明 §5.4） | — | O(1) 分派 | `unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, MetaTypes)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)` | `[x]` |
| 17 | `construct::apply(...)` 0 元 | A | 等价 `new T()` | 堆分配并默认构造，返回新对象 | T 需可默认构造 | 分配/构造异常透传 | O(1) | `unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, ArityMatrixApply)`；`unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, CtorExceptionPropagates)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, ConstructReturnTypesAreTargetPointer)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, AutoAndDecltypeAutoDeduceTargetPointer)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)` | `[x]` |
| 18 | `construct::apply(a1..aN)` 1~8 元 | A | 等价 `new T(args...)` | 逐实参交给 T 的构造函数；元数与类型表一致 | 实参按 `const A&` 或引用元素按 `A&`（#20~#25） | 构造/分配异常透传 | O(1) | `unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, ArityMatrixApply)`；`unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, ArityExceptionPropagates)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, ConstructReturnTypesAreTargetPointer)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, AutoAndDecltypeAutoDeduceTargetPointer)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)` | `[x]` |
| 19 | `construct::in_place(storage, ...)` 0~8 元 | A | 等价 placement `new(storage) T(args...)` | 在给定原始内存就地构造，返回 storage 地址；不额外分配（make_shared 单次分配路径） | 调用方保证对齐/生存期/手动析构 | 同上 | O(1) | `unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, ArityMatrixInPlace)`；`unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, ArityExceptionPropagates)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, ConstructReturnTypesAreTargetPointer)`；`cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:TEST(VariadicCxx14ConstexprAuto, AutoAndDecltypeAutoDeduceTargetPointer)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)` | `[x]` |
| 20 | `construct::value_type` / `typelist_type` / `arity` / `param1..paramN` | B | 本库 scoped 承诺 | 元数据类型自查：arity == 类型表元数；paramN 为转发形参类型 | paramN 是 `detail::construct_param` 的公开结果类型（测试可直接使用） | — | — | `unit/variadic/variadic_construct_test.cpp:TEST(VariadicConstruct, MetaTypes)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)` | `[x]` |
| 21 | 值元素转发：`typelist<A>` → `const A&` | A | C++14 值传递语义的 C++98 近似 | 目标按值形参时恰好一次拷贝（无额外拷贝） | 不模拟转发引用；以拷贝计数断言 | 拷贝异常透传 | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, ValueConstRef)` | `[x]` |
| 22 | 引用元素转发：`typelist<A&>` → `A&` | A | C++14 左值引用语义 | 绑定原对象、写穿可见 | 避免 C++98 非法"引用的引用"（`const A&` 无法用于引用元素） | — | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, ReferenceElement)` | `[x]` |
| 23 | 函数类型元素：`typelist<R(A1..)>` → `R(&)(A1..)` | B | C++14 函数引用传递语义 | 绑定函数左值，不衰变；0~8 形参函数类型特化矩阵 | 超过 8 形参请写函数指针类型元素 | — | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, FunctionElementMatrix)` | `[x]` |
| 24 | 数组元素：`typelist<A[N]>` → `const A(&)[N]` | A | C++14 数组引用语义 | 绑定原数组，不衰变/不拷贝 | N 由类型表元素固定 | — | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, ArrayElement)` | `[x]` |
| 25 | volatile 元素：`typelist<volatile A>` → `const volatile A&` | B | C++98 载体 | 只读访问 volatile 原对象 | 目标 ctor 形参写 `const volatile A&` | — | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, VolatileAndMemberPointer)` | `[x]` |
| 26 | 成员指针元素：`typelist<A B::*>` → `const A B::* const&` | B | C++98 载体 | 成员指针按 const 引用转发 | — | — | O(1) | `unit/variadic/variadic_forward_test.cpp:TEST(VariadicForward, VolatileAndMemberPointer)` | `[x]` |
| 27 | `tag<X>` 元素透传（不解读、不拷贝） | B | 本库移动载体互操作（兼容说明 §5.3） | 类型表元素写 `cxx14::tag<X>`，调用点 `cxx14::move(x)`；construct 以 `const tag<X>&` 原样透传，消费侧 `T(const tag<X>&)` 自行 `get()` | tag 只做前向声明；使用 tag 形态须包含 `<cxx14/move/move.hpp>`（或伞头）；移动职责在目标类型 | 目标 ctor 异常透传 | O(1) | `unit/variadic/variadic_tag_test.cpp:TEST(VariadicTag, TagPassThroughPreservesIdentity)`；`unit/variadic/variadic_tag_test.cpp:TEST(VariadicTag, TagConsumerOwnsMoveResponsibility)`；`unit/variadic/variadic_tag_test.cpp:TEST(VariadicTag, TagForwardedAsConstReference)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TagForwardingComposesAcrossTusAndUsesForwardDeclaration)` | `[x]` |
| 28 | `CXX14_TYPELIST_1..8` 固定元数宏 | B | 本库 scoped 承诺 | 展开为 1~8 元 `cxx14::typelist`；严格标准路径（不依赖 C99 变参宏） | 宏实参含裸逗号类型必须先 typedef | — | — | `unit/variadic/variadic_macro_test.cpp:TEST(VariadicMacro, FixedArityMacros)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)` | `[x]` |
| 29 | `CXX14_TYPELIST(...)` 统一入口（1~8 元） | B | 本库 scoped 承诺（便利层） | 按实参个数分派到固定元数宏 | 依赖 `__VA_ARGS__` 扩展（仅 g++/clang++ 等支持；严格标准路径用 #28）；0 元不提供（空表写 `null_type`）；嵌套展开出裸逗号会计数错（§6） | — | — | `unit/variadic/variadic_macro_test.cpp:TEST(VariadicMacro, UnifiedEntry)`；`unit/variadic/variadic_macro_test.cpp:TEST(VariadicMacro, MacroAsTypeArgument)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)` | `[x]` |
| 30 | 9~16 元诊断：`CXX14_TYPELIST_9..16` 命中显式错误宏 | B | 本库 scoped 承诺 | 超过 8 元必编译失败，诊断稳定含 `CXX14_TYPELIST_ARITY`（不静默截断） | >16 个实参超出计数哨兵，不承诺诊断文本 | — | — | `unit/variadic/variadic_macro_test.cpp:TEST(VariadicMacro, NargCount)` | `[x]` |
| 31 | `CXX14_PP_NARG(...)` 计数 1~16 | B | 本库预处理设施（公开便利层） | 数出实参个数（哨兵表上限 16） | 9~16 只用于诊断分派，不是接口上限 | — | — | `unit/variadic/variadic_macro_test.cpp:TEST(VariadicMacro, NargCount)`；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)` | `[x]` |
| 32 | 含裸模板逗号的类型实参：必须 typedef 中转 | C | 预处理固有限制（VARIADIC-001 固化） | `CXX14_TYPELIST(std::pair<int,int>)` / `CXX14_TYPELIST((std::pair<int,int>))` 均**编译失败**；正确写法是先 `typedef pair_ii` 再传 | 头注释旧版"整体加括号后手动展开"的承诺在语言层不成立（括号不是合法 type-id 的一部分）；负向固化 | — | — | 负向 `neg_variadic_bare_template_comma.cpp`、`neg_variadic_paren_workaround.cpp`；正向 `variadic_macro_test.cpp:CommaTypeViaTypedef`（typedef 中转成功） | `[x]` |
| 33 | 可变参数模板语法 / 参数包展开 / 引用折叠 / 完美转发 | C | [temp.variadic] 14.5.3 | **不提供**（C++98 语言不可表达）；本模块用显式类型表 + 固定元数特化替代 | 不支持 `template<class...> `、`Args&&...`、包展开 | — | — | 契约声明 + 头注释 §4；负向 `neg_variadic_bare_template_comma.cpp`、`neg_variadic_paren_workaround.cpp`（并见 #16/#30） | `[x]` |
| 34 | `detail::reverse`（文档承诺的 `reverse` 变换） | B | 本库 scoped 承诺的**文档-实现偏差** | 头注释 @brief 曾列 `reverse` 为变换；task-45 集成后实现移入 `cxx14::detail::reverse`（与 `<algorithm>` 公开面 `cxx14::reverse` 函数同名冲突） | 公开契约**不含** `reverse`；本契约按实现事实登记，测试不把 detail 当公开面（黑盒不测） | — | — | `unit/variadic/variadic_typelist_test.cpp:TEST(VariadicTypelistTransforms, PublicTransformsWithoutReverse)` | `[x]` |

### 1.1 历史逃逸缺陷逐条映射

| 历史缺陷 | 契约行 | 测试/负向证据 | 结论 |
|---|---|---|---|
| **VARIADIC-001**（P2/B1）：`variadic.hpp:462` 注释承诺"宏实参含裸逗号（如 `std::pair<int,int>`）可整体加一层括号后手动展开"——**语言层不成立**：`CXX14_TYPELIST((T))` 展开成 `typelist<(T), null_type>`，括号不是合法 type-id 部分，g++/clang++ 均报错；括号只影响预处理计数 | #32 | 负向 `neg_variadic_paren_workaround.cpp`（括号 workaround 必须失败）；`neg_variadic_bare_template_comma.cpp`（裸逗号必须失败）；正向 `variadic_macro_test.cpp` 用 typedef 中转后成功 | 契约明确：**含逗号模板实参必须 typedef 中转**；该缺陷属文档承诺与实现不一致（无运行期行为偏差），**不修库**，按 lead 口径登记为 C 类边界 + 负向固化。**修复状态：已修复。** `9dfdad6`（task-111）删除头注释旧承诺并改为正确结论、兼容说明 §4 同步；task-164 补正向用例 `variadic_macro_test.cpp:CommaTypeViaTypedef` 并更新本行状态 |
| 文档-实现偏差 2：`typelist.hpp` @brief 把 `reverse` 列为公开变换，实际在 `cxx14::detail::reverse`（task-45 集成决定） | #34 | 无正向测试（黑盒不测 detail）；契约 §6 记录偏差事实 | 公开契约按实现事实登记，不承诺 `cxx14::reverse` 类型工具 |

### 1.4 1.1.8 标准属性 / 对齐 / TLS B 类边界（task-205）

| # | 契约点 | 类 | 标准条款 | 语义 / 边界 | 测试证据（用例 / 负向 / 报告） | 覆盖 |
|---|---|---|---|---|---|---|
| B1 | 标准属性零消费点（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`） | B | [dcl.attr.noreturn] / [dcl.attr.deprecated] / [dcl.attr.dep]（C++14 7.6） | 本模块公开接口无标准属性适用项：构造失败由类型系统/静态断言表达，无 `noreturn` 函数、无弃用承诺、无依赖传播（`carries_dependency`）语义；库不消费任何标准属性，C++98 档也不借扩展属性模拟 | 头内 `[[` / `CXX14_NORETURN` / `CXX14_ALIGN*` 均 0 命中；`[[deprecated]]` / `[[noreturn]]` 仅作编译器强制力探针（不入库）；`tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp:TEST(VariadicCxx14AttrAlignTls, PublicSurfaceIsUsableWithoutStandardAttributeConsumption)`；报告 `docs/验证/1.1.8/variadic.md` §2.1/§7 | `[x]` |
| B2 | 对齐：元载体自然对齐 1；`construct` 目标对齐继承与 over-aligned 边界 | B | [basic.align] 3.11 / [expr.new] 5.3.4 / [meta] 20.15 | 元载体（`null_type`/`typelist`/`tuple_size`/`tuple_element`/`contains`/`index_of`/变换/`construct`）为空类型 `alignof = 1`、无 `alignas`/`aligned_storage` 包装；`construct::apply` 的 `new T(...)` 与 `in_place` 的 `::new (storage) T(...)` 使目标按自身自然对齐；over-aligned 目标（`alignas(32/64)`）可经 `alignas` 原始缓冲或 `aligned_storage` 放置构造；C++14 无 aligned `operator new`，over-aligned 堆 `new` 不保证对齐 | 堆 `new` over-aligned 在 g++ 严格档命中 `-Werror=aligned-new=` 编译失败、非 `-Werror` 告警且本机对齐、clang 无告警（环境/实现定义边界，非 P0，见报告 §2.2/§5）；`tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp:TEST(VariadicCxx14AttrAlignTls, MetaCarriersHaveNaturalAlignmentAndNoOverAlignment)`、`InPlaceRespectsTargetAlignmentIncludingOverAlignedCarriers`、`ApplyUsesNaturalAlignmentForFundamentalTargets`；1.1.11 修订：原负向 `neg_variadic_not_overaligned.cpp` 锁载体自然对齐 ABI（N3）已删除（§13），对齐回归由本行正测 `alignof(...) == 1` 承担；报告 `docs/验证/1.1.8/variadic.md` §2.2/§7 | `[x]` |
| B3 | TLS：无公开/内部 TLS 载体；`thread_local` 存储与 0 元默认构造约束 | B | [dcl.thread] / [basic.start]（C++14 3.7.2 / 9.4.2） | 库不提供 TLS 公开 API，头内无 `thread_local` / `__thread` 内部载体；C++11+ 用户可自建 `thread_local` 对齐存储并配合 `construct::in_place` 构造目标，各线程独立；TLS 不豁免 `construct` 0 元 `apply()` 对目标 `T` 可默认构造的要求 | `thread_local` 是 C++11 关键字，C++98 档不可用（C++98 只有非标准 `__thread` 扩展；B 类边界）；`tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp:TEST(VariadicCxx14AttrAlignTls, ThreadLocalStorageCarriesIndependentConstructedTargets)`；负向 `neg_variadic_thread_local_no_default_ctor.cpp`；报告 `docs/验证/1.1.8/variadic.md` §2.3/§7 | `[x]` |

### 1.5 1.1.9 声明与链接 B 类边界（task-235）

| # | 契约点 | 类 | 标准条款 | 语义 / 边界 | 测试证据（用例 / 负向 / 报告） | 覆盖 |
|---|---|---|---|---|---|---|
| B4 | `tuple_size<null_type>::value` 不可 odr-use | B | [basic.def.odr] 3.2 / [temp.expl.spec] 14.7.3 | `tuple_size<null_type>` 是全特化类，`value` 在 header-only C++98 下无法给出类外定义（多 TU 会多重定义）；作为常量表达式读取可用，取地址/绑定引用须实例化定义 → 链接失败（与 GCC 6.4 `std::tuple_size` 类外定义语义的 C++98 载体差异）；模板部分特化 `tuple_size<typelist<...>>`/`contains`/`index_of` 的 `value` 与 `index_of::npos` 均有类外定义，可安全 odr-use | `cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)`（模板特化跨 TU 取址链接）与 `TEST(VariadicCxx14LinkOdr, NullTypeTupleSizeIsValueOnlyBoundary)`（`// CONTRACT: variadic:B4`，全特化只读值）；报告 `docs/验证/1.1.9/variadic.md` §2.3/§5 | `[x]` |
| B5 | `typelist<H, T = null_type>` 默认实参 | B | [temp.param] 14.1 / [dcl.fct.default] 8.3.6 | 两公开头默认实参仅此 1 处（类模板尾参数）；C++98/14 语义一致；跨 TU 以 `typelist<int>` 与 `typelist<int, null_type>` 两种写法互换/取址结果一致；`construct` 的 `apply`/`in_place` 无默认实参，`paramN`/`lparamN` 显式 | `cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)`（`// CONTRACT: variadic:B5`） | `[x]` |
| B6 | `tag<X>` 前向声明与定义包含顺序 | B | [temp.param] 14.1 / [basic.def.odr] 3.2 | `variadic.hpp` 对 `cxx14::tag` 只做前向声明（`:60` 附近），不依赖 `move.hpp` 完整定义；先含 `variadic.hpp` 后含 `move.hpp`（或反向）、或经伞头均可编译链接；仅当目标 ctor 实际调用 `tag::get()` 时才需完整定义 | `cxx14/variadic/variadic_cxx14_link_odr_test.cpp:TEST(VariadicCxx14LinkOdr, TagForwardingComposesAcrossTusAndUsesForwardDeclaration)`（`// CONTRACT: variadic:B6`，跨 TU 传 `tag<X>` 并由定义方消费） | `[x]` |
| B7 | `construct::apply`/`in_place` 重载族取址须函数指针类型消歧 | B | [over.over] 13.4 / [temp.over] 14.8.1 | 1~8 元特化的 `apply`/`in_place` 各有 const&/值转发族（#17~#19）与左值族（转发引用折叠近似）两族同名重载；取址须以目标函数指针 typedef 消歧，`auto p = &...::apply` 等裸取址无法唯一确定重载集，必须编译失败；成员函数指针类型随族而异 | 负向 `neg_variadic_apply_address_ambiguous.cpp`（`NEG-STD: c++14`）；`cxx14/variadic/variadic_cxx14_link_odr_test.cpp` 以 typedef 函数指针取址验证两族跨 TU 可寻址（`// CONTRACT: variadic:17` 等）；报告 `docs/验证/1.1.9/variadic.md` §5 | `[x]` |

### 1.6 1.1.10 类型 / 成员 / 模板 B 类边界（task-255）

| # | 契约点 | 类 | 标准条款 | 语义 / 边界 | 测试证据（用例 / 负向 / 报告） | 覆盖 |
|---|---|---|---|---|---|---|
| B8 | `tuple_size` / `contains` / `index_of` 为 value-only 常量载体；cv 转发类非聚合 | B | [tuple.helper] 20.4.2.5 / [class.prop] 9 | 三者为最小 value 载体：`tuple_size<TL>::value`（`const size_t`）与 `contains`/`index_of::value`/`npos`（`const bool`/`const size_t`）均为类内 `static const`；**不派生 `integral_constant`**、不提供 `value_type`/`type`/`operator value_type()`/`operator()`（与 GCC 6.4 `std::tuple_size` 的 UnaryTypeTrait/integral_constant 形状不同，仅以 `value` 语义对拍）；1.1.11 记**释放候选/待立项**（§13）：对齐需扩成员面，本轮不改库、1.1.12 再定、不列 P0；12 个 cv 转发形态（`tuple_size<{const,volatile,cv} TL>`、`tuple_size<{const,volatile,cv} null_type>`、`contains<{const,volatile,cv} TL, ...>`、`index_of<{const,volatile,cv} TL, ...>`）因公开继承 `: tuple_size<TL>`（等）在 C++14 下 `__is_aggregate=0`，非 cv 载体为聚合（=1）；`tuple_element<I, cv TL>` 经 `add_const/add_volatile/add_cv` 计算 `type`、不派生；`tuple_size<null_type>::value` 的只读性另见 B4 | `tests/cxx14/variadic/variadic_cxx14_type_member_template_test.cpp:TEST(VariadicCxx14TypeMemberTemplate, TupleSizeMemberSurfaceIsValueOnlyBoundary)`（value-only 成员面、非 `integral_constant`、std 对拍探针、聚合/non-aggregate 见报告 §3/§6）；负向 `neg_variadic_tuple_size_value_const_assign.cpp`（`NEG-STD: c++14`，1.1.11 重编号 §3 #10）；原 `neg_variadic_tuple_size_value_type_absent.cpp` 按 N3 删除（§13，释放候选/待立项）；报告 `docs/验证/1.1.10/variadic.md` §3/§6 | `[x]` |
| B9 | 显式实例化 / `extern template` 仅 C++14 可用，C++98 不可表达 | B | [temp.explicit] 14.7.2 / [temp.spec] 14.7 | `extern template` 声明与显式实例化定义自 C++11 起才有；C++98 档不能禁用隐式实例化，等价面由"头文件模板跨 TU 自然共享实体/ODR 链接"承担；C++14 档 `_test_tu2.cpp` 显式实例化 `tuple_size`×5（`tl4`/`const tl4`/`volatile tl4`/`cv tl4`/`tl8`）、`contains`×3、`index_of`×4、`construct<target4,tl4>`，主 TU `extern template` 后跨 TU 取址/调用同一实体（探针 `EI-OK=1`，双编译器） | `tests/cxx14/variadic/variadic_cxx14_type_member_template_test.cpp:TEST(VariadicCxx14TypeMemberTemplate, ExplicitInstantiationSharesEntityAcrossTus)` + `variadic_cxx14_type_member_template_test_tu2.cpp` + `variadic_cxx14_type_member_template_shared.hpp`；报告 `docs/验证/1.1.10/variadic.md` §3/§5 | `[x]` |
| B10 | 内部 `detail::same` / `detail::is_convertible_lvalue_ref` 的 `static const bool value` 无类外定义 | B | [basic.def.odr] 3.2 / [temp.inst] 14.7.1 | `include/cxx14/variadic/typelist.hpp:58/64` 的 `detail::same<...>::value` 与 `include/cxx14/variadic/variadic.hpp:213` 的 `detail::is_convertible_lvalue_ref<...>::value` 仅作常量表达式读取（`contains`/`index_of`/左值族 SFINAE 内部）；无类外定义，若被 odr-use（取址/绑引用）在 C++98 `-O0`/多 TU 下会 undefined reference；属内部非公开契约（不承诺取址）；公开 `tuple_size<typelist<...>>`/`contains`/`index_of` 偏特化的 `value`/`npos` 均有类外定义（`typelist.hpp:354–373`），仅 `tuple_size<null_type>::value` 归 B4 | 源码审计（`typelist.hpp:58,64,343–372`、`variadic.hpp:213`）；不设负向（内部、仅链期，负向运行器不覆盖链接）；报告 `docs/验证/1.1.10/variadic.md` §3/§4/§7 | `[x]` |

## 2. oracle 双标准差分

> **历史记录**：旧 `tests/unit/variadic/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module variadic`）。

## 3. 负向测试清单（10 个 TU，每项恰好 1 条 NEG-EXPECT + NEG-LINE，措辞无关；1.1.11 修订 14→10：删 4 条 N3、保留 10 条重编号并标注 N1/N2，见 §13）

| # | 类 | 被拒绝用法 | 文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|---|
| 1 | N2 | 9 元类型表的 `construct`（只特化 0~8；B 类元数边界，§13） | `neg_variadic_construct_nine_args.cpp` | `(incomplete\|no member\|invalid use\|implicit instantiation\|no matching)` | 编译失败 |
| 2 | N2 | `CXX14_TYPELIST` 9 元（显式元数错误，B 类元数边界） | `neg_variadic_macro_nine_args.cpp` | `CXX14_TYPELIST_ARITY` | 编译失败 |
| 3 | N1 | 括号 workaround `CXX14_TYPELIST((T<...>))`（VARIADIC-001；括号不是合法 type-id，[temp.arg.type] 14.3.1） | `neg_variadic_paren_workaround.cpp` | `(template argument\|invalid\|expected\|not a type\|no type)` | 编译失败 |
| 4 | N2 | 裸模板逗号 `CXX14_TYPELIST(T<int,int>)` 未 typedef（预处理逗号切分限制，§13） | `neg_variadic_bare_template_comma.cpp` | `(CXX14_TYPELIST_ARITY\|template argument\|invalid\|expected\|not declared)` | 编译失败 |
| 5 | N2 | `CXX14_TYPELIST()` 空调用（C++98 预处理不区分零实参与空实参，不提供 0 元宏，§13） | `neg_variadic_empty_macro_call.cpp` | `(CXX14_TYPELIST_ARITY\|template argument\|invalid\|expected\|not declared\|primary-expression)` | 编译失败 |
| 6 | N1 | `tuple_element` 下标越界（[tuple.helper] 20.4.2.5 / [meta]：须 I < tuple_size） | `neg_variadic_tuple_element_oob.cpp` | `(incomplete\|no type named\|invalid use\|implicit instantiation)` | 编译失败 |
| 7 | N1 | 类型表元数与 `apply` 实参数不一致（实参多于可行函数形参，[over.match] 13.3） | `neg_variadic_construct_arity_mismatch.cpp` | `(no matching\|no member\|invalid\|too few\|candidate)` | 编译失败 |
| 8 | N1 | 1.1.8 TLS B3（`NEG-STD: c++14`）：无默认构造目标在 `thread_local` 初始化上下文中调用 0 元 `construct::apply()`；TLS 不豁免默认构造要求，必须编译失败（[expr.new] 5.3.4） | `neg_variadic_thread_local_no_default_ctor.cpp` | `(no matching function for call\|no matching constructor\|no default constructor\|use of deleted function)` | 编译失败 |
| 9 | N1 | 1.1.9 重载族取址 B7（`NEG-STD: c++14`）：`construct<T, typelist<int>>::apply` 有 const&/值转发族与左值族两族同名重载；`auto p = &...::apply` 裸取址无法唯一确定重载集，必须编译失败（[over.over] 13.4/1；须以目标函数指针类型 typedef 消歧） | `neg_variadic_apply_address_ambiguous.cpp` | `(unable to deduce\|overloaded function type\|couldn.t deduce\|incompatible initializer\|unable to resolve)` | 编译失败 |
| 10 | N1 | 1.1.10 B8 成员面（`NEG-STD: c++14`）：`tuple_size::value` 为 `static const` 只读成员；对其赋值必须编译失败（[class.static.data] 9.4.2 / [dcl.type.cv]；g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type`） | `neg_variadic_tuple_size_value_const_assign.cpp` | `(assignment of read-only variable\|cannot assign to variable)` | 编译失败 |

运行器：`python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` → `总计 10 项：PASS 10`；clang++ 同 10/10 PASS（1.1.11 修订后实测 10/10，2026-12-24；1.1.10 修订前 14/14，2026-12-24；1.1.9 实测 12/12，2026-12-23；1.1.8 实测 11/11，2026-12-22；默认编译参数 `-std=c++98`，1.1.8–1.1.11 的 C++14 用例由 `NEG-STD: c++14` 覆盖为 `-std=c++14`；C++98 档 7 条 + C++14 档 3 条 = 10 条）。

> **1.1.11 修订**：删除 4 条 N3（原 #8/#9 `_M_lvalue_ok` 私有判定器访问控制、原 #10 载体自然对齐 ABI、原 #13 `tuple_size` 无 `value_type`）；保留 10 条旧→新编号：1–7→1–7、原 #11→#8、原 #12→#9、原 #14→#10；逐条判定/理由/替代写法见 §13 与 `docs/验证/1.1.11/variadic.md`。

## 4. 覆盖率记录（剔除前 / 剔除后两套数字 + 解释）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module variadic --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 文档承诺 vs 实现事实（VARIADIC-001 与逆变换 reverse）

1. **`CXX14_TYPELIST((T))` 括号 workaround 不存在**（VARIADIC-001）：括号只影响
   预处理器计数（把裸逗号藏进括号 → 计为 1 个实参），到语言层展开为
   `typelist<(T), null_type>`，`(T)` 不是合法 type-id → g++/clang++ 均编译失败。
   本契约按实现事实规定：**含逗号模板实参必须 typedef 中转**；
   负向 `neg_variadic_paren_workaround.cpp` / `neg_variadic_bare_template_comma.cpp`
   固化该契约。**修复状态：已修复**（`9dfdad6`, task-111 删除旧注释承诺并把
   兼容说明 §4 改为正确结论；task-164 复核并补正向用例
   `variadic_macro_test.cpp:CommaTypeViaTypedef`），不新增语言层能力。
2. **`reverse` 不在公开面**：`typelist.hpp` @brief 把它列为变换，但 task-45 集成
   决定移入 `cxx14::detail::reverse`（与 `<algorithm>` 的公开 `cxx14::reverse`
   函数同名冲突）。契约按实现事实登记（#34），黑盒不测 detail 名。
3. **`-pedantic` 告警口径**：`CXX14_TYPELIST(...)` 依赖 `__VA_ARGS__` 扩展，
   扩展头靠 `#pragma GCC system_header` 抑制其**定义**告警；本模块测试 TU 在
   `-std=c++98 -Wall -Wextra -pedantic` 下 0 告警（本仓库 CMake 测试口径）。
4. **预处理嵌套误算**（头注释 §6 已知局限 9）：`CXX14_TYPELIST(CXX14_TYPELIST_1(int), char)`
   内层展开出的裸逗号会被计数一并数入 → 元数错算；契约要求改用固定元数宏或先
   typedef 内层（文档已声明，不做静默修正）。

## 7. 已知边界（非缺陷）

1. **0~8 元上限**：`construct` 只有 0~8 元特化；9 元及以上无特化 → 使用处编译失败
   （不静默截断到 8）。类型表本身无上限（仅受编译器模板深度限制）。
2. **无转发引用/引用折叠/完美转发**（C 类）：值实参按 `const A&`、引用元素按 `A&`、
   数组/函数类型各按其引用族转发；需要"移动/独占"时用 `tag<X>` + 显式 `cxx14::move`。
3. **tag 形态要求目标类型显式消费**：`T(const cxx14::tag<X>&)`；库只透传不解读，
   且 tag 只做前向声明（使用 tag 必须包含 move.hpp/伞头）。
4. **跨 std 边界只能拷贝**：无转发引用可保持，std 类型实参按 const 左值参与构造。
5. **类型表元素不自动 decay**：必须精确描述实参类型；多组构造重载时由调用方保证
   类型表唯一命中（不代替重载决议）。
6. **cv 限定只支持查询**：tuple_size/tuple_element/contains/index_of 支持 cv 表；
   `construct` 与变换算法要求表本身无限定；函数类型元素不能加 cv（C++98 限制）。
7. **宏实参含裸逗号**：必须 typedef 中转（VARIADIC-001 固化的 C 类边界）。
8. **V-01 测试设施告警（已修）**：`variadic_construct_test.cpp` 的 0~8 元矩阵曾用
   匿名变参宏 + 空 `__VA_ARGS__` 调用，GCC ≤11 的 `#pragma GCC diagnostic` 对
   `-Wvariadic-macros` 无效、`-Wc++20-extensions` 门控错误、空实参触发
   `-Wpedantic`（GCC 4.4.7 用 C99 措辞）。修复：全部改**固定元数宏族**
   `CHECK_APPLY_0..8` / `CHECK_IN_PLACE_0..8` / `CHECK_THROW_1..8` /
   `CHECK_THROW_9`（9 元拒绝的 SFINAE 断言），不再定义变参宏、不写任何
   suppression；CMake 对 `unit/variadic/` 测试 TU 追加 `-Werror`，把
   `-Wall -Wextra -pedantic` 0 告警固化为构建期门禁（gcc 4.4.7/5.4/11/15、
   clang 3.4/3.8/22 五档由矩阵自动复核；MSVC /W4 口径不适用）。
9. **V-02 测试设施潜伏 UB（已修）**：`vtest::storage<T>` 曾为
   `union { char bytes[sizeof(T)]; void*; long; double; bool; }`（对齐 8），
   对 `alignof(T)=16` 的 `long double` 做 placement new 会未对齐（UB）。
   修复：union 增加 `long double` 成员（对齐 ≥16），并新增
   `InPlaceLongDoubleAlignment` 断言（地址 % alignof(long double) == 0、
   storage 的 sizeof/alignof ≥ T）；16 以上超对齐类型仍属 C++17 前环境边界。
10. **1.1.9 声明/链接边界**：`tuple_size<null_type>::value` 只可作常量表达式、不可
    odr-use（B4）；两公开头默认实参仅 `typelist` 尾参数 1 处（B5）；`tag<X>` 前向
    声明与 `move.hpp` 包含顺序无关（B6）；`construct::apply/in_place` 双族同名
    重载取址须函数指针 typedef 消歧（B7）。
11. **1.1.10 类型/成员/模板边界**：`tuple_size`/`contains`/`index_of` 为
    value-only 常量载体（不派生 `integral_constant`、无 `value_type`/`type`/调用符，
    与 GCC 6.4 `std::tuple_size` 的 UnaryTypeTrait 形状差异，B8）；这 3 类的 12 个
    cv 转发形态（`<const/volatile/cv>` × `tl4`/`null_type`/`contains`/`index_of`）
    因公开继承在 C++14 下 `__is_aggregate=0`（非 cv 载体为聚合，同源 B8）；
    `extern template`/显式实例化 C++98 不可用、以头文件模板自然 ODR 链接等价
    （B9）；内部 `detail::same`/`is_convertible_lvalue_ref::value` 无类外定义、
    只作常量表达式读取（B10）。

## 8. 验收清单

> 1.1.7 接口属性族轮更新：新增 1.1.7 final/多态目标测试、负向 2 条与报告条目，历史验收项保持原样（2026-12-11 记录）；当前树实测见 `docs/验证/1.1.7/variadic.md`。
> 1.1.8 标准属性 / 对齐 / TLS 轮更新：新增 1.1.8 用例 1 TU / 5 TEST、负向 2 条、§1.4 B1–B3 与报告条目，历史验收项保持原样；当前树实测见 `docs/验证/1.1.8/variadic.md`。
> 1.1.9 声明与链接轮更新：新增 2-TU 链接/ODR 用例 1 TU / 5 TEST（+ `_tu2.cpp` / `_shared.hpp`）、负向 1 条、§1.5 B4–B7 与报告条目，历史验收项保持原样；当前树实测见 `docs/验证/1.1.9/variadic.md`。
> 1.1.10 类型 / 成员 / 模板属性轮更新：新增类型/成员/模板对拍用例 1 组 2 TU（主 TU 6 TEST / 43 标记 + `_tu2.cpp` / `_shared.hpp`）、C++98 单元用例 1 TU / 3 TEST / 20 标记、负向 2 条、§1.6 B8–B10 与报告条目，历史验收项保持原样；当前树实测见 `docs/验证/1.1.10/variadic.md`。

- [x] `docs/test-contract/variadic.md` 覆盖全部公开接口与 scoped 承诺（34 行：A10/B22/C2/D0）
- [x] `variadic.md`（git 历史归档）的 VARIADIC-001 逐条映射 + 负向固化（§1.1/§6）
- [x] `tests/unit/variadic/` 当前 **15 个 TU / 82 TEST**（1.1.10 新增 `type_member_test.cpp` 3 TEST；1.1.7 复核于 g++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 重跑 PASS（历史 2026-12-11 于 main `519a21bf` 实测 6 个 gtest TU / 27 TEST 全绿（`ctest -R variadic`）；1.1.6 复核未重跑 unit，新增 cxx14 TU 3/3 PASS，见下行与 `docs/验证/1.1.6/variadic.md` §6）
- [x] oracle 双标准差分 1 组 **13 条用例全 SAME**
- [x] 负向 **10 个 TU**（1.1.11 修订 14→10：删 4 条 N3；历史：1.1.7 新增 2 条私有判定器访问负向[1.1.11 删]、1.1.8 新增 2 条对齐/TLS 负向[对齐负向 1.1.11 删]、1.1.9 新增 1 条重载族取址负向[保留]、1.1.10 新增 2 条 value-only 成员面负向[absent 1.1.11 删]），runner PASS 10/10（g++ 与 clang++，措辞无关；§13）
- [x] 覆盖率 gate PASS；剔除前/后两套数字 + 18 条例外逐行原因（§4）
- [x] mutation **5 条全 KILLED**（4 断言 + 1 编译级）
- [x] `test_purity.py --repo . --module variadic --gate` PASS
- [x] 1.1.6 属性族：`tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`（3 TEST / 83 处静态断言）锁定 `tuple_size`/`contains`/`index_of` 常量表达式可用性与声明类型、cv 转发、`tuple_element` cv 并集、`apply`/`in_place` 0~8 元精确返回 `T*`、左值族函数指针类型与 `auto`/`decltype(auto)` 推导；g++ 与 clang++ C++14（-O0/-O2）均 PASS；P0 = 0，报告 `docs/验证/1.1.6/variadic.md`
- [x] 1.1.7 接口属性族（task-181）：`tests/cxx14/variadic/variadic_cxx14_final_test.cpp`（4 TEST / 62 处静态断言 / 20 条契约标记）锁定 final 值/数组/引用/0~8 元目标构造、final 多态派生目标经基类虚派发与虚析构、`typelist` cv 转发与公开继承面非多态、公开类型面不变式、`-Wsuggest-override` 0 告警；负向 2 条锁定 `_M_lvalue_ok` 私有访问双档；g++ 与 clang++ C++14 严格档 4/4 PASS；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.7/variadic.md`
- [x] 1.1.8 标准属性 / 对齐 / TLS（task-205）：`tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（5 TEST / 77 处静态断言 / 3 条契约标记 B1–B3）锁定标准属性零消费点的严格档公开面可用性、元载体自然对齐 1 且无 over-aligned 包装、`construct::in_place` 对 `alignas(32/64)` 与 `aligned_storage` 按目标对齐落位、`apply` 基本对齐目标、`thread_local` 对齐载体每线程独立构造；负向 2 条（§3 第 10、11 项，`NEG-STD: c++14`）锁定"元载体不得 over-aligned"与"TLS 不豁免 0 元默认构造要求"（1.1.11 修订：原第 10 项对齐负向按 N3 删除，回归由正测 `alignof == 1` 承担，见 §13）；g++ 与 clang++ C++14 严格档 5/5 PASS，cxx14 合计 4 TU / 13 TEST + unit 14 TU / 79 TEST 全 PASS；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.8/variadic.md`
- [x] 1.1.9 声明与链接（task-235）：`tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp`（5 TEST / 27 条契约标记，跨 TU ODR/链接）+ `_tu2.cpp` / `_shared.hpp` 锁定元载体静态成员、默认实参、tag 前向声明与重载族取址；负向 1 条（§3 第 12 项，`NEG-STD: c++14`）锁定重载族裸取址必须失败；g++ 与 clang++ C++14 严格档（x64 与 `-m32`）5/5 PASS，cxx14 合计 5 TU / 18 TEST，unit 14 TU / 79 TEST 回归 PASS；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.9/variadic.md`
- [x] 1.1.10 类型 / 成员 / 模板属性（task-255）：`tests/cxx14/variadic/variadic_cxx14_type_member_template_test.cpp`（6 TEST / 43 条契约标记 / 46 期望断言 + 165 `static_assert`）+ `_test_tu2.cpp` / `_shared.hpp` 锁定 `typelist` 成员/变换、`tuple_size`/`tuple_element`/`contains`/`index_of` 与 `std::tuple` 对拍（cv 转发、重复首命中、npos、空表）、载体类型属性与常量声明类型、`construct` 0/4/8 元成员面与运行期一致、`extern template`+显式实例化跨 TU 一致、B8 value-only 成员面；C++98 单元 `tests/unit/variadic/type_member_test.cpp`（3 TEST / 20 标记 / 91 期望断言）同语义回归；负向 2 条（§3 第 13、14 项，`NEG-STD: c++14`）；g++ 与 clang++ 严格档 cxx14 24/24 PASS、unit 82/82 PASS、负向 14/14 PASS；库实现头 0 改动，P0 = 0，报告 `docs/验证/1.1.10/variadic.md`

- [x] 1.1.11 负向测试修订（task-277）：14 条逐条 N1/N2/N3 分类（N1 6 / N2 4 / N3 4），N3 清零、删 4 条，负向 14→10；保留 10 条补 C++14 依据/替代写法；库源码 0 改动；无新增正测（正测 1.1.7–1.1.10 已锁公开面，见 §13）；报告 `docs/验证/1.1.11/variadic.md`
- [x] 未改库实现；未 push/未动 main（分支 `feat/test-variadic`，基线 `feat/test-rewrite@702d1c4`）

## 9. 1.1.7 接口属性族复核（task-181）

> 范围依据：`接口属性审查范围.md` §4「1.1.7 专项任务分解」与 `docs/1.1.7计划书.md` variadic 行（`无 virtual/override/final 代码 | 契约/门禁/审计；报告 | N/A | 0.25`）。基线：`ver117/integration`（自 `main e282d19b` 切出；`1.1.6` 已发布）；T0 `override_spec.hpp`（`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`，task-161）与 T1 `NEG-STD: c++14`（task-162）已落地。

### 9.1 审计结论（P0 / P1 / P1-B / P2）

| 类别 | 结论 | 说明 |
|---|---|---|
| P0 | **0 项** | 无 `virtual`/`override`/`final` 关键字、无用户声明析构、无公开多态类；无需改库实现头（`include/cxx14/variadic/**` 0 改动） |
| P1 / P1-B | **0 项** | 无多态目标/虚析构/覆盖/异常规范新增；无新增 B 边界 |
| P2 | **2 项（本轮已闭环）** | ① `_M_lvalue_ok` 私有访问控制面：新增 C++98 与 C++14 双档负向用例锁定；② 契约计数 / §3 负向清单 / §9 复核节 / `docs/验证/1.1.7/variadic.md` 同步 |

### 9.2 审计证据（文件:行）

- 关键字扫描：`grep -rnE "virtual|override|final" include/cxx14/variadic/` → 0 行；`CXX14_DETAIL_(OVERRIDE|FINAL|IS_FINAL)` 在 variadic 头内 0 处；用户声明析构 `~X(` → 0 处。
- 继承面仅 9 处，均为 `typelist.hpp` cv 转发公开继承（非多态 trait）：
  - `include/cxx14/variadic/typelist.hpp:108` `tuple_size<const TL> : public tuple_size<TL>`；`:113` volatile；`:118` const volatile。
  - `:189` `contains<const TL, T> : public contains<TL, T>`；`:194` volatile；`:199` const volatile。
  - `:253` `index_of<const TL, T> : public index_of<TL, T>`；`:258` volatile；`:263` const volatile。
- 访问控制：`construct` 1~8 元特化的左值族 SFINAE 判定器 `_M_lvalue_ok` 保持 `private`（`include/cxx14/variadic/variadic.hpp:327/389/454/523/597/673/752/835` 的 `private:` 段）；公开面仅 `paramN`/`lparamN`/`apply`/`in_place`/`arity`/`value_type`/`typelist_type`；0 元特化与 `typelist` 全部公开；内部实现位于 `cxx14::variadic::detail`。
- 目标构造语义：`construct` 只做 `new T(...)` / placement new，不持有/销毁对象；故 final 类、final 多态派生类、数组/引用/`tag` 目标均成立；final 多态目标由调用方经基类指针 `delete` 或显式虚析构（`p->~PolyBase()`）负责生命周期。
- T0 宏可见性：`<cxx14/variadic/variadic.hpp>` 经 `typelist.hpp → type_traits.hpp → platform.hpp → override_spec.hpp` 传递可见；variadic 头自身 0 使用，不产生共享平台改动。
- `-Wsuggest-override` 探针：variadic-only TU 0 告警；当前伞头 `#include <cxx14/cxx14.hpp>`（g++ 与 clang++，`-O2 -Wall -Wextra -Werror -pedantic-errors`）0 告警；缺 `override` sanity 探针 1 告警证明旗标生效。

### 9.3 测试与验证

- 新增 `tests/cxx14/variadic/variadic_cxx14_final_test.cpp`（1 TU / 4 TEST / 62 处静态断言 / 20 条 `// CONTRACT:` 标记）：
  - `FinalAndPolymorphicTargets`：final 值、final 8 元、final 数组、final 引用、final `tag<T>`、多态 final 派生目标（`PolyBase*` 虚派发 + 虚析构计数 + `construct::in_place` 显式虚析构）。
  - `FinalTargetsArityMatrix`：final 目标在 0~8 元 `apply`/`in_place`、右值族/左值族、`A&`/`A[N]`/`tag<X>`、多重实例化下的类型不变式。
  - `TypelistCvForwardingNonPolymorphic`：cv 转发返回类型幂等、公开继承面 `is_base_of`、非多态/无虚析构/非 final 类型不变式。
  - `PublicAccessSurface`：`construct` 元信息与 `push_front`/`push_back`/`concat` 公开结果类型、`paramN` 公开可用。
- 新增负向 2 条（§3 第 8、9 项）：`_M_lvalue_ok` 私有判定器外部访问在 C++98 与 `NEG-STD: c++14` 两档均必须编译失败。
- 实测结果（2026-12-21，本机 g++ 15.2.0 / clang++ 22.1.2，独立构建目录 `/tmp/cxx14-117-worker3`）：
  - 严格档新测试：g++ / clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` → 4/4 PASS（各 4 TEST）。
  - 既有 cxx14 variadic 回归：`variadic_cxx14_constexpr_auto_test.cpp` 3/3 + `variadic_cxx14_noexcept_test.cpp` 1/1 → 共 4/4 PASS（g++ 与 clang++ 均 PASS）。
  - 负向：`run_negative_tests.py --module variadic --cxx g++ --cxxflags="-Wall -Wextra"` → 9/9 PASS；clang++ → 9/9 PASS。
  - unit C++98 回归：`tests/unit/variadic/` 14 TU / 79 TEST，g++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 全 PASS。
  - 门禁：`test_purity.py --repo . --module variadic --gate` 16/16 PASS；`check_contract_refs.py --repo . --module variadic` 5/5 PASS；报告路径 `docs/验证/1.1.7/variadic.md`。
  - 未执行：全量 `build-1.1.7` / 三机矩阵（由 lead 汇总）；GCC 4.4.7、Clang 3.4 等老编译器未在本机复核。

### 9.4 残余风险与跨模块

- 本模块无公开多态类、无虚函数/虚析构、无 `override`/`final` 关键字，因此 1.1.7 对 ver117 `override_spec.hpp` 的引入在 variadic 模块内无行为变化；仅新增 `_M_lvalue_ok` 访问控制双档负向锁定。
- 残余风险：测试仅覆盖 GCC 15.2 / Clang 22.1 本机；C++14 模式下 `_M_lvalue_ok` 的私有访问报错措辞依赖编译器，已用措辞无关 NEG-EXPECT 正则锁定；final 目标测试不依赖宿主 `std::is_final` 之外的实现细节（本机 std 对拍仅用于标准语义 oracle）。
- 跨模块：无新增共享头改动；T0 宏由 lead/umbrella-version 维护，其他模块若需使用应直接包含 `override_spec.hpp`（经 `platform.hpp` 可见）。

## 10. 1.1.8 标准属性 / 对齐 / TLS 审查（task-205）

> 范围依据：`接口属性审查范围.md` §5 与 `docs/1.1.8计划书.md` variadic 行；工作树基线 `ver118/integration`（含 lead 与其它 worker 未提交改动，本任务只改本模块写域）。唯一 C++14 参照基准 `third_party/gcc-6.4/include/c++/6/`；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。审查日期 2026-12-22，本机 g++ 15.2.0 / clang++ 22.1.2。

### 10.1 结论（P0 / P1 / P2）

| 类别 | 结论 |
|---|---|
| P0 缺陷 | **0**：库实现头未改动；对齐/TLS 无破坏公开契约的缺陷 |
| P1 登记 B | **0**：标准属性零消费点、对齐/over-aligned、TLS 边界均登记为 B 类边界（§1.4 B1–B3；C 类仍 2 条，D 类 0） |
| P2 同步 | **2**：① `docs/test-contract/variadic.md` §1.4 B1–B3 + §0/§3/§8/§10 同步；② 新增 1.1.8 报告 `docs/验证/1.1.8/variadic.md` 与交接。`docs/cxx14.md` 汇总计数由 lead/umbrella-version 维护 |

### 10.2 审计证据（摘要）

- **标准属性（B1）**：`include/cxx14/variadic/variadic.hpp` 与 `typelist.hpp` 对 `[[`、`CXX14_NORETURN`、`CXX14_ALIGN*`、`alignas`、`alignof`、`__attribute__`、`__declspec`、`thread_local`、`__thread` 均 0 命中；`noexcept` 4 命中仅 `variadic.hpp:11` include 路径与 `:40/:42/:43` 头注释（`:40` 注明 apply/in_place 不写 noexcept，`:42` 登记 B-1），`CXX14_DETAIL_NOEXCEPT` 1 命中同为 `:40` 注释；`typelist.hpp` 全 0。全仓 `include/cxx14/` 的 `[[noreturn]]` 映射只在平台 `attributes.hpp:39/57/61`，本模块 0 消费。scratch 探针（非入库）`[[noreturn]]` 非终止返回与 `[[deprecated]]` 调用在 g++ 严格档报 `function declared ‘noreturn’ has a ‘return’ statement [-Werror]` / `‘int legacy_api()’ is deprecated: simulated legacy API [-Werror=deprecated-declarations]`，clang++ 对应 `[-Werror,-Winvalid-noreturn]` / `[-Werror,-Wdeprecated-declarations]`，均 rc=1；证明严格档 `-Werror` 下无属性适用项的公开面可用（`PublicSurfaceIsUsableWithoutStandardAttributeConsumption`）。GCC 6.4 基准 `[[noreturn]]` 仅 `bits/nested_exception.h:69,114`，`[[deprecated]]`/`carries_dependency` 全 0；本模块无对应设施。
- **对齐（B2）**：scratch 探针两编译器严格档 rc=0：`alignof(null_type)=1`、`typelist=1`、`tuple_size=1`、`tuple_element=1`、`contains=1`、`index_of=1`、`push_front=1`、`push_back=1`、`concat=1`、`construct<int,null_type>=1`、`construct<oa32, typelist<int>>=1`；宿主 `alignof(std::max_align_t)=16`、`long double=16`。`construct<oa32, tl>::in_place` 进 `alignas(32)` 缓冲地址 %32=0（值 7）、`oa64` 进 `alignas(64)` 缓冲 %64=0（值 0）、`std::aligned_storage<sizeof oa32, alignof oa32>` + `in_place` %32=0（值 9）、`apply(3, 5L)` 基本对齐目标地址 %alignof(natural)=0。over-aligned 堆 `construct<oa32, tl>::apply(7)`：g++ 严格档 `-Werror` rc=1，`include/cxx14/variadic/variadic.hpp:310:24: error: ‘new’ of type ‘oa32’ with extended alignment 32 [-Werror=aligned-new=]`；g++ 去 `-Werror` 为 `[-Waligned-new=]` 告警、本机 %32=0；clang++ 严格/非严格 rc=0 无告警、本机 %32=0（C++14 不保证，环境/实现定义边界，锁 GCC 6.4 无 aligned-new 语义）。GCC 6.4 参照：`type_traits:1477-1478` `alignment_of` 用 `__alignof__`、`:2052` `aligned_storage` 用 `__alignof__(__aligned_storage_msa)`，`cstddef:56` `using ::max_align_t;`，`bits/stl_pair.h:194/199-200` 普通成员无 alignas。负向 `neg_variadic_not_overaligned.cpp` 固化"元载体不得 over-aligned"（1.1.11 按 N3 删除，见 §13）。
- **TLS（B3）**：两头 `thread_local`/`__thread` 0 命中（无公开 TLS API、无内部载体）；GCC 6.4 参照 `include/c++/6` 的 `thread_local` 仅 `experimental/random:45,57` 内部静态引擎，`utility`/`tuple`/`type_traits`/`cstddef` 0，本模块无 TLS 设施适用项。C++14 探针两编译器 rc=0，输出 `PROBE-OK tls main_mod=0 w_mod=0 live_main_after=1 live_worker=0 addr_diff=1 val_main=5`：`thread_local` 对齐缓冲经 `construct::in_place` 构造 `alignas(32)` 目标，本线程与工作线程均按 32 对齐、地址不同、各线程构造/析构独立。C++98 档：`thread_local` g++ `identifier ‘thread_local’ is a keyword in C++11 [-Werror=c++11-compat]` 与 `‘thread_local’ was not declared in this scope`，clang++ `unknown type name 'thread_local'`；非标准 `__thread` 动态初始化 g++ `non-local variable ‘value’ declared ‘__thread’ needs dynamic initialization`、clang++ `initializer for thread-local variable must be a constant expression`，均 rc=1。`construct` 0 元 `apply()` 仍 `new T()`（`variadic.hpp:285`），无默认构造目标在 `thread_local` 初始化上下文调用即编译失败（负向 `neg_variadic_thread_local_no_default_ctor.cpp`：g++ `include/cxx14/variadic/variadic.hpp:285:24: error: no matching function for call to ‘no_default_target::no_default_target()’`；clang++ `no matching constructor for initialization of 'no_default_target'` + 测试行 28 实例化回溯）。

### 10.3 测试变更与实测结果（2026-12-22）

- 新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（1 TU / 5 TEST / 77 处 `static_assert` / 3 条契约标记 B1–B3）；新增负向 2 条（§3 第 10、11 项）；`tests/cxx14/variadic/` 合计 4 TU / 13 TEST；负向 11 条。既有正向/负向/unit 用例未改动；库实现头 0 改动。
- 正向（独立 scratch `/tmp/cxx14-118b-worker8/`，g++ 15.2.0 / clang++ 22.1.2，`-std=c++14/-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：cxx14 4 TU / 13 TEST + unit 14 TU / 79 TEST = 18 目标 / 92 TEST 两编译器全 PASS、0 告警；新 TU 5/5 PASS（TLS 测试 `--gtest_repeat=20` 稳定 20/20）。
- 负向：`python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` → 11 项 PASS 11、FAIL 0；clang++ 同 11/11 PASS。
- 契约：`python3 tools/check_contract_refs.py --repo . --module variadic` → 5/5 PASS（计数见报告 §7）。
- 纯净度：`python3 tools/test_purity.py --repo . --module variadic --gate` → 16/16 PASS。
- 独立 CMake/Ninja 构建（`/tmp/cxx14-118b-worker8/build`，Release，`CXX14_ENABLE_CXX14_TESTS=AUTO`，重新 configure 后注册 112 个 cxx14 TU）：`ninja` 构建 19 个 variadic ctest 目标 rc=0、0 warning/error；`ctest -R variadic --output-on-failure` → 19/19 PASS。
- 未执行：全量 `build-1.1.8` / 三机矩阵（lead 汇总）；GCC 4.4.7 / Clang 3.4 等老编译器本机未复核；覆盖率 / mutation 工具本轮不重跑（历史记录存档，见 §4/§5）。


## 11. 1.1.9 声明与链接审查（task-235）

> 范围依据：`接口属性审查范围.md` §6 与 `docs/1.1.9计划书.md` variadic 行；工作树基线 `ver119/integration`（2026-12-23）。唯一 C++14 参照基准 `third_party/gcc-6.4/include/c++/6/`；本机 g++ 15.2.0 / clang++ 22.1.2。

### 11.1 结论（P0 / P1 / P2）

| 类别 | 结论 |
|---|---|
| P0 缺陷 | **0**：库实现头 0 改动（`variadic.hpp` 928 行、`typelist.hpp` 376 行）；无声明/链接/ODR 违规 |
| P1 登记 B | **4**（§1.5 B4–B7）：`tuple_size<null_type>::value` 不可 odr-use、`typelist` 尾默认实参、`tag` 前向声明包含顺序、`construct` 重载族取址消歧 |
| P2 同步 | **3**：① `docs/test-contract/variadic.md` §0/§1/§1.5/§3/§7/§8/§11 同步；② 新增 2-TU 链接/ODR 测试（`variadic_cxx14_link_odr_test.cpp` + `_tu2.cpp` + `_shared.hpp`）与负向 1 条；③ 新增报告 `docs/验证/1.1.9/variadic.md` |

### 11.2 审计证据（摘要）

- **声明修饰/类外定义**：两公开头 `using` / `extern` / `friend` / `inline` / 匿名命名空间均 0 命中；`operator` 4 处均为注释（函数对象注释与"operator new 抛异常"）；`virtual`/`override`/`final` 0；`static` 数据成员仅 `typelist` 的 `value`/`npos`（9 个 `value` + 3 个 `npos` 声明），`variadic.hpp` 无静态数据成员（`construct` 特化的 `enum { arity }` 与 `static` 成员函数均为声明，无类外定义需求）。
- **类外定义清单**（`typelist.hpp`）：`index_of<null_type, T>::npos` :225–:226；`index_of<typelist<H, Tail>, T>::npos` :236–:237；`index_of<typelist<T, Tail>, T>::npos` :247–:249；`tuple_size<typelist<H, T>>::value` :354–:355；`contains<...>::value` 三处 :357–:364；`index_of<...>::value` 三处 :366–:373。`tuple_size<null_type>::value` 为全特化类静态成员，头内 :346–:352 注释明确说明不可类外定义 → 只可常量表达式使用（B4）；其余模板偏特化成员均可跨 TU 取址链接。
- **默认实参**：两公开头仅 `typelist.hpp:42` `template <typename H, typename T = null_type> struct typelist` 一处；`construct` 的 `paramN`/`lparamN` 均为显式 typedef（B5）。
- **tag 前向声明**：`variadic.hpp:60` 附近 `template <class T> class tag;` 仅前向声明；`variadic.hpp` 不包含 `move.hpp`；`tag<X>` 元素按 `const tag<X>&` 透传（B6）。
- **重载族取址**：`apply`/`in_place` 在 1~8 元特化中各有两个同名重载（非模板的 const&/值转发族与左值族模板）；`auto p = &construct<t, typelist<int>>::apply` 在 g++ 报 `unable to deduce 'auto' from '& cxx14::variadic::construct<t, cxx14::typelist<int> >::apply'`、clang++ 报 `variable 'p' with type 'auto' has incompatible initializer of type '<overloaded function type>'`（负向 B7）；以 `typedef T* (*fn)(const int&)` 等目标函数指针取址可跨 TU 链接（2-TU 用例）。
- **GCC 6.4 参照**：`third_party/gcc-6.4/include/c++/6/type_traits` 的 `tuple_size`/`tuple_element` 为主模板 + 偏特化，`std::tuple` 对应特化提供类外 `value` 定义（`bits/stl_pair.h` 等），本库 C++98 类型表以偏特化类外定义对齐该可 odr-use 语义；`tuple_size<null_type>` 无 std 对应设施，其只读边界为本库自定 B 类。
- **1.1.8 既有用例潜伏 ODR-use 修复（P2）**：`variadic_cxx14_attr_align_tls_test.cpp:487` 原写 `EXPECT_EQ(0u, (::cxx14::tuple_size<::cxx14::null_type>::value))`，gtest 以 const 引用比较 → 对全特化静态成员取引用（odr-use）；x64 `-O2` 被常量折叠掩盖，`-O0`/`-m32` 链接报 `undefined reference to cxx14::tuple_size<cxx14::null_type>::value`（g++/clang++ 均复现）。按 B4 改为一元 `+` 值读取（`+::cxx14::tuple_size<::cxx14::null_type>::value`），`-O2`/`-O0`/`-m32` 三档复测 5/5 PASS；这也为 B4 提供链接期实证。
- **scratch 探针**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/varprobe`，非入库）：(`a`) 偏特化 `value`/`npos` 跨 TU 取址链接通过（-O0/-O2，g++/clang++）；(`b`) 取 `&tuple_size<null_type>::value` 编译通过但 -O0 链接失败（undefined reference），-O2 因常量折叠不取址——锁定 B4 为"可 odr-use"语义边界而非编译期错误；(`c`) 裸取址 `auto p = &...::apply` 两编译器均编译失败；(`d`) `tag<X>` 先 `variadic.hpp` 后 `move.hpp` 与反向包含均编译通过。

### 11.3 测试变更与实测结果（2026-12-23）

- 新增 2-TU 链接/ODR 测试：`tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp`（306 行 / 5 TEST / 27 条 `// CONTRACT:` 标记）+ `variadic_cxx14_link_odr_test_tu2.cpp`（112 行）+ `variadic_cxx14_link_shared.hpp`（101 行；无 gtest 依赖）。
  - `TypelistQueriesAndTransformsAreOdrUsableAcrossTus`：跨 TU 取址 `tuple_size<typelist<...>>::value`、`contains<...>::value`、`index_of<...>::value`/`npos` 并比对两 TU 结果一致；`tuple_element`/变换类型一致。
  - `ConstructEntryPointsAreOdrUsableAcrossTus`：1~8 元 `apply`/`in_place` 两族各以目标函数指针 typedef 取址、跨 TU 调用与返回类型一致。
  - `TagForwardingComposesAcrossTusAndUsesForwardDeclaration`：两 TU 分别在不同包含顺序下转发 `tag<X>` 并由目标 ctor 消费，值/所有权正确。
  - `DefaultedTailAndMacroExpansionsAgreeAcrossTus`：`typelist<int>` 与 `typelist<int, null_type>` 两写法跨 TU 类型/值一致；`CXX14_TYPELIST` 宏族展开与显式表一致。
  - `NullTypeTupleSizeIsValueOnlyBoundary`：`tuple_size<null_type>::value == 0` 仅作常量表达式使用（B4）。
- 新增负向 1 条（§3 第 12 项，`neg_variadic_apply_address_ambiguous.cpp`，`NEG-STD: c++14`）：裸取址重载族必须编译失败。
- 实测（2026-12-23，本机 g++ 15.2.0 / clang++ 22.1.2，`-std=c++14/-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：cxx14 5 TU / 18 TEST：g++/clang++ 在 x64 `-O2`、x64 `-O0`、`-m32 -O2` 三档均 18/18 PASS（含 -O0 跨 TU 链接与 -m32 链接）；unit 14 TU / 79 TEST（`-std=c++98 -O2`）g++/clang++ 各 79/79 PASS；负向 runner `12 项 PASS 12、FAIL 0`（g++ 与 clang++）。`nm -C` 探针：全 `variadic.hpp` TU 的 `cxx14::` 强符号（`T/D/B/R`）0 个（g++/clang++）。
- 门禁：`python3 tools/test_purity.py --repo . --module variadic --gate` → 16/16 PASS；`python3 tools/check_contract_refs.py --repo . --module variadic` → 5/5 PASS（32 A/B 行 + 7 B 边界行，199 标记/18 文件，见报告 §7）；`python3 tools/check_test_includes.py --repo .` PASS；`git diff --check` 0 告警。
- 独立 CMake/Ninja 构建（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/build`）：构建 20 个 variadic ctest 目标 rc=0；`ctest -R variadic` → 20/20 PASS（19 个模块测试 + 1 个 `xintegration_utility_traits_variadic_test`）。
- 未执行：全量 `build-1.1.9` / 三机矩阵（lead 汇总）；GCC 4.4.7 / Clang 3.4 本机未复核；覆盖率 / mutation 工具本轮不重跑（历史存档见 §4/§5）。

## 12. 1.1.10 类型 / 成员 / 模板属性审查（task-255）

> 范围依据：`接口属性审查范围.md` §7 与 `docs/1.1.10计划书.md` variadic 行；工作树基线 `ver1110/integration`（2026-12-24；含 lead 与其它 worker 未提交改动，本任务只改本模块写域）。唯一 C++14 参照基准 `third_party/gcc-6.4/include/c++/6/`；宿主 `std::` 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。审查日期 2026-12-24，本机 g++ 15.2.0 / clang++ 22.1.2。

### 12.1 结论（P0 / P1 / P2）

| 类别 | 结论 |
|---|---|
| P0 缺陷 | **0**：库实现头 0 改动（`variadic.hpp` 928 行、`typelist.hpp` 376 行）；公开类型/成员/模板面与 C++14 标准强制语义及 GCC 6.4 基准一致；1.1.6–1.1.9 结论不回退 |
| P1 登记 B | **3**（§1.6 B8–B10）：`tuple_size`/`contains`/`index_of` value-only 常量载体（非 `integral_constant`；cv 转发类非聚合）、`extern template`/显式实例化 C++98 不可用、内部 `detail` 静态常量无类外定义 |
| P2 同步 | **3**：① 新增 C++14 类型/成员/模板对拍测试（1 组 2 TU：主 TU 6 TEST / 43 标记 + `_tu2.cpp` / `_shared.hpp`）、C++98 单元测试（1 TU / 3 TEST / 20 标记）与负向 2 条（12→14）；② `docs/test-contract/variadic.md` §0/§1.6/§3/§7/§8/§12 同步；③ 新增报告 `docs/验证/1.1.10/variadic.md` |

### 12.2 审计证据（摘要）

- **类型成员与查询面**（A 行 #2–#11）：`typelist` 的 `head`/`tail`、`push_front`/`push_back`/`concat` 结果类型、`tuple_element` 逐元 `type`、cv 表转发（const/volatile/cv 叠加幂等/并集）与 `std::tuple_size`/`std::tuple_element`（宿主 std 作标准强制语义对拍）一致；`tuple_size` 0/1/4/8 元 = 0/1/4/8；`index_of` 重复元素首次命中、未命中 `value == npos == 表长`；`contains` 真/假与 cv 转发、空表基例 `null_type`；`construct` 0/4/8 元 `value_type`/`typelist_type`/`arity`（匿名 enum，4 字节）/`paramN`（`const _T&` 族）/`lparamN`（`_T&` 族）逐元与运行期 `apply`/`in_place` 一致（含 bool 末元转换、`tag`/引用/数组/函数/cv/成员指针元素形状）。
- **类型属性/成员/模板层**：非 cv 元载体 `tuple_size`/`contains`/`index_of` 为聚合、平凡、标准布局、空、字面类型、非多态、非 final；`construct` 特化仅 `value_type`/`typelist_type`/`arity`/`paramN`/`lparamN`（无静态成员）；`std::is_aggregate` 探针（`/tmp/w118b7-10/probe_agg_cv.cpp`，双编译器）：非 cv 载体 = 1；`tuple_size<{const,volatile,cv} TL>`（3）+ `tuple_size<{const,volatile,cv} null_type>`（3）+ `contains<{const,volatile,cv} TL, ...>`（3）+ `index_of<{const,volatile,cv} TL, ...>`（3）= 12 个 cv 转发形态 = 0（公开继承 `: tuple_size<TL>` 等的 C++14 规则；同源 B8）；`tuple_size<const TL>` 等 `__is_base_of<tuple_size<TL>, tuple_size<const TL>>=1`（`tuple_element` 经 `add_const/add_volatile/add_cv` 计算、不派生）。
- **GCC 6.4 基准**：`type_traits:1477–1478` `alignment_of`、`:2052` `aligned_storage`；`tuple` / `bits/stl_pair.h` 的 `tuple_size`/`tuple_element` 与 `std::tuple` 对拍；`bits/stl_pair.h:194` 元素无 `alignas`；`[temp.explicit]`/`[temp.spec]` 对照 `extern template`（`_test_tu2.cpp` 显式实例化）。
- **模板层 / SFINAE / 实例化**：`extern template` 声明（主 TU）+ 显式实例化定义（`_test_tu2.cpp`）使 `tuple_size`×5/`contains`×3/`index_of`×4/`construct<target4,tl4>` 跨 TU 共享实体且取址/调用一致（B9；C++98 档不可用，等价面由头文件模板自然 ODR 链接承担）；偏特化分派（首元命中 O(1)/尾递归/空表基例）经类型与值双面锁定；`construct` 重载族/私有左值判定器边界沿用 1.1.7–1.1.9 负向，不回退。
- **负向**：新增 2 条 `NEG-STD: c++14` 负向 — `neg_variadic_tuple_size_value_type_absent.cpp`（1.1.11 按 N3 删除，见 §13；原测 `tuple_size<tl>::value_type` 不存在，g++ `does not name a type` / clang++ `no type named 'value_type'`）、`neg_variadic_tuple_size_value_const_assign.cpp`（`value=1` 赋值只读，g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type`），固化 B8 成员面边界；runner 12→14 条。
- **非缺陷/未触发**：B9/B10 仅链接期或 C++98 语言不可用，且负向运行器不注入 `-pedantic-errors`，不设负向（报告 §5/§7）；`tuple_size<null_type>::value` 不可 odr-use 沿用 B4，不重开。
- **1.1.6 历史项**：1.1.6 的 constexpr/auto 与 `tuple_size<null_type>::value`、`apply`/`in_place` 不可 constexpr 等结论沿用；1.1.7 final/override 与 1.1.8 属性/对齐/TLS、1.1.9 声明/链接结论不回退（本模块无相关库改动）。

### 12.3 测试变更与实测结果（2026-12-24）

- 新增 `tests/cxx14/variadic/variadic_cxx14_type_member_template_test.cpp`（708 行 / 6 TEST / 43 条 `// CONTRACT:` 标记 / 46 处期望断言 + 165 条 `static_assert`）+ `variadic_cxx14_type_member_template_test_tu2.cpp`（123 行，显式实例化）+ `variadic_cxx14_type_member_template_shared.hpp`（85 行，无 gtest 依赖）；新增 C++98 单元测试 `tests/unit/variadic/type_member_test.cpp`（249 行 / 3 TEST / 20 条 `// CONTRACT:` 标记 / 91 处期望断言）；新增负向 2 条（§3 第 13、14 项）；`tests/cxx14/variadic/` 合计 6 TU / 24 TEST；`tests/unit/variadic/` 合计 15 TU / 82 TEST；负向 14 条；库实现头 0 改动。
- 正向（本机 `/tmp/w118b7-10/verify`，g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 与 `-std=c++98 ...`）：cxx14 6 个主 TU 两编译器全 PASS（5+3+4+5+1+6 = 24/24）；unit 15 个 TU 合并一可执行 82/82 PASS（16 test case）；两编译器均 0 告警。
- 负向：`python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` → 14 项，FAIL 0；clang++ 同 14 项，FAIL 0。
- 契约：`python3 tools/check_contract_refs.py --repo . --module variadic` → 5/5 PASS；`python3 tools/test_purity.py --repo . --module variadic --gate` → 16/16 PASS；`python3 tools/check_test_includes.py --repo .` → PASS；`git diff --check` → 0 告警。
- 独立 CMake/Ninja 构建与 `ctest`：实测见 `docs/验证/1.1.10/variadic.md` §8；未执行：全量 build / 三机矩阵（lead 汇总）、GCC 4.4.7 / Clang 3.4、覆盖率/mutation 工具（历史存档 §4/§5）。

## 13. 1.1.11 负向测试修订（task-277）

> 依据：`docs/1.1.11计划书.md` §3（N1/N2/N3 判定规则）、`接口属性审查范围.md` §7.6；报告 `docs/验证/1.1.11/variadic.md`。
> 范围：`tests/negative/variadic/` 全 14 条逐条重分类；库源码 `include/**` 零改动（`variadic.hpp` 928 / `typelist.hpp` 376 行）；未改正测/单元测试。
> 口径：**N1** = C++14 明确禁止/无此接口/无可行匹配（保留并补标准依据）；**N2** = C++14 合法但 C++98 语言/载体边界（保留并写替代写法）；**N3** = 旧实现假设/实现细节推导/非标准要求（删除或改写，N3 清零）。

### 13.1 分类总览

- 重分类结果：**N1 = 6、N2 = 4、N3 = 4（删除）→ 14→10；N3 清零**。
- 删除 4 条：原 #8 `neg_variadic_private_lvalue_detector.cpp`、原 #9 `neg_variadic_private_lvalue_detector_cxx14.cpp`、原 #10 `neg_variadic_not_overaligned.cpp`、原 #13 `neg_variadic_tuple_size_value_type_absent.cpp`。
- 保留 10 条旧→新编号：原 #1–#7→新 #1–#7、原 #11→新 #8、原 #12→新 #9、原 #14→新 #10（文件内容仅补 1.1.11 分类注释，NEG-EXPECT/NEG-LINE/断言未改）。

| 旧 # | 文件（保留者） | 分类 | 判定依据 / 替代写法 | 去向 |
|---|---|---|---|---|
| 1 | `neg_variadic_construct_nine_args.cpp` | N2 | C++14 合法 9 参构造，但 C++98 无变长模板、`construct` 只特化 0~8（B16 元数边界）；替代：拆 ≤8 元分步构造/聚合包装后传入，或直接 `new T(...)`；类型表本身无元数上限（手写 `typelist<...>`） | 保留 → #1 |
| 2 | `neg_variadic_macro_nine_args.cpp` | N2 | C++14 合法 9 元列表，宏族 `CXX14_TYPELIST` 只支持 1~8 元（C++98 预处理/定长近似，显式 `CXX14_TYPELIST_ARITY`）；替代：`CXX14_TYPELIST_8(前 8 元)` 后接 `typelist<尾元>`/手写嵌套类型表，或拆 ≤8 元构造 | 保留 → #2 |
| 3 | `neg_variadic_paren_workaround.cpp` | N1 | [temp.arg.type] 14.3.1：模板实参须为 type-id，`(T)` 不是合法 type-id；宿主 `template<class> struct X; X<(int)>` g++ `template argument 1 is invalid` / clang++ `expected expression`；与库实现无关 | 保留 → #3 |
| 4 | `neg_variadic_bare_template_comma.cpp` | N2 | 预处理按逗号切分实参，裸模板逗号被当作宏实参分隔符（C++14 亦不可直接传）；替代：先 `typedef` 起别名再 `CXX14_TYPELIST(alias)`，或直接写 `cxx14::typelist<...>` | 保留 → #4 |
| 5 | `neg_variadic_empty_macro_call.cpp` | N2 | C++98 预处理无法把“零实参”与“一个空实参”区分，不提供 `CXX14_TYPELIST_0`/空调用；替代：空类型表直接写 `cxx14::null_type` | 保留 → #5 |
| 6 | `neg_variadic_tuple_element_oob.cpp` | N1 | [meta]/[tuple.helper] 20.4.2.5：`tuple_element<I, T>` 要求 `I < tuple_size<T>::value`；宿主 `std::tuple_element<2, std::tuple<int,char>>` 两编译器 `static assertion failed: tuple index must be in range` | 保留 → #6 |
| 7 | `neg_variadic_construct_arity_mismatch.cpp` | N1 | [over.match] 13.3 / [expr.call]：实参个数多于可行函数形参且无默认实参 → 无可行函数；宿主 `std::pair<int,int> p(1,2,3)` g++ `no matching function` / clang++ `no matching constructor` | 保留 → #7 |
| 8 | `neg_variadic_private_lvalue_detector.cpp` | N3 | 锁内部特化的私有左值族判定器名 `_M_lvalue_ok` 外部不可访问；C++14 标准不要求该内部成员/名字存在，属实现细节（非标准可观察面）；公开访问控制由 1.1.7 正测/公开合约承担 | **删除** |
| 9 | `neg_variadic_private_lvalue_detector_cxx14.cpp` | N3 | 同上（C++14 档）；删除后不再以内部名作公开契约门禁 | **删除** |
| 10 | `neg_variadic_not_overaligned.cpp` | N3 | 锁元载体自然对齐 1（ABI 实现形状）；C++14 只要求空类对齐 ≥1、不要求 ==1，属本库 ABI 选择；删除后回归由正测 `variadic_cxx14_attr_align_tls_test.cpp:MetaCarriersHaveNaturalAlignmentAndNoOverAlignment` 的 `alignof(...) == 1` 锁定 | **删除** |
| 11 | `neg_variadic_thread_local_no_default_ctor.cpp` | N1 | [expr.new] 5.3.4：`new T()` 要求可访问默认构造，`thread_local` 存储/初始化上下文不改变该要求；宿主 `thread_local nd* p = new nd();`（无默认构造）g++ `no matching function for call to 'nd::nd()'` / clang++ `no matching constructor` | 保留 → #8 |
| 12 | `neg_variadic_apply_address_ambiguous.cpp` | N1 | [over.over] 13.4/1：重载函数名取址须由目标类型唯一确定，无目标类型上下文 ill-formed；宿主 `auto p = &std::vector<int>::begin;` g++ `unable to deduce 'auto'` / clang++ `incompatible initializer of type '<overloaded function type>'` | 保留 → #9 |
| 13 | `neg_variadic_tuple_size_value_type_absent.cpp` | N3 | 锁 B8 value-only 成员形状（`tuple_size` 无 `value_type`）；“无某成员”不属 C++14 禁止项，属实现成员面选择（N3）；**释放候选/待立项**：GCC 6.4 `std::tuple_size<tuple<...>> : public integral_constant<size_t, sizeof...>` 提供 `value_type`/`type`/`operator value_type()`/`operator()`，本库若完全对齐需扩成员面（1.1.10 报告 §7 已记“需单独立项、非 P0”）；本轮不改库，1.1.12 再定是否立项，不列 P0（B8 保留登记） | **删除** |
| 14 | `neg_variadic_tuple_size_value_const_assign.cpp` | N1 | [class.static.data] 9.4.2 / [dcl.type.cv]：`static const` 成员只读，赋值 ill-formed；宿主 `std::tuple_size<std::tuple<int>>::value = 1` g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type` | 保留 → #10 |

### 13.2 N1 标准依据与宿主 std 探针

- 探针源：`/home/wpx/桌面/tmp/cxx14-1111-w118b-3/std_probe.cpp`（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`，g++ 15.2.0 / clang++ 22.1.2，2026-12-24）：
  - C1 `X<(int)>`：g++ rc=1 `template argument 1 is invalid` / clang++ rc=1 `expected expression`（N1 #3）；
  - C2 `tuple_element<2, tuple<int,char>>`：g++ `static assertion failed: tuple index must be in range` / clang++ 同（N1 #6）；
  - C3 `pair<int,int>(1,2,3)`：g++ `no matching function for call to 'std::pair<int, int>::pair(int, int, int)'` / clang++ `no matching constructor for initialization of 'std::pair<int, int>'`（N1 #7）；
  - C4 `auto p = &std::vector<int>::begin`：g++ `unable to deduce 'auto' from '& std::vector<int>::begin'` / clang++ `variable 'p' with type 'auto' has incompatible initializer of type '<overloaded function type>'`（N1 #9）；
  - C5 `tuple_size<tuple<int>>::value = 1`：g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type`（N1 #10）；
  - C6 `thread_local nd* p = new nd();`（`nd` 仅 `explicit nd(int)`）：g++ `no matching function for call to 'nd::nd()'` / clang++ `no matching constructor for initialization of 'nd'`（N1 #8）；
  - C7 正向对照 COMPILED：`std::tuple_size<tuple<int>>` 派生 `integral_constant<size_t,1>`、有 `value_type`/`type`/`operator()`（N3 #13 释放候选的 GCC 6.4/宿主依据；GCC 6.4 `type_traits:69-81`/`tuple:1240-1243` 同形状）。
- GCC 6.4 依据：`type_traits:69-81`（`integral_constant` 含 `static constexpr value`/`value_type`/`type`/`operator value_type()`/`operator()`）；`tuple:1240-1243`（`tuple_size<tuple<...>> : public integral_constant<size_t, sizeof...>`）；其余 N1 为语言规则，与库/实现无关。

### 13.3 负向删除/保留与验证（2026-12-24 实测）

- 删除：4 条 N3 文件已删除（`tests/negative/variadic/` 10 个文件：7 C++98 + 3 C++14 `NEG-STD: c++14`）。
- 负向 runner：`python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` → 10/10 PASS、FAIL 0；`--cxx clang++` → 10/10 PASS、FAIL 0（完整输出见 `docs/验证/1.1.11/variadic.md` §6）。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module variadic` → 5/5 PASS。
- 纯度：`python3 tools/test_purity.py --repo . --module variadic --gate` → PASS（完整输出见报告）。
- 正测/单元未改，直接回归：`ctest -R variadic`（独立 CMake/Ninja 构建）→ 见报告 §6。
- 未执行：三机矩阵（lead 汇总）、完整全量 ctest（仅跑 variadic 相关）、库源码改动（无）。
