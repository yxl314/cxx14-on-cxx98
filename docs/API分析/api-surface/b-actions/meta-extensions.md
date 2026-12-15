# 1.0.5 B-meta 处置明细（meta/extensions + bitset，共 225 行）

> 任务：task-28「1.0.5 B-meta：type_traits/functional/move/variadic/detail/version/bitset」；分支 `feat/105-b-meta`（基线 `main@6dab1abb`）。
> 输入：`classification/meta-extensions.csv`、`classification/bitset.csv`（以 `class=B` 为准）、`classification-summary.md` §5、`docs/test-contract/`、`include/`、`tests/`、`third_party/gcc-6.4/`。
> 口径：**A = 语义等价（含表示差异）**；**B = 有可复现边界近似**（边界必须写清 C++98/平台限制）。本表逐 B 行给出处置：**保留 B** 或 **升级 A**；不把近似冒充 A，也不把语义等价停留在 B。
> 输入列 `class=1.0.3` 保持 1.0.3 分类原值；`class=1.0.5` 为本轮处置后类值；行级明细见同目录 `meta-extensions.csv`（225 数据行，列含 boundary/evidence/action）。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| B 行闭合 | **225 / 225**（meta-extensions 219：functional 130 / type_traits 77 / move 12；bitset 6） |
| 处置 | **保留 B 221 行；升级 A 4 行**（bitset `hash<bitset<N>>`/`hash<bitset<0>>` 族） |
| 边界组 | **59 组**（type_traits 37〔B01–B36 + B5〕、functional 10、move 8、bitset 3） |
| 源码改动 | **0**（`include/`、`src/` 未改；225 行边界均已有实现，处置为复核/契约/测试/登记） |
| 升级 | `hash<bitset<N>>` + 其 `operator()` + `hash<bitset<0>>` + 其 `operator()` **B→A**（契约 `bitset.md #52` B→A） |
| 契约标签修正 | functional `#33` A→B；`#17/#28/#44` A→A（B 边界注记）；move `#11/#22/#23` A（B）→B |
| 补测 | 新增 `BitsetHash.HashEqualityAcrossConstructionHistories`；新增负向 `neg_functional_function_nine_arguments.cpp`、`neg_functional_refwrap_nine_args.cpp` |
| 门禁 | ctest **241/241**；负向 meta 模块 46+18+12+3+7 **全 PASS**；tools pytest **1309 passed**、tools 覆盖率 **100%**（行/分支）；tools_audit（gate/tests）PASS；contract/platform/layer/purity/layout/includes/std_deps/fake_green/install_export 全 PASS |
| 不破坏 1.0.4 A | 无公开头/实现改动；1.0.4 A 行语义未变 |

**一句话**：meta 组 219 行 + bitset 6 行 B 全部有处置；其中 4 行 hash 因「标准不规定哈希数值 + noexcept 项目 A 口径」升级 A，其余 221 行为 C++98 变参/右值引用/noexcept/constexpr/编译器内建能力边界，保留 B 并给出可复现探针与负向用例。

## 1. 行级闭合与分布

| 模块 | 1.0.3 B 行 | 1.0.5 保留 B | 1.0.5 升级 A | 边界组 |
|---|---:|---:|---:|---:|
| functional | 130 | 130 | 0 | 10 |
| type_traits | 77 | 77 | 0 | 37 |
| move | 12 | 12 | 0 | 8 |
| bitset | 6 | 2 | 4 | 3 |
| **合计** | **225** | **221** | **4** | **59** |

- 闭合校验：脚本按 CSV 逐行读取 `class=B`，断言 225 行全部映射到 59 个边界组且每组契约锚点存在；无未处置行、无组外行。
- 每个边界组至少 1 条**可复现证据**：契约行测试证据列（`// CONTRACT` 标记回填）+ 本目录探针（§6）+ 负向用例 + 门禁运行记录（§8）。

## 2. type_traits：77 行 / 37 组（全部保留 B）

77 行是 B01–B36（+B5 标准版本分支）在 `target_only`（定长偏特化/拒绝形态）与 `signature_mismatch`（变参→定长）下的逐档声明展开。**全部为 C++98 语言边界或内建能力边界，不可升级 A**。

| # | 边界组（契约行） | B 行 | 边界（C++98/平台） | 处置 | 证据 |
|---|---|---:|---|---|---|
| 1 | aligned_storage<Len,Align>::type<br>`type_traits.md §1#B31` | 2 | C++98 无 alignas：以 __alignof__ + aligned 属性实现对齐桶（1..256），默认对齐取 CXX14_ALIGNOF(long double) vs GCC __aligned_storage_msa；超桶/非法对齐实例化期拒绝。 | **保留 B** | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignedStorageSatisfiesSizeAndAlignment)`；保留 B；契约 B31 已登记；无源码动作。 |
| 2 | aligned_union<Len,Types...>::type<br>`type_traits.md §1#B32` | 2 | C++98 无变参模板：0~8 元定长特化 + detail::none 哨兵；9 元 wrong number of template arguments（负向）。 | **保留 B** | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignedUnionSizeAndAlignment)`；保留 B；契约 B32 已登记；无源码动作。 |
| 3 | common_type<T1..T8>::type<br>`type_traits.md §1#B36` | 9 | C++98 无变参模板：1~8 元定长特化 + detail::none 哨兵；9 元 wrong number of template arguments（负向）。 | **保留 B** | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, CommonTypeThreeToEightArguments)`；保留 B；契约 B36 已登记；无源码动作。 |
| 4 | is_constructible 0~8 元定长 + 内建/SFINAE 近似<br>`type_traits.md §1#B01` | 9 | C++98 无变参模板：按实参个数 0~8 元生成偏特化 + detail::none 哨兵；9 元 wrong number of template arguments。无 __is_constructible 内建的老编译器（GCC 4.4–12）对私有/删除构造"假阳性优先"；GCC 13+/Clang/MSVC 内建路径与 std 同值。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsConstructible)`；保留 B；契约 B01 已登记；无源码动作（1.0.5 仅复核）。 |
| 5 | is_nothrow_constructible 0~8 元定长<br>`type_traits.md §1#B03` | 9 | 同 B01 的 0~8 元定长/哨兵边界；C++98 无 noexcept 运算符，无内建时按"可构造 + 平凡"近似（非平凡 noexcept 构造判假）。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowConstructible)`；保留 B；契约 B03 已登记；无源码动作。 |
| 6 | is_trivially_constructible 0~8 元定长<br>`type_traits.md §1#B02` | 9 | 同 B01 的 0~8 元定长/哨兵边界；trivial 判定依赖 __is_trivially_constructible/表达式探针，无内建时按"可构造且平凡"保守近似。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyConstructible)`；保留 B；契约 B02 已登记；无源码动作。 |
| 7 | alignment_of<T>::value<br>`type_traits.md §1#B33` | 5 | 依赖 CXX14_ALIGNOF(__alignof__)；cv void 以空特化显式拒绝（负向 evidence #41）。 | **保留 B** | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignmentOf)`；保留 B；契约 B33 已登记；无源码动作。 |
| 8 | add_rvalue_reference<T>::type<br>`type_traits.md §1#B34` | 1 | C++98 无 T&& 语法：与 add_lvalue_reference 同值（实测 add_rvalue_reference<int>::type == int&）；C++11/14 标准模式精确。 | **保留 B** | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformRef, AddRvalueReferenceIsCxx98LvalueBoundary)`；保留 B；契约 B34 已登记；无源码动作（语言不可表达）。 |
| 9 | is_abstract<br>`type_traits.md §1#B29` | 1 | 基于 __is_abstract 内建或 is_polymorphic 派生近似。 | **保留 B** | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsAbstract)`；保留 B；契约 B29 已登记；无源码动作。 |
| 10 | is_assignable<br>`type_traits.md §1#B13` | 1 | 表达式 SFINAE/内建混合探测；const 成员/引用成员隐式删除属已知差异。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsAssignable)`；保留 B；契约 B13 已登记；无源码动作。 |
| 11 | is_convertible<br>`type_traits.md §1#B30` | 1 | 有 __is_convertible（GCC13+/Clang）/__is_convertible_to（MSVC）时与 std 逐值一致；无内建时表达式 SFINAE "假阳性优先"（私有/歧义基类判真）但绝不硬错误。 | **保留 B** | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsConvertible)`；`unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, ConvertibleAccessBoundaryNeverHardErrors)`；保留 B；契约 B30 已登记；无源码动作。 |
| 12 | is_copy_assignable<br>`type_traits.md §1#B16` | 1 | 同 B13 的表达式 SFINAE 近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsCopyAssignable)`；引用折叠对拍 `tests/cxx14/type_traits/type_traits_cxx14_a4_move_test.cpp`；保留 B；契约 B16 已登记；无源码动作。 |
| 13 | is_copy_constructible<br>`type_traits.md §1#B07` | 1 | 表达式 SFINAE 探测 const T& 构造；私有/删除拷贝构造在无内建档假阳性，有 __is_constructible 内建时与 std 同值。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsCopyConstructible)`；引用折叠对拍 `tests/cxx14/type_traits/type_traits_cxx14_a4_move_test.cpp`（`int&&`/`const int&`/`volatile int&` 等）；保留 B；契约 B07 已登记；无源码动作。 |
| 14 | is_default_constructible（由 is_constructible 派生）<br>`type_traits.md §1#B04` | 1 | 0 元档随 B01；私有/删除默认构造在无内建档假阳性。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsDefaultConstructible)`；保留 B；契约 B04 已登记；无源码动作。 |
| 15 | is_destructible<br>`type_traits.md §1#B22` | 1 | C++98 档：非类恒真、类按内建/平凡析构保守近似（非平凡公共析构 C++98 语义下判假）；C++11/14 标准模式内建或表达式探针精确。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsDestructible)`；保留 B；契约 B22 已登记；无源码动作。 |
| 16 | is_move_assignable<br>`type_traits.md §1#B19` | 1 | C++98 档与 is_copy_assignable 同值；标准模式按 is_assignable<T&,T&&>。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)`；保留 B；契约 B19 已登记；无源码动作。 |
| 17 | is_move_constructible<br>`type_traits.md §1#B10` | 1 | C++98 档"移动即拷贝"（与 is_copy_constructible 同值）；C++11/14 标准模式按 is_constructible<T,T&&> 精确（move-only 判真）。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)`；保留 B；契约 B10 已登记；无源码动作。 |
| 18 | is_nothrow_assignable<br>`type_traits.md §1#B15` | 1 | 同 B13；C++98 无 noexcept 运算符。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsNothrowAssignable)`；保留 B；契约 B15 已登记；无源码动作。 |
| 19 | is_nothrow_copy_assignable<br>`type_traits.md §1#B18` | 1 | 同 B13；noexcept 探测边界。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsNothrowCopyAssignable)`；保留 B；契约 B18 已登记；无源码动作。 |
| 20 | is_nothrow_copy_constructible<br>`type_traits.md §1#B09` | 1 | 内建/表达式探针混合；C++98 无 noexcept。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)`；保留 B；契约 B09 已登记；无源码动作。 |
| 21 | is_nothrow_default_constructible（由 is_nothrow_constructible 派生）<br>`type_traits.md §1#B06` | 1 | 0 元档随 B03；noexcept 探测边界。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)`；保留 B；契约 B06 已登记；无源码动作。 |
| 22 | is_nothrow_destructible<br>`type_traits.md §1#B24` | 1 | C++98 档非平凡但 throw() 的析构判 false（实测探针 =0，std=1）；C++11/14 标准模式内建/表达式探针精确。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsNothrowDestructible)`；保留 B；契约 B24 已登记；无源码动作（C++98 语言无法表达 noexcept 析构判定）。 |
| 23 | is_nothrow_move_assignable<br>`type_traits.md §1#B21` | 1 | C++98 档与 is_nothrow_copy_assignable 同值；标准模式按 T&& 精确。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)`；保留 B；契约 B21 已登记；无源码动作。 |
| 24 | is_nothrow_move_constructible<br>`type_traits.md §1#B12` | 1 | C++98 档与 is_nothrow_copy_constructible 同值；标准模式按 T&& 精确。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)`；保留 B；契约 B12 已登记；无源码动作。 |
| 25 | is_polymorphic<br>`type_traits.md §1#B28` | 1 | 依赖 __is_polymorphic 内建；无内建时（虚函数探测）近似。 | **保留 B** | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsPolymorphic)`；保留 B；契约 B28 已登记；无源码动作。 |
| 26 | is_standard_layout<br>`type_traits.md §1#B27` | 1 | 依赖 __is_standard_layout 内建；无内建时模板近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsStandardLayout)`；保留 B；契约 B27 已登记；无源码动作。 |
| 27 | is_trivial<br>`type_traits.md §1#B25` | 1 | 依赖 __is_trivial 内建；无内建时模板近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsTrivial)`；保留 B；契约 B25 已登记；无源码动作。 |
| 28 | is_trivially_assignable<br>`type_traits.md §1#B14` | 1 | 同 B13；trivial 判定内建近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyAssignable)`；保留 B；契约 B14 已登记；无源码动作。 |
| 29 | is_trivially_copy_assignable<br>`type_traits.md §1#B17` | 1 | 同 B13；trivial 赋值内建近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyCopyAssignable)`；保留 B；契约 B17 已登记；无源码动作。 |
| 30 | is_trivially_copy_constructible<br>`type_traits.md §1#B08` | 1 | 内建/表达式探针混合；无内建时按平凡构造近似。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)`；保留 B；契约 B08 已登记；无源码动作。 |
| 31 | is_trivially_copyable<br>`type_traits.md §1#B26` | 1 | 依赖 __is_trivially_copyable 内建；无内建时模板近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsTriviallyCopyable)`；保留 B；契约 B26 已登记；无源码动作。 |
| 32 | is_trivially_default_constructible（由 is_trivially_constructible 派生）<br>`type_traits.md §1#B05` | 1 | 0 元档随 B02；trivial 判定内建近似。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)`；保留 B；契约 B05 已登记；无源码动作。 |
| 33 | is_trivially_destructible<br>`type_traits.md §1#B23` | 1 | 私有/删除析构按编译器内建能力近似；无内建时按平凡析构近似。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsTriviallyDestructible)`；保留 B；契约 B23 已登记；无源码动作。 |
| 34 | is_trivially_move_assignable<br>`type_traits.md §1#B20` | 1 | C++98 档与 is_trivially_copy_assignable 同值；标准模式按 T&& 精确。 | **保留 B** | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyMoveAssignableFollowsTrivialCopy)`；保留 B；契约 B20 已登记；无源码动作。 |
| 35 | is_trivially_move_constructible<br>`type_traits.md §1#B11` | 1 | C++98 档与 is_trivially_copy_constructible 同值；标准模式按 T&& 精确。 | **保留 B** | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)`；保留 B；契约 B11 已登记；无源码动作。 |
| 36 | underlying_type<T>::type<br>`type_traits.md §1#B35` | 1 | 依赖 __underlying_type 内建；无内建时不提供 ::type（类模板可实例化但无 type）；非枚举硬错（负向）。 | **保留 B** | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, UnderlyingTypeCxx98HonestFailureBoundary)`；保留 B；契约 B35 已登记；无源码动作。 |
| 37 | integral_constant 的 constexpr 成员（A29/B5 标准版本分支）<br>`type_traits.md §2.1#15 / §1 A29（B5 标准版本分支）` | 3 | C++98 档无 constexpr：转换运算符/operator()/value 仅运行期可用；C++11/14 标准模式经 CXX14_TT_CXX11_CONSTEXPR 精确（tests/cxx14 对拍）。 | **保留 B** | （见契约行测试证据列）；保留 B；契约 §2.1#15/A29 已登记标准版本分支；无源码动作。 |

**要点**：
1. **定长上限**：`is_constructible`/`is_nothrow_constructible`/`is_trivially_constructible` 0~8 元可用、9 元 `wrong number of template arguments`；`common_type`/`aligned_union` 1~8 元可用、9 元硬错（负向 #36/#37）——探针 `neg_tt_*_nine.cpp` 全部 EXPECTED-FAIL。
2. **内建近似（不可消除）**：无 `__is_constructible`/`__is_convertible` 的老编译器（GCC 4.4–12）"假阳性优先"；本机 g++ 15.2 有内建档，探针实测 `is_constructible<私有构造>=0`、`is_convertible<私有基类>=0` 与 std 同值；老编译器档由契约 §2.2 + `hunt_r4_tt_01` 回归锁定。
3. **C++98 档形态**：`add_rvalue_reference<int>::type == int&`（无 `T&&`，B34）；`is_nothrow_destructible<非平凡 throw() 析构>=0`（B24，C++98 无法判定 noexcept）；`alignment_of<void>`/`underlying_type<非枚举>` 显式拒绝（B33/B35）；`aligned_storage` 对齐桶/属性（B31）。
4. **B5 标准版本分支**：`integral_constant` 的 `constexpr` 转换/`operator()` 在 C++98 档为空，C++11/14 标准档精确（`tests/cxx14/type_traits/` 对拍）。

## 3. functional：130 行 / 10 组（全部保留 B）

130 行集中为 6 族：placeholders（29）、bind 定长展开（27）、function 类模板/构造/赋值/调用/bool（约 65）、reference_wrapper 调用（9）。**全部为 C++98 无变参/无右值引用/无 explicit 转换函数边界。**

| # | 边界组（契约行） | B 行 | 边界（C++98/平台） | 处置 | 证据 |
|---|---|---:|---|---|---|
| 1 | function tag 载体移动构造<br>`functional.md §1#36` | 10 | C++98 无移动构造：function(const tag<function>&) 转移存储且源变空（std 仅要求 moved-from 有效未指定）。 | **保留 B** | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TagMoveConstruction)`；保留 B；契约 #36 已登记；无源码动作。 |
| 2 | function 模板构造（Lvalue-Callable）<br>`functional.md §1#37` | 10 | __is_lvalue_callable SFINAE 表达 Lvalue-Callable；不可调用体/不兼容函数指针 is_constructible=false（实测）；残余 cv/实参类型近似（已修复 P3 残缺陷）。 | **保留 B** | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, ConstructFromFunctorAndCall)`；保留 B；契约 #37/#56 已登记；无源码动作。 |
| 3 | placeholders::_1.._29<br>`functional.md §1#24` | 29 | _1.._29 全部已提供（target.csv 变量行漏采属抽取口径，非缺口）；C++98 定长 bind 的调用元数上限 8 使 _9.._29 仅 trait 可判、不可实际作调用占位符；头内 namespace-scope const 对象为内部链接（std 为外部链接单实体）——取地址/跨 TU 身份不可观察等价。 | **保留 B** | `unit/functional/bind_test.cpp:TEST(FunctionalBind, PlaceholdersAndArity)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)`；保留 B；契约 #24 已登记（8 元上限 + trait 可判）；无源码动作。 |
| 4 | function<R(Args...)> 0~8 元类模板<br>`functional.md §1#33` | 9 | C++14 变参类模板 vs C++98 0~8 元 9 个偏特化：0~8 元签名内语义等价；>8 元为不完整类型（负向 neg_functional_function_nine_arguments.cpp）。 | **保留 B** | —；保留 B；契约 #33 由 A 改 B（0~8 定长上限）；新增负向 neg_functional_function_nine_arguments.cpp。 |
| 5 | function::operator bool<br>`functional.md §1#43` | 9 | C++98 无 explicit 转换函数：隐式 operator bool，判空语义正确（!f/f==0 可用），无 operator==(nullptr_t) 重载本体。 | **保留 B** | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, BoolConversion)`；保留 B；契约 #43 已登记；无源码动作。 |
| 6 | bind(f, b0..b7) 0~8 个绑定实参 / tag 形参族<br>`functional.md §1#28` | 27 | C++98 无变参/完美转发：0~8 个绑定实参定长重载（9 个负向拒绝）；调用实参须左值；绑定实参按值 decay；tag 形参族返回 rvalue<_Bind> 载体。 | **保留 B** | `unit/functional/bind_test.cpp:TEST(FunctionalBind, BasicFormsAndArity)`；`unit/functional/bind_test.cpp:TEST(FunctionalBind, BoundArgumentDecayAndReference)`；保留 B；契约 #28 标注 A（B：0~8 定长/左值实参）；无源码动作。 |
| 7 | function 模板赋值（Lvalue-Callable）<br>`functional.md §1#40` | 9 | 同 #37 约束；临时构造+swap 强异常安全。 | **保留 B** | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TemplateAssignment)`；保留 B；契约 #40 已登记；无源码动作。 |
| 8 | reference_wrapper<T>::operator() 0~8 元定长重载<br>`functional.md §1#17` | 9 | C++98 无变参：0~8 元定长重载（9 元无候选，负向）；实参通过 _A1& 左值引用形参转发（实参须左值，§7-4）；无 result_type 目标返回 void（弱结果边界）。 | **保留 B** | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, CallableWrappers)`；`unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, MemberDataPointerTargets)`；保留 B；契约 #17 由 A 标注为 A（B：0~8 定长/实参须左值）；新增负向 neg_functional_refwrap_nine_args.cpp。 |
| 9 | function::operator() 0~8 元定长<br>`functional.md §1#44` | 9 | 0~8 元定长重载（>8 元随 #33 类模板上限不可用）；非引用形参按值转发，引用形参保持引用。 | **保留 B** | `unit/functional/function_call_test.cpp:TEST(FunctionalFunctionCall, ArgumentsByValueAndArities)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；保留 B；契约 #44 标注 A（B：0~8 定长）；无源码动作。 |
| 10 | function tag 载体移动赋值<br>`functional.md §1#41` | 9 | C++98 无移动赋值：源变空（同 #36 源空契约）。 | **保留 B** | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TagMoveAssignment)`；保留 B；契约 #41 已登记；无源码动作。 |

**要点**：
1. **0~8 元定长**是 C++98 无变参模板的语言边界：`function` 9 个偏特化、`bind`/`reference_wrapper::operator()` 定长重载；>8 元由新增负向 `neg_functional_function_nine_arguments.cpp`、`neg_functional_refwrap_nine_args.cpp` 与既有 `neg_functional_bind_nine_args.cpp` 锁定（不静默截断）。
2. **`reference_wrapper::operator()` 实参须左值**（形参为 `_A1&`）：探针实测 `rw(a1..a8)` 可用、字面量/右值实参在重载决议被拒绝——与契约 §7-4 一致。
3. **`function` Lvalue-Callable SFINAE**：探针实测不可调用体/不兼容函数指针 `is_constructible=false`、兼容函数指针 `=true`；残余 cv/实参近似已由 #37/#56 登记。
4. **tag 载体移动**（#36/#41）：源变空（std 仅要求有效未指定）；**隐式 operator bool**（#43）：`!f`/`f==0` 判空语义正确，无 `explicit`、无 `operator==(nullptr_t)` 本体。
5. **placeholders `_1.._29`**：目标**已全部提供**（`bind.hpp:59-90`；target.csv 变量行漏采属抽取口径，**不是缺口**）；C++98 定长 bind 的调用元数上限 8 使 `_9.._29` 仅 `is_placeholder` trait 可判、不可实际作调用占位符；头内 namespace-scope const 对象为内部链接（std 为外部链接单实体）。三因素叠加保留 B，不升级 A。

## 4. move：12 行 / 8 组（全部保留 B）

12 行全部是 C++98 无右值引用/无 noexcept 运算符的**返回形态/交付载体**边界，不可升级 A。

| # | 边界组（契约行） | B 行 | 边界（C++98/平台） | 处置 | 证据 |
|---|---|---:|---|---|---|
| 1 | exchange(T&, const T&) 拷贝入口<br>`move.md §1#22` | 1 | C++98 无法按值返回 move-only 类型：copy 入口按值返回旧值要求可访问拷贝构造；自交换保护。 | **保留 B** | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntryReturnsOldValueAndAssignsNew)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntryUsesCopyForCopyOnlyType)`；保留 B；契约 #22 由 A（B）明确为 B；无源码动作。 |
| 2 | exchange(T&, const tag<T>&) tag 入口<br>`move.md §1#23` | 1 | 旧值就地搬进 rvalue<T> 载体（零拷贝，支持 move-only）；无 tag 赋值类型回退拷贝赋值且源保持原值（std 为 moved-from）；两者都不可赋值则实例化硬错。 | **保留 B** | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryMovesOldIntoCarrier)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryTagAssignMovesSource)`；保留 B；契约 #23 由 A（B）明确为 B；无源码动作。 |
| 3 | fwd/forward 单跳转发<br>`move.md §1#19` | 1 | 无引用折叠/完美转发：只提供 tag/rvalue/裸左值单跳入口，不能保持 cv/引用组合；forward<T>(...) 显式模板实参受限。 | **保留 B** | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagAndRvalueFormsReturnTag)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, PlainLvalueForwardsAsConstReference)`；保留 B；契约 #19 已登记；无源码动作（完整形态为 C 类 #26）。 |
| 4 | move(T(&)[N]) 数组四 cv 形态<br>`move.md §1#14` | 4 | std::move 返回 T(&&)[N]；C++98 返回 T(&)[N]（no-op 引用，元素可写穿透）。真实探针：int (&ra)[3] = cxx14::move(arr)。 | **保留 B** | `unit/move/move_entries_test.cpp:TEST(MoveEntries, ArraysAreNoOpsInAllCvForms)`；保留 B；契约 #14 已登记；无源码动作。 |
| 5 | move(const T&) -> const T&<br>`move.md §1#15` | 1 | std 返回 const T&&；C++98 降级 const T&（消费走拷贝，源不变）。 | **保留 B** | `unit/move/move_entries_test.cpp:TEST(MoveEntries, ConstLvalueDegradesToConstReference)`；保留 B；契约 #15 已登记；无源码动作。 |
| 6 | move(volatile T&) -> volatile T&<br>`move.md §1#16` | 1 | std 返回 volatile T&&；C++98 返回 volatile T&，不可被正常消费（负向 #10）。 | **保留 B** | `unit/move/move_entries_test.cpp:TEST(MoveEntries, VolatileLvalueDegradesToVolatileReference)`；保留 B；契约 #16 已登记；无源码动作。 |
| 7 | move(T&) 非平凡资源左值 -> tag<T><br>`move.md §1#11` | 1 | C++98 无 T&&：返回 tag<T> 载体（打标记不窃取，消费点 T(const tag<T>&) 才转移）。真实探针：tag<Res> t = cxx14::move(r) 后 r 未被搬。 | **保留 B** | deleted`；保留 B；契约 #11 由 A（B）明确为 B；无源码动作。 |
| 8 | move(函数左值) -> 函数引用<br>`move.md §1#17` | 1 | std 返回 Fn&&；C++98 返回 Fn&（函数无可搬状态，避免 tag<Fn> 二义）。 | **保留 B** | `unit/move/move_entries_test.cpp:TEST(MoveEntries, FunctionLvalueIsNoOp)`；保留 B；契约 #17 已登记；无源码动作。 |
| 9 | move_if_noexcept 申报制<br>`move.md §1#18` | 1 | C++98 无 noexcept 运算符/可拷贝性探测：以公开 move_traits<T>::nothrow_move 人工申报代替；默认对违约 tag 移动乐观、不探测可拷贝性。 | **保留 B** | `unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, NothrowMoveReturnsTagBranch)`；`unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, CopyFallbackReturnsConstReference)`；保留 B；契约 #18 已登记；无源码动作。 |

**要点**：`move(T&)` 非平凡资源返回 `tag<T>`（打标记不窃取，探针验证源未被搬）；数组/const/volatile/函数左值返回左值引用而非 `T&&`（探针以载体绑定验证）；`move_if_noexcept` 以公开 `move_traits<T>::nothrow_move` 申报制代替 `noexcept` 探测；`exchange` 两入口旧值交付/拷贝回退源状态差异；`forward` 单跳受限（完整形态为 C 类 #26）。

## 5. bitset：6 行 / 3 组（保留 B 2、升级 A 4）

| # | 边界组（契约行） | B 行 | 边界（C++98/平台） | 处置 | 证据 |
|---|---|---:|---|---|---|
| 1 | hash<bitset<N>> / hash<bitset<0>><br>`bitset.md §1#52` | 4 | [unord.hash] 不规定具体哈希数值：语义仅要求相等对象同值、程序期内稳定；实现载体 FNV-1a 与 libstdc++ _Hash_bytes 数值不同属表示差异（同 typeindex hash 的 A 口径）。noexcept 未表达按项目 A 口径（同 §1#8/9/10/11/12/18/19/27/43/44/48/49）。hash<bitset<0>> 恒 0。 | **升级 A** | `unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashOfBitset)`；`unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashEqualityAcrossConstructionHistories)`；升级 A；契约 #52 B->A；补测 HashEqualityAcrossConstructionHistories（跨构造历史/位宽 0/5/65 + 重复求值稳定）。 |
| 2 | bitset(unsigned long long) 构造载体<br>`bitset.md §1#3` | 1 | C++98 无 unsigned long long 词法：公开形参为 detail::uint64_t（LP64/ILP32/LLP64 定宽 64 位），取 64 位值低 N 位、N>64 高位清零；-m32 ILP32 实跑保持高半字。不可升 A：形参类型拼写与 std 不同型。 | **保留 B** | ambiguous)`；保留 B；契约 #3 已登记；1.0.5 复核 -m32 探针。 |
| 3 | to_ullong() 返回载体<br>`bitset.md §1#29` | 1 | C++98 无 unsigned long long 词法：返回 detail::uint64_t（64 位定宽），64 位值语义/overflow_error 保证同一；-m32 往返实测。不可升 A：返回类型拼写/类型与 std 不同。 | **保留 B** | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToULLong)`；保留 B；契约 #29 已登记；1.0.5 复核 -m32 探针。 |

**要点**：
1. **uint64 载体（#3/#29）保留 B**：C++98 无 `unsigned long long` 词法，公开形参/返回为 `detail::uint64_t`（64 位定宽）；LP64 与 **`-m32` ILP32 实跑一致**（`b64/b32/b65` 低位截断、高半字保留、`to_ullong` 64 位往返、超 64 位 `overflow_error`、`bitset<0>` 为 0，见 §6）。**不可升 A**：形参/返回类型拼写与 std 不同型。
2. **hash（#52）升级 A**：标准不规定具体哈希数值（`[unord.hash]` 只要求相等对象同值、程序期内稳定），实现载体 FNV-1a 与 libstdc++ `_Hash_bytes` 数值不同属**表示差异**；`noexcept` 未表达按项目 A 口径（同 12 条 bitset A 行）；`hash<bitset<0>>` 与参考实现同为 0；相等→同值已跨构造历史/位宽验证（新增 TEST）。详见 §9。
3. **bitset uint64/hash 无源码改动**：语义/边界已在 1.0.4 实现；本轮为复核 + 契约 + 补测。

## 6. 独立复现探针（`b-actions/probes/`）

```bash
# 正例：C++98 严格档编译并运行（含 type_traits/functional/move/bitset uint64）
bash docs/API分析/api-surface/b-actions/probes/run_boundary_probes.sh
# 负例：9 元上限 / void 对齐 / 非枚举底层类型等 8 例必须编译失败
# （run_boundary_probes.sh 已包含负例段，输出 EXPECTED-FAIL）
# 32 位 ILP32 复核（uint64 载体高半字保留）
g++ -m32 -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include \
  docs/API分析/api-surface/b-actions/probes/p_bitset_uint64.cpp -o /tmp/p_bitset_uint64_32 && /tmp/p_bitset_uint64_32
```

- 探针源码：`probes/p_tt_boundaries.cpp`、`p_functional_boundaries.cpp`、`p_move_boundaries.cpp`、`p_bitset_uint64.cpp`；负例 `probes/neg_*.cpp`。
- 完整输出：`probes/probe-output.txt`（C++98 LP64）、`probes/probe-output-m32.txt`（`-m32` ILP32）。
- 实测摘要（全部与契约边界一致）：`add_rvalue_reference<int>::type == int&`；`is_nothrow_destructible<非平凡 throw() 析构>=0`；`is_constructible<私有构造>=0`；`is_convertible<私有基类>=0`；8 元 `common_type`/`aligned_union` 可实例化；`bind` 8 元可调用、9 元编译失败；`function<int(...9)>` 不完整类型编译失败；`rw(8 左值)` 可调用、9 元无候选；`move(非平凡)=tag<Res>` 且源未搬、`move(int(&)[3])` 为 no-op 引用、`exchange` copy/tag 两入口边界成立；`-m32` uint64 载体往返一致。
- 负例（8/8 EXPECTED-FAIL）：`is_constructible` 9 元、`common_type` 9 元、`aligned_union` 9 元、`alignment_of<void>`、`underlying_type<非枚举>`、`function` 9 元、`reference_wrapper` 9 元、`bind` 9 个绑定实参。

## 7. 契约与测试变更清单

| 文件 | 变更 |
|---|---|
| `docs/test-contract/type_traits.md` | §0 追加「1.0.5 B 复核」段：77 行=B01–B36 逐档展开、保留 B、边界/探针/负向证据；**类值不变**（A53/B36/C28/D6） |
| `docs/test-contract/functional.md` | `#33` A→**B**（0~8 定长上限）；`#17/#28/#44` 类值保持 A 并显式标注 B 边界；§0 计数 A38/B16、负向 18 条；新增 1.0.5 B 复核段 |
| `docs/test-contract/move.md` | `#11/#22/#23` 由「A（B）」明确为 **B**（语义等价、载体/交付形态边界）；§0 计数 A20/B10；新增 1.0.5 B 复核段 |
| `docs/test-contract/bitset.md` | `#52` B→**A**（标准不规定数值 + noexcept 项目 A 口径 + equal→same 补测）；§0 计数 A51/B4；新增 1.0.5 B 复核段（#3/#29 保留 B） |
| `tests/unit/bitset/bitset_hash_test.cpp` | 新增 `HashEqualityAcrossConstructionHistories`（`// CONTRACT: bitset:52`）：跨构造历史/位宽 0/5/65 的相等→同值、重复求值稳定、`hash<0>=0` |
| `tests/negative/functional/neg_functional_function_nine_arguments.cpp` | 新增：`function` 9 元签名为不完整类型（B 边界，必须编译失败） |
| `tests/negative/functional/neg_functional_refwrap_nine_args.cpp` | 新增：`reference_wrapper::operator()` 9 元调用无候选（B 边界） |
| `docs/API分析/api-surface/b-actions/meta-extensions.csv` | **225 行逐 B 行处置明细**（row_id/module/diff_type/kind/qualname/class 1.0.3→1.0.5/disposition/boundary_group/contract_anchor/boundary/evidence/action_taken） |
| `docs/API分析/api-surface/b-actions/probes/` | 4 正例 + 8 负例 + runner + 输出（LP64/`-m32`），可独立复现 |

**未改动**：`include/`、`src/`（0 源码改动）、`classification/` 原 CSV（1.0.3 分类只读）、1.0.4 A 行实现与契约既有 A 行语义。

## 8. 门禁证据（本 worktree 实跑）

| 门禁 | 命令 | 结果 |
|---|---|---|
| 默认 ctest（全量） | `cmake --build build -j2 && ctest -j2` | **241/241 PASS**（含新增 hash TEST；`tests/cxx14/` 9 项标准模式对拍 PASS） |
| 负向（meta 模块） | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate --module <m>` | type_traits 46 / functional **18** / move 12 / bitset 3 / variadic 7，**FAIL 0** |
| 契约覆盖 | `python3 tools/check_contract_refs.py --repo .` | 23 项 **PASS**（新测试标记无幽灵/未覆盖） |
| 平台/层/纯度 | `tools/platform_guard.py --gate`、`layer_guard.py --gate`、`test_purity.py --gate` | **PASS**（10/0、567 边 0 违规、8/0） |
| 布局/包含粒度 | `tools/check_layout.py`、`check_test_includes.py` | **PASS**（158 头/579 消费者；820 条 include 0 违规） |
| tools 测试 | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools 覆盖率 | 同上 + `--cov=tools --cov-branch --cov-fail-under=100` | **100.00%**（7894 stmts / 2938 branches，0 miss） |
| tools 审计 | `tools/tools_audit.py --repo . --gate`、`--profile tests --gate` | **PASS**（PMD 0 违规、CPD 0 重复、例外 0） |
| 标准库依赖 | `tools/probe_std_deps.py --repo . --gate` | 16 项 **FAIL 0** |
| 反假绿 | `tools/fake_green_guard.py --repo . --build-dir build --cxx g++ --gate` | **PASS**（预期/实际登记 241，源对账一致） |
| install/export | `tools/install_export_guard.py --repo . --gate` | 41 项 **PASS**（下游 find_package 真编译/运行） |

> 说明：C++ 行/分支覆盖率门禁需 `lcov`（本机未安装，属 INFRA 可选环境）；本轮按计划书口径执行 **tools 覆盖率 100%**（含 tools/tests 自身），并以默认 ctest + 定向负向用例覆盖 meta 行为面。

## 9. 升级复核记录：bitset hash 4 行 B→A

**处置**：`hash<bitset<N>>` 偏特化（1 行）、`hash<bitset<N>>::operator()`（1 行）、`hash<bitset<0>>` 显式特化（1 行）、`hash<bitset<0>>::operator()`（1 行）→ **A**；契约 `bitset.md #52` B→A。

**依据**（按项目 1.0.3 口径 A=语义等价，含表示差异）：
1. **标准不规定哈希数值**：C++14 [unord.hash] 20.5.3 / DR 1182 对 `hash<bitset<N>>` 只要求"相等对象返回相同值、程序期内稳定"，**未规定具体数值**；实现载体从 libstdc++ `_Hash_bytes` 改为本库 `container::_Hash_impl`（FNV-1a）不构成调用面语义差异。
2. **表示差异先例**：1.0.3 分类中 `typeindex` 的 hash 表示差异已判 **A**；bitset 另 12 行"仅差 `_GLIBCXX_NOEXCEPT`"亦判 **A**（C++98 档宏展开为空、项目以文档化不抛保证等同 A）。hash 行同时具备"数值未规定 + noexcept 未表达"两类表示差异，按同一口径应为 A。
3. **可观察语义实测**：相等对象（含不同构造历史：`set/flip/set+reset`、复制、跨字 65 位）哈希同值；同一对象重复求值稳定；`hash<bitset<0>>` 与参考实现同为 0（`probes/p_bitset_uint64.cpp` + 新增 `BitsetHash.HashEqualityAcrossConstructionHistories`）。
4. **C++98 基线声明等价**：`_GLIBCXX_NOEXCEPT` 在 C++98 档展开为空，参考声明退化为与 target 逐字同形态；C++14 消费档的 noexcept 可观察差异按项目 A 口径处理（与 bitset 12 条 A 行一致）。

**与 1.0.3 分类审计的差异说明**：`classification-audit.md` C1 记录 "bitset B4、理由成立"，其口径是"与 libstdc++ 实测数值不同"即 B。本表按标准语义（数值未规定）判 A，属**口径升级而非实现改动**；若 lead 采用更严的"与参考实现逐值一致"口径，可将该 4 行回退 B——回退成本=契约 `#52` 标签 + 本表 4 行 disposition，不影响任何源码/测试（数值不同属标准未规定，回退不涉及缺陷）。

## 10. 保留 B 的统一理由与待 lead 复核点

**保留 B 的六类不可升级边界**：
1. **变参定长**（C++98 无变参模板）：`function`/`bind`/`reference_wrapper`/`is_constructible` 族/common_type/aligned_union 的 0~8/1~8 元上限；
2. **右值引用缺失**（C++98 无 `T&&`）：move 载体/返回形态、`add_rvalue_reference`、move 族 trait 的"移动即拷贝"；
3. **explicit/noexcept/constexpr 语法缺失**：`operator bool` 隐式、`integral_constant` constexpr 成员、nothrow 族；
4. **编译器内建能力**（`__is_constructible`/`__is_convertible`/`__is_trivial`/`__underlying_type` 等）：无内建老编译器近似；有内建档与 std 同值；
5. **对齐/平台属性**：`aligned_storage` 的 `aligned` 属性、`alignment_of` 的 `__alignof__`；
6. **词法/类型载体**：bitset `unsigned long long`→`detail::uint64_t`。

**待 lead 复核点**：
- **P1（已在本表执行，可回退）**：bitset hash 4 行 B→A 的口径（§9）；如维持 1.0.3 审计口径，回退 B。
- **P2（契约标签，已执行）**：functional `#33` A→B；`#17/#28/#44` A（B）注记；move `#11/#22/#23` A（B）→B —— 目的是让契约与 1.0.3 `class=B` 逐行一致（"不得近似冒充 A"）。
- **P3（工具/抽取口径，未改源码）**：`placeholders::_1.._29` 与部分 `function` 声明在 target.csv 未采到（变量/internal-linkage 定义抽取口径），建议 1.0.6 API 对照表任务修抽取，不改分类；
- **P4（无升级的确认）**：除 hash 4 行外**无其他可升级项**；type_traits 77 行/functional 126 行/move 12 行均为上表六类语言/平台边界，不存在"用近似冒充 A"或"本可 A 却留 B"的项。

## 11. 复现

```bash
# 1) 逐行处置明细（225 行）
python3 - <<'PY'
import csv
rows=list(csv.DictReader(open('docs/API分析/api-surface/b-actions/meta-extensions.csv',encoding='utf-8')))
print(len(rows), sum(r['class_1_0_5']=='A' for r in rows))  # 225 4
PY
# 2) 边界探针（正例 + 负例，输出与 probes/probe-output.txt 对齐）
bash docs/API分析/api-surface/b-actions/probes/run_boundary_probes.sh
# 3) 定向回归
cmake --build build -j2 && ctest -R "bitset|type_traits|functional|move|variadic" -j2 --output-on-failure
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate --module functional
```
