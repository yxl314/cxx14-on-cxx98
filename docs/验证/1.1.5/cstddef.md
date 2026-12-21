# cstddef 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 值 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 · noexcept / throw / 异常规范 |
| 基线 / 集成 | 基线 `84acc17ae`；最终态为主仓 `ver115/integration`（库侧无改动；`CXX14_DETAIL_NOEXCEPT` 统一 `c35c77914` 不涉及本模块；铁面测试整改 `dd94bbb2b` / `ver115/iron-g1`） |
| 审计对象 | `include/cxx14/cstddef.hpp`（52 行）、`include/cxx14/detail/platform/compiler/stddef.hpp`（72 行）；**0 处异常规范声明** |
| 参考面 | C++14 [cstddef.syn]（N4140）、宿主 `std::max_align_t`/`offsetof`/`NULL`、`third_party/gcc-6.4`（GCC 6.4 `<cstddef>` 经 `<stddef.h>`）、g++ 13.3.0 / clang++ 18.1.3 |
| 公开面 | 1 个聚合 POD：`cxx14::max_align_t`（4 个公开标量成员：`long double`、platform `long_long`、`void*`、函数指针）；2 个标量别名 `cxx14::size_t`/`cxx14::ptrdiff_t`（`using ::std::size_t`/`::std::ptrdiff_t`，同型转发）；`offsetof`/`NULL` 宿主 C 宏透传；**无用户声明函数**；`nullptr_t`/`byte` 不提供（C 类） |
| 本机 | g++ 13.3.0（Ubuntu 13.3.0-6ubuntu2~24.04.2）、clang++ 18.1.3（aarch64） |
| 探针 / 构建 | `/home/honor/桌面/tmp/cxx14-115-probes/cstddef/` · `/home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}` |
| 结论 | **P0 = 0（无修复、不修改任何公开头/平台头）**；P1/B = 4 类登记（B-1…B-4）；P2 = 5（测试补齐/旧机兼容/整改/文档）；**标准未规定 / 契约选择登记**见 §4.3 |

## 1. 审计口径与 P 级判定

- 依据 `docs/1.1.5计划书.md`：P0 = 标准/GCC 6.4 无条件 `noexcept` 缺失、可抛面误标、`noexcept(expr)`/`is_nothrow_*` 与 std 不一致、`throw()` 体内有可抛调用；P1/B = C++98 载体/实现定义边界登记；P2 = 测试补齐、旧机测试侧兼容、文档同步。参考以 C++14 标准 + GCC 6.4 为准。
- **异常规范载体盘点**：`cstddef.hpp` + `stddef.hpp` 中 `throw` / `noexcept` / `try` / `catch` **0 命中**；`CXX14_DETAIL_NOEXCEPT` 0 处。cstddef 无类外函数声明、无 `noexcept(false)` 析构、无 `=delete` 成员、无用户声明构造函数/赋值/析构 → 无「可抛却写 `throw()`」对象，也无「应 `noexcept` 而缺失」声明可修。
- `cxx14::max_align_t` 的默认/拷贝/移动构造、拷贝/移动赋值、析构全部隐式、平凡、`noexcept(true)`；聚合初始化/值初始化不抛。`size_t`/`ptrdiff_t` 是标量别名。`offsetof`/`NULL` 为宿主宏。
- **源码范围**：`cstddef.hpp`、`stddef.hpp` 相对基线 `84acc17ae` **0 改动**（`git diff 84acc17ae..HEAD -- include/cxx14/cstddef.hpp .../stddef.hpp` 为空）。`stddef.hpp` 的 `max_align_t` 对齐/布局为 1.1.4 既有实现（B13）：GNU/Clang 用无参 `__attribute__((aligned))`，MSVC 用成员自然 ABI 最大对齐；与异常规范正交，本轮不改。

## 2. C++14 规范清单与对拍结果

### 2.1 公开面与异常规范

| 公开实体 | 形态 | 用户声明异常规范 | C++14 语义 | 等级 |
|---|---|---|---|---|
| `cxx14::max_align_t` | 4 公开标量成员的聚合；隐式特殊成员；可为基类 | 无（无用户声明函数） | 默认/拷贝/移动构造、拷贝/移动赋值、析构全隐式平凡、`noexcept(true)`；聚合初始化/值初始化不抛 | A |
| `cxx14::size_t` / `cxx14::ptrdiff_t` | `using ::std::size_t` / `::std::ptrdiff_t`（与宿主同型） | 无（标量） | 标量类型，平凡；四类构造/赋值/析构不抛 | A |
| `cxx14::nullptr_t` | **不提供**（C 类政策，C++14 `std::nullptr_t` 由 std 提供） | — | 负向用例锁定不可见 | C |
| `cxx14::byte` | **不提供**（C++17 设施，超出 C++14 目标） | — | 负向用例锁定不可见 | C |
| `offsetof` / `NULL` | 宿主 C 头宏透传 | 无（宏） | 与宿主 std 宏同源 | A |

> cstddef 无类外函数声明，无 `throw()` 动态异常规范、无 `noexcept(false)` 析构、无重载运算符/分配器/交换函数可审；这些形态归 `type_traits` 与其它模块（§7）。

### 2.2 C++14 标准模式对拍（`tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp`，431 行；4 TEST / 31 EXPECT / **85 `static_assert`**）

- 只经公开头 `<cxx14/cstddef.hpp>` + `<cxx14/type_traits/type_traits.hpp>` + std 头（`<cstddef>`/`<type_traits>`）+ gtest；`-std=c++14`；无平台/编译器/标准 `#if`、无能力分档宏、无 `tests/support` 依赖。
- TEST：`CstddefCxx14A5.NothrowSpecsOfMaxAlignMatchStd`、`AggregateConstructionAssignmentAndDestroyAreNoexcept`、`CvArrayReferencePointerFormsFollowStd`、`SizeAndPtrdiffAliasesAreScalarNothrow`。
- 85 `static_assert` 覆盖：`std::is_same<cxx14::size_t, std::size_t>`/`ptrdiff_t` 同型；`max_align_t` 的 6 个 `std::is_nothrow_*` 族（默认/拷贝/移动构造、拷贝/移动赋值、析构）与 `cxx14` 侧逐值对拍（全 1）；`<M, const M&>`/`<M, M>`/`<M, M&>`/`<M, int>`/`<M, long double>`/`<M, long double, long long, void*, fnptr>` 等可构造性与 nothrow 对拍（聚合括号构造 `int`/`long double` 为 0，与 std 一致）；`is_nothrow_assignable<M&, const M&>`/`<M&, M&>`/`<M&, M>` 为 1、`<M&, int>` 为 0、`<M, const M&>` 为 1；数组/cv/引用/指针/函数指针形态 `is_nothrow_destructible` 对拍；`size_t`/`ptrdiff_t` 标量 6 族 nothrow 对拍；`noexcept(M{})`、`noexcept(M())`、`noexcept(M{1.0L, 2LL, nullptr, nullptr})`、`noexcept(M(declval<const M&>()))`、`noexcept(declval<M&>() = declval<const M&>())`、`noexcept(declval<M&>().~M())` 等表达式；`constexpr M empty = {}; constexpr M full = {…};` 聚合 constexpr 初始化；`alignof(M) >= alignof(long double/long long/void*/fnptr/std::max_align_t)` 与运行期地址对齐。
- 31 运行期 `EXPECT`：`M{}`/`M()`/拷贝构造/赋值/析构 `EXPECT_NO_THROW` 与 `noexcept` 表达式一致（`EXPECT_TRUE(noexcept(...))`）；`max_align_t` 地址/元素对齐、`long double` placement new；标量别名值语义。

### 2.3 C++98 单测（6 测试 TU + 2 辅助 TU + 1 支持头；34 TEST / 237 EXPECT / 0 `static_assert`）

| 文件 | 行数 | TEST | EXPECT | 覆盖要点 |
|---|---|---|---|---|
| `tests/unit/cxx14/cstddef_const_test.cpp` | 256 | 6 | 46 | 宿主同型 + cv 身份、const/volatile 可用性、POD/const 可用、对齐 ≥ 每个标量、堆对象地址 ABI 对齐、const 限定结构体 `offsetof` |
| `tests/unit/cxx14/cstddef_implicit_test.cpp` | 228 | 5 | 42 | 尺寸类型隐式整型转换、`max_align_t` 无隐式转换、聚合初始化形态、null/零指针转换、`offsetof` 结果隐式转换 |
| `tests/unit/cxx14/cstddef_nothrow_test.cpp` | 140 | 5 | 36 | `max_align_t` 默认/拷贝/移动构造、拷贝/移动赋值、析构 nothrow 族为真；`<M,const M&>`/`<M,M>` 可构造且不抛，`<M,int>`/`<M,long double>` 为 0；**nothrow 声称 ⇒ 可用性**不变量；标量别名 nothrow 族；运行期可用性（`EXPECT_NO_THROW`） |
| `tests/unit/cxx14/cstddef_ref_test.cpp` | 224 | 9 | 48 | `size_t`/`ptrdiff_t` 宿主同型与引用绑定、值类别实参、`ptrdiff_t` 引用/值类别、`max_align_t` 引用绑定/聚合与指针形态、`offsetof` 结果值类别、cv 引用绑定、引用尺寸性质 |
| `tests/unit/cxx14/cstddef_special_members_test.cpp` | 247 | 5 | 49 | 尺寸类型平凡值类型；`max_align_t` 隐式平凡特殊成员；聚合与公开成员（全成员 `{0,0,0,0}`）；无 delete/私有特殊成员；`offsetof`/`NULL` 转发 |
| `tests/unit/cxx14/cstddef_test.cpp` | 134 | 4 | 16 | `SizeAndDifferenceTypesMatchHost`、`MaxAlignTypeHasGreatestScalarAlignment`、`OffsetofIsForwardedFromHost`、`CoexistsWithHostCstddefHeaderInBothOrders` |
| `cstddef_test_host_first.cpp` / `cstddef_test_lib_first.cpp` + `support_cstddef.hpp` | 38 / 46 / 头 | — | — | `<stddef.h> → <cxx14/cstddef.hpp>` 与反向 include 顺序的辅助 TU probe（编译期证据） |

- 全部 cstddef 单测无 `std::` 对拍断言（`tests/unit/cxx14/cstddef_*` 断言只用 `cxx14::`/宿主标量；std 同型/对拍集中在 C++14 TU）；辅助 TU 仅声明/定义 probe 函数，不依赖 `tests/support` 旧 helper。
- `MaxAlignAggregateInitializationForms` / `MaxAlignIsAggregateWithPublicMembers`：值初始化用 `MaxAlign()`（等价空花括号零初始化；旧 GCC 对 `{}` 触发 `-Wmissing-field-initializers`）与全成员 `{0, 0, 0, 0}` 聚合初始化；数组 `MaxAlign array_of[2] = {};` 保留（数组成员的聚合初始化不受该旧告警影响）。
- `MaxAlignObjectAddressSatisfiesAbiAlignment` 用堆数组 `new cxx14::max_align_t[2]` + `offsetof` 对齐取模 + placement new `long double` 验证地址对齐；`static const` 数组同样验证；注释说明「部分 32 位 ABI 下局部数组栈对齐可能弱于对象对齐（宿主 ABI 限制，非库缺陷；静态存储与堆分配仍按对象对齐），故用堆存储验证」。
- 旧 GCC 兼容（测试侧）：`cstddef_implicit_test.cpp` 的 `{}` 值初始化改 `MaxAlign()`（随 legacy 兼容修复合入）；`cstddef_const_test.cpp` 的 `std::size_t` 同型断言迁 cxx14 TU、单测统一 `cxx14::size_t`/`::size_t`；`cstddef_ref_test.cpp` 的 `std::size_t`/`std::ptrdiff_t` 改 `cxx14::` 别名；`cstddef_special_members_test.cpp`/`cstddef_test.cpp` 去 `std::size_t` 身份断言改直接断言；无 `#if`/平台宏/能力档。

### 2.4 负向（C 类政策）

`tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp`（18 行）、`neg_cstddef_byte_not_exported.cpp`（17 行）：`cxx14::nullptr_t` 与 `cxx14::byte` 必须编译失败（NEG-EXPECT 命中未声明/非成员诊断，NEG-LINE 同源）；1.1.5 验证轮 cxx14 负向 8/8 PASS。

## 3. P0 判定：0 项（无修复）

- **异常规范载体**：cstddef 公开面无用户声明函数，无 `noexcept`/`throw()` 声明与实现不一致对象；`max_align_t` 隐式特殊成员全平凡 `noexcept(true)`。
- **trait 声称 nothrow ⇒ 可用且不抛**：`is_nothrow_*` 公开 trait 均与可用性族取交（`is_nothrow_default_constructible = is_default_constructible && …` 等，源码审查）；`NothrowClaimsImplyUsability` 锁定；C++14 对拍 85 `static_assert` + 31 运行期断言无假阳性。
- **移动/析构**：隐式移动=拷贝（平凡），`is_nothrow_move_*` 直接对拍为 1；C++98 档 move=copy 语义等价（契约 B12/B21）；析构 `noexcept(true)`。
- **`throw()` 边界**：无 `throw()` 函数声明（宿主头仅宏/typedef/聚合）；不存在 `throw()` 内可抛调用。
- 结论：cstddef **无 P0**；不修改任何公开头/平台头（源码 0 改动）。

## 4. P1 / B 登记边界与「标准未规定 / 契约选择」

### 4.1 P1 / B（登记，不改）

| 编号 | 边界 | 最终态说明 |
|---|---|---|
| **B-1** | type_traits 的 nothrow 近似档 | **type_traits 1.1.5 P0 已在主仓修复**：新增 `CXX14_TT_NOTHROW_EXPR_PROBE`（`type_traits.hpp` L84–86 附近）用 `noexcept(T(declval<Args>()...))`/`noexcept(declval<T>() = declval<U>())` 精确判定；GCC 5–12 C++11+ 档 nothrow 对拍误差 168→9/0。剩余 B-1（C++98/CLASSIC `is_nothrow_destructible` 以 `__has_trivial_destructor` 近似，非平凡 `throw()` 析构判假）、B-2（GCC 5–9 多实参 `is_constructible` 假阴性）、B-3（GCC 4.4–4.9 无表达式 SFINAE）、B-4（C++98 `is_nothrow_assignable` 恒假）归 `type_traits` 报告 §5；**cstddef 测试不再以能力分档/条件守卫规避**，C++98 单测只锁跨档稳定值（正值为真；不锁不可靠近似值），C++14 TU 直接 `static_assert` 对拍 |
| **B-2** | `max_align_t` 布局与标准库实现定义 | 4 个公开标量成员（`long double`/`long long`/`void*`/函数指针），本机 `sizeof=48`、4 成员 vs 宿主 `std::max_align_t` 2 成员、`sizeof=32`，`alignof` 均 16；对齐口径 GNU/Clang `__attribute__((aligned))`（i386=16、x86_64=16、macOS arm64=16），MSVC 自然 ABI（x86=8、x64=8，与 MSVC `std::max_align_t` 一致）。实现定义布局，**不抛语义不受影响**；测试不比较 `sizeof`/成员数/成员序，只比较对齐（`alignof(M) >= alignof(std::max_align_t)` 与标量）、同型别名与 nothrow 语义 |
| **B-3** | C++98 无 `noexcept` 关键字/表达式/`constexpr` | C++98 档写 `is_nothrow_*`/可用性/运行期 `EXPECT_NO_THROW` 与跨档稳定值；`noexcept(...)` 表达式与 `constexpr` 对象只在 C++14 TU 对拍（C++98 语言级边界，非库分档）；C++98 析构保守近似归 type_traits B-1 |
| **B-4** | `constexpr` 聚合对象仅在 C++14 可写 | C++98 无 `constexpr`（语言级）；C++98 单测对应项为运行期聚合初始化/值初始化/拷贝/赋值/析构；C++14 TU 用 `constexpr M empty = {}; constexpr M full = {…};` 与 `static_assert` 锁定 |
| **C-1** | `cxx14::nullptr_t` 不提供 | 1.1.4 既有 C 类政策（契约 #20）；C++11+ 标准模式由宿主 `std::nullptr_t` 提供 `nullptr` 语义不受影响；负向用例固化 |
| **C-2** | `cxx14::byte` 不提供 | C++17 设施，超出 C++14 目标；负向用例固化 |

### 4.2 P2

| 编号 | 内容 | 状态 |
|---|---|---|
| P2-1 | 1.1.4 未成组锁定 `max_align_t` nothrow 族/`noexcept(...)`/`constexpr` 聚合/标量别名/`nullptr_t`/`byte` 不可导出 | 已做：新增 `cstddef_nothrow_test.cpp`（5 TEST）、`cstddef_cxx14_a5_nothrow_test.cpp`（4 TEST）、2 负向 |
| P2-2 | 旧机跨编译器测试侧兼容（空聚合初始化 `-Wmissing-field-initializers`、`std::size_t`/`std::ptrdiff_t` 同型断言、能力分档/条件守卫） | 已做：`MaxAlign()` 值初始化替代空花括号（数组 `= {}` 保留）、std 同型/对拍迁 cxx14 TU、单测直接断言；C++14 TU 自包含 |
| P2-3 | 异常规范对拍补齐（C++14 TU 85 `static_assert`） | 已做 |
| P2-4 | 文档同步 | `docs/test-contract/cxx14.md` 行 19 与计数同步归契约 owner；本报告按最终态重写；`tests/cxx14/README.md` 已由 gate owner 更新 |
| P2-5 | `max_align_t` 局部数组 ABI 对齐证据 | 测试改堆数组 + `static const` 数组；注释登记 ABI 限制（§4.3） |

### 4.3 标准未规定 / 契约选择登记

| 项 | 标准状态（C++14） | 本库选择 / 依据 |
|---|---|---|
| `max_align_t` 成员数、成员序、`sizeof` | 实现定义（[cstddef.syn] 只要求「POD 类型，对齐不弱于任何标量」） | 4 公开标量成员固定为 `long double`/`long long`/`void*`/函数指针；测试不锁 `sizeof`/成员数与 std 相同，只锁 `alignof(M) >= alignof(std::max_align_t)`、≥ 各标量对齐、`is_trivially_*`/聚合性与 nothrow 语义（B-2） |
| `max_align_t` 对齐取值 | 实现定义（i386 下 `long long`/`double` ABI 布局对齐 4 而 preferred 8；std 取最大对齐） | GNU/Clang 无参 `__attribute__((aligned))`（i386/x86_64/macOS arm64 实测 16；过对齐对 POD 载体会安全）；MSVC 自然 ABI（x86=8/x64=8，与 MSVC `std::max_align_t` 一致）；`CXX14_COMPILER_MSVC` 平台归一化选择，业务头不吃平台分支 |
| `max_align_t` 局部数组/栈对象对齐 | 编译器/ABI 保证，标准不额外规定 | 不假设 `max_align_t` 局部数组对齐覆盖对象对齐（部分 32 位 ABI 栈对齐弱于对象对齐）；测试用堆 `new M[2]` 与 `static const` 数组验证 ABI 对齐（`MaxAlignObjectAddressSatisfiesAbiAlignment`）；库本身不提供对齐分配器（C++98） |
| `cxx14::size_t`/`ptrdiff_t` 与 `std::size_t`/`std::ptrdiff_t` 同一类型 | 标准要求 `std::size_t` 为 `<cstddef>` 中实现定义的无符号类型（与 `sizeof` 同宽）；`<cstdint>`/`<cstddef>` 关系由实现定义 | 直接 `using ::std::size_t`/`::std::ptrdiff_t`（非新类型，保证与宿主/容器 `size_type` 可互换）；C++14 TU `std::is_same` 对拍；C++98 单测以 `cxx14::` 侧 cv/可用性/引用绑定锁定，不依赖 std 名称 |
| `offsetof` / `NULL` | `offsetof` 为 C 标准宏（C++14 要求对标准布局类型可用）；`NULL` 由 `<cstddef>` 宿主定义（实现定义空指针常量） | 原样透传宿主宏；C++98 单测与运行期 `offsetof` 验证（含 const 限定结构体/嵌套）；无自造替代实现 |
| `cxx14::nullptr_t` / `cxx14::byte` 不提供 | C++14 `<cstddef>` 提供 `std::nullptr_t`（C++11）；`std::byte` 为 C++17 | C 类政策：C++98 无 `nullptr`/`enum class`，不做语言版本分支/伪模拟；负向用例锁定 `cxx14::` 不可见；标准模式下继续由宿主 `std::` 提供 |
| `max_align_t` C++14 聚合括号多参构造（`M{…}` 多参、`M(...)`） | 聚合初始化只允许花括号列表/值初始化（C++14 无括号聚合初始化） | 与 std 一致：`is_constructible<M, int>`、`<M, long double>`、`<M, long double, long long, void*, fnptr>` 为 0（nothrow 亦 0）；C++98 单测以聚合初始化/值初始化/拷贝构造/赋值/析构锁定可用性，不锁不可用构造 |
| C++98 `noexcept` 不可写 | C++98 无 `noexcept`/`constexpr` 关键字 | C++98 单测不出现 `noexcept`/`constexpr`/`throw()`；不抛语义通过 `cxx14::is_nothrow_*`、可用性、运行期 `EXPECT_NO_THROW` 表达；C++14 TU 用 `noexcept(...)`/`constexpr` 直接对拍（B-3/B-4） |
| 依赖 type_traits 的 nothrow trait 精确性 | 标准不规定实现近似策略；本库旧编译器档存在近似 | type_traits 1.1.5 P0 已合入（`CXX14_TT_NOTHROW_EXPR_PROBE`）；cstddef 测试不写能力分档、不按编译器改断言；本机严格档实跑通过；剩余 type_traits B 类边界归其报告（B-1…B-4） |

## 5. 变更文件

| 文件 | 动作 | 说明 |
|---|---|---|
| `tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp` | 新增/重写 | C++14 标准模式异常规范对拍（431 行；4 TEST / 31 EXPECT / 85 `static_assert`）；自包含公开头 + std 对拍，无旧门禁/能力分档/`tests/support` 依赖 |
| `tests/unit/cxx14/cstddef_nothrow_test.cpp` | 新增 | 纯 C++98 回归（140 行；5 TEST / 36 EXPECT）：nothrow 族、可构造性边界、声称⇒可用性、标量族、运行期可用性 |
| `tests/unit/cxx14/cstddef_const_test.cpp`、`cstddef_ref_test.cpp`、`cstddef_special_members_test.cpp`、`cstddef_test.cpp`、`cstddef_implicit_test.cpp`、`support_cstddef.hpp` | 修改 | 铁面整改/旧机兼容：删 `CXX14_STD14_*`/`CXX14_TEST_*` 宏与旧 support include、`#if`；std 同型对拍迁 cxx14 TU，单测改 `cxx14::size_t` 直接断言；空聚合初始化改 `MaxAlign()`（数组 `= {}` 保留）；`support_cstddef.hpp` guard 改 `CXX14_TESTS_*` |
| `tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp`、`neg_cstddef_byte_not_exported.cpp` | 新增 | C 类负向：`cxx14::nullptr_t`/`cxx14::byte` 不可导出 |
| `docs/验证/1.1.5/cstddef.md` | 重写 | 本报告（最终态口径 + 标准未规定/契约选择登记） |

未改：`include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`（0 改动）、`tests/CMakeLists.txt`、`docs/test-contract/**`、其它模块。`cstddef_test_host_first.cpp`/`cstddef_test_lib_first.cpp` 保持不变（既有 include 顺序 probe）。

## 6. 验证命令与结果（本机 Ubuntu aarch64，g++ 13.3.0，clang++ 18.1.3，串行 `-j2`）

```bash
# G1 严格档（45 文件 × g++/clang++ × c++98/c++14）：0 fail（见 atomic.md §7 同轮记录）
bash /home/honor/桌面/tmp/cxx14-iron-probes/g1/g1_strict_all.sh
# 构建 + ctest（build 目录 /home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}）
ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-builds/g1-gcc \
      -R "^cxx14_test_(unit_cxx14_cstddef_|cxx14_cstddef_)" -j2   # 7 项：6 unit + 1 cxx14
# 负向（既有回归；本轮文档清理未复跑）
python3 tools/run_negative_tests.py --module cxx14                 # 8/8 PASS（含 cstddef 2 项）
```

| 结果 | 值 |
|---|---|
| ctest（cstddef 范围） | **7/7 PASS**（6 unit + 1 cxx14），g++ 与 clang++ 各一轮；G1 合计 **41/41 PASS** |
| 严格档 | 45 个 G1 测试文件 g++/clang++ 0 fail（cstddef 7 TU 均 0 告警） |
| 负向 | cxx14 负向 8/8 PASS（含 `neg_cstddef_nullptr_t_not_exported.cpp`、`neg_cstddef_byte_not_exported.cpp`；1.1.5 验证轮记录，本轮未改负向） |
| 闸门 | `test_purity.py` G1 范围 0 违规；`check_test_includes.py` PASS；`check_license_headers.py` bad=0 |
| 全量 327 | 按任务要求**未跑**；只做本模块相关构建/探针 |

## 7. 跨模块发现 / 风险 / 交接

1. **type_traits 依赖（已闭环）**：type_traits 1.1.5 P0（GCC 5–12 nothrow 精确化）合入主仓后，cstddef 的 C++14 TU 不再需要能力分档；剩余 B-1…B-4 近似档只在 `type_traits` 契约登记，cstddef 测试不锁不可靠正值、不在源文件分档。
2. **ABI 风险**：`max_align_t` 的栈数组对齐在部分 32 位 ABI 弱于对象对齐，属编译器/ABI 限制（非库缺陷）；需要最严标量首选对齐的调用方应使用 `cxx14::alignment_of`；测试以堆/静态存储验证，避免把 ABI 限制误判为库缺陷。
3. **C++14 测试矩阵**：`tests/cxx14/cstddef/` 只在支持 `-std=c++14` 的编译器注册；GCC 4.4/Clang 3.4 不注册，不新增旧机构建失败；C++14 TU 仅经公开头 + std 对拍，五机同源同断言（健康矩阵归总验证轮）。
4. **负向与契约**：`cxx14::nullptr_t`/`byte` 的来源是 1.1.4 C 类政策，非本轮新增；`docs/test-contract/cxx14.md` 行 19 与计数同步归契约 owner。
5. **1.1.6 交接**：cstddef 异常规范面为 **N/A 闭环**（无用户声明函数）；若后续引入类外函数/分配器/重载运算符，需重审 `noexcept` 面并更新 C++14 对拍与 C++98 回归；`max_align_t` 布局/对齐为 B-2 登记项，任何布局调整需同步 `alignof` 对拍与 ABI 测试。
