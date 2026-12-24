# 契约文件 · type_traits

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `type_traits`（聚合头 `#include <cxx14/type_traits/type_traits.hpp>`） |
| 公开头文件 | `include/cxx14/type_traits/type_traits.hpp`（5744 行）；共 **1** 个公开头（排除 `detail/`；合计 5744 行） |
| 标准依据 | C++14 `[meta]` 族：[meta.help]/[meta.unary.cat]/[meta.unary.comp]/[meta.unary.prop]/[meta.rel]/[meta.trans.cv/ref/sign/arr/ptr/other]/[meta.enable]；cppreference `<type_traits>` C++14 页面 |
| 兼容性分类来源 | `docs/API分析/17-type_traits.md`（1.1.8 口径 125 行矩阵：A53/B38/C28/D6；1.1.9 增 B39 后 126 行；1.1.10 增 B40/C29 后本契约 128 行；历史 1.0.8 口径 120 项 A88/B22/C4/D6）、`docs/cxx14兼容说明.md` §5 |
| 测试目录 | `tests/unit/type_traits/`（16 个主 TU + 2 个辅助 TU `constant_test_tu1.cpp`/`odr_link_test_tu2.cpp` / 106 个 TEST）；`tests/regression/type_traits/`（2 个 TU / 8 个 TEST，锁 C++98 档非回归面）；`tests/negative/type_traits/`（56 条负向用例；1.1.11 删除 2 条 N3 后）；**C++14 标准模式**（`-std=c++14`/MSVC `/std:c++14` 或默认 C++14 模式编译；对拍矩阵同时覆盖 `-std=c++11` 档）精确性对拍见 `tests/cxx14/`（19 个主 TU + 2 个 2-TU 辅助 TU / 68 个 TEST + 3 个 helper：`support_strict_checks.hpp`、`support_property_fixtures.hpp`、`support_property_templates.hpp`）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（counts 同步）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/type_traits.md`；1.1.7 virtual/override/final 复核见 §12，报告见 `docs/验证/1.1.7/type_traits.md`；1.1.8 标准属性/对齐/TLS 复核见 §13，报告见 `docs/验证/1.1.8/type_traits.md`；1.1.9 声明与链接/ODR 复核见 §14，报告见 `docs/验证/1.1.9/type_traits.md`；1.1.10 类型/成员/模板属性复核见 §15，报告见 `docs/验证/1.1.10/type_traits.md` |
| 完成状态 | **本轮（A1/A2/A3/A4/B5 内建化 + 标准版本分支）+ 1.0.8 B 收口 + 1.1.6 属性族复核（§11）+ 1.1.7 virtual/override/final 复核（§12）+ 1.1.8 标准属性/对齐/TLS 复核（§13）+ 1.1.9 声明与链接/ODR 复核（§14）+ 1.1.10 类型/成员/模板属性复核（§15）**：契约 128 行（A 53 / B 40 / C 29 / D 6）；`tests/unit/type_traits/` 16 个主 TU + 2 个辅助 TU / 106 TEST；回归 `tests/regression/type_traits/` 2 TU / 8 TEST；`tests/cxx14/type_traits/` 19 个主 TU（+2 个 2-TU 辅助 TU）/ 68 TEST；负向 56 条（1.1.11 前 58 条，删 2 条 N3 实现假设负向）；标准模式精确性以 `tests/cxx14/` 对拍为准（见 §9.1）；1.1.7 复核：无 P0、源码 0 改动，新增 C++14 正向对拍 1 TU/6 TEST 与 4 条 `NEG-STD: c++14` 负向（见 §12）；1.1.8 复核：**P0=1**（`aligned_union::alignment_value` 缺类外定义，已修复）、P1=0、P2=2，新增 C++14 正向 1 TU/8 TEST 与 5 条 `NEG-STD: c++14` 负向（见 §13）；1.1.9 复核：**P0=0**、**P1=1**（BUG-TT-017：4 个 `cxx14::detail` 探针 `value` 缺类外定义已补，边界 B39）、**P2=2**，新增 C++98 2-TU 正向 1 TU/4 TEST + C++14 2-TU 正向 1 TU/4 TEST 与 2 条 `NEG-STD: c++14` 负向（见 §14）；1.1.10 复核：**P0=1**（BUG-TT-018：GCC 5+ `-std=c++11/14` 档 0 元平凡构造内建被误归保守近似，3 夹具 `is_trivially_*` 相对 std 假阴性，已修；边界 B40/C29）、P1=0、P2=2，新增 C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST 与 1 条 `NEG-STD: c++14` 负向（见 §15）；1.1.11 负向修订（§16）：58 条全量分类 N1 19 / N2 37 / N3 2，N3 清零（删除原 #44/#45），负向 56 条并重编号，契约行不变（A 53 / B 40 / C 29 / D 6，共 128 行）；契约对账 `python3 tools/check_contract_refs.py --repo . --module type_traits`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module type_traits --gate` 输出为准 |

**A/B/C/D 计数**：A 类 53 行、B 40 行、C 类 29 行、D 类 6 行（共 128 行）；1.1.8 新增 B37/B38（标准属性公开消费点 / TLS）；1.1.9 新增 B39（内部探针 `value` 类外定义 / 内部名 ODR 边界）；1.1.10 新增 B40（C++98 档 0 元平凡构造内建保守近似）与 C29（`is_aggregate` C++14 不提供）。

**1.0.5 B 复核（meta-extensions B 组，type_traits 77 行 diff）**：逐边界组复现结论见
`docs/API分析/api-surface/b-actions/meta-extensions.md` §2。36 个 §1 B 行（B01–B36）
**全部保留 B、无升级**：77 行 diff 是 B01–B36 在
`target_only`/`signature_mismatch` 下的逐档声明展开（0~8 元定长特化 + `detail::none`
哨兵、`constexpr` 缺口、内建近似、`void`/非枚举/超元数拒绝形态）。关键边界复现：
（a）**定长上限**：`is_constructible`/`is_nothrow_constructible`/`is_trivially_constructible`
0~8 元可用、9 元 `wrong number of template arguments`；`common_type`/`aligned_union`
1~8 元可用、9 元硬错（负向 #36/#37）；
（b）**内建近似**：`is_constructible<私有构造>`/`is_convertible<私有基类>` 在
GCC 13+/Clang/MSVC 内建档与 std 同值，无内建老编译器（GCC 4.4–12）按"假阳性优先"
近似（§2.2），C++98 档 `is_move_*`/`is_nothrow_destructible` 与 copy/平凡族同值；
（c）**载体/拒绝形态**：`add_rvalue_reference<T>` 在 C++98 档与
`add_lvalue_reference<T>` 同值（无 `T&&` 语法）、`alignment_of<void>`/`underlying_type<非枚举>`
显式拒绝、`aligned_storage` 超桶拒绝（负向 #40–#43）；
（d）**B5 标准版本分支**：`integral_constant` 的 `constexpr` 转换/`operator()` 在
C++98 档为空、C++11/14 标准档精确（`tests/cxx14/type_traits/` 对拍）。
1.0.5 独立探针（C++98 档 + `-m32` 无关）复现见 b-actions §6。

**1.0.8 B 收口（meta-extensions B 组，type_traits 77 行）**：验收输入与逐行处置见
`docs/API分析/api-surface/b-review/meta-extensions.md` §2/§3。77 行 = B01–B36 的逐档
声明展开，**保留 B 70 + fix 7 + upgrade 0**（fix = B32 aligned_union 2 行 + B33
alignment_of 5 行；其余保留 B）。复核方法与关键结论：
（a）**跨标准档差分**：C++98 档 cxx14 头 vs C++14 档 std 头，同一类型/trait 矩阵
（值类/复合属性/关系/变换/构造/赋值/析构/trivial/nothrow/common_type/
aligned_storage/aligned_union/alignment_of/underlying_type，**1201 行输出**）
在 LP64 与 `-m32` ILP32 两档逐行比较：差异集合**恰为**已登记 B 边界——析构族
保守近似（非平凡析构类 `is_destructible`/`is_nothrow_destructible` 判 false）、
C++98 语义的 nothrow 构造族（隐式构造/析构无 `throw()` 规格 → g++ C++98 内建判
false）、`add_rvalue_reference` 与左值引用同值、i386 `aligned_storage` 默认对齐
（`CXX14_ALIGNOF(long double)`=4/8 vs libstdc++ `__aligned_storage_msa`=16）。
无未登记差异。
（b）**BUG-108-META-02（i386 抽象类对齐硬错误，已修复）**：i386 的 ABI 对齐探针
`alignof_abi<T>` 需要一个 `T` 数据成员；抽象类不能作数据成员（探针实例化硬错误），
而 std 的 `alignment_of<抽象类>`/`aligned_union<Len, 抽象类>` 合法（-m32 std=4）。
修复：平台层新增 `CXX14_ALIGNOF_DIRECT(T)`（直接 `__alignof__`/`__alignof`），
type_traits 的 `alignment_of` 按 `is_class && is_abstract` 分派到直接对齐
（类类型上 `__alignof__` 即 ABI 对齐，-m32 实测与 std 同值 4）；`union_align_of`
复用同一分派。B32/B33 分类仍为 B（定长/桶/对齐口径边界不变），修复的是平台缺陷。

**模块性质说明（覆盖率口径关键）**：type_traits 是**纯编译期模板头**——公开接口只产出类型与
编译期常量，不生成运行时代码。gcov 只统计「真实编译出的可执行行」，因此本模块的公开头
分母只有 `integral_constant` 的两个运行期成员函数（`operator value_type()`、`operator()()`）
——覆盖率门禁实测 `type_traits 100.0% 4/4`（lcov 口径含函数入口行，branch 0/0 已登记）；
其余公开接口的验证由「编译期断言 + 负向用例 + 标准模式对拍」承担（见
`docs/test-spec.md` §5 口径说明）。

**标准版本分支（本轮政策裁决 A1/A2/A3/A4/B5）**：type_traits 的 platform 层允许
`#if __cplusplus >= 201103L`（MSVC 另参考 `_MSVC_LANG`；其 `__cplusplus` 恒 199711L）。
该分支**精确到唯一文件** `include/cxx14/detail/platform/compiler/type_traits_language.hpp`
（platform_guard R5 的 `tt_language` owner zone），归一化输出能力宏
`CXX14_TT_CXX11` / `CXX14_TT_CXX11_CONSTEXPR` / `CXX14_TT_CXX11_EXPR_PROBE`；
type_traits.hpp 只用这些平台宏包裹最小区域，不写语言标准守卫。其它模块/层面继续
「纯 C++98、零语言标准分支」。

**术语（全仓统一口径）**：描述编译口径时统一用「**C++14 标准模式**」（`-std=c++14` / MSVC
`/std:c++14` 或默认 C++14 模式编译；C++98 单一口径为对照档）；描述 platform 层机制时统一用
「**标准版本分支**」（`#if __cplusplus >= 201103L`；MSVC 配合 `_MSVC_LANG`）。不再使用
「方言 / 消费方言 / dialect」等旧称。

## 1. 接口契约表

> 判定：**A** 语义等价；**B** 有边界近似（边界已写明并测试）；**C** C++98 不可诚实模拟
> （显式不提供，负向用例证明真的没有）；**D** C++11/14 后废弃/移除（不提供）。
> 所有 trait 的异常保证均为「无（编译期，不抛）」、复杂度均为 O(1) 编译期（表内不再重复展开）。

### 1.1 接口契约全表（A 53 / B 40 / C 29 / D 6，共 128 行）

> 行号前缀 `A01..A53` / `B01..B40` / `C01..C29` / `D01..D06` 与类判定一一对应；
> 每行「测试用例」列均可解析到现存测试（正向/负向用例），由 `tools/check_contract_refs.py` 对账。type_traits 为纯编译期模块：
> 异常保证=无、复杂度=O(1)（表内统一口径）。
>
> **¹ 标准版本分支（本轮 A1/A2/A3/A4/B5 政策裁决）**：C++98 档 A/B 行语义等价/近似
> 的前提是「类型可由 C++98 语法拼写」——`char16_t`/`char32_t`、右值引用 `T&&`、
> ref 限定函数类型等 C++11 独有类型/语法在 C++98 档不可拼写，行为逐字按 C++98
> 口径交付（行内 ¹ 即此口径）。C++11/14 标准模式（`-std=c++11/14`；MSVC
> `/std:c++14`）下，platform 层标准版本分支（`#include` 见 §0 说明）打开精确路径：
> `char16_t`/`char32_t` 整型判定、`T&&` 形态的引用/变换 trait、noexcept 析构与
> move 族按 `T&&` 语义、`integral_constant` constexpr 成员均与 std 逐值一致
> （受影响 A 行：A02/A07/A13/A17/A18/A20/A29/A38/A46；证据见 §9.1 的标准模式
> 对拍）。C++98 档不回归（`tests/regression/type_traits/` 锁定）。

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A01 | `is_void<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsVoid)` | `[x]` |
| A02 | `is_integral<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | —（C++11/14 标准模式：`char16_t`/`char32_t` 与 std 一致判真；C++98 档二者不可拼写、不出现） | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsIntegral)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| A03 | `is_floating_point<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsFloatingPoint)` | `[x]` |
| A04 | `is_array<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsArray)` | `[x]` |
| A05 | `is_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsPointer)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, PublicTraitValuesShareIntegralConstantEntity)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| A06 | `is_lvalue_reference<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, References)` | `[x]` |
| A07 | `is_rvalue_reference<T>::value`¹ | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量（C++98 档恒 false——语言范围等价；C++11/14 标准模式按 `T&&` 精确） | —（C++98 档恒 false——语言范围等价；C++11/14 标准模式按 `T&&` 精确：`is_rvalue_reference<int&&>` 为真） | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, References)` | `[x]` |
| A08 | `is_reference<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, References)` | `[x]` |
| A09 | `is_enum<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsEnum)` | `[x]` |
| A10 | `is_union<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsUnionAndIsClass)` | `[x]` |
| A11 | `is_class<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsUnionAndIsClass)` | `[x]` |
| A12 | `is_function<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, IsFunction)` | `[x]` |
| A13 | `is_member_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, MemberPointers)` | `[x]` |
| A14 | `is_member_object_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, MemberPointers)` | `[x]` |
| A15 | `is_member_function_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/category_test.cpp:TEST(TypeTraitsCategory, MemberPointers)` | `[x]` |
| A16 | `is_fundamental<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsComposite, FundamentalAndArithmetic)` | `[x]` |
| A17 | `is_arithmetic<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | —（C++11/14 标准模式下 `char16_t`/`char32_t` 经 `is_integral` 判真而随之为真） | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsComposite, FundamentalAndArithmetic)` | `[x]` |
| A18 | `is_scalar<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsComposite, ScalarObjectCompound)` | `[x]` |
| A19 | `is_object<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsComposite, ScalarObjectCompound)` | `[x]` |
| A20 | `is_compound<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsComposite, ScalarObjectCompound)` | `[x]` |
| A21 | `is_const<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, ConstAndVolatile)` | `[x]` |
| A22 | `is_volatile<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, ConstAndVolatile)` | `[x]` |
| A23 | `is_empty<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, IsEmpty)` | `[x]` |
| A24 | `is_signed<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, SignedAndUnsigned)` | `[x]` |
| A25 | `is_unsigned<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, SignedAndUnsigned)` | `[x]` |
| A26 | `has_virtual_destructor<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, HasVirtualDestructor)`；1.1.7 C++14：`cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp:TEST(Cxx14TypeTraitsVirtualFinal, FinalClassVirtualTraitsMatchStd)`（final 类 / 多态非虚析构叶） | `[x]` |
| A27 | `is_same<T,U>::value` | A | [meta.rel] | 同型判定 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, IsSame)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, PublicTraitValuesShareIntegralConstantEntity)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| A28 | `is_base_of<Base,Derived>::value` | A | [meta.rel] | 基类关系（含私有/歧义基类语义按标准） | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/composite_property_test.cpp:TEST(TypeTraitsProperty, IsBaseOf)` | `[x]` |
| A29 | `integral_constant<T,v>`（`value_type`/`type`/`value`/转换/`operator()`） | A | [meta.help] | 编译期常量载体；`true_type`/`false_type` 为其别名 | —（C++11/14 标准模式：`value` 为 `static constexpr`（`CXX14_TT_CXX11_CONSTEXPR`），转换运算符与 `operator()` 为 `constexpr`，对象参与常量表达式，并可承载指针/成员指针/`nullptr_t`/引用等非整型字面非类型模板实参（1.1.6 修复）；C++98 档 `value` 为 `static const`（in-class 初始化仅整型/枚举）、无 constexpr，语义与改造前一致） | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, IntegralConstantMembers)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| A30 | `true_type` / `false_type` | A | [meta.help] | `integral_constant<bool,true/false>` 别名 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, TrueFalseTypeAliases)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| A31 | `integral_constant::value` 类外定义（ODR） | A | [meta.help] | 取址/多 TU 链接必须唯一（历史回归面） | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, IntegralConstantValueHasExternalDefinition)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| A32 | `remove_const<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, RemoveCv)` | `[x]` |
| A33 | `remove_volatile<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, RemoveCv)` | `[x]` |
| A34 | `remove_cv<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, RemoveCv)` | `[x]` |
| A35 | `add_const<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, AddCv)` | `[x]` |
| A36 | `add_volatile<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, AddCv)` | `[x]` |
| A37 | `add_cv<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformCv, AddCv)` | `[x]` |
| A38 | `remove_reference<T>::type` | A | [meta.trans.ref] | 类型变换；`type` 为变换结果 | —（C++11/14 标准模式按 `T&&` 精确剥离；C++98 档只有左值引用，语义不变） | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformRef, RemoveReference)` | `[x]` |
| A39 | `add_lvalue_reference<T>::type` | A | [meta.trans.ref] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformRef, AddLvalueReference)` | `[x]` |
| A40 | `remove_pointer<T>::type` | A | [meta.trans.ptr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformPointer, RemovePointer)` | `[x]` |
| A41 | `add_pointer<T>::type` | A | [meta.trans.ptr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformPointer, AddPointer)` | `[x]` |
| A42 | `make_signed<T>::type` | A | [meta.trans.sign] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformSign, MakeSigned)` | `[x]` |
| A43 | `make_unsigned<T>::type` | A | [meta.trans.sign] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformSign, MakeUnsigned)` | `[x]` |
| A44 | `remove_extent<T>::type` | A | [meta.trans.arr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformArray, RemoveExtent)` | `[x]` |
| A45 | `remove_all_extents<T>::type` | A | [meta.trans.arr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_ptr_sign_arr_test.cpp:TEST(TypeTraitsTransformArray, RemoveAllExtents)` | `[x]` |
| A46 | `decay` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | —（C++11/14 标准模式经精确 `remove_reference` 正确剥离 `T&&`；C++98 档语义不变） | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, Decay)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| A47 | `conditional` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, Conditional)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| A48 | `enable_if` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, EnableIf)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)` | `[x]` |
| A49 | `common_type<T1,T2>::type`（2 元） | A | [meta.trans.other] | 2 元公共类型（`decay` 后按条件运算符规则） | C++98 无变参模板：3~8 元为另一行（B） | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, CommonTypeTwoArguments)` | `[x]` |
| A50 | `rank<T>::value` | A | [meta.unary.prop] | 数组维度秩 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, Rank)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMemberValuesAgreeAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, StaticMemberValuesMatchStdOracle)` | `[x]` |
| A51 | `extent<T,I>::value` | A | [meta.array] | 数组第 I 维长度 | — | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, Extent)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMemberValuesAgreeAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, StaticMemberValuesMatchStdOracle)` | `[x]` |
| A52 | `declval<T>()` | A | [declval] | 未求值上下文中的 `T&&` 替身（C++98 以 tag 实现） | C++98/标准模式均以左值引用近似（C++11 标准模式的 `declval` 精确化不在本轮范围，登记见 §7 #16）；仅声明、不产生运行期代码 | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, DeclvalUsableInUnevaluatedContext)` | `[x]` |
| A53 | 数组版 `swap(T(&)[N], T(&)[N])` | A | [utility.swap] | 逐元素交换；`N` 由推导得出 | C++98 载体：模板重载而非 `enable_if` 约束 | 无（编译期） | O(1) 编译期 | `unit/type_traits/constant_test.cpp:TEST(TypeTraitsConstant, ArraySwapSwapsElementwise)` | `[x]` |
| B01 | `is_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；签名级探针不锁定「多实参类构造」的档位相关取值（无内建档保守假阴性）；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsConstructible)` | `[x]` |
| B02 | `is_trivially_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyConstructible)` | `[x]` |
| B03 | `is_nothrow_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowConstructible)` | `[x]` |
| B04 | `is_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsDefaultConstructible)` | `[x]` |
| B05 | `is_trivially_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)` | `[x]` |
| B06 | `is_nothrow_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)` | `[x]` |
| B07 | `is_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsCopyConstructible)`；引用折叠对拍 `tests/cxx14/type_traits/type_traits_cxx14_a4_move_test.cpp`（`int&&`/`const int&`/`volatile int&` 等） | `[x]` |
| B08 | `is_trivially_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)` | `[x]` |
| B09 | `is_nothrow_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)` | `[x]` |
| B10 | `is_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 档「移动即拷贝」（与 `is_copy_constructible` 同值）；C++11/14 标准模式按 std 定义 `is_constructible<T, T&&>`——move-only 类型判真、与 std 同值（无 `__is_constructible` 内建的老编译器回退近似，登记 §7 #14） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)` | `[x]` |
| B11 | `is_trivially_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 档与 `is_trivially_copy_constructible` 同值；C++11/14 标准模式按 `is_trivially_constructible<T, T&&>`（有内建档精确） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)` | `[x]` |
| B12 | `is_nothrow_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 档与 `is_nothrow_copy_constructible` 同值；C++11/14 标准模式按 `is_nothrow_constructible<T, T&&>`（noexcept move-only 类型判真，与 std 同值） | 无（编译期） | O(1) 编译期 | `unit/type_traits/construct_test.cpp:TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)` | `[x]` |
| B13 | `is_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsAssignable)` | `[x]` |
| B14 | `is_trivially_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyAssignable)` | `[x]` |
| B15 | `is_nothrow_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsNothrowAssignable)` | `[x]` |
| B16 | `is_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsCopyAssignable)`；引用折叠对拍 `tests/cxx14/type_traits/type_traits_cxx14_a4_move_test.cpp` | `[x]` |
| B17 | `is_trivially_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyCopyAssignable)` | `[x]` |
| B18 | `is_nothrow_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（已知差异，见 §7） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsNothrowCopyAssignable)` | `[x]` |
| B19 | `is_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 档与 `is_copy_assignable` 同值；C++11/14 标准模式按 `is_assignable<T&, T&&>`（move-only 类型判真、与 std 同值；`const`/引用成员隐式删除由内建精确判定） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)` | `[x]` |
| B20 | `is_trivially_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 档与 `is_trivially_copy_assignable` 同值；C++11/14 标准模式按 `is_trivially_assignable<T&, T&&>`（有内建档精确） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, IsTriviallyMoveAssignableFollowsTrivialCopy)` | `[x]` |
| B21 | `is_nothrow_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 档与 `is_nothrow_copy_assignable` 同值；C++11/14 标准模式按 `is_nothrow_assignable<T&, T&&>`（与 std 同值） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsAssign, MoveAssignableFollowsCopyBoundary)` | `[x]` |
| B22 | `is_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | C++98 档：非类恒真、类按内建/平凡析构保守近似；C++11/14 标准模式用内建或 `declval<T&>().~T()` 表达式探针**精确**（含数组按元素递归、私有/删除析构判假、抽象类判假）；无界数组（`int[]`）属标准 UB 域（本库判 `false`，与 std 的 `is_destructible<int[]>` 实现一致） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsDestructible)` | `[x]` |
| B23 | `is_trivially_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | 私有/删除析构形态按编译器内建能力近似 | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsTriviallyDestructible)` | `[x]` |
| B24 | `is_nothrow_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | C++98 档：非类恒真、类仅平凡析构判真（非平凡但 noexcept 的析构会误判 false——A3 缺陷）；C++11/14 标准模式用内建 `__is_nothrow_destructible` 或 `noexcept(declval<T&>().~T())` 表达式探针**精确**（非平凡 noexcept 析构判真、数组按元素递归、void/函数判假、引用判真） | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsDestruct, IsNothrowDestructible)` | `[x]` |
| B25 | `is_trivial<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsTrivial)` | `[x]` |
| B26 | `is_trivially_copyable<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsTriviallyCopyable)` | `[x]` |
| B27 | `is_standard_layout<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | `unit/type_traits/assign_destruct_test.cpp:TEST(TypeTraitsProperty, IsStandardLayout)` | `[x]` |
| B28 | `is_polymorphic<T>::value` | B | [meta.unary.prop] | 多态类判定 | 依赖 `__is_polymorphic` 内建；无内建时近似（1.1.7 复核：C++14 模式下对 final 类与 std 逐值一致，见 §12） | 无（编译期） | O(1) 编译期 | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsPolymorphic)`；1.1.7 C++14：`cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp:TEST(Cxx14TypeTraitsVirtualFinal, FinalClassVirtualTraitsMatchStd)` | `[x]` |
| B29 | `is_abstract<T>::value` | B | [meta.unary.prop] | 抽象类判定 | 基于 `__is_abstract` 内建或 `is_polymorphic` 派生（1.1.7 复核：C++14 模式下对 final 具体叶/抽象基类与 std 逐值一致，见 §12） | 无（编译期） | O(1) 编译期 | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsAbstract)`；1.1.7 C++14：`cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp:TEST(Cxx14TypeTraitsVirtualFinal, FinalClassVirtualTraitsMatchStd)` | `[x]` |
| B30 | `is_convertible<From,To>::value` | B | [meta.rel] | 可转换性判定 | 有 `__is_convertible`（GCC 13+/Clang）/`__is_convertible_to`（MSVC）内建时**所有目标形态**（类值、类引用、类指针、cv 限定）走内建、与 std 逐值一致；无内建时表达式 SFINAE 假阳性优先且**绝不硬错误**（私有/保护/歧义基类 → 基类引用/指针/类值判真，契约 §2.2 #3/#4） | 无（编译期） | O(1) 编译期 | `unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, IsConvertible)`；`unit/type_traits/relation_test.cpp:TEST(TypeTraitsRelation, ConvertibleAccessBoundaryNeverHardErrors)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, ConstReferenceBindingsAreLinkable)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, ConstReferenceBindingsLinkToSingleDefinition)` | `[x]` |
| B31 | `aligned_storage<Len,Align>::type` | B | [meta.trans.other] | 对齐存储块 | `__alignof__` + `aligned` 属性；跨编译器对齐属性口径不一致；超桶负向拒绝 | 无（编译期） | O(1) 编译期 | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignedStorageSatisfiesSizeAndAlignment)` | `[x]` |
| B32 | `aligned_union<Len,Types...>::type` | B | [meta.trans.other] | 对齐联合块 | C++98 无变参模板：0~8 元固定重载；超 8 元负向拒绝；抽象类实参经 1.0.8 直接对齐分派（BUG-108-META-02） | 无（编译期） | O(1) 编译期 | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignedUnionSizeAndAlignment)`；`cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp:2462-2464`（抽象类 `ttfix::Abstract` 的 `aligned_union` 尺寸/对齐文件作用域断言）；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| B33 | `alignment_of<T>::value` | B | [meta.unary.prop] | 类型对齐要求 | `__alignof__`；`void` 等非法类型负向拒绝；i386 用 ABI 探针，**抽象类在 1.0.8 改走直接 `__alignof__`**（BUG-108-META-02；std 允许抽象类） | 无（编译期） | O(1) 编译期 | `unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignmentOf)`；`cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp:2455-2461`（文件作用域 `STRICT_VALUE_EQ` 对拍，含 `ttfix::Abstract` `:2456`）；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)`、`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| B34 | `add_rvalue_reference<T>::type` | B | [meta.trans.ref] | 右值引用变换 | C++98 档无右值引用语法，与 `add_lvalue_reference` 同值；C++11/14 标准模式按 `T&&` 精确（引用折叠、void/abominable function 返回自身，A1）。MSVC 无 C++98 模式、整树以 C++14 模式编译，因此共享 C++98 测试只断言跨档稳定边界；精确 T&& 由 `tests/cxx14/type_traits/` 对拍 | 无（编译期） | O(1) 编译期 | `cxx14/type_traits/type_traits_cxx14_a1_reference_test.cpp`、`unit/type_traits/transform_cv_ref_test.cpp:TEST(TypeTraitsTransformRef, AddRvalueReferenceCrossModeStableBoundary)` | `[x]` |
| B35 | `underlying_type<T>::type` | B | [meta.trans.other] | 枚举底层类型 | 依赖 `__underlying_type` 内建；无内建时不提供 `::type`（探针只锁类模板可实例化）；非枚举负向拒绝 | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, UnderlyingTypeCxx98HonestFailureBoundary)` | `[x]` |
| B36 | `common_type<T1..T8>::type`（3~8 元） | B | [meta.trans.other] | 多参数公共类型 | C++98 无变参模板：3~8 元固定特化；超 8 元负向拒绝 | 无（编译期） | O(1) 编译期 | `unit/type_traits/transform_other_test.cpp:TEST(TypeTraitsTransformOther, CommonTypeThreeToEightArguments)` | `[x]` |
| B37 | 标准属性公开消费点（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`） | B | [dcl.attr]/[depr] | 标准属性 / 对齐 / TLS 审计（1.1.8） | 公开头对三属性 **0 消费点**；对齐经平台层 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` 在 C++14 映射为标准 `alignas`/`alignof`（无属性宏被静默忽略）；无 `[[noreturn]]` 声明点、无废弃接口、无 `[[carries_dependency]]` 消费点，不伪造可选设施（`noexcept` 声明不属于标准属性）；严格档 `-Werror` 哨兵见 §13 | 无（编译期） | O(1) 编译期 | `cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp:TEST(TypeTraitsCxx14AttrAlignTls, PublicSurfaceStrictDiagnostics)`；`cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp:TEST(TypeTraitsCxx14AttrAlignTls, AlignmentOfMatchesAlignof)` | `[x]` |
| B38 | TLS（`thread_local` 公开 API / 内部载体） | B | [dcl.stc]/[basic.stc.thread] | 标准属性 / 对齐 / TLS 审计（1.1.8） | 无公开 TLS API、模块内无 TLS 载体（`type_traits.hpp` `grep` 0 命中）；不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::aligned_storage` 槽（每线程独立、地址对齐）；C++98 无 `thread_local`（语言边界，§13） | 用户自建 TLS 对象每线程独立 | 线程局部 | `cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp:TEST(TypeTraitsCxx14AttrAlignTls, ThreadLocalStoragePerThread)` | `[x]` |
| B39 | 内部探针 `value` 的类外定义（`cxx14::detail::is_convertible_probe` / `is_convertible_prvalue_probe` / `pointer_converts_to_voidp` / `is_function_size_probe`） | B | [meta.rel]/[meta.unary.cat]；[basic.def.odr] | 1.1.9 声明与链接：C++98 回退探针 `value` 类外定义（BUG-TT-017） | 4 个 `cxx14::detail` 内部探针 `value` 补充类外定义（与 BUG-TT-014 同形）；公开 API 的 `value` 实体统一为 `integral_constant`，不直接 odr-use 内部探针（公开 2-TU 探针 16/16 PASS）；detail 名不属公开契约面（`tests/` 禁引用，R14），链接期负向不可表达（以 `/tmp` 2-TU 探针 pre/post 对照验证）；`is_function_size_probe` 仅 MSVC 分支（GNU 不实例化，以 `-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制验证）；旧工具链（GCC 4.4–4.9 无表达式 SFINAE 档）未实机 | 无（编译期/链接期静态数据成员） | O(1) 编译期 | `cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp:TEST(TypeTraitsCxx14OdrLink, PublicStaticMembersHaveSingleAddressAcrossTUs)`；`unit/type_traits/odr_link_test.cpp:TEST(TypeTraitsOdrLink, StaticMembersHaveSingleAddressAcrossTUs)` | `[x]` |
| B40 | C++98 档 0 元平凡构造内建的保守近似（`trivial_default_ctor_impl` / `trivial_construct_impl_0`） | B | [meta.unary.prop]；GCC 5–9 `__is_trivially_constructible` 0 元内建边界 | 1.1.10 类型/成员/模板属性复核：0 元内建分档（BUG-TT-018） | GCC 5+ 的 `-std=c++98` 档 0 元内建会实例化隐式默认构造（GCC 5–9 对不可默认构造类硬错误、GCC 10–13 把 const/引用成员类判真），故仅 C++98 档类/联合回退 `__is_trivial` 保守近似（「隐式平凡默认构造 + 用户自定义拷贝赋值」类假阴性：GCC C++98 判 false，Clang/宿主 std 判 true）；GCC 5+ 的 `-std=c++11/14` 标准模式改走 `__is_trivially_constructible(T)` 精确判定（BUG-TT-018 修复，与 GCC 6.4 `type_traits:1358-1368` 一致）；Clang `-std=c++98`（0 元安全内建）含 const 非类成员类可返回真（登记）；公开 `is_trivially_constructible<T>` 与 `is_trivially_default_constructible<T>` 全档取同一实现 | 无（编译期） | O(1) 编译期 | `cxx14/type_traits/type_traits_cxx14_trivially_default_parity_test.cpp:TEST(TypeTraitsCxx14TriviallyDefaultParity, ImplicitDefaultWithUserCopyAssign)`；`unit/type_traits/trivially_default_parity_test.cpp:TEST(TypeTraitsTriviallyDefaultUnit, ImplicitTrivialDefaultWithUserAssign)` | `[x]` |
| C01 | `add_const_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_const_not_provided.cpp | `[x]` |
| C02 | `add_cv_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_cv_not_provided.cpp | `[x]` |
| C03 | `add_lvalue_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_lvalue_reference_not_provided.cpp | `[x]` |
| C04 | `add_pointer_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_pointer_not_provided.cpp | `[x]` |
| C05 | `add_rvalue_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_rvalue_reference_not_provided.cpp | `[x]` |
| C06 | `add_volatile_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_volatile_not_provided.cpp | `[x]` |
| C07 | `aligned_storage_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_aligned_storage_not_provided.cpp | `[x]` |
| C08 | `aligned_union_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_aligned_union_not_provided.cpp | `[x]` |
| C09 | `common_type_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_common_type_not_provided.cpp | `[x]` |
| C10 | `conditional_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_conditional_not_provided.cpp | `[x]` |
| C11 | `decay_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_decay_not_provided.cpp | `[x]` |
| C12 | `enable_if_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_enable_if_not_provided.cpp | `[x]` |
| C13 | `make_signed_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_make_signed_not_provided.cpp | `[x]` |
| C14 | `make_unsigned_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_make_unsigned_not_provided.cpp | `[x]` |
| C15 | `remove_all_extents_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_all_extents_not_provided.cpp | `[x]` |
| C16 | `remove_const_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_const_not_provided.cpp | `[x]` |
| C17 | `remove_cv_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_cv_not_provided.cpp | `[x]` |
| C18 | `remove_extent_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_extent_not_provided.cpp | `[x]` |
| C19 | `remove_pointer_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_pointer_not_provided.cpp | `[x]` |
| C20 | `remove_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_reference_not_provided.cpp | `[x]` |
| C21 | `remove_volatile_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_volatile_not_provided.cpp | `[x]` |
| C22 | `result_of_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_result_of_not_provided.cpp | `[x]` |
| C23 | `underlying_type_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_underlying_type_not_provided.cpp | `[x]` |
| C24 | `is_null_pointer<T>::value` | C | [meta.unary.cat] | 判定 `nullptr_t` | C++98 无 `nullptr_t`；恒 false 属误导 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_null_pointer_not_provided.cpp | `[x]` |
| C25 | `is_final<T>::value` | C | [meta.unary.prop] | 判定 `final` 类 | C++98 无 `final` 语义，无法判定 —— 不提供；**1.1.7 复核：C++14 模式亦不提供**（C++98 基线不无条件暴露依赖 final 语义的 trait）；`__is_final` 仅平台/库内兼容入口（`detail/platform/support/pre47_compat.hpp:33-34`、`detail/platform/compiler/override_spec.hpp:38-42`），不进入公开面 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_final_not_provided.cpp、negative/type_traits/neg_cxx14_is_final_not_provided.cpp（`NEG-STD: c++14`） | `[x]` |
| C26 | `bool_constant<B>`（C++17） | C | [meta.help] | `integral_constant<bool,B>` 别名 | C++17 设施，C++14 契约范围外 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_bool_constant_not_provided.cpp | `[x]` |
| C27 | `_v` 变量模板族（`is_same_v` 等）（C++17） | C | [meta] C++17 | C++17 `_v` 变量模板 | C++17 设施 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_same_v_not_provided.cpp | `[x]` |
| C28 | `void_t<...>`（C++17） | C | [meta.trans.other] | `void` 探测辅助 | C++17 设施 —— 不提供（C++98 用重载探测代替） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_void_t_not_provided.cpp | `[x]` |
| C29 | `is_aggregate<T>::value`（C++17） | C | [meta.unary.prop] C++17 | 判定聚合类型 | C++17 设施（C++14 参照无此 trait）—— 不提供；`__is_aggregate` 仅平台内建可用、不进入公开面 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_cxx14_is_aggregate_not_provided.cpp（`NEG-STD: c++14`） | `[x]` |
| D01 | `is_pod<T>::value` | D | [depr.meta.types] | POD 判定 | C++20 废弃/移除 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_pod_not_provided.cpp | `[x]` |
| D02 | `is_literal_type<T>::value` | D | [depr.meta.types] | 字面类型判定 | C++17 废弃/C++20 移除 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_literal_type_not_provided.cpp | `[x]` |
| D03 | `result_of<F(Args...)>::type` | D | [depr.meta.types] | 调用结果类型（C++11 形式） | C++17 废弃/C++20 移除（由 `invoke_result` 取代）—— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_result_of_not_provided.cpp | `[x]` |
| D04 | `has_trivial_default_constructor<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_default_constructor_not_provided.cpp | `[x]` |
| D05 | `has_trivial_copy_constructor<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_copy_constructor_not_provided.cpp | `[x]` |
| D06 | `has_trivial_copy_assign<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_copy_assign_not_provided.cpp | `[x]` |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/type_traits/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module type_traits`）。

## 3. 负向测试清单（56 条；C/D 类与 B 类禁止用法；1.1.11 由 58 条重编号）

> 运行：`python3 tools/run_negative_tests.py --repo . --module type_traits`
> 结果：**56/56 PASS**（全部编译失败且 error 诊断命中 NEG-EXPECT 措辞无关正则；2026-12-24 1.1.10 实测：g++ 15.2.0 全量 58/58、clang++ 22.1.2 全量 58/58，其中 12 条 `NEG-STD: c++14` 两编译器均 PASS；1.1.11 删除 2 条 N3、重编号后为 **56/56 PASS**，实测见 §16.4）。
> 1.1.7 补记：本表原漏列 3 个既有负向文件与 4 个 C++14 新增负向，已补齐；1.1.8 新增 5 条 C++14 对齐边界负向（现 #49–53，见 §13）；1.1.9 新增 2 条 C++14 只读静态成员负向（现 #54–55，见 §14）；1.1.10 新增 1 条 C++14 `is_aggregate` 不提供负向（现 #56，见 §15）。**1.1.11 修订**：全量 58 条按 §16.1 规则分类为 N1 19 / N2 37 / N3 2；删除 2 条 N3 实现假设负向（原 #44 `neg_aligned_union_size_value_not_exported.cpp`、原 #45 `neg_constructible_probes_not_exported.cpp`；公开面收缩事实保留于 §7），其余按表序重编号（原 #46–#58 → #44–#56；总数 58→56）；分类、保留依据与删除理由见 §16。
> 每类证据路径：`tests/negative/type_traits/neg_*.cpp`；NEG-EXPECT 只描述语言语义，
> 不含编译器标识/诊断排版 token（test_purity 检查）。

| # | 契约点 | 用例文件（`tests/negative/type_traits/`） | NEG-EXPECT（措辞无关正则摘要） | 期望 |
|---|---|---|---|---|
| 1–23 | 23 个 `_t` 别名不提供（C）（N2） | `neg_alias_*_not_provided.cpp`（23 个） | `does not name a template type\|is not a member\|no member named` | 编译失败 |
| 24 | `is_null_pointer` 不提供（C）（N2） | `neg_is_null_pointer_not_provided.cpp` | `is not a member\|no member named\|does not name a template type` | 编译失败 |
| 25 | `is_final` 不提供（C）（N2） | `neg_is_final_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |
| 26 | `bool_constant` 不提供（C++17）（N1） | `neg_bool_constant_not_provided.cpp` | `does not name a template type\|is not a member` | 编译失败 |
| 27 | `_v` 变量模板不提供（C++17）（N1） | `neg_is_same_v_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |
| 28–30 | `is_pod`/`is_literal_type`/`result_of` 不提供（D）（N2） | `neg_is_pod_not_provided.cpp` 等 | `is not a member\|does not name a template type` | 编译失败 |
| 31–33 | `has_trivial_*` 族不提供（D）（N2） | `neg_has_trivial_*_not_provided.cpp`（3 个） | 同上 | 编译失败 |
| 34 | `enable_if<false>` 无 `::type`（B 边界）（N1） | `neg_enable_if_false_has_no_type.cpp` | `does not name a type\|no type named .type.` | 编译失败 |
| 35 | `common_type` 无公共类型硬错误（B 边界）（N1） | `neg_common_type_no_common_type.cpp` | `have different types\|incompatible operand types` | 编译失败 |
| 36 | `common_type` 9 元超上限（B 边界）（N2） | `neg_common_type_nine_arguments.cpp` | `wrong number of template arguments\|too many` | 编译失败 |
| 37 | `aligned_union` 9 元超上限（B 边界）（N2） | `neg_aligned_union_nine_arguments.cpp` | 同上 | 编译失败 |
| 38 | `make_signed<bool>` 拒绝（B 边界）（N1） | `neg_make_signed_bool_rejected.cpp` | `does not name a type\|no type named .type.` | 编译失败 |
| 39 | `make_unsigned<bool>` 拒绝（B 边界）（N1） | `neg_make_unsigned_bool_rejected.cpp` | 同上 | 编译失败 |
| 40 | `underlying_type<非枚举>` 拒绝（B 边界）（N1） | `neg_underlying_type_non_enum_rejected.cpp` | `not an enumeration type\|does not name a type` | 编译失败 |
| 41 | `alignment_of<void>` 拒绝（B 边界，BUG-TT-009）（N1） | `neg_alignment_of_void_rejected.cpp` | `is not a member\|invalid\|incomplete` | 编译失败 |
| 42 | `aligned_storage` 非法对齐 3 拒绝（B 边界）（N1） | `neg_aligned_storage_bad_alignment.cpp` | `incomplete type\|does not name a type` | 编译失败 |
| 43 | `aligned_storage` 超 256 对齐桶拒绝（B 边界）（N2） | `neg_aligned_storage_over_bucket.cpp` | 同上 | 编译失败 |
| 44 | `void_t` 不提供（C28；1.1.7 补列表行）（N1） | `neg_void_t_not_provided.cpp` | `does not name a template type\|no template named\|is not a member\|no member named\|has not been declared\|expected initializer before\|no type named` | 编译失败 |
| 45 | C++14 档 `final` 类不可作基类（1.1.7 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_final_class_inheritance_rejected.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 46 | C++14 档 `override` 缺 `const` 限定签名不匹配（1.1.7 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_override_wrong_signature.cpp` | `marked .override.\|does not override\|did not override\|override specifier` | 编译失败 |
| 47 | C++14 档 `override` 覆盖非虚基类成员（1.1.7 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_override_not_virtual.cpp` | 同上 | 编译失败 |
| 48 | C++14 档公开 `is_final` 亦不提供（C25；1.1.7 新增；`NEG-STD: c++14`）（N2） | `neg_cxx14_is_final_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |
| 49 | C++14 档 `aligned_storage<0, Align>` 零长拒绝（B31；1.1.8 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_aligned_storage_zero_length.cpp` | `negative size\|narrowing\|size of array\|incomplete type\|no type named .type.\|undefined template` | 编译失败 |
| 50 | C++14 档 `aligned_union<Len>` 0 元实参拒绝（B32；1.1.8 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_aligned_union_zero_arguments.cpp` | `incomplete type\|implicit instantiation of undefined template\|undefined template\|no type named .type.` | 编译失败 |
| 51 | C++14 档 `aligned_storage` 对齐桶上限 256（`alignas(512)` 超桶拒绝，B31；1.1.8 新增；`NEG-STD: c++14`）（N2） | `neg_cxx14_aligned_storage_over_256_align.cpp` | `incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template` | 编译失败 |
| 52 | C++14 档 `aligned_union` 的 over-aligned 实参受 256 桶约束（`alignas(512)` → 拒绝，B32/B31；1.1.8 新增；`NEG-STD: c++14`）（N2） | `neg_cxx14_aligned_union_over_256_align.cpp` | `incomplete type\|no type named .type.\|implicit instantiation of undefined template\|undefined template` | 编译失败 |
| 53 | C++14 档 `alignment_of<void>` 拒绝（B33；1.1.8 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_alignment_of_void_rejected.cpp` | `is not a member\|no member named\|incomplete type` | 编译失败 |
| 54 | C++14 档 `integral_constant<...>::value` 只读（赋值拒绝，A31；1.1.9 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_integral_constant_value_read_only.cpp` | `assignment of read-only\|cannot assign to variable\|read-only variable` | 编译失败 |
| 55 | C++14 档 `aligned_union<...>::alignment_value` 只读（赋值拒绝，B32/B39；1.1.9 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_aligned_union_alignment_value_read_only.cpp` | 同上 | 编译失败 |
| 56 | C++14 档公开 `is_aggregate` 不提供（C29；1.1.10 新增；`NEG-STD: c++14`）（N1） | `neg_cxx14_is_aggregate_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module type_traits --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 完成核对清单

- [x] 公开头文件逐个列尽：1 个公开头（`type_traits/type_traits.hpp`）的全部公开名字在 §1 有行（125 行；120 项文档矩阵中「数组版 swap」由 move 模块提供、已单列说明，其余逐项对应）
- [x] A 类全部等价验证（396 项 oracle 双标准差分 + 单元矩阵）；B 类边界与已知差异已登记并测试（§1/§2.1/§4）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include、无自带 main；`test_purity.py --module type_traits --gate` PASS）
- [x] **每个 A/B 契约行有签名级编译期探针**（89/89；`conformance_guard --module type_traits --gate` PASS；探针文件禁条件编译）
- [x] C/D 行负向用例 44 条（含 C28 `void_t`/C29 `is_aggregate`）+ 1.1.7/1.1.8 C++14 边界 9 条 + 1.1.9 C++14 只读静态成员 2 条 + 1.1.10 C++14 `is_aggregate` 不提供 1 条，共 56 条（1.1.11 删除 2 条 N3 后）；负向 runner 56/56 PASS
- [x] oracle 双标准差分 2 组（396 等值 + 4 已知差异双向核对）；`oracle/*_stdref.cpp` 不 include `<cxx14/...>`
- [x] `tests/negative/type_traits/` 56 条负向用例覆盖 C/D 类与禁止用法/边界（1.1.11 删除 2 条 N3、重编号后）；`run_negative_tests.py --module type_traits` 56/56 PASS
- [x] 「头文件 0 告警」硬门禁：`unit/type_traits/` 全部测试 TU 在 `-Wall -Wextra -pedantic -Werror` 下编译（CMake 逐 TU `-Werror`，不全局关告警）；gcc 4.4.7/5.4/11/15、clang 3.4/3.8/18/22 矩阵复核 0 告警
- [x] `coverage_report.py --module type_traits --gate` PASS（line 4/4=100%，branch 0/0；见 §4）
- [x] 3 条 mutation KILLED 证据（§5）
- [x] `ctest -L cxx14_module_type_traits` 全绿（历史记录：旧测试体系本机 g++15.2 + clang++22 两套构建均 5/5；当前基线：单元 16 主 TU（+2 辅助）/106 TEST + 回归 2 TU / 8 TEST + cxx14 19 主 TU（+2 辅助）/68 TEST，2026-12-24 于 `ver1110/integration` 独立构建 `/home/wpx/桌面/tmp/cxx14-1110b4/tt/build` 实测 37/37 PASS，见 §15.3）；六机八配置为历史记录（§9）
- [x] 报告：`test-rewrite-type_traits.md`（git 历史归档；契约条目/测试数/覆盖率/新发现缺陷/未覆盖项）
- [x] **本轮 A1/A2/A3/A4/B5 内建化**：C++11/14 标准模式精确性 std 对拍 256 项 × g++/clang × c++11/c++14 **0 差异**（§9.1）；C++98 档非回归 183 项 × g++/clang **0 差异**，并由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp`（5 TEST）固化
- [x] **标准版本分支收口**：唯一语言标准守卫文件 `include/cxx14/detail/platform/compiler/type_traits_language.hpp`；`platform_guard.py --gate` / `--selftest` PASS（`tt_language` owner zone 正/负例）；宏白名单按族同步（`cxx14.md` §1 #7 / §7 B-8：g++ 482 / clang 483，五族 = 103 + 75 + 140 + 109 + 55）
- [x] **1.1.8 标准属性/对齐/TLS 复核（§13）**：P0=1 修复（BUG-TT-016 `aligned_union::alignment_value` 类外定义，`-O0` odr-use 链接回归）；三标准属性公开头 0 消费点、`[[deprecated]]`/`[[carries_dependency]]` 全库 0 消费（不伪造）；TLS 0 公开 API/载体（不新增）；C++14 正向 1 TU/8 TEST + 5 条 C++14 对齐边界负向（现 §3 #49–53，原 #51–55）；负向 55/55（g++/clang++，当时）；契约 125 行；`test_purity` 16 项 0 FAIL、`check_contract_refs` 5 项 PASS（91 A/B 行、182 标记/22 文件）；报告 `docs/验证/1.1.8/type_traits.md`
- [x] **1.1.9 声明与链接 / ODR 复核（§14）**：P0=0；P1=1 修复（BUG-TT-017：4 个 `cxx14::detail` 探针 `value` 补类外定义，`type_traits.hpp` 5719→5736 行；边界 B39 登记）；静态数据成员/inline/friend/extern/匿名命名空间/using 声明/默认实参 `grep` 审计 0 违规；公开 2-TU ODR 探针 16/16 PASS（pre/post）；C++14 2-TU 正向 1 TU/4 TEST + C++98 2-TU 正向 1 TU/4 TEST；2 条 `NEG-STD: c++14` 只读静态成员负向（现 §3 #54–55，原 #56–57）；负向 57/57（g++/clang++，当时）；契约 126 行（A 53 / B 39 / C 28 / D 6）；`test_purity` 16 项 0 FAIL、`check_contract_refs` 5 项 PASS（A/B 92 行、205 标记/24 文件）；`ctest -R type_traits` 34/34；报告 `docs/验证/1.1.9/type_traits.md`
- [x] **1.1.10 类型/成员/模板属性复核（§15）**：P0=1 修复（BUG-TT-018：GCC 5+ `-std=c++11/14` 档 `trivial_default_ctor_impl`/`trivial_construct_impl_0` 误走保守近似致 3 夹具假阴性，两处 `#if` 条件补 `|| CXX14_TT_CXX11`，`type_traits.hpp` +18/−9（5736→5744 行）；修复后探针 1174/1174 一致）；C++14 正向 3 TU/9 TEST（平凡构造对拍 5 TEST + 实例化/默认实参/偏特化/显式实例化 4 TEST）、C++98 正向 1 TU/5 TEST；1 条 `NEG-STD: c++14` C29 负向（现 §3 #56，原 #58）；负向 58/58（g++/clang++，当时）；契约 128 行（A 53 / B 40 / C 29 / D 6）；`test_purity` 16 项 0 FAIL、`check_contract_refs` 5 项 PASS；独立构建 `ctest -R type_traits` 37/37；报告 `docs/验证/1.1.10/type_traits.md`
- [x] **1.1.11 负向测试修订（§16）**：全量 58 条按 §16.1 规则分类 N1 19 / N2 37 / N3 2；N3 清零（删除原 #44 `neg_aligned_union_size_value_not_exported.cpp`、原 #45 `neg_constructible_probes_not_exported.cpp` 两条实现假设负向）；负向 56 条重编号（原 #46–#58 → #44–#56；12 条 `NEG-STD: c++14` 不变）；负向 runner 56/56 PASS（g++ 15.2.0 / clang++ 22.1.2）；契约 128 行不变（A 53 / B 40 / C 29 / D 6）；`test_purity` PASS、`check_contract_refs --module type_traits` PASS；报告 `docs/验证/1.1.11/type_traits.md`

## 7. C++98 语言/实现边界与标准模式差异汇总

> 本轮（A1/A2/A3/A4/B5）之后本模块有两套语义档：**C++98 档**（`-std=c++98`，
> 全库单一口径、不回归）与 **C++11/14 标准模式**（`-std=c++11/14`；MSVC
> `/std:c++14`，其 `__cplusplus` 恒 199711L 故用 `_MSVC_LANG`）——后者由 platform 层
> 标准版本分支开启精确路径。下表逐项登记「两档差异」与 C++98 档保留的近似。

| # | 边界 | 影响接口 | 测试处理 | 依据 |
|---|---|---|---|---|
| 1 | C++98 无 alias template / 变量模板 → `_t`/`_v`/`bool_constant` 不提供 | C 类行 | 负向用例（§3 #1–27） | C++98 语法 |
| 2 | **A1 标准模式差异**：C++98 档无右值引用 → `add_rvalue_reference` 与 `add_lvalue_reference` 同值、`is_rvalue_reference` 恒 false；C++11/14 标准模式按 `T&&` 精确（`remove_reference<int&&>`、`decay<int&&>`、`is_reference/is_lvalue_reference/is_rvalue_reference<int&&>`、`add_rvalue_reference<int>` 与 std 同值） | `add_rvalue_reference`、`remove_reference`、`decay`、`is_reference`、`is_lvalue_reference`、`is_rvalue_reference` | C++98 档由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 锁定；标准模式由 `tests/cxx14/` 对拍 + §9.1 | 标准版本分支（platform 层 `type_traits_language.hpp`） |
| 3 | C++98 无 deleted 函数/表达式 SFINAE → 含 const/引用成员类的 `is_copy_assignable`/`is_assignable` 在 GCC/Clang 上判真（C++14 std 判假）；C++11/14 标准模式有 `__is_assignable` 内建（GCC 6+/Clang/MSVC）时与 std 同值 | `is_copy_assignable`、`is_assignable`、`*_move_assignable` | 单元断言（仅 C++98 稳定值）；精确对拍见 `tests/cxx14/` 与 oracle 已知差异 #2–#4 双向登记 | BUG-TT-003 文档化 |
| 4 | C++98 访问检查不参与 SFINAE → 私有拷贝构造/私有基类探测曾为硬错误；N1/N2 修复后改为**假阳性优先**的可判定近似（不再硬错误）；第四轮 A-R4-TRAITS-001 把 `is_convertible` 的**所有目标形态**（值/引用/指针）纳入同一策略：有内建（GCC 13+/Clang/MSVC）精确，无内建（GCC 4.4–12）风险形态宽判真、**绝不硬错误** | `is_constructible` 族、`is_copy_constructible`、`is_convertible` | §2.2 #1–#4 登记；C++98 测试不硬编码老编译器近似值（仅断言稳定值）；精确对拍/矩阵见 `tests/cxx14/`；六机实测均不再硬错误 | N1/N2 预验证（`6105c43`）+ 第四轮 A-R4-TRAITS-001 |
| 5 | **A3 析构族按「标准版本 × 编译器内建能力」三层分档**：① **C++98 档 + 无析构内建**（GCC 全档、clang3.4 等经典档）：保守近似——仅平凡析构类判不抛/可析构，非平凡公共析构类假阴性；② **C++98 档 + 有内建**（**clang 的 `__is_destructible`/`__is_nothrow_destructible` 在 `-std=c++98` 模式也可用**）：按 C++98 异常规格精确——`throw()` 非抛出析构判真（含成员传播）、无规格用户析构按 C++98 语义判假、trivial 判真；③ **C++11/14 标准模式**：内建（Clang/MSVC）或 `decltype/noexcept(declval<T&>().~T())` 表达式探针（GCC 4.7+）按 C++11+ 语义精确——隐式 noexcept 析构判真、`noexcept(false)` 判假、私有/删除析构判假、数组按元素递归、void/函数判假、引用/标量判真 | `is_destructible`、`is_nothrow_destructible` | 回归测试仅断言 C++98 稳定值（不硬编码老编译器近似值、无 `#if`/能力分支）；C++14 精确析构族由 `tests/cxx14/` A3 对拍覆盖 | 标准版本分支 + `CXX14_TT_CXX11_EXPR_PROBE` + 能力宏 |
| 6 | C++98 隐式成员无 `throw()` 规格 → nothrow 族在 `-std=c++98` 模式可能假阴性（现代内建按 C++98 异常规格判定）；C++11/14 标准模式下 nothrow 族由内建（GCC 6+/Clang/MSVC）判定，与 std 同值 | nothrow 族 | 仅断言 C++98 稳定值（int/noncopy）；精确值由 `tests/cxx14/` C++14 对拍覆盖 | 头注释「nothrow 族语义边界」 |
| 7 | 无 `__underlying_type` 的老编译器（GCC 4.4）→ `underlying_type` 诚实不提供 `type`；`make_signed/unsigned<枚举>` 相应不可用 | `underlying_type`、`make_signed`、`make_unsigned` | 不按宏分档：C++98 测试只断言稳定枚举值，C++14 对拍覆盖 `underlying_type`（§8 #2） | 头注释「诚实失败」 |
| 8 | `common_type` 无公共类型/超 8 元、`aligned_storage` 非法对齐/超桶、`alignment_of<void>`、`make_*<bool>` 为编译期硬错误（std 部分场景 SFINAE 友好） | 对应 B 类行 | 负向用例（§3 #34–43） | 契约 §1 边界列 |
| 9 | 数组版 `swap` 不在本模块公开头（由 move 模块提供） | 非本模块接口 | 单列说明，不计入本模块契约行 | `cxx14兼容说明.md` §5 |
| 10 | 「假阳性优先」近似：`is_convertible<私有拷贝类&, 类>`、`is_copy_constructible<继承私有拷贝基类>`、`is_convertible<私有/保护/歧义基类, 基类引用/指针>` 在**无内建老编译器**（GCC 4.4–12）返回 1（std=0）；有 `__is_convertible`/`__is_constructible` 内建（GCC 13+/Clang/MSVC）时与 std 同值 0 | `is_convertible`、`is_constructible` 族 | 登记为 B 类近似（§2.2 #1–#4），**不判缺陷**、不放入 oracle 等值表（测试不按近似值跳过，精确对拍在 `tests/cxx14/`）；六机实测老编译器亦不再硬错误（第四轮 A-R4-TRAITS-001 修复后） | 六机预验证 N1/N2 + 本机 g++15.2/clang++22/g++4.4.7/5.4/9.5 实测 |
| 11 | MSVC 19.51 的 `std::aligned_storage<L, A>` 对扩展对齐（`A > alignof(max_align_t)`，如 16/32）触发标准库自身 static_assert | `aligned_storage`（oracle 参考侧） | oracle 等值差分只覆盖基础对齐桶 1/4/8；cxx14 的 16/32/64/128/256 桶由 `core_test` 独立验证（平台边界，非本库缺陷） | MSVC 19.51 实测 |
| 12 | MSVC 允许「函数指针→`void*`」隐式转换扩展：MSVC 的 `__is_convertible` 判真，而 `std::is_convertible` 按标准规则判假；GCC/Clang 判假 | `is_convertible`（函数指针→void* 形态） | 该形态**不放入**跨平台等值差分/单元矩阵（主机语言扩展语义不一致）；A 类标准语义在 GCC/Clang 上由其他转换矩阵覆盖 | MSVC 19.51 实测 |
| 13 | MSVC 始终启用 C++11 语义（无真正 C++98 语言模式）：`deleted` 隐式赋值可被内建精确判定 → §2.1 #2–#4 在 MSVC 上与 std 同值；同时 MSVC 的 `_MSVC_LANG` 判定标准模式，故 A1–A4/B5 精确路径在 MSVC 上始终生效（`integral_constant` 为 constexpr、析构族按 C++11+ 语义：无规格用户析构隐式 noexcept → 不抛析构判真；`throw()`/`noexcept(true)` 判真） | `is_assignable`/`is_copy_assignable` 等；A1–A4/B5 | 测试按归一化平台宏 `CXX14_COMPILER_MSVC` / `CXX14_TT_CXX11` 分档锁定两种登记结果（§2.1 说明）；不判缺陷 | MSVC 19.51 实测 |
| 14 | **A4 标准模式差异**：C++98 档无移动语义，`is_move_*`/`is_nothrow_move_*`/`is_trivially_move_*` 与对应 copy 族同值（「移动即拷贝」）；C++11/14 标准模式按 `T&&` 语义：`is_constructible<T,T&&>` / `is_nothrow_constructible<T,T&&>` / `is_assignable<T&,T&&>` / `is_nothrow_assignable<T&,T&&>`（move-only 类型判真、noexcept move 判真，与 std 同值）。C++98 档无移动语义，移动族一律与 copy 族同值（与编译器是否在 C++98 模式提供 `__is_constructible` 等内建无关——C++98 档不启用 T&& 路径）；无 `__is_constructible`/`__is_assignable` 内建的老编译器（GCC 4.7–5.x）在标准模式下仍回退 C++98 近似（超出五机支持矩阵，登记为边界） | `is_move_constructible`、`is_nothrow_move_constructible`、`is_move_assignable`、`is_nothrow_move_assignable`、`is_trivially_move_*` | C++98 档回归锁定（`hunt_r4_tt_01` 的“移动=拷贝”跨档不变量 + trivial 类型两档均平凡）；标准模式对拍见 §9.1 / `tests/cxx14/` A4 对拍 | 标准版本分支 + `CXX14_TT_CONSTRUCTIBLE`/`_ASSIGNABLE`/`_NOTHROW_*` |
| 15 | **A2/B5 标准模式差异**：`is_integral<char16_t/char32_t>` 在 C++11/14 标准模式为真（C++98 档类型空间不可拼写），`make_signed/unsigned` 按宽度映射（char16_t→short/unsigned short、char32_t→int/unsigned int）；`integral_constant` 的 `value` 为 `static constexpr`（1.1.6 修复）、转换运算符/`operator()` 在标准模式为 `constexpr`（C++98 档展开为空，非 constexpr 语义，但 `value`/运行期可调用语义不变） | `is_integral`、`is_arithmetic`、`is_fundamental`、`is_scalar`、`make_signed`、`make_unsigned`、`integral_constant` | C++98 档回归锁定（`hunt_r4_tt_01`）；标准模式对拍/常量表达式探针见 §9.1 | `CXX14_TT_CXX11` / `CXX14_TT_CXX11_CONSTEXPR` |
| 16 | `declval<T>()` 在 C++11/14 标准模式仍返回左值引用（C++98 近似；精确 `T&&` 的 `declval` 会改变全库 SFINAE 面，不在本轮范围）。A3 的析构探针在模块内部使用私有 `detail::tt_declval_rvalue`（声明为 `noexcept` 的 `T&&` 返回）而非公开 `declval` | `declval`（A52） | 公开 `declval` 语义保持不变（单元/契约行不回归）；内部探针仅标准模式编译；1.1.6 复核维持左值近似，精确 `T&&` 需跨模块裁决（见 `docs/验证/1.1.6/type_traits.md` §7） | 本轮范围边界（A52 仍按 C++98 近似交付；1.1.6 维持不扩权） |
| 18 | **1.1.7 语言边界**：C++98/C++11 档无 `final`/`override` 语言关键字（`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 仅 C++14+ 展开，C++98/C++11 为空）→ final 类/override 签名检查只能在 C++14 档锁定：正向用 `tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp`，负向用 `NEG-STD: c++14` 用例（§3 #45–48）；C++98 档由 `unit/type_traits/` 与回归锁定 | `is_polymorphic`/`is_abstract`/`has_virtual_destructor` 的 final 类形态；语言边界 | C++14 正向 1 TU/6 TEST/69 编译期断言；C++98 档无 final 语法用例 | `docs/1.1.7计划书.md` §3；T0 `detail/platform/compiler/override_spec.hpp` |
| 19 | **1.1.7 复核（B28/B29 既有近似维持）**：`is_polymorphic`/`is_abstract`/`has_virtual_destructor` 在无内建平台恒 false 假阴性近似；C++14 模式下 GCC 4.4+/Clang/MSVC 内建精确，对本库 final 类与 std 逐值一致；C++98 档不硬编码类类型真值（1.1.5 G6 已从 unit 移除，精确性由 C++14 对拍承担） | `is_polymorphic`/`is_abstract`/`has_virtual_destructor` | C++14 对拍 `FinalClassVirtualTraitsMatchStd`（51 条 `STRICT_VALUE_EQ`）；C++98 回归只锁稳定值 | 实现 `type_traits.hpp:3258-3317`；`tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp` |
| 20 | **1.1.7 复核（`__is_final` 兼容入口，非公开面）**：`pre47_compat.hpp:33-34` 对 GCC<4.7 定义 `__is_final(_Tp) 0`；T0 `override_spec.hpp:38-42` 的 `CXX14_DETAIL_IS_FINAL` 为库内统一入口（tuple EBO/exception throw_with_nested/hashtable 空 final 节点自适应/smart_ptr）；`type_traits` 本模块 0 处调用、不暴露 `is_final`（C25）。老 GCC 上库内 final 守卫退化为不启用 final 路径，仅影响库内优化/自适应，不改变 type_traits 公开面 | 无（本模块不调用；仅兼容入口存在） | `grep` 源码 0 引用；C++14 负向 #48；GCC<4.7 无实机，登记为源码对照 | T0 `override_spec.hpp`；`pre47_compat.hpp:33-34` |
| 21 | **1.1.7 测试夹具写法边界（非库缺陷）**：严格档 clang 22.1.2 对「final 类内新声明 virtual」报 `-Wunnecessary-virtual-specifier`、对「抽象且 final」类报 `-Wabstract-final-class`（`-Wall -Wextra -Werror` 实测）→ 正向夹具把新虚函数声明在基类、final 类仅以 `override` 覆盖；不构造抽象 final 类（抽象类夹具 `abstract_base`/`abstract_mixed` 均非 final） | C++14 测试夹具（非公开接口） | `type_traits_cxx14_virtual_final_test.cpp` 夹具注释；g++/clang++ 严格档均 0 告警，`-Wsuggest-override` 0 告警 | clang++ 22.1.2 / g++ 15.2.0 实测 |
| 22 | **1.1.8 对齐存储桶与默认对齐（B31/B32）**：`aligned_storage` 对齐桶仅 1..256——C++14 标准模式 `alignas(512)` 类型如实报告对齐 512（与 std 同），但 `aligned_storage<Len, 512>`/`aligned_union<0, Over512>` 超桶在实例化期拒绝（GCC 6.4 `std::aligned_storage` 任意对齐 `type_traits:2031-2052`，本库为有限桶近似）；`aligned_union<Len>` 0 元实参拒绝（GCC 6.4 为 `static_assert`）；`aligned_storage` 默认对齐 `CXX14_ALIGNOF(long double)`（x86-64=16 与 std 同；i386=4 vs libstdc++ `__aligned_storage_msa`=16，§0 (a)）；`alignment_of<void>` 拒绝（与 C++14 std 硬错误同） | `aligned_storage`、`aligned_union`、`alignment_of` | C++14 负向 #50–53 锁定；正向 `type_traits_cxx14_align_attr_tls_test.cpp`（桶 1..256 共 19 组 + `OverAlignedStorageBucketsUpTo256`）；i386 `-m32` 探针实测默认对齐 4 | `tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp`；g++ 15.2 / clang++ 22.1 `-std=c++14` 与 `-m32` 实测；GCC 6.4 源码对照 |
| 23 | **1.1.8 标准属性消费面（B37）**：三标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）在 `include/cxx14/type_traits/**` **0 消费点**；`[[deprecated]]`/`[[carries_dependency]]` 全库公开头 0 消费（不伪造废弃接口/carries_dependency 语义）；对齐三宏在 C++14 档由共享平台头 `attributes.hpp` 映射为标准 `alignas`/`alignof`（GNU/Clang `:58-61`、MSVC `:36-39`），type_traits 消费 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`；`CXX14_NORETURN` 消费点在 error/concurrency 模块（非本模块）；公开 `noexcept` 仅 `integral_constant` 两成员 + `declval`（1.1.6 B-3） | 全部公开面（属性审计） | `grep` 证据（`type_traits.hpp` 三属性 0 命中；全库 `deprecated`/`carries_dependency` 0 命中）；严格档 `-Werror` 正向哨兵 `PublicSurfaceStrictDiagnostics` | `include/cxx14/type_traits/type_traits.hpp:5445-5651`；`include/cxx14/detail/platform/compiler/attributes.hpp:36-39/:58-61`；`cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp` |
| 24 | **1.1.8 TLS 面（B38）**：无公开 TLS API、`type_traits.hpp` 无内部 TLS 载体（`grep` `thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0 命中）；不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::aligned_storage` 槽（每线程独立、地址对齐；`ThreadLocalStoragePerThread`）；C++98 无 `thread_local` 关键字（语言边界） | 无 TLS 接口（审计登记） | C++14 正向两线程测试；C++98 档不拼写 `thread_local` | `grep` 证据 + `cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp`；标准 [dcl.stc]/[basic.stc.thread] |

| 25 | **1.1.9 声明与链接 / ODR 边界（B39）**：4 个 `cxx14::detail` 内部探针 `value`（`is_convertible_probe`/`is_convertible_prvalue_probe`/`pointer_converts_to_voidp`/`is_function_size_probe`）缺类外定义（BUG-TT-017 已补）；detail 名不属公开契约面（`tests/` 禁引用，R14），直接 odr-use 属链接期行为、负向用例框架无法静态表达（以 `/tmp` 2-TU 探针 pre/post 对照验证）；公开 `value` 实体统一归 `integral_constant`/`aligned_union::alignment_value`（公开 2-TU 探针 16/16 PASS，无 P0）；`is_function_size_probe` 仅 MSVC 分支（GNU 不实例化，以 `-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制验证）；旧工具链（GCC 4.4–4.9 无表达式 SFINAE 档）未实机 | `cxx14::detail` 内部探针（非公开） | 公开面 2-TU ODR：`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp`（4 TEST）+ `unit/type_traits/odr_link_test.cpp`（4 TEST）；内部探针 pre/post 探针矩阵（8/8 与 4/4） | 实现 `type_traits.hpp:705/:1572/:2576/:2635`（类外定义）；GCC 6.4 `type_traits` 无同类内部探针 ODR 缺口（探针经 `true_type`/`false_type`/`__bool_constant` 派生） |
| 26 | **1.1.10 平凡构造 0 元边界（B40）**：GCC 5+ 的 `-std=c++98` 档 0 元内建 `__is_trivially_constructible(T)` 会实例化隐式默认构造（GCC 5–9 对不可默认构造类硬错误、GCC 10–13 把 const/引用成员类判真），故仅 C++98 档类/联合用 `__is_trivial` 保守近似；`-std=c++11/14` 标准模式用 0 元内建精确判定（BUG-TT-018 修复），与 GCC 6.4 `type_traits:1358-1368` 及宿主 std 逐值一致；Clang `-std=c++98` 走 0 元安全内建，含 const 非类成员类可判真（本机无实例用例，登记） | `is_trivially_default_constructible`、`is_trivially_constructible`（0 元）、`is_trivial`/`is_trivially_copyable` 相关类 | C++14 对拍 `type_traits_cxx14_trivially_default_parity_test.cpp`（5 TEST，12 夹具含 `DefAssign`/`TrivDefaultOnly`/`OnlyAssign`）；C++98 单元 `trivially_default_parity_test.cpp`（5 TEST，只断言全档稳定值/两元形式一致，不硬编码 GCC 近似值） | 实现 `type_traits.hpp:3536-3542`（`trivial_default_ctor_impl` 精确分支；C++98 保守分支 `:3543-3566`）/`:4620-4632`（`trivial_construct_impl_0`）；GCC 6.4 `type_traits:1358-1368`；平台宏 `CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE`（`type_traits_probe.hpp` 仅 GNU 定义） |
## 8. 未覆盖项与理由（不允许静默跳过）

| # | 项 | 原因 | 跟进 |
|---|---|---|---|
| 1 | 老编译器（GCC 4.4/5.4，无 `__is_constructible` 内建）上 `is_constructible<私有拷贝构造类>` 的精确值；以及同一批老编译器在 **C++11/14 标准模式**下 A4 move 族/notrow 族的精确值 | N1/N2 修复后该形态不再硬错误，但为「假阳性优先」B 类近似（返回 1，§2.2 登记）；标准模式下精确定义要求 `__is_constructible`/`__is_assignable`/`__is_nothrow_*` 内建（GCC 6+/Clang/MSVC），GCC 4.7–5.x 回退近似（超出五机支持矩阵）；C++98 测试不硬编码老编译器的近似值（只断言稳定值）；精确断言在 `tests/cxx14/` | 若后续为老 GCC 补 C++11 表达式 SFINAE 兜底，按 §7 #14 更新登记 |
| 2 | 老编译器上 `underlying_type` 的 `type` 缺失分支 | 该分支定义为「诚实不提供 type」，C++98 无法在不触发硬错误的前提下做正向断言；C++98 测试仅断言稳定值 + 文档登记（不按宏分档；C++14 精确对拍在 `tests/cxx14/`） | 同 #1 |
| 3 | abominable function（cv/ref 限定函数类型）的 `is_function` 判定 | C++98 语法无法拼写 `void() const` 直接类型实参（ref 限定是 C++11 语法）；C++11/14 标准模式有 `__is_function` 内建（Clang 3+/GCC 14+）时精确，无内建档由 0~16 元签名匹配 + 形态无关兜底保证；公开面测试只能覆盖可拼写形态（C++98 档） | 标准模式对拍覆盖 `int() const`（§9.1）；契约已说明 |
| 4 | `is_convertible<From, 按值抽象类>`（BUG-TT-008）的精确值 | N1/N2 修复后按「假阳性优先」近似（§2.2 同类登记）；oracle 等值表仅保留跨编译器稳定的抽象类转换形态 | 精度提升（内建）后按 §2.1/§2.2 更新 |
| 5 | `is_convertible<函数指针, void*>`（MSVC 主机扩展语义不一致，§7 #12） | 该形态无跨平台一致语义（MSVC 扩展 vs 标准规则）；不放入等值差分，避免把平台差异误判为库缺陷 | 平台语义已在契约登记 |
| 6 | gcov branch 记录为 0/0 | 纯编译期模板头没有可执行分支（§4），非「未覆盖分支」；`type_traits.coverage-exceptions` 登记 0 条 | 若未来出现可执行分支需补测试 |
| 7 | 标准模式精确路径的**多机覆盖** | 标准模式（`-std=c++11/14`）新增路径编译条件与平台内建集绑定；本机只验证 g++15.2 / clang++22.1，MSVC c++14 与 macOS 双编译器由 Lead 多机复验 | 见 §9.2（多机复验状态） |

| 8 | 内部探针 `value` 的直接 odr-use 链接期行为（BUG-TT-017）与 MSVC 分支 `is_function_size_probe` | 内部名不属公开面（R14 禁止 `tests/` 引用 `cxx14::detail::`）；链接期负向无法用编译失败负向用例框架表达（改用 `/tmp` 2-TU 探针 pre/post 对照）；MSVC 分支未实机，仅 `-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制宏验证；GCC 4.4–4.9 旧工具链未实机 | 分类 P1/B39（§7 #25）；类外定义已补齐，公开面 2-TU ODR 由仓库内测试锁定；若后续平台/旧工具链复验失败，按 §14 更新 |
| 9 | C++98 档 GCC 5+ 0 元平凡构造的精确口径（B40）与 Clang `-std=c++98` 含 const 非类成员类判真形态 | `-std=c++98` 档 0 元内建不安全/实现差异：GCC 5–9 硬错误、GCC 10–13 假阳性，故 C++98 档按 `__is_trivial` 保守近似（B40）；精确值只在 C++14 标准模式由 `__is_trivially_constructible(T)` 承担，C++98 单元不硬编码编译器分支值；Clang `-std=c++98` 0 元安全内建对含 const 非类成员类判真未实机构造用例 | 分类 B40（§7 #26）；标准模式对拍已覆盖 12 夹具 13 trait；若后续旧工具链复验失败/新增形态，按 §15 更新 |
## 9. 六机验证记录（`6105c43` 库基线 + 本任务测试；task-66 签名探针复验见 `（已归档）`）

> 验证方式：把 `include` + 本任务 5 个测试 TU + gtest 源码拷贝到目标机，按各平台工具链
> 编译并**运行**（oracle 参考侧 `-std=c++14` 独立编译链接）；MSVC 用 `/std:c++14 /W4`。
> 全部编译 0 error；5/5 TU 全部 RUN_PASS。

| # | 机器 / 工具链 | 语言模式 | 结果 |
|---|---|---|---|
| 1 | 本机 Linux g++ 15.2 | 测试 TU `-std=c++98`；参考侧 `-std=c++14` | 5/5 RUN_PASS |
| 2 | 本机 Linux clang++ 22.1 | 同上 | 5/5 RUN_PASS |
| 3 | centos6 g++ 4.4.7（参考侧借用 g++ 9.1 编 C++14） | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 4 | centos6 g++ 9.1.1 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 5 | ubuntu16 g++ 5.4 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 6 | macOS Apple clang 17.0 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 7 | win11 MSVC 19.51（x64，`/std:c++14 /W4`） | C++14（MSVC 无真正 C++98 模式，§7 #13） | 5/5 RUN_PASS |
| 8 | win11 MinGW g++ 16.2（**16 位 wchar_t**） | C++98 / C++14 | 5/5 RUN_PASS（0 项目告警） |

**平台差异下的测试分档**：`is_copy_assignable`/`is_assignable` 的 const/ref 成员国标版本差异
（§2.1 #2–#4）在 MSVC 上与 std 同值，测试按归一化平台宏 `CXX14_COMPILER_MSVC` 分档锁定；
`char`/`wchar_t` 符号性由语言事实 `((T)-1 < (T)0)` 推导（MinGW/MSVC 的 16 位 wchar_t 下
自动判无符号），不硬编码平台结果。

## 9.1 标准模式（C++11/14）精确性对拍记录（本机，2026-12；**历史记录：R4 修复分支**）

> 目的：A1/A2/A3/A4/B5 的精确性用「仓库外探针」与宿主 `std::` 逐值对拍，而非只靠
> 单元断言。探针不入库（仓库纪律：测试只用公开接口 + 纯 C++98；标准模式对拍目录
> 由 `tests/cxx14/` 独立交付）。

- **对拍矩阵**：256 项 trait × 类型矩阵（`int&&`/`const int&&`/`int&`/`int`、
  move-only/`noexcept` move/throw move/copy-only、`char16_t`/`char32_t`、
  非平凡 noexcept 析构/noexcept(false) 成员析构/私有析构/删除析构、数组/函数/
  void/引用/抽象类/联合/枚举、`make_*`/`underlying_type`/`common_type` 等）；
  另加 48 项边界矩阵（未知界数组 `int[]`/`int[][4]` 析构、抽象类析构、
  volatile 限定、函数引用、abominable function `void() const` 与 ref 限定
  `int() &`/`int() &&`、union 的 `is_base_of`/`is_class`、`is_scalar`/
  `is_compound` 组合等）。
- **工具链**：g++ 15.2.0、clang++ 22.1.2；`-std=c++11` 与 `-std=c++14` 各一遍。
- **结果**：4/4 组合 **std vs cxx14 逐项 0 差异**（256/256 + 48/48 一致）。
- **C++98 非回归**：同一份 183 项 C++98 矩阵分别在改造前（`f7fca533` 的 `include/`）
  与改造后编译运行，g++/clang++ `-std=c++98` **0 差异**。
- **B5 常量表达式**：`constexpr` 转换/`operator()` 在 g++/clang++ × `-std=c++11/14`
  下以 `static_assert` 通过。
- **A3 补充**：为覆盖「非平凡且可能抛出的析构」，矩阵使用成员 `~M() noexcept(false)`
  的类；std 判 `is_nothrow_destructible=false`，cxx14 标准模式同值。
- **告警面**：伞头 `<cxx14/cxx14.hpp>` 空 TU 在 g++/clang++ × `-std=c++98/11/14`
  × `-pedantic-errors -Wall -Wextra -Werror` 下 **0 告警**；type_traits 单测 TU +
  新回归 + 集成 TU 在 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` ×
  g++/clang++ × `-m64/-m32` 共 52 个目标 **0 告警**。
- **测试计数（历史记录）**：R4 修复分支当时默认 ctest **208/208**（基线 207 + 新回归 1）、
  INFRA ctest **219/219**（基线 218 + 新回归 1）、覆盖率构建 ctest 209/209 全绿；
  `fake_green_guard` 登记对账 PASS（预期/实际 208）。**当前基线**（2026-12-11 main `519a21bf`）
  默认 **226/226**、INFRA **237/237**（含 `tests/cxx14/` 标准模式 8 TU）。
- **覆盖率**：`coverage_report.py --build-dir cov --gate` PASS——17 模块
  line/branch 全 100%，`type_traits 100.0% 4/4`（`type_traits.coverage-exceptions`
  仍为 0 条，无新增例外/锚点迁移）。

## 9.2 多机复验状态（Lead 复验）

| 机器 / 工具链 | 档位 | 状态 |
|---|---|---|
| 本机 Linux g++ 15.2 / clang++ 22.1 | C++98 + `-std=c++11/14` 标准模式 | **本轮已验**（§9.1） |
| g++ 4.4.7 / clang 3.4 | C++98（严格档） | 待 Lead 复验（平台层 code review：`CXX14_TT_CXX11=0`、`_EXPR_PROBE=0`，全部回退 C++98 档；注意 **clang 的 C++98 档仍提供 `__is_destructible`/`__is_nothrow_destructible` 内建 → 析构族按内建精确、g++ 无内建 → 保守近似**，§7 #5 已登记，回归测试按能力宏分档断言）；**centos6 g++ 4.4.7 预验收**：回归测试已消除「宏实参内 `T(...)()`」形态（旧 g++ C++98 解析为“返回函数的类型声明”），改为 `typedef` + 具名对象表达 value/转换/调用三面断言，clang3.4 同解析路径 |
| MSVC 19.51（`/std:c++14 /W4`） | 标准模式（`_MSVC_LANG` 判定） | 待 Lead 复验 |
| macOS Apple clang 双编译器 | C++98 + 标准模式 | 待 Lead 复验 |

## 10. 新发现缺陷与登记

- **task-66 签名级探针**：89 条 A/B 接口全部存在且签名/`::type`/`::value` 与契约一致，**未发现新增接口级缺陷**。
  探针暴露的 `is_constructible` 多实参类形态在无内建老编译器档保守假阴性、`underlying_type`
  无内建档不提供 `::type`，均属契约已登记的 B 类近似档（B01/B35 边界列），不计新缺陷。

| # | 缺陷 | 状态 | 登记位置 |
|---|---|---|---|
| 1 | BUG-TT-015（MSVC）`is_function<函数类型>` 在 MSVC 19.51 硬错误 C2668（`pointer_converts_to_voidp<T*>::test` 四重载歧义） | **已由 `feat/test-rewrite` N2 修复**（`6105c43`），MSVC 19.51 真机复验 5/5 通过 | `test-found-bugs.md`（git 历史归档）BUG-TT-015 |
| 2 | 无新增库缺陷（Linux/GCC 侧 3 个边角专项 `make_signed<char>`、`make_unsigned<signed char>`、非 int 底层枚举 `underlying_type` 全部按 C++14 通过） | — | — |
| 3 | FIND-TT-001（task-40 狩猎 P1）：GCC 5.4 上 `type_traits.hpp` 的 11 处 `long long` 拼写产生 `-Wlong-long`（`#pragma GCC diagnostic ignored` 对 `__extension__ template<>` 形态静默无效、`__extension__` 不覆盖模板实参/typedef） | **已修复（task-41）**：11 处拼写下沉 `platform::compiler::long_long/unsigned_long_long` 别名（平台层已归一的 64 位整型，自身在 pragma 抑制区段），删除本头 4 处 `CXX14_DETAIL_LONG_LONG_PUSH/POP`；类型同一性/特化语义不变；gcc 5.4 11→**0**、gcc 4.4.7 22→**0**、gcc11/15/clang18/22 保持 0；新增逐 TU `-Werror` 门禁 | 本契约 §2.4 + `（已归档）` P1 |
| 4 | **BUG-TT-016**（1.1.8，task-201，P0）：`aligned_union<Len, T1..T8>::alignment_value` 仅有类内 `static const` 初始化、缺类外定义；`-O0` 下 odr-use（取址/绑定引用）链接报 `undefined reference to cxx14::aligned_union<...>::alignment_value`（g++ 15.2.0 与 clang++ 22.1.2 均复现；`-O2` 被内联掩盖） | **已修复（1.1.8，task-201）**：按 GCC 6.4 `type_traits:2105-2106` 同形补类外定义（`static const` 非 constexpr，逐字一致），`type_traits.hpp` +10 行（5709→5719）；未改值/可见性/其它公开面；回归 `TypeTraitsCxx14AttrAlignTls.AlignedUnionAlignmentValueOdrUsable`，`-O0`/`-O2` × g++/clang++ 8/8 PASS | 本契约 §13.2；`docs/验证/1.1.8/type_traits.md` |
| 5 | **BUG-TT-017**（1.1.9，task-220，P1）：`cxx14::detail::pointer_converts_to_voidp`、`is_function_size_probe`、`is_convertible_probe`、`is_convertible_prvalue_probe` 的 `value` 仅有类内 `static const bool` 初始化、缺类外定义；直接 odr-use（取址/`const&` 绑定）2-TU 链接报 `undefined reference to cxx14::detail::...::value`（g++ 15.2.0 / clang++ 22.1.2 × c++98/c++14 × `-O0`/`-O2` 8/8 复现；公开 API 的 `value` 均经 `integral_constant` 中转，公开 ODR 面探针 16/16 PASS，无 P0） | **已修复（1.1.9，task-220）**：按 BUG-TT-014（`c7709755`）同形补 4 条类外定义（`type_traits.hpp` 5719→5736 行，+17 行含注释）；detail 探针 8/8 + 强制宏 4/4 pre-fix LINKFAIL → post-fix PASS；未改值/可见性/公开面 | 本契约 §14.2、§7 #25、§8 #8；`docs/验证/1.1.9/type_traits.md` |
| 6 | **BUG-TT-018**（1.1.10，task-240，P0）：`trivial_default_ctor_impl`（`:3536-3542`，条件 `:3536-3538`）与 `trivial_construct_impl_0`（`:4620-4632`，条件 `:4622-4624`）的 0 元分档条件仅判 `!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)`，未区分标准模式 → GCC 5+（含 GCC 15.2）`-std=c++11/14` 档类/联合一律回退 `__is_trivial`，导致「隐式平凡默认构造 + 用户自定义拷贝赋值/析构」夹具（`DefAssign`/`TrivDefaultOnly`/`OnlyAssign`）的 `is_trivially_constructible<T>`/`is_trivially_default_constructible<T>` 相对宿主 std 假阴性（探针 1174 项中 6 项失配；GCC 6.4 标准模式用 `__is_trivially_constructible(T)` 直接精确） | **已修复（1.1.10，task-240）**：两处 `#if` 条件补 `\|\| CXX14_TT_CXX11`（+18/−9，5736→5744 行），仅影响 GCC 5+ `-std=c++11/14` 档；修复后 g++ 15.2 / clang++ 22.1 探针 1174/1174 一致（0 失配）；未改平台头/公开面/其它值；残余 C++98 近似登记 B40（§7 #26） | 本契约 §15.2、§7 #26、§8 #9；`docs/验证/1.1.10/type_traits.md` |

### 测试侧平台归一化说明

- 测试**不按平台/编译器分支**，也不使用能力宏跳过或改写断言；精确类类型 trait 矩阵与 std 对拍
  统一位于 `tests/cxx14/`（C++14 标准模式），C++98 测试只断言跨平台稳定的 C++98 语义值
  （`docs/铁面测试规范.md` R1–R16）。
- GCC 4.4.7 无 C++14 支持时 `tests/cxx14/` 不注册（D 类语言边界），不进入 C++98 断言面——
  该语言差异按测试层边界记录，不视为模块缺陷。

## 7. 1.0.3 公开面收缩（task-4）

- 构造/转换近似的 SFINAE 探针（`constructible1_expr_id`、`copy_construct_probe`、`is_base_of_access_agnostic`、`constructible1_same_source`、`constructible_ref_probe`）移入 `detail::type_traits`；公开 trait 名与语义不变。
- `aligned_union` 非标准内部尺寸成员降为 private 且改用 `_M_size_value`；标准公开面仅 `type` / `alignment_value`（B32 不变）。`tuple_element<array<...>>` / `tuple_element<tuple<...>>` 的编译期诊断 typedef 改 private + `_` 前缀，不再进入公开面。
- 负向锁定：`tests/negative/type_traits/neg_constructible_probes_not_exported.cpp`、`neg_aligned_union_size_value_not_exported.cpp`（1.1.11 按 N3 规则删除，见 §16.3；公开面收缩事实仍保留于本节，内部名不属公开契约面）。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 10. 1.0.7 A 复审（meta/extensions 组 · type_traits 123 A 行）

> 任务：task-34「1.0.7 A 复审：meta 组（342 行）」；逐行记录见
> `docs/API分析/api-surface/a-review/meta-extensions.csv`/`meta-extensions.md`。

### 10.1 方法：两条独立证据链

1. **C++98 交付档广矩阵 std 对拍**（本库主交付口径）：用两台同编译器程序分别
   编译 `-std=c++98`（cxx14 头）与 `-std=c++14`（`std::` 参考），对同一类型/
   trait 矩阵输出逐行比较，要求 **diff = 0**：
   - 值类 A 行（A01–A28/A50/A51）：`is_void/is_integral/.../has_virtual_destructor/
     rank/extent` **26 trait × 52 类型**（含 `void`、cv、引用、数组/多维数组、
     函数/函数指针、成员指针、类/联合/枚举、私有/歧义基类派生等）；
   - 变换类 A 行（A32–A49）：`remove_*/add_*/make_*/decay` **14 trait × 52 类型**，
     比较 `::type` 的类型拼写（同编译器 `__PRETTY_FUNCTION__`）一致；
   - 关系/载体：`is_same/is_base_of`（含私有/歧义基类）、2 元 `common_type`、
     `conditional`、`enable_if`、`integral_constant`/`true_type`/`false_type`、
     `extent` 维度、`declval` 近似形态——**108 行输出 diff = 0**。
2. **C++14 标准模式精对拍**（标准版本分支精确路径）：
   `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp` 用
   `static_assert` 对 **26 值类 trait + 14 变换 trait × 52 类型**、`rank/extent`、
   `make_signed/make_unsigned` 合法域、`is_same/is_base_of` 对、2 元
   `common_type`、`conditional/enable_if`、`integral_constant` 别名、
   `add_lvalue_reference<int()>`、`remove_pointer<int* const>` 等逐项与 `std`
   对拍；与既有 9 个标准模式 TU（A1–A5/B5 主题）互补。

### 10.2 结论

- 123 A 行全部 PASS，**未发现语义 bug**，无需降级。
- 已知边界仍按 §2/§7 分档（A 行前提是“标准模式精确 / C++98 档语言可拼写范围
  内等价”）：C++98 档 `is_rvalue_reference` 恒 false、`add_rvalue_reference` 与
  `add_lvalue_reference` 同值、noexcept 族与 `integral_constant` constexpr 不模拟、
  `declval` 左值近似——均为既有登记项，1.0.7 未改变。

## 11. 1.1.6 属性族复核（task-112 P0 + task-125 收尾）

> 输入：1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计；本模块写域为 `include/cxx14/type_traits/type_traits.hpp`、`tests/cxx14/type_traits/**`、本契约与 `docs/验证/1.1.6/type_traits.md`；平台探测头只读。完整报告见 `docs/验证/1.1.6/type_traits.md`。

### 11.1 审计结论与改动

- **P0-1（已修复）**：`integral_constant<T, v>::value` 在 C++11+ 档缺 `constexpr`（C++14 [meta.help] 要求 `static constexpr T value = v;`），导致指针/成员指针/`nullptr_t`/引用/数组指针/函数指针等非整型字面 NTTP 及 `value` 参与常量表达式的场景不可用；修复为 `static const CXX14_TT_CXX11_CONSTEXPR T value = v;` 并同步类外定义（C++98 档宏为空，语义不变）。
- **B-3 收尾（task-125，lead 裁决）**：既有 1.1.1 P1-1 遗留——`integral_constant` 两成员 `operator value_type()` / `operator()()` 缺 `noexcept`；仅在 C++11+ 档补 `noexcept`（模块内 `CXX14_TT_CXX11_NOEXCEPT`，C++98 档为空，不引入 `throw()`），修复后 `noexcept` 对拍 cxx14=1/std=1。
- **B 类登记（4 类）**：B-1 C++98 非整型 NTTP 语言边界（C++98 档保持整型/枚举语义）；B-2 `declval<T>()` 左值近似（**lead 裁决：1.1.6 维持 A52 近似，排入 1.2.0 总收口评估**）；B-3 已修复；B-4 C++98 无 constexpr（语言边界）。
- **auto / 返回类型**：公开 API 0 处 `auto`/尾置返回（N/A，有调用侧与内部探针证据）；`integral_constant` 两成员返回 `value_type` 与 std 同型，`declval` 维持既有 B 边界。
- **P2（3 项）**：契约 A29/A52/§7 登记（已由本文件同步，见 §1/§7）、新增 TU、报告。
- 变更：`type_traits.hpp` +28/−11（5709 行）；新增 `tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp`（543 行、6 TEST、76 `static_assert`、3 个 `CONTRACT` 标记）。
- 1.1.6 未改 §1 其它 A/B 契约行、既有 CONTRACT 标记与历史段落。

### 11.2 测试与验证（摘要）

- 新增 TU：`IntegralValuesUsableAtRuntimeAndCompileTime`、`NonIntegralLiteralNonTypeArguments`（18 种特化）、`ValueAddressIsOdrUsable`、`ReturnTypesAndAutoDeductionMatchStd`、`DeclvalUnevaluatedContext`、`NoexceptSpecificationMatchesStd`。
- worker-1 私有构建 `/tmp/cxx14-116-build-worker1`（Ninja，g++ 15.2.0）：`ctest -R type_traits` **30/30 PASS**（cxx14 14 + unit 14 + regression 2）；新 TU 另以 g++/clang++ 22.1.2 `-std=c++14 -Wall -Wextra -Wpedantic -Werror` 独立编译运行 **6/6 PASS**、0 告警；负向 `run_negative_tests --module type_traits` **46/46 PASS**；关联 integration **3/3 PASS**。
- 门禁：`test_purity --module type_traits --gate` 16 项 0 FAIL；`check_contract_refs` 5 项 0 FAIL；`check_test_includes` PASS；`check_license_headers` bad=0。
- C++98 档：预处理输出与改造前逐字一致（`diff 0`，B-3 修复前后均验证）；C++98 独立头编译探针与 `-std=c++98` 既有测试未回归；GCC 6.4 仅源码对照、未实机运行；MSVC 未实测（本机无 MSVC）。
- 未执行：`build-1.1.6` 全量构建/ctest（lead 统一执行）；1.1.6 其它模块 integration；新 TU 的 C++11 单独构建（新 TU 使用 C++14 放宽的 constexpr 循环/分支与 `decltype(auto)`，按 `tests/cxx14` 规则仅 `-std=c++14` 构建）。
- 历史报告 `docs/验证/1.1.5/type_traits.md` 未改；1.1.6 收尾时计数（cxx14 14 TU / 41 TEST / 负向 46 条）见上；1.1.7 更新见 §0/§12。

## 12. 1.1.7 virtual/override/final 复核（task-166）

> 输入：1.1.7 属性族（virtual / override / final 及适用项）；本模块写域为 `include/cxx14/type_traits/**`、`tests/{cxx14,unit,negative}/type_traits/**`、本契约与 `docs/验证/1.1.7/type_traits.md`；平台层/根文档/CMake/tools/version 只读。完整报告见 `docs/验证/1.1.7/type_traits.md`。

### 12.1 审计口径与结论

- **范围**：`include/cxx14/type_traits/type_traits.hpp`（5709 行，唯一公开头）+ 只读平台入口 `detail/platform/compiler/type_traits_language.hpp`、`type_traits_probe.hpp`。
- **关键字/多态站点**：`grep -nE '\bvirtual\b|\boverride\b|\bfinal\b' include/cxx14/type_traits/type_traits.hpp` 仅命中注释 `:5657`（`is_final` 说明），**0 处 `virtual`/`override`/`final` 关键字声明**；`0` 处用户类型派生、`0` 个用户定义析构、`0` 处 `throw(`（仅注释 `:110`、`:138`）；公开多态类 `0` 个、override 站点 `0` 个；`-Wsuggest-override` 0 告警（无虚函数可覆盖）。
- **`is_final`（C 类，C25）**：维持公开不提供；**C++14 模式亦不提供**。`__is_final` 兼容入口只存在于平台层：`detail/platform/compiler/override_spec.hpp:38-42`（`CXX14_DETAIL_IS_FINAL`，GCC<4.7 回退 0）与 `detail/platform/support/pre47_compat.hpp:33-34`（`#ifndef __is_final` 兜底）；本模块 `__is_final`/`CXX14_DETAIL_IS_FINAL`/`is_final` 公开符号均 0 引用（C++98 与 C++14 负向锁定，§3 #25/#48）。
- **内部 `__is_final` 统一入口**：全库 final 守卫（`tuple.hpp`、`error/exception.hpp`、`detail/container/hashtable_policy.hpp`、`smart_ptr/shared_ptr_base.hpp`）均已走 `CXX14_DETAIL_IS_FINAL`（`grep -rln` 命中 5 文件 = 4 使用方 + 定义头）；本模块无须迁移。
- **虚 traits（A26 / B28 / B29）**：`is_polymorphic` / `is_abstract` / `has_virtual_destructor` 在 `CXX14_TT_CLASSIC`（GCC 4.4+/Clang/MSVC）走内建 `__is_polymorphic`/`__is_abstract`/`__has_virtual_destructor`（`type_traits.hpp:3269-3287`），cv 先剥离（`:3305-3319`）；无内建平台恒 false 近似（B28/B29 既有边界，§7 #19）。C++14 模式对 final 类/抽象类/非虚析构多态类与 std 逐值一致（57 条 `STRICT_*`）。
- **异常规范**：公开面 2 个 `integral_constant` 成员 + `declval` 的 noexcept 规格沿用 1.1.6 B-3 修复（`CXX14_TT_CXX11_NOEXCEPT`，C++98 档不引入 `throw()`）；`declval` 返回型仍为左值近似（A52 / §7 #16，B，1.2.0 复议）——1.1.7 未改。
- **定级**：**P0 = 0**；**P1 = 0**；**P2 = 测试与契约/报告**（新增 C++14 正向 TU + 4 条 C++14 负向、§0/§1/§3/§7 同步、本 §12、`docs/验证/1.1.7/type_traits.md`）；**B 类新增登记 4 项**（§7 #18–21）。
- **范围对照**：`接口属性审查范围.md` §4.2 type_traits 行与 `docs/1.1.7计划书.md` type_traits 行（无 virtual 代码；虚 traits 内建精确/无内建近似；`is_final` C 类不提供且在 C++14 亦不提供；`__is_final` 仅内部/兼容入口）全部一致。

### 12.2 P0 修复

无（0 项）。`include/cxx14/type_traits/**` 源码 0 改动（`git diff -- include/cxx14/type_traits` 为空）；未改平台层/根文档/CMake/tools/version。

### 12.3 正向/负向证据与验证

- 新增正向 TU：`tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp`（402 行；6 TEST；57 条 `STRICT_VALUE_EQ`/`STRICT_TYPE_EQ` + 12 条 `static_assert` = 69 条编译期断言；3 个 `CONTRACT` 标记：A26/B28/B29，`:286-288`）。覆盖：final 多态/抽象/非多态/空类/联合虚 traits 与关系/变换对拍；`override` 编译期签名检查（返回、参数、const、协变返回指针、虚析构、noexcept）；基类引用/指针/成员函数指针虚派发；多态删除；noexcept 虚函数覆盖与 `declval`/`integral_constant` 异常规范。
- 新增负向（`NEG-STD: c++14`）：`neg_cxx14_final_class_inheritance_rejected.cpp`（16 行）、`neg_cxx14_override_wrong_signature.cpp`（23 行）、`neg_cxx14_override_not_virtual.cpp`（23 行）、`neg_cxx14_is_final_not_provided.cpp`（15 行）；§3 #45–48。
- 命令与结果（2026-12-21 实测）：
  - 私有构建 `/tmp/cxx14-117-worker1`（Ninja，g++ 15.2.0，`-O2 -Wall -Wextra -Werror -pedantic-errors`，重新 configure 纳入新 TU）：`ctest -R 'cxx14_test_(cxx14|unit|regression)_type_traits_'` → **31/31 PASS**（cxx14 15 + unit 14 + regression 2）。
  - 新 TU 以 clang++ 22.1.2 同严格档独立编译+链接运行 → **6/6 PASS**；`-Wsuggest-override` 在 g++/clang++ 严格档均 0 告警（gtest 以 `-isystem` 引入）。
  - 负向：`python3 tools/run_negative_tests.py --repo . --module type_traits` → **50/50 PASS**；4 条 `neg_cxx14_*` 以 `--cxx clang++` 复跑 → **4/4 PASS**。
  - 门禁：`test_purity --module type_traits --gate` **16 项 0 FAIL**（扫描 31 gtest TU/50 负向/1 helper/86 测试源）；`check_contract_refs --module type_traits` **5 项 0 FAIL**（89 A/B 行、168 标记/21 文件）；`check_license_headers` bad=0；`check_test_includes` PASS（0 条 detail include）；`platform_guard --gate` 10 项 0 FAIL；`layer_guard` PASS（161 头/646 include 边/0 违规）。
- C++98 档：未改源码/既有测试；既有 unit 14 TU/97 TEST 与 regression 2 TU/8 TEST 全绿（31/31 的一部分）。
- 未执行：MSVC、GCC 6.4、GCC<4.7 实机；全库 `build-1.1.6` 不触碰；`docs/验证/1.1.6/type_traits.md` 为历史快照不改。

### 12.4 B 类边界与跨模块事项

- B 类边界：§7 #18（C++98/C++11 无 final/override 关键字）、#19（无内建平台虚 traits 恒 false 近似；B28/B29 既有）、#20（GCC<4.7 `__is_final` 回退 0 只影响库内守卫；本模块 0 引用）、#21（严格档 clang 对 final 类内 virtual/抽象 final 类的告警 → 夹具写法边界，非库缺陷）。
- 跨模块事项（不在本模块写域，报 lead）：`docs/API分析/17-type_traits.md:15/:17/:28/:36` 口径漂移——称 C++14 新增 `is_final` 且与 std 精确对拍、称 cxx14 9 个 TU（实际 15）；与 C25 及 `tests/cxx14/type_traits/` 不符。本任务未改 API 分析文档。
- 无共享平台/根文档/CMake/tools/version 改动；无需要 lead 处理的 P0 共享改动。

## 13. 1.1.8 标准属性 / 对齐 / TLS 复核（task-201）

> 输入：`接口属性审查范围.md` §5（标准属性 / 对齐 / TLS）+ `docs/1.1.8计划书.md`；本模块写域为 `include/cxx14/type_traits/**`、`tests/{cxx14,unit,negative}/type_traits/**`、本契约与 `docs/验证/1.1.8/type_traits.md`；共享平台头 `detail/platform/**`（含 `attributes.hpp`）只读引用，未改。完整报告见 `docs/验证/1.1.8/type_traits.md`。

### 13.1 审计口径与结论

- **范围与基线**：`include/cxx14/type_traits/type_traits.hpp`（5719 行，唯一公开头）+ 只读平台入口 `detail/platform/compiler/attributes.hpp`、`type_traits_language.hpp`、`noexcept_spec.hpp`；C++14 参照基准 `third_party/gcc-6.4/include/c++/6/type_traits`（`aligned_storage`/`aligned_union`/`alignment_of` 在 `:2031-2106`），宿主 std 仅作标准强制可观察语义补充；i386 ABI 锁 GCC 6.4 口径 + 本机探针实测。
- **标准属性（B37）**：`grep -nE '\[\[noreturn\]\]|\[\[deprecated\]\]|\[\[carries_dependency\]\]|CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY' include/cxx14/type_traits/type_traits.hpp` → **0 命中**；`grep -rnE '\[\[deprecated\]\]|\[\[carries_dependency\]\]|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY' include/cxx14/` → **0 命中**（全库无废弃接口、无 `carries_dependency` 消费点，type_traits 不伪造可选设施）。公开 `noexcept` 消费点仅 3 处（1.1.6 B-3 已登记）：`integral_constant::operator value_type()`（`:139`）、`operator()()`（`:146`）、`declval`（`:2131`，`CXX14_DETAIL_NOEXCEPT`）；`CXX14_NORETURN` 消费点全在 error/concurrency 模块（`error/system_error.hpp:657`、`error/exception.hpp:144/:478/:531`、`concurrency/future.hpp:603/:4907`、`detail/error/throw_helpers.hpp:45-75`），type_traits **0 处**。
- **对齐（B31/B32/B33）**：共享平台头 `attributes.hpp` 在 C++14 档把 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` 映射为标准 `alignas`/`alignof`（GNU/Clang `:58-61`、MSVC `:36-39`；C++98 走 `__attribute__((aligned(n)))`/i386 ABI 探针 `:63/:102-116`）。type_traits 对齐实现：`alignment_of`（`:5445-5499`；抽象类走 `CXX14_ALIGNOF_DIRECT`，`void`/cv 空特化无 `value`）、`aligned_storage`（`:5510-5560`；桶 1..256，默认对齐 `CXX14_ALIGNOF(long double)`，`CXX14_ALIGNAS(ALIGN) aligner`）、`aligned_union`（`:5563-5651`；1~8 元固定形态，`alignment_value` 为最大值）。
  - **C++14 严格档实测**（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：`alignment_of` 与 `alignof`/`std::alignment_of` 逐值一致（23 类型，含抽象类、数组、`alignas(64)[3]`）；桶 1..256 的 `aligned_storage` size=round_up(Len,Align)、align=Align、trivial/standard_layout、地址对齐；默认对齐 x86-64=16=std；`alignas(512)` 超 256 桶实例化期拒绝（负向 #51/#52）。
  - **i386 ABI 探针**（`-m32`）：`sizeof(void*)=4`；g++/clang++ `alignof(long double)=4`；`cxx14::alignment_of<Over512>::value=512` 与 std 同值；`cxx14::aligned_storage<8>::type` 默认对齐=4（`CXX14_ALIGNOF(long double)`）vs libstdc++ `__aligned_storage_msa`=16（既有 B 边界，§0 (a)）；`alignof(max_align_t)` g++=16 / clang++=8。
  - **P0（BUG-TT-016，已修复）**：`aligned_union<Len, T1..T8>::alignment_value` 仅有类内 `static const` 初始化、缺类外定义；`-O0` 下 odr-use（取址/绑定引用）链接报 `undefined reference to cxx14::aligned_union<...>::alignment_value`（g++、clang++ 均复现；`-O2` 被内联掩盖）。按 GCC 6.4 `type_traits:2105-2106` 补类外定义（`static const` 非 constexpr，逐字一致），`type_traits.hpp` +10 行（5709→5719）。修复后新 TU 在 `-O0`/`-O2` 两编译器链接并 8/8 PASS；`nm -C` 可见 `alignment_value` 定义/引用。
- **TLS（B38）**：`grep -nE 'thread_local|__thread|CXX14_THREAD_LOCAL|pthread_key|FlsAlloc|TlsAlloc' include/cxx14/type_traits/type_traits.hpp` → **0 命中**；本库无公开 TLS API、type_traits 模块内无内部 TLS 载体；**不新增公开 TLS API**。正向证据：C++11+ 用户可自建 `thread_local cxx14::aligned_storage<sizeof(double), alignof(double)>::type` 槽，两线程并发构造/析构各自独立、地址对齐、互不串扰（`ThreadLocalStoragePerThread`）；C++98 档无 `thread_local` 关键字（语言边界，§7 #24）。
- **B 类新增登记 3 项**：§7 #22（对齐桶上限 256 / 默认对齐 `long double` 口径 / 0 元 `aligned_union` 拒绝）、#23（标准属性 0 消费面与 `noexcept` 既有登记）、#24（TLS 0 公开 API/载体）。
- **定级**：**P0 = 1**（BUG-TT-016，已修复）；**P1 = 0**；**P2 = 2**（新增 C++14 正向 TU 1 个 + C++14 负向 5 条、§0/§1/§3/§6/§7/§10 同步、本 §13、报告 `docs/验证/1.1.8/type_traits.md`）。
- **范围对照**：`接口属性审查范围.md` §5.1/§5.2 type_traits 行与本轮结论一致（三标准属性 0 消费点；对齐经平台层标准拼写 + 桶/默认对齐 B 边界；TLS 无公开 API/载体）。

### 13.2 P0 修复

- **BUG-TT-016**：`include/cxx14/type_traits/type_traits.hpp`（+10 行，5709→5719）在 `aligned_union` 主模板 `};` 之后插入类外定义：
  `template < ::std::size_t Len, typename T1, ..., typename T8> const ::std::size_t aligned_union<Len, T1, ..., T8>::alignment_value;`
  （类内 `static const ::std::size_t alignment_value = ...;` 不变）。依据：GCC 6.4 `type_traits:2105-2106` 同形；C++14 中 `static const` 类外定义与 `constexpr` 类外定义等价，选 `static const` 与 GCC 6.4 逐字一致并兼容 C++98 档语法。未改 `alignment_value` 值/可见性/其它公开面；未改平台层/根文档/CMake/tools/version。

### 13.3 正向/负向证据与验证

- 新增正向 TU：`tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp`（470 行；8 TEST；14 个 `CONTRACT` 标记：B31/B32/B33/B37/B38；严格档 `-Wall -Wextra -Werror -pedantic-errors` 0 告警）：`PublicSurfaceStrictDiagnostics`（B37）、`AlignmentOfMatchesAlignof`（B33，23 类型对拍 `alignof`/std）、`AlignedStorageBucketsSatisfySizeAndAlignment`（B31，19 组桶 1..256）、`AlignedStorageDefaultAlignmentFollowsLongDouble`（B31）、`AlignedUnionSizeAlignmentAndValue`（B32）、`AlignedUnionAlignmentValueOdrUsable`（B32 P0 回归）、`OverAlignedStorageBucketsUpTo256`（B31/B32，1..256）、`ThreadLocalStoragePerThread`（B38，两线程）。
- 新增 C++14 负向（`NEG-STD: c++14`；§3 #49–53）：`neg_cxx14_aligned_storage_zero_length.cpp`、`neg_cxx14_aligned_union_zero_arguments.cpp`、`neg_cxx14_aligned_storage_over_256_align.cpp`、`neg_cxx14_aligned_union_over_256_align.cpp`、`neg_cxx14_alignment_of_void_rejected.cpp`。
- 命令与结果（2026-12-22 实测）：
  - 新 TU 严格档：g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Ithird_party/googletest/include` 编译、链接（gtest 静态库自建 `/tmp/cxx14-118b-1/gt/`）并运行 → **8/8 PASS**；`-O0` 同参数 → **8/8 PASS**（g++ 与 clang++；g++ `-O0` 曾报 `-Wmaybe-uninitialized` 于未初始化 `aligned_storage` 块取址，已改为值初始化 `storage_type block = storage_type();` 消除）。
  - 负向：`python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` → **55/55 PASS**；`--cxx clang++` → **55/55 PASS**（5 条新增 `neg_cxx14_aligned*`/`neg_cxx14_alignment_of_void*` 两编译器均 PASS）。
  - 契约对账：`python3 tools/check_contract_refs.py --repo . --module type_traits` → 5 项 PASS（A/B 接口契约行 91 条 = A53+B38；标记 182 个/22 文件，含新 TU 14 个；无幽灵标记）。
  - 纯净度：`python3 tools/test_purity.py --repo . --module type_traits --gate` → 16 项 0 FAIL（R1–R16 全 0）。
  - 许可证/包含/平台/分层：`python3 tools/check_license_headers.py --repo .` → total=1075 derived=68 self=1007 bad=0；`check_test_includes.py --repo .` → PASS（1370 条 include、21 允许头、0 条 detail include）；`platform_guard.py --repo . --gate` → 10 项 0 FAIL；`layer_guard.py --repo .` → PASS（161 头/648 边/0 违规）。
  - CMake/Ninja 独立构建 `/tmp/cxx14-118b-1/build`（Release，g++ 15.2.0，重新 configure 纳入新 TU）：`ctest -R 'cxx14_test_(cxx14|unit|regression)_type_traits_'` → **32/32 PASS**（cxx14 16 + unit 14 + regression 2）。
- C++98 档：源码仅 +10 行类外定义（C++98 语法兼容）；既有 unit 14 TU/97 TEST 与 regression 2 TU/8 TEST 全绿（32/32 的一部分）；1.1.8 未新增 C++98 负向（现有 50 条锁定 C++98 边界）。
- 未执行：MSVC、GCC 6.4、GCC 4.4/5.4 实机（GCC 6.4 仅源码对照）；三机/六机复验（lead 统一执行）；全量库构建与其它模块 ctest。

### 13.4 B 类边界与跨模块事项

- B 类边界：§7 #22（`aligned_storage` 256 桶上限 / 默认对齐 `CXX14_ALIGNOF(long double)`：x86-64=16 与 std 同、i386=4 vs libstdc++ 16；`aligned_union` 0 元拒绝；`alignment_of<void>` 拒绝）、#23（标准属性 0 消费面，不伪造 `[[deprecated]]`/`[[carries_dependency]]`）、#24（无公开 TLS API/载体；C++98 无 `thread_local`）；均为 ABI/语言/标准库近似边界，**不判缺陷**。
- 跨模块事项（只读观察，报 lead）：共享平台头 `include/cxx14/detail/platform/compiler/attributes.hpp`（lead/T0 维护）在 C++14 档映射正确——GNU/Clang `:58-61` 与 MSVC `:36-39` 均把 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` → `alignas`/`alignof`、`CXX14_NORETURN` → `[[noreturn]]`；`CXX14_ALIGNED_TYPE(T,n)` 保持扩展属性，type_traits 不消费。`CXX14_NORETURN` 公开消费点在 error/concurrency 模块（`error/exception.hpp`、`error/system_error.hpp`、`concurrency/future.hpp`、`detail/error/throw_helpers.hpp`），其 C++14 标准拼写生效性由对应模块复核确认。无共享平台/根文档/CMake/tools/version 改动；无需要 lead 处理的 P0 共享改动。

## 14. 1.1.9 声明与链接 / ODR 复核（task-220）

> 输入：`接口属性审查范围.md` §6（1.1.9 专章）+ `docs/1.1.9计划书.md`；本模块写域为 `include/cxx14/type_traits/**`、`tests/{cxx14,unit,negative,regression}/type_traits/**`、本契约与 `docs/验证/1.1.9/type_traits.md`；共享平台头 `detail/platform/**` 只读引用，未改；未改其它模块写域/根文件/CMake/tools。完整报告见 `docs/验证/1.1.9/type_traits.md`。

### 14.1 审计口径与结论

- **范围与基线**：`include/cxx14/type_traits/type_traits.hpp`（唯一公开头，5719→5736 行）+ `detail/type_traits/traits_minimal_include.hpp`、`tests/cxx14/type_traits/support_strict_checks.hpp`；C++14 参照基准 `third_party/gcc-6.4/`（`include/c++/6/type_traits`、`bits/`），宿主 std 仅作 C++14 标准强制可观察语义补充。
- **声明/链接/ODR 审计面**（§6.2）：static 数据成员类外定义、inline/friend/extern "C"/extern template/匿名命名空间/using 声明/默认实参/占位符外部链接/重复强符号 —— `type_traits.hpp` 中 `inline` 0、`friend` 0、`extern` 0（含 `extern "C"` 与 `extern template`）、匿名 `namespace {` 0、`using` 声明 1 处（`:2842` `using detail::none;`，1.1.4 既有内部契约，非公开名泄漏）、默认实参 0、`thread_local` 0；`nm -C` 对仅含 `type_traits.hpp` 的 TU 无强符号定义，仅用户函数符号。
- **公开 `value` 实体**：全部 A/B 公开 trait 的 `value` 最终归 `integral_constant<T,V>::value`（类外定义 `:158`）或 `aligned_union::alignment_value`（类外定义 `:5674`），无自有 static 数据成员。2-TU ODR 探针（`/tmp` 与仓库内 2-TU 测试）：公开静态成员取址/`const&` 绑定/两 TU 地址一致/同值实体共享/异值实体互异 —— **16/16 配置 PASS**（g++ 15.2.0 / clang++ 22.1.2 × c++98/c++14 × `-O0`/`-O2`，pre/post 修复均 PASS）。
- **BUG-TT-017（P1，已修复）**：4 个 `cxx14::detail` 内部探针 `value` 仅有类内 `static const bool` 初始化、缺类外定义：`pointer_converts_to_voidp<P>::value`（`:705`）、`is_function_size_probe<T>::value`（`:1572`，仅 MSVC `CXX14_TT_FUNCTION_SIZE_PROBE` 分支）、`is_convertible_probe<From,To>::value`（`:2576`）、`is_convertible_prvalue_probe<T,To>::value`（`:2635`）。直接 odr-use（取址/`const&` 绑定）2-TU 链接报 `undefined reference to cxx14::detail::...::value`：pre-fix 8/8 配置 LINKFAIL（`-O0`/`-O2` 均复现；g++/clang++ × c++98/c++14），强制宏档 4/4 LINKFAIL；post-fix 8/8 与 4/4 PASS（`det=111 bad=0` / `msvc-branch fsp=0 bad=0`）。公开 API 不受影响（`value` 均经 `integral_constant` 中转，常量表达式消费不 odr-use 内部探针）→ **P0 = 0**。修复按 BUG-TT-014（`c7709755`）既有口径：在对应类定义后补 `template <...> const bool X<...>::value;` 类外定义；`type_traits.hpp` +17 行（5719→5736），未改任何值/可见性/公开面。
- **GCC 6.4 对照**：`third_party/gcc-6.4/include/c++/6/type_traits` 探针走 `true_type`/`false_type`/`__bool_constant` 派生与内建 `__is_convertible`/`__is_function`，无自有 `value` 载体，无同类类外定义缺口；本库探针载体为 C++98 回退实现细节。
- **static 成员跨模块抽查**（只读，交对应 owner）：`variadic/typelist.hpp` 部分特化 `tuple_size`/`contains`/`index_of`/`npos` 已有类外定义（`:353-372`），仅全特化 `tuple_size<null_type>::value`（`:98`）不可在头内定义（C++98 逐 TU 重复定义；`:343-351` 已登记 B 边界，1.1.5 修复口径）；`align/ratio.hpp`（`:200-201/:418`）、`chrono/chrono.hpp`（`:886`，`__clock_steady_flag::is_steady`）已定义；跨模块探针（`ratio`/`tuple_size<tuple>`/`system_clock::is_steady`/`steady_clock::is_steady` 两 TU 地址一致）4/4 配置 PASS。详见报告「跨模块事项」。
- **定级**：**P0 = 0**；**P1 = 1**（BUG-TT-017 已修复；残留边界 B39 登记）；**P2 = 2**（2-TU ODR 正向 2 TU/8 TEST、C++14 只读静态成员负向 2 条、§0/§1/§3/§6/§7/§8/§10.1 同步、本 §14、报告 `docs/验证/1.1.9/type_traits.md`）。

### 14.2 P1 修复

- **BUG-TT-017**：`include/cxx14/type_traits/type_traits.hpp`（+17 行，5719→5736）补 4 条类外定义（每条带 2 行注释，形状与既有 `is_pointer_formable` 等一致）：
  - `:703-705` `template <typename P> const bool pointer_converts_to_voidp<P>::value;`
  - `:1569-1572` `template <typename T> const bool is_function_size_probe<T>::value;`（位于 `#if defined(CXX14_TT_FUNCTION_SIZE_PROBE)` 分支内）
  - `:2573-2576` `template <typename From, typename To> const bool is_convertible_probe<From, To>::value;`
  - `:2632-2635` `template <typename T, typename To> const bool is_convertible_prvalue_probe<T, To>::value;`
  - 依据：类内声明均为 `static const bool value = ...;`（C++98 兼容），类外定义为 C++98 合法语法；与 BUG-TT-014（`c7709755`）修法逐字同形。未改值/可见性/公开面/平台层。

### 14.3 正向/负向证据与验证

- 新增正向 2-TU ODR 测试（2 个 TU 由 `tests/CMakeLists.txt` 按 `<stem>_test_*.cpp` 自动链接，不改 CMake）：
  - `tests/cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp` + `type_traits_cxx14_odr_link_test_tu2.cpp`（C++14 标准模式；4 TEST；9 个 `CONTRACT` 标记：A05/A27/A30/A31/A50/A51/B30/B32/B33；对拍 `std::` 常量），`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 严格档 g++/clang++ 0 告警、4/4 PASS。
  - `tests/unit/type_traits/odr_link_test.cpp` + `odr_link_test_tu2.cpp`（C++98 主交付档；4 TEST；14 个 `CONTRACT` 标记：A05/A27/A30/A31/A50/A51/B30/B32/B33/B39），严格档 g++/clang++ 0 告警、4/4 PASS。
  - 断言面：公开静态成员取址非空且跨 TU 地址一致（`true_type`/`false_type`/`integral_constant<int,7>`/`alignment_of<double>`/`aligned_union<...>::alignment_value`/`is_same`/`is_pointer`/`is_convertible`/`rank`/`extent`）；`const&` 绑定可链接且跨 TU 同址；同值公开 trait 的 `value` 共享 `integral_constant<bool|size_t,V>::value` 实体、异值实体互异。
- 新增 C++14 负向（`NEG-STD: c++14`；§3 #54–55）：`neg_cxx14_integral_constant_value_read_only.cpp`（赋值 `integral_constant<int,1>::value`）、`neg_cxx14_aligned_union_alignment_value_read_only.cpp`（赋值 `aligned_union<0,int>::alignment_value`）；g++ 报 `assignment of read-only variable ...`、clang++ 报 `cannot assign to variable 'value' with const-qualified type ...`，均 PASS。
- 探针矩阵（2026-12-22 实测）：公开 ODR pre/post 16/16 PASS；detail 探针 pre 8/8 LINKFAIL → post 8/8 PASS；MSVC 分支强制宏 pre 4/4 LINKFAIL → post 4/4 PASS。
- 命令与结果：
  - 严格档新 TU：g++ 15.2.0 / clang++ 22.1.2（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 1.8.1 自建静态库 `/tmp/cxx14-119b4/tt/gtest_gcc|gtest_clang`）→ 2-TU 测试 8/8 PASS（cxx14 4 + unit 4；两编译器）。
  - 负向：`python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` → **57/57 PASS**；`--cxx clang++` → **57/57 PASS**。
  - 契约对账：`python3 tools/check_contract_refs.py --repo . --module type_traits` → 5 项 PASS（A/B 接口契约行 92 条 = A53+B39；契约标记 205 个/24 文件；无幽灵标记）。
  - 纯净度：`python3 tools/test_purity.py --repo . --module type_traits --gate` → 16 项 0 FAIL（R1–R16 全 0）。
  - CMake/Ninja 独立构建 `/tmp/cxx14-119b4/tt/build`（Release，g++ 15.2.0；新 2-TU 目标自动注册）：`ctest -R type_traits` → **34/34 PASS**（unit 15 + cxx14 17 + regression 2）。
- 未执行：MSVC/Win32、GCC 6.4、GCC 4.4/5.4、macOS 实机；`-m32` 本轮仅探针未做（1.1.8 已做对齐 `-m32`）；全量库构建/其它模块 ctest；`-O0` 仅在 `/tmp` 探针矩阵验证（仓库 ctest 为默认 Release 构建）。

### 14.4 B 类边界与跨模块事项

- B 类边界：§7 #25、§8 #8（内部探针 `value` 类外定义 / 内部名不属公开面 / 链接期负向不可表达 / MSVC 分支仅源码与强制宏验证 / 旧工具链未实机）。
- 跨模块事项（只读观察，报 lead，不属本模块写域）：
  - `variadic/typelist.hpp:98` `tuple_size<null_type>::value` 全特化无类外定义（C++98 头内无法定义；`-O0` 下取址/`const&` 绑定链接失败；`:343-351` 已登记 B 边界，1.1.5 口径）；部分特化与 `npos` 已有定义（`:353-372`），2-TU 探针链接/地址一致 4/4 PASS；未改。lead 提示的 task-208 清单中 `:103/:174/:177/:190/:216/:231` 已由既有类外定义覆盖。
  - `ratio`/`chrono`/`tuple` 静态成员 2-TU 探针 PASS（见 §14.1）。
  - `docs/API分析/17-type_traits.md` 仍为 1.1.8 口径（125 行矩阵），未同步 1.1.9 B39；本轮未改 API 分析文档。
- 无共享平台/根文档/CMake/tools/version 改动。

## 15. 1.1.10 类型/成员/模板属性复核（task-240）

> 输入：`接口属性审查范围.md` §7（1.1.10 专章）+ `docs/1.1.10计划书.md`；写域为 `include/cxx14/type_traits/**`、`tests/{cxx14,unit,negative}/type_traits/**`、本契约与 `docs/验证/1.1.10/type_traits.md`；共享平台头 `detail/platform/**` 只读未改；未改其它模块写域/根文件/CMake/tools。完整报告见 `docs/验证/1.1.10/type_traits.md`。

### 15.1 审计口径与结论

- **范围与基线**：`include/cxx14/type_traits/type_traits.hpp`（5744 行；修复前 5736）+ 平台头 `type_traits_probe.hpp`/`type_traits_language.hpp`/`traits.hpp`（只读）；C++14 参照 `third_party/gcc-6.4/`（`include/c++/6/type_traits`、`bits/`），宿主 std 仅作 C++14 标准强制可观察语义补充。
- **审计面**（§7.2）：静态/constexpr 数据成员（`integral_constant::value`、`aligned_union::alignment_value`、detail 探针 `value`）、变量模板（`_v` 0 公开）、平凡/标准布局/聚合/字面类型（`is_trivial`/`is_trivially_*`/`is_standard_layout`、`is_pod`/`is_literal_type` 不提供）、类级 `final`（`is_final` 不提供，17 个 final 夹具）、模板参数与默认实参、SFINAE/偏特化/显式实例化边界；另与 GCC 6.4 标准模式逐夹具对拍，发现 **BUG-TT-018**。
- **P0（BUG-TT-018，已修复）**：GCC 5+ `-std=c++11/14` 档 `trivial_default_ctor_impl` 与 `trivial_construct_impl_0` 的 0 元分档未含 `CXX14_TT_CXX11`，导致 `DefAssign`/`TrivDefaultOnly`/`OnlyAssign` 三类夹具的 0 元平凡构造相对宿主 std/`__is_trivially_constructible(T)` 假阴性（探针 6 项失配）；修复后探针 1174/1174（g++15.2、clang++22.1 均 0 失配）；残余 C++98 保守近似登记 B40，`is_aggregate` 不提供登记 C29。
- **定级**：**P0 = 1**（BUG-TT-018 已修复）；**P1 = 0**；**P2 = 2**（C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST、C29 负向 1 条、§0/§1/§3/§6/§7/§8/§10/§15 与报告）。

### 15.2 P0 修复

- **BUG-TT-018**：`include/cxx14/type_traits/type_traits.hpp`（+18/−9，5736→5744 行）：
  - `trivial_default_ctor_impl`（`:3536-3542`）：`#if` 条件（`:3536-3538`）为 `defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) && (!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE) || CXX14_TT_CXX11)`，精确分支 `:3539-3542` 走 `__is_trivially_constructible(T)`，C++98 保守分支 `:3543-3566` 保留 `__is_trivial`；
  - `trivial_construct_impl_0`（`:4620-4632`，条件 `:4622-4624`）同条件，精确分支 `:4625` 走 `__is_trivially_constructible(T)`，否则回落 `trivial_default_ctor_impl<T>`（`:4629`）；
  - 依据：GCC 6.4 `third_party/gcc-6.4/include/c++/6/type_traits:1358-1368` 的 `is_trivially_constructible`（0 元）即 `__is_trivially_constructible(_Tp)`；GCC 5+ 标准模式 0 元内建安全精确，仅 `-std=c++98` 档需回退 `__is_trivial`；未改平台头/公开面/其它值。

### 15.3 正向/负向证据与验证

- 新增 C++14 正向（`tests/cxx14/type_traits/`，C++14 标准模式，严格档 g++/clang++ 0 告警）：
  - `type_traits_cxx14_trivially_default_parity_test.cpp`（5 TEST，12 夹具 × 13 trait `STRICT_VALUE_EQ` 宿主 std 对拍 + 标准强制值 + 0 元形式一致 + SFINAE 分派 + 类型成员）；helper `support_property_fixtures.hpp`/`support_property_templates.hpp`；
  - `type_traits_cxx14_instantiation_test.cpp` + `_tu2.cpp`（4 TEST：显式实例化定义/extern template 跨 TU ODR、0–8 元默认实参、偏特化选择、final 用户类型实例化）。
- 新增 C++98 正向 `tests/unit/type_traits/trivially_default_parity_test.cpp`（5 TEST，只断言全档稳定值/形式一致与标准强制值，不硬编码 GCC 近似分支）；C++98 严格档 g++/clang++ 0 告警、5/5 PASS。
- 新增 `NEG-STD: c++14` 负向 `tests/negative/type_traits/neg_cxx14_is_aggregate_not_provided.cpp`（C29；§3 #56，原 #58）；负向 58/58 PASS（g++/clang++，2026-12-24 实测）。
- 命令与结果（2026-12-24 实测）：
  - 探针：`probe_tt110` 修复前 1174 项 6 失配（3 夹具 × tdc/tc）；修复后 g++ 15.2.0 / clang++ 22.1.2 均 `checks=1174 mismatches=0`；C++98 档 12 夹具矩阵见报告 §4。
  - 严格档新 TU：g++ 15.2.0 / clang++ 22.1.2（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，gtest 1.8.1 自建静态库）→ C++14 3 TU 链接运行 9/9 PASS；C++98 unit 5/5 PASS（两编译器）。
  - 负向：`python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` → **58/58 PASS**；`--cxx clang++` → **58/58 PASS**。
  - 契约对账：`python3 tools/check_contract_refs.py --repo . --module type_traits` → 5 项 PASS（A/B 行 93 条 = A53+B40；标记 261 个/27 文件；无幽灵标记）。
  - 纯净度：`python3 tools/test_purity.py --repo . --module type_traits --gate` → 16 项 0 FAIL（R1–R16 全 0）。
  - CMake/Ninja 独立构建 `/home/wpx/桌面/tmp/cxx14-1110b4/tt/build`（Release，g++ 15.2.0；新 TU 自动注册）：`ctest -R type_traits` → **37/37 PASS**。
- 未执行：MSVC/Win32、GCC 6.4、GCC 4.4/5.4、macOS 实机；`-m32` 本轮未做；全量库构建/其它模块 ctest；`-fno-exceptions`/`-fno-rtti` 组合未跑。

### 15.4 B 类边界与跨模块事项

- B 类边界：§7 #26、§8 #9（B40：C++98 档 0 元内建保守近似；Clang C++98 判真形态未实机）；C29：`is_aggregate`（C++17）不提供。
- 跨模块事项：无新增共享问题；1.1.10 复核期间 `interface`/计划/范围文档与其它模块写域未改；`docs/test-contract/cxx14.md` 由 task-236/umbrella 维护，本轮未改。


## 16. 1.1.11 负向测试修订（task-262）

> 目的：1.1.11「删除实现假设负向」全量复核。本轮**不改库源码**、不改正测、不改契约 A/B/C/D 行（仍 128 行：A 53 / B 40 / C 29 / D 6）；只对 `tests/negative/type_traits/` 全量 58 条按 N1/N2/N3 逐条分类，删除 N3（实现假设），保留 N1/N2 并同步契约计数/编号/依据。
> 规则来源：`docs/1.1.11计划书.md` §2.3、`docs/验证/1.1.11/README.md`；先例：`docs/test-contract/concurrency.md` §17（负向重编号 34→27、R 类行）、`docs/test-contract/container.md` §11 行 R 类案例。

### 16.1 分类规则（N1/N2/N3）与判定依据

| 类 | 定义 | 处置 | 本轮判定依据 |
|---|---|---|---|
| N1 | C++14 明确禁止（标准 ill-formed / deleted / 无匹配 / 明确不提供） | 保留 | C++14 标准条款（[meta.*]/[class.derived]/[class.virtual]/[dcl.fct.spec] 等）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/type_traits` 对应实现；宿主 std（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14`）行为 |
| N2 | C++98 语言边界（C++14 合法但纯 C++98 不可表达），或仅 C++11+ 才有的标准设施库明确不提供，或已登记 B 行/文档化实现边界（0~8 定长 arity、对齐桶 1..256 等），且存在替代写法 | 保留 | §7 边界表 + C/D 类行；替代写法见 §16.2 末列 |
| N3 | 实现假设（旧契约/旧分类/实现细节推导，非标准要求）；锁定内部名/实现细节或本应支持的 C++14 合法接口 | 删除（确有接口缺口转 R 类并另报 lead） | 公开面收缩事实保留于 §7；内部名不属公开契约面（测试层 R14 禁引用 detail）；本模块无 R 类 |

### 16.2 保留清单（56 条：N1 19 / N2 37）

| 新 # | 原 # | 类 | 用例（`tests/negative/type_traits/`） | 判定依据（标准 / GCC 6.4 / 宿主 std）与替代写法 |
|---|---|---|---|---|
| 1–23 | 1–23 | N2 | `neg_alias_*_not_provided.cpp`（23 个） | C++14 提供 `_t` 别名模板（[meta.trans.*]），C++98 无 alias template 不可表达（C 类；§7 #1）；替代：`typename X<...>::type`；GCC 6.4 在 C++98 档不提供别名模板 |
| 24 | 24 | N2 | `neg_is_null_pointer_not_provided.cpp` | C++11/14 标准 trait `is_null_pointer`（[meta.unary.prop]），库 C 类不提供（C++98 目标）；GCC 6.4 `type_traits:561-564` 有、宿主 std C++14 有；替代：`is_same<remove_cv<T>::type, decltype(nullptr)>` |
| 25 | 25 | N2 | `neg_is_final_not_provided.cpp` | C++14 标准 trait `is_final`（[meta.unary.prop]），库 C25/C 类不提供（C++98 目标）；GCC 6.4 `type_traits:713-716` 有、宿主 std C++14 有；替代：`__is_final` 内建（平台层 `CXX14_DETAIL_IS_FINAL` 为库内入口，非公开）或派生探针 |
| 26 | 26 | N1 | `neg_bool_constant_not_provided.cpp` | `bool_constant` 为 C++17 设施，C++14 无此名（C 类）；GCC 6.4 C++14 档不提供、宿主 std `-std=c++14` 不提供；替代：`integral_constant<bool, B>` |
| 27 | 27 | N1 | `neg_is_same_v_not_provided.cpp` | `_v` 变量模板为 C++17 设施，C++14 标准不要求（库 C 类）；GCC 6.4/宿主 std `-std=c++14` 均不提供；替代：`is_same<A,B>::value` |
| 28–30 | 28–30 | N2 | `neg_is_pod_not_provided.cpp`、`neg_is_literal_type_not_provided.cpp`、`neg_result_of_not_provided.cpp` | C++11/14 标准设施（`is_pod`/`is_literal_type`/`result_of`，[meta.unary.prop]/[meta.trans.other]），库 D 类不提供（C++98 目标）；GCC 6.4 `type_traits:689/:695/:2275-2281` 有、宿主 std C++14 有；替代：`is_trivial && is_standard_layout` / `__is_literal_type` / `decltype` 或 SFINAE 推导 |
| 31–33 | 31–33 | N2 | `neg_has_trivial_default_constructor_not_provided.cpp`、`neg_has_trivial_copy_constructor_not_provided.cpp`、`neg_has_trivial_copy_assign_not_provided.cpp` | C++11 遗留 trait 族（C++14 标准标记 deprecated，由 `is_trivially_*` 取代），库 D 类不提供；GCC 6.4 `type_traits:1448-1463` 有、宿主 std C++14 有；替代：`is_trivially_default_constructible` / `is_trivially_copy_constructible` / `is_trivially_copy_assignable` |
| 34 | 34 | N1 | `neg_enable_if_false_has_no_type.cpp` | `enable_if<false,T>` 按 [meta.trans.other]/[meta.enable] 无 `::type`（A/B 语义，A 类等价面）；GCC 6.4 `type_traits:2165-2171` 主模板空、宿主 std 同 |
| 35 | 35 | N1 | `neg_common_type_no_common_type.cpp` | `common_type<int, void*>` 无公共类型 → 无 `::type`（[meta.trans.other]；LWG 2141 SFINAE 友好）；GCC 6.4 `type_traits:2189-2247` SFINAE 实现无 `type`、宿主 std 报 `no type named .type.`；本库为硬错误（§7 #8 B 边界），负向只锁“无 `type`/使用失败”的可观察结果（NEG-EXPECT 含本库诊断措辞） |
| 36 | 36 | N2 | `neg_common_type_nine_arguments.cpp` | C++98 无变参模板 → `common_type` 0~8 元定长（B36；§7 #8），9 元超上限；替代：嵌套 `common_type<common_type<A,B>::type, C>`；GCC 6.4 变参 1..8 元以上均可用 |
| 37 | 37 | N2 | `neg_aligned_union_nine_arguments.cpp` | 同上：`aligned_union` 0~8 元定长（B36），9 元超上限；替代：嵌套 `aligned_union<Len, aligned_union<0, A, B>::type, C>` |
| 38 | 38 | N1 | `neg_make_signed_bool_rejected.cpp` | `make_signed<bool>` 被标准排除（[meta.trans.other]：T 为整型/枚举且非 bool）；GCC 6.4 `type_traits:1939` 显式特化声明不定义（`::type` 报 incomplete）、宿主 std 同拒 |
| 39 | 39 | N1 | `neg_make_unsigned_bool_rejected.cpp` | 同上：GCC 6.4 `type_traits:1835` 显式特化声明不定义；宿主 std 同拒 |
| 40 | 40 | N1 | `neg_underlying_type_non_enum_rejected.cpp` | `underlying_type<T>` 要求 T 为枚举（[meta.trans.other]）；GCC 6.4 `type_traits:2254` `__underlying_type(_Tp)` 内建对非枚举报错、宿主 std 同；B34 边界（无内建时不提供 `::type`，非枚举在探针下不可实例化） |
| 41 | 41 | N1 | `neg_alignment_of_void_rejected.cpp` | `alignment_of<void>` 违反 [meta.unary.prop]（T 须完整类型/数组；void 不满足）；宿主 std（g++15/clang++22，`-std=c++14`）硬错误（1.1.8 探针实测）、GCC 6.4 `type_traits:1477-1479` 为 `__alignof__(_Tp)`；本库 B33 显式拒绝 |
| 42 | 42 | N1 | `neg_aligned_storage_bad_alignment.cpp` | `aligned_storage<1, 3>` 的 `Align` 非合法对齐值（[meta.trans.other]：Align 须为某类型的 alignof；3 非 2 的幂）；GCC 6.4 `type_traits:2052-2060` 与宿主 std 均拒绝；B31 边界（非法对齐显式拒绝） |
| 43 | 43 | N2 | `neg_aligned_storage_over_bucket.cpp` | `aligned_storage<1, 512>`：C++14 合法对齐（`alignas(512)` 类型合法），但本库对齐桶限 1..256（B31）；GCC 6.4 `type_traits:2052-2060` 任意 2^k 对齐；替代：`alignas(512) unsigned char buf[N]` 手工存储或 ≤256 桶 |
| 44 | 46 | N1 | `neg_void_t_not_provided.cpp` | `void_t` 为 C++17 设施（CWG 1558 DR；C++14 标准不要求，C 类 C28）；GCC 6.4 C++14 档无公开 `std::void_t`（仅内部 `__void_t`）；替代：自实现 `make_void<T...>` 或 `detail` 内部 `__void_t`（非公开） |
| 45 | 47 | N1 | `neg_cxx14_final_class_inheritance_rejected.cpp` | C++14 [class.derived]：`final` 类不可作基类；GCC 6.4 与宿主 std（`-std=c++14`）同拒；C++98 无 `final` 语法（§7 #18） |
| 46 | 48 | N1 | `neg_cxx14_override_wrong_signature.cpp` | C++14 [class.virtual]/[dcl.fct.spec]：`override` 须匹配被覆盖虚函数签名；缺 `const` 即 ill-formed；GCC 6.4/宿主 std 同（C++98 无 `override` 关键字） |
| 47 | 49 | N1 | `neg_cxx14_override_not_virtual.cpp` | C++14 [class.virtual]：`override` 覆盖非虚成员 ill-formed；GCC 6.4/宿主 std 同 |
| 48 | 50 | N2 | `neg_cxx14_is_final_not_provided.cpp` | C++14 标准 trait `is_final`（C25），库 C++98 目标不提供（含 C++14 档）；GCC 6.4 `type_traits:713-716` 有、宿主 std 有；替代：`__is_final` 内建/派生探针 |
| 49 | 51 | N1 | `neg_cxx14_aligned_storage_zero_length.cpp` | C++14 [meta.trans.other]：`aligned_storage<Len, Align>` 的 `Len` shall be nonzero；GCC 6.4 以零长数组扩展实现（严格档 `-pedantic-errors` 同拒）、宿主 std 严格档拒；本库显式拒绝（B31） |
| 50 | 52 | N1 | `neg_cxx14_aligned_union_zero_arguments.cpp` | C++14 [meta.trans.other]：`aligned_union` 至少一个类型；GCC 6.4 `type_traits:2093` `static_assert(sizeof...(_Types) != 0, "At least one type is required")`、宿主 std 同拒；本库拒绝（B32） |
| 51 | 53 | N2 | `neg_cxx14_aligned_storage_over_256_align.cpp` | C++14 合法 over-aligned（`alignas(512)`）但本库对齐桶限 1..256（B31）；GCC 6.4 任意对齐、宿主 std 支持；替代：手工 `alignas(512)` 存储或 ≤256 桶 |
| 52 | 54 | N2 | `neg_cxx14_aligned_union_over_256_align.cpp` | 同上：`aligned_union` 的 over-aligned 实参受 256 桶约束（B32/B31）；替代：手工存储/嵌套 ≤256 桶 |
| 53 | 55 | N1 | `neg_cxx14_alignment_of_void_rejected.cpp` | 同原 #41：`alignment_of<void>` 违 [meta.unary.prop]（B33）；宿主 std 硬错误、GCC 6.4 `__alignof__` 语义 |
| 54 | 56 | N1 | `neg_cxx14_integral_constant_value_read_only.cpp` | `integral_constant<...>::value` 为 `static constexpr` 只读静态成员（A31；[meta.help]；GCC 6.4 `type_traits:69-88`），赋值 ill-formed；宿主 std 同拒 |
| 55 | 57 | N1 | `neg_cxx14_aligned_union_alignment_value_read_only.cpp` | `aligned_union<...>::alignment_value` 为只读 `static const` 成员（B32/B39；GCC 6.4 `type_traits:2100` `static const size_t alignment_value`），赋值 ill-formed；宿主 std 同拒 |
| 56 | 58 | N1 | `neg_cxx14_is_aggregate_not_provided.cpp` | `is_aggregate` 为 C++17 设施（C29；C++14 无此名）；GCC 6.4 C++14 档不提供、宿主 std `-std=c++14` 不提供；替代：`__is_aggregate` 内建（GCC/Clang，C++17 档）或 C++17 编译器 |

### 16.3 删除清单（N3 2 条）

| 原 # | 用例文件（已删除） | 旧锁定内容 | 删除理由 |
|---|---|---|---|
| 44 | `neg_aligned_union_size_value_not_exported.cpp` | 1.0.3 公开面收缩：`aligned_union` 内部尺寸成员（`_M_size_value`）不公开 | 内部名/实现细节，非标准成员名、非 C++14 属性；公开面仅 `type`/`alignment_value` 的事实保留在 §7 1.0.3 节与 §1 B32；属 N3「内部名 + 实现细节」（与 container 1.1.11 删除 `neg_container_adaptor_detail_not_exported`/`neg_container_protected_impl_access`、concurrency 删除 `neg_execute_native_thread_routine_not_exported` 同类） |
| 45 | `neg_constructible_probes_not_exported.cpp` | 1.0.3 公开面收缩：`constructible1_expr_id` 等 5 个构造/转换 SFINAE 内部探针不在 `cxx14::` 公开 | 内部探针名（`detail::type_traits` 命名空间），非标准名、非 C++14 属性；公开面收缩事实保留 §7 1.0.3 节；属 N3 |

> 删除不影响公开契约面：`_t`/`is_null_pointer`/`is_final` 等 C/D 类负向全部保留；公开面收缩事实继续由 §7 1.0.3 节与 §1 B32 记录。删除后内部名不再被负向锁定，属测试层覆盖退让（非公开接口回退），已在 §16.5 登记。

### 16.4 实测与对账（2026-12-24，工作区 `ver1111/integration` @ `40de7fe5`；含其他 worker 并发改动）

- 目录计数：`tests/negative/type_traits/` 58 → **56 个 `.cpp`**（`NEG-STD: c++14` 12 条不变；`NEG-STD: c++98` 44 条 = 56−12）。
- 负向 runner（g++ 15.2.0）：`python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` → **56 项，FAIL 0 项**。
- 负向 runner（clang++ 22.1.2）：`--cxx clang++` → **56 项，FAIL 0 项**。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module type_traits` → 5 项 PASS（A/B 接口契约行 93 条；契约标记 261 个/27 个文件）。
- 纯净度：`python3 tools/test_purity.py --repo . --module type_traits --gate` → 16 项，FAIL 0 项。
- 包含粒度：`python3 tools/check_test_includes.py --repo .` → 1627 条 cxx14 include，PASS（0 条细粒度/detail include）。
- 许可证头：`python3 tools/check_license_headers.py` → total=1303 bad=0。
- `git diff --check` 通过；库源码（`include/cxx14/type_traits/**`）与正测 0 改动（`git status` 仅契约 + 2 个负向删除）。
- 未执行：未重跑 CMake/ctest 正测（本模块未改库源码、未改正测、未改 CMake 注册；负向用例改动只影响负向 runner）；未跑六机/八配置；未重跑 1.1.10 C++14 正测（无回归面）。

### 16.5 新发现 / 遗留问题

- **新增 N3 为零**：除上述 2 条 1.0.3 内部名负向外，其余 56 条均能归入 N1（C++14 标准禁止或 C++17 设施未提供）或 N2（C++98 语言边界 / C++11+ 标准设施不提供 / 文档化 B 实现边界），未发现“锁定本应支持的 C++14 合法接口”的其它负向，故无新增 R 类行、无新增接口缺口。
- **测试覆盖退让登记**：删除 2 条负向后，内部名 `_M_size_value` 与 detail 探针不再由负向用例锁定（R14 本禁测试引用 detail）；公开面收缩事实仍记于 §7 1.0.3 与 §1 B32。建议后续轮次由公开面契约行 + 正测承担，不再以负向锁内部名。
- **N2 边界维护**：`_t` 别名（23 条）与 C++11+ 标准设施（`is_null_pointer`/`is_final`/`is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` 族）仍为 C++98 目标的 C/D 类边界，其替代写法已写入 §16.2；若未来引入 C++11+ 专属目标模式，需重新评估这些负向。
- **历史报告不回改**：`docs/验证/1.1.8/type_traits.md`、`1.1.9/type_traits.md`、`1.1.10/type_traits.md` 等历史快照中的旧编号/旧文件名/旧计数（55/57/58 条）保留为当时事实；本契约 §0/§3/§6/§7/§12–§15 的 §3 引用已按新编号同步并标“原 #NN”。
