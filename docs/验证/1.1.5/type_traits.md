# type_traits 模块 · 1.1.5 属性审计报告（noexcept / throw() / is_nothrow_* 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报、`is_nothrow_*` 精确性）** |
| 模块 | `include/cxx14/type_traits/type_traits.hpp`、`include/cxx14/detail/type_traits/**`、`include/cxx14/detail/platform/compiler/{type_traits_language.hpp,type_traits_probe.hpp,traits.hpp}`（平台探测头只读）；`tests/unit/type_traits/**`、`tests/regression/type_traits/**`、`tests/cxx14/type_traits/**`、本报告 |
| 参考 | C++14 [meta.unary.prop] / [meta.rel] / [except.spec]；**vendored GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6/type_traits` 与 `bits/`，唯一基准）＋宿主 `g++ 13.3.0 -std=c++14` 作为标准库真值第二观察列；编译器 `g++ 13.3.0` / `clang++ 18.1.3` |
| 结论 | **P0（库）= 1 类（已修复）**：GCC 5–12 的 C++11+ 档（有表达式/SFINAE 能力但无 nothrow 内建）`is_nothrow_*` 家族缺精确判定（旧实现仅用经典 `__has_nothrow_*` 近似且 `is_nothrow_assignable` 恒假），修复后 base→fixed：GCC 5–9 档 168→9（余 9 项为 B-2 多参 `is_constructible` 连锁假阴性）、GCC 10–12 档 168→0、GCC 13+/Clang18 内建档 0→0（535 项 C++14 对拍）。**P1/B = 4 类**（B-1…B-4，登记不改，见 §4）＋宿主 std 分裂项 A 组 4 行/B 组 2 行直接断言并登记。**附加库修复（lead，`37bc6e0ad`）**：`is_trivially_constructible` 非类引用目标绑定误判（`trivial_construct_ref_binding<T,A1>`），C 组 11 行 C++14 std 对拍闭环。**P2 = 0 遗留**：测试侧零平台/编译器/配置宏、零能力分档、无 `#if`（include guard 除外）、无跳过/放宽；C++14 std 对拍统一在 `tests/cxx14/type_traits/`（13 TU/35 TEST，含 2,519 行/2,389 条 `STRICT_*` 类类型精确矩阵覆盖 B01–B36）；C++98 unit 只保留可严格判定的基础类型/语言契约断言（14 TEST TU + 1 辅助/97 TEST）。库内无条件不抛声明统一写 `CXX14_DETAIL_NOEXCEPT`（C++98 展开 `throw()`，C++11+/MSVC 展开 `noexcept`；本模块 `type_traits.hpp` 5 处：`declval`/`nothrow_declval` 等，`:2110/:2111/:2114/:3312/:3696`）。 |
| 测试 | `tests/unit/type_traits` **14 TEST TU + 1 辅助 TU（97 TEST，2,343 行；另有 213 行 fixtures 头）**、`tests/regression/type_traits` **2 TU（8 TEST，224 行）**、`tests/cxx14/type_traits` **13 TU（35 TEST，4,398 行；另有 49 行 `support_strict_checks.hpp`）**；模块相关 29 个目标（14+2+13）两编译器全过；负向 `tests/negative/type_traits` **46/46** 通过；测试侧平台/能力/配置宏命中 **0** |
| 验证 | `g++ 13.3.0` / `clang++ 18.1.3`：G6 阶段 94/94（本模块 29/29）；集成最终全量 ctest **374/374**（干净严格档 `-std=c++98` 与 `-std=c++14`（`-pedantic-errors -Wall -Wextra -Werror`））；新铁面门禁 15 项 0 FAIL；`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers` PASS |

## 1. 审计口径与范围

- 判级（`接口属性审查范围.md` §3）：
  - **P0**：C++14 无条件 `noexcept` 缺失/错误导致 `noexcept(expr)`/`is_nothrow_*` 误判；`throw()` 体内可抛；条件 noexcept 被写成 `throw()`；trait 声称 nothrow 而操作可抛。
  - **P1/B**：C++98 能力/载体限制导致的近似或不可表达；跨模块归属；宿主标准库漂移或实现分歧（登记、不伪造）。
  - **P2**：文档、契约与测试同步。
  - **真实性红线**：不得伪标；`throw()` 只用于「体内恒不抛」或「标准明定无条件 noexcept（可抛即 terminate，与 GCC 一致）」；GCC 6.4 无 noexcept 处不标。
- **声明书写口径（最终态）**：库内所有无条件不抛声明统一写 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/detail/platform/compiler/noexcept_spec.hpp`：`_MSC_VER >= 1900` 或 `__cplusplus >= 201103L` 展开 `noexcept`，纯 C++98 展开 `throw()`）；宏只改变拼写、不改变 C++98 函数类型与异常语义（不抛承诺 + 违约 terminate）。测试侧不引用该内部宏，只对公开 API 的 `noexcept(expr)` 做标准对拍/直接断言。
- **范围**：`type_traits.hpp` 的 `is_nothrow_*` 与 `is_trivially_constructible` 等精确路径、`type_traits_probe.hpp` 能力归一化（只读）；测试整改覆盖 `tests/unit/type_traits`、`tests/regression/type_traits`、`tests/cxx14/type_traits`。平台探测头 `CXX14_TT_*` 是库内能力归一化宏，**不出现在测试**；测试侧零平台/编译器/配置宏、零分档分支、零跳过/放宽。
- **测试分层（最终态）**：
  - C++98（`tests/unit/`、`tests/regression/`）：只用公开聚合头 + gtest，只断言 C++98 可严格判定的基础类型（标量/数组/函数/引用/`void`/枚举）与语言契约不变量；不引用 std oracle、不引用任何能力/平台/配置宏、无 `#if`（include guard 除外）。
  - C++14（`tests/cxx14/`）：与宿主 `std::` 严格对拍（`is_*`/`is_nothrow_*`/`is_trivially_*` 等），覆盖类类型精确矩阵（B01–B36）；标准强制项严格 `== std`，标准未规定或宿主实现分歧项改为直接断言并登记（§4）。

## 2. P0-1（库修复）：GCC 5–12 C++11+ 档 `is_nothrow_*` 缺精确判定

**现象（修复前）**

| 编译器档（C++14 对拍，535 项） | base 差异 | fixed 差异 | 剩余构成 |
|---|---|---|---|
| GCC 5–9（CLASSIC 回退档，有 `__is_constructible`/`__is_assignable`，无 `__is_nothrow_constructible`/`__is_nothrow_assignable`，`__has_builtin=0`） | **168** | **9** | 仅 2–8 元 `is_nothrow_constructible<MultiCtor/Multi2, ...>`（B-2 连锁） |
| GCC 10–12（`CONSTRUCTIBLE=1, ASSIGNABLE=1, IS_CONVERTIBLE=0`，仍无 `is_nothrow` 内建） | **168** | **0** | — |
| GCC 13+ / Clang 18（有 `__is_nothrow_*` 内建） | 0 | 0 | — |

base 的 168 项失配全部是假阴性，按 trait 分布：`is_nothrow_assignable` 59、`is_nothrow_constructible` 51（1 元 `T&&`/explicit/move-only 及多参）、`is_nothrow_move_constructible` 28、`is_nothrow_move_assignable` 28、`is_nothrow_copy_constructible` 1、`is_nothrow_default_constructible` 1。

**根因**：GCC 5–12 在 C++11+ 模式下不提供 `__is_nothrow_constructible`/`__is_nothrow_assignable` 内建；旧实现依赖经典 `__has_nothrow_constructor/copy/assign` 近似：
- 1 元 `nothrow_construct1_approx` 只认拷贝形态（`A1 == const T& / T&`），对 `T&&`、显式构造、多参判假；
- 2–8 元 `nothrow_construct_impl_2..8` 恒假；`nothrow_assign_impl` 恒假 ⇒ `is_nothrow_assignable` 恒假、移动/拷贝赋值连带假阴性；
- 0 元 `is_nothrow_default_constructible` 依赖 `__has_nothrow_constructor` 近似，显式构造等可失配。

**修复（`include/cxx14/type_traits/type_traits.hpp`，+205/−9）**：
1. **库内探针归一化**：`CXX14_TT_NOTHROW_EXPR_PROBE`（0/1；`CXX14_TT_EXPR_SFINAE_SAFE && CXX14_TT_CXX11`）：精确覆盖 GCC 5–12 的「C++11+ 且表达式 SFINAE 安全、但无 nothrow 内建」档；内建档（GCC 13+/Clang/MSVC）与纯 C++98/CLASSIC 旧档不进入。
2. 表达式探针：`nothrow_ctor_expr_probe<T, A1..A8>` 以 `noexcept(static_cast<T>(declval<A1>()))` / `noexcept(T(declval<A1>(), ...))`（0–8 元，涵盖 explicit、`T&&`、多参）判定；`nothrow_assign_expr_probe<T,U>` 以 `noexcept(declval<T>() = declval<U>())` 判定；函数模板尾置返回类型 SFINAE 使不可构造/不可赋值/私有/删除/抽象/`void`/数组/函数等形态折叠为 `false_type`，不产生硬错误；支持 `declval` 的 std 对齐形式（`declval`/`nothrow_declval` 声明统一 `CXX14_DETAIL_NOEXCEPT`）。
3. 接线：`nothrow_default_ctor_impl`、`nothrow_copy_ctor_impl<T,true>`、`nothrow_copy_assign_impl<T,true>`、`nothrow_construct1_approx`、`nothrow_construct_impl_0..8`、`nothrow_assign_impl` 在该档改走表达式探针；内建档、CLASSIC 近似档、无右值引用/C++98 档逐字保持原分支。
4. 公开 trait 取交不变：`is_nothrow_constructible<T, Args...> = is_constructible<T, Args...> && nothrow_construct_impl_N<T, Args...>`、`is_nothrow_assignable<T,U> = is_assignable<T,U> && nothrow_assign_impl<T,U>`、`is_nothrow_copy/move_*` 与对应 `is_copy/move_*` 取交——维持「不抛 ⇒ 可用」契约，不引入假阳性（GCC 5–9 的 `is_constructible` 多参保守假连带 nothrow 保守假，B-2）。

**口径依据**：C++14 [meta.unary.prop] `is_nothrow_constructible<T,Args...>` = `is_constructible` 且 `noexcept(T(declval<Args>()...))`；[meta.rel] `is_nothrow_assignable<T,U>` = `is_assignable` 且 `noexcept(declval<T>() = declval<U>())`。表达式探针结果与 GCC 13 内建档（`std` 真值）535/535 一致。

**效果**：上述各编译器档 `noexcept(expr)` 与 `is_nothrow_*` 由近似转为精确；GCC 13+/Clang18、MSVC、C++98/CLASSIC、GCC 4.4–4.9 路径行为不变（0 回归）。`is_nothrow_destructible` 本轮未改（内建档 / C++11 表达式探针 / CLASSIC 近似），C++14 对拍 0 失配。

## 3. 附加库修复（lead，`37bc6e0ad`）：`is_trivially_constructible` 引用目标绑定

- 问题：非类 `T` 的 `is_trivially_constructible<T, A1>` 对引用目标（如 `T = int&`，`A1 = int&`；cv 引用、派生→基引用）误判。
- 修复：`type_traits.hpp` 增加 `trivial_construct_ref_binding<T, A1>`（非类分支按引用绑定判据绑定，`is_reference<T>` 且 `A1` 可绑定到 `T` 时为真）；CSM 类类型与非类形态统一。
- 复验（`tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp` C 组 **11 行** std 对拍，`g++13` 与 `clang18` 的 std 真值一致）：
  - 真值 8 行：`MutableBox&, MutableBox&`、`const MutableBox&, MutableBox&`、`const Base98&, Derived98&`、`Base98&, Derived98&`、`const MutableBox&, const MutableBox&`、`const MutableBox&, MutableBox`、`int&, int&`、`const int&, int&`；
  - 假值 3 行：`int, HasOp`、`const MutableBox&, ConvToBox`、`const MutableBox&, HasOp`。
  - 修复前 12 处偏离 std；修复后全部与 `std` 一致（两编译器）。

## 4. P1 / B 登记（不伪造、不硬错误化）

| 编号 | 形态 | 最终表现 | 依据 / 处置 |
|---|---|---|---|
| B-1 | C++98/CLASSIC 档 `is_nothrow_destructible` 以 `__has_trivial_destructor` 近似 | 非平凡但 `throw()` 析构的成员类（`NxDtorMember`）判 0（C++14 std 为 1；C++98 探针 24 项唯一 1 项差异）；可抛析构成员判 0 与 std 一致 | C++98 无 `noexcept` 表达式探针/`__is_nothrow_destructible`；`__has_trivial_destructor` 只看平凡性，无法识别 `throw()` 析构；无假阳性，登记不改 |
| B-2 | GCC 5–9 多实参 `is_nothrow_constructible` 保守假阴性 | 535 项矩阵剩 9 项：`MultiCtor` 2–8 元全假（8）+ `Multi2` 2 元（1）；GCC 10–12 起为 0 | GCC 5–9 `is_constructible` 2–8 元无内建恒假（1.1.3 已登记）；公开 trait 取交连带保守假；若精确化需同步扩 `is_constructible` 多参探针（超出本轮 nothrow 主题） |
| B-3 | GCC 4.4–4.9 无表达式 SFINAE 仍走旧近似 | 行为与 base 一致（`CXX14_TT_NOTHROW_EXPR_PROBE=0`，不进新档）；旧近似不退化 | 语言/前端能力边界（1.1.3/1.1.4 登记）；原「三机/九机模拟档」历史过程已废止（§8） |
| B-4 | C++98 模式 `is_nothrow_assignable` 恒假、非拷贝形态 `is_nothrow_constructible` 假阴性 | 与 base 一致（`CXX14_TT_NOTHROW_EXPR_PROBE=0`）；C++98 无 `noexcept`/右值引用，保持保守近似 | 1.1.4 已登记 C++98 边界；C++14 模式由表达式探针精确 |
| B-5（测试侧宿主分裂，A 组 4 行） | cv 限定（abominable）函数类型 → 函数指针 `is_convertible`：`ConstVoidFn`/`VolatileVoidFn`/`ConstVolatileVoidFn` → `void(*)()`、`ConstIntFn` → `int(*)(int)` | 本库保守取 0；libstdc++13 std=1、libc++/clang std=0（宿主实现分歧） | `HostSplitAbominableAndArrayCasesAreConservative` 直接 `EXPECT_FALSE`（不做 std 对拍），登记 B 类 |
| B-6（测试侧宿主分裂，B 组 2 行） | 数组元素析构不可访问 `PrivDtor[2]` 的默认构造/构造性 | 本库取 0；libstdc++13 std=1、libc++/clang std=0 | 直接 `EXPECT_FALSE`；标量 `PrivDtor` 两编译器 std 均 0，保留 std 对拍 |

## 5. 测试体系与最终清单

### 5.1 C++14 严格 std 对拍（`tests/cxx14/type_traits/`，13 TU / 35 TEST / 4,398 行 + 49 行 helper）

- `type_traits_cxx14_class_matrix_test.cpp`（**2,519 行、2,389 条 `STRICT_*` static_assert、2 TEST**）：类类型精确矩阵，覆盖 **B01–B36**（类/枚举/函数/数组/引用/`void`/`std::type_info` 的 `is_constructible`/`is_assignable`/`is_convertible`/`is_trivially_*`/`is_nothrow_*`/`is_destructible` 等；夹具在文件内 `ttfix::` 命名空间，与 `tests/unit/type_traits/support_type_traits_fixtures.hpp` 类型族对齐）；两个 TEST：`ClassTypeMatrixMatchesStd`（B01–B36 主体）、`HostSplitAbominableAndArrayCasesAreConservative`（A 组 4 行 + B 组 2 行直接 `EXPECT_FALSE`）。C 组 11 行见 §3。
- `support_strict_checks.hpp`（49 行）：`same_type` + `STRICT_TYPE_EQ` / `STRICT_VALUE_EQ`（无条件 `static_assert` 对拍 `std::`，无任何配置/平台宏）。
- 其余 12 个文件（全部无条件 std 对拍/标准强制直接断言，无档位/能力门控）：
  - `type_traits_cxx14_nothrow_spec_test.cpp`（95 行、6 TEST、42 断言，自 unit 迁入）：基础类型（int/指针/数组/引用/void/函数）`is_nothrow_*`/`is_*` 真值、引用绑定与 `is_nothrow_* ⇒ is_*` 蕴含（`throw()` 规范面已由 C++14 `noexcept` 参数化测试承担）；
  - `type_traits_cxx14_a1_reference_test.cpp`（100 行）：`remove_reference`/`add_rvalue_reference`/`decay`/`remove_*` 与 `is_*` 对拍；
  - `a2_unicode_integral_test.cpp`（79 行）：`char16_t`/`char32_t` 与 `make_signed/unsigned` 对拍；
  - `a3_destructible_test.cpp`（142 行、4 TEST）：`is_destructible`/`is_trivially_destructible`/`is_nothrow_destructible`（普通/无抛/可抛/私有/删除/抽象/数组/引用元素）；
  - `a4_move_test.cpp`（185 行、3 TEST）：`is_move_constructible/assignable`、`is_nothrow_move_*`、copy-only/move-only、`T&&` 构造/赋值；
  - `a5_nothrow_expr_test.cpp`（334 行、1 TEST `NoexceptSpecMatrix`）：**69 项** `noexcept`/`is_nothrow_*` 对拍（0/1 元、显式、`noexcept(false)`、move-only、拷贝、赋值、成员指针、数组、引用、`void`/函数、抽象类、私有拷贝、聚合、枚举、`=delete` 析构/成员、多参形态）；
  - `a_review_test.cpp`（379 行）：`noexcept(expr)` 与 `is_nothrow_*` 复核矩阵（本地 `REVIEW_*` 严格检查宏）；
  - `b5_integral_constant_test.cpp`（94 行、2 TEST）：`integral_constant` 族与 `is_same` 对拍；
  - `composite_property_test.cpp`（204 行）：复合属性与 `common_type`/`is_convertible` 等对拍；
  - `infra_test.cpp`（43 行、2 TEST）：C++14 纯语言设施自检（泛型 lambda 等；不依赖配置宏）；
  - `nullptr_composite_test.cpp`（76 行、2 TEST）：`nullptr_t` 复合属性对拍；
  - `transform_other_test.cpp`（148 行）：`make_signed/unsigned`、`underlying_type`、`common_type`、`is_convertible` 等对拍。
- 断言/告警：C++14 测试在 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 下 0 告警；动态异常规范在 C++14 测试中以 `noexcept`/`noexcept(false)` 书写（矩阵中 13+6 处已由 `throw()`/`throw(int)` 等价改写，消除 `-Wdeprecated`）。

### 5.2 C++98 unit（`tests/unit/type_traits/`，14 TEST TU + 1 辅助 TU / 97 TEST / 2,343 行 + 213 行 fixtures 头）

- 只保留 C++98 可严格判定的基础类型与语言契约断言：`abominable_function_probe`(6)、`aligned`(3；含 `EXPECT_TRUE(sizeof(storage_4_default) >= 4)`，消除 `-Werror=unused-local-typedefs` 并覆盖 `aligned_storage<4>`)、`assign_destruct`(14)、`category`(10)、`composite_property`(8)、`constant`(7；`constant_test_tu1.cpp` 为辅助 TU)、`construct`(11)、`const_volatile`(10)、`explicit_safe_bool_conv`(3)、`relation`(4)、`special_member_access`(4)、`transform_cv_ref`(5)、`transform_other`(6)、`transform_ptr_sign_arr`(6)。
- unit 原 nothrow 规格/析构基础断言已迁入 `tests/cxx14/type_traits/type_traits_cxx14_nothrow_spec_test.cpp`（95 行、6 TEST，见 §5.1）；unit 侧不再保留该用例 TU，仅保留上述基础类型与语言契约断言。
- 修正的旧错误断言（最终态）：
  - `explicit_safe_bool_conv_test.cpp`：`is_convertible<int(*)(int), void(*)()>` 应为 `false`；`is_convertible<int&, int>` 应为 `true`；
  - `type_traits_cxx14_nothrow_spec_test.cpp`：`is_nothrow_constructible<int&, int&>` 应为 `true`；
  - `special_member_access_test.cpp`：`is_constructible<int&, int&>` 应为 `true`。
- 测试侧平台/编译器/配置宏引用 0；`#if` 0（include guard 除外）；std oracle 0；无跳过/放宽。

### 5.3 回归（`tests/regression/type_traits/`，2 TU / 8 TEST / 224 行）

- `hunt_r4_tt_01_test.cpp` 重写（去能力分支与 `std::strcmp` oracle；5 TEST 保留公开可移植回归断言；精确类类型面由 §5.1 矩阵承载）；`hunt_r2_tt_common_type_enum_test.cpp` 仅同步注释。

### 5.4 负向与扫描

- `tests/negative/type_traits` **46/46** 通过（不改语义）。
- 目标目录（unit/regression/cxx14/negative 的 type_traits）测试侧 `CXX14_*` 平台/能力/配置宏命中 **0**；无分档/跳过/放宽；platform/detail 库内实现宏未进入测试。

## 6. 验证与证据

- 编译器/环境：`Ubuntu 24.04.5 LTS` aarch64，`g++ 13.3.0`、`clang++ 18.1.3`。
- C++14 535 项对拍矩阵（修复前→后）：GCC 13.3/Clang 18 内建档 0→0；GCC 5–9 档模拟 168→9（B-2）；GCC 10–12 档模拟 168→0；严格档 0 告警。
- C++98 `probe_fb98`（24 项，C++14 std 作 oracle）：修复前后均 1 项差异（`is_nothrow_destructible<NxDtorMember>`，B-1），其余 23 项一致、无假阳性。
- `type_traits_cxx14_nothrow_spec_test.cpp` 6/6（g++/clang `-std=c++14`）；`type_traits_cxx14_a5_nothrow_expr_test.cpp` PASS（g++/clang `-std=c++14`）；其余 11 个 cxx14 测试 29/29 PASS。
- 告警清扫：G6 改动涉及的 40 个测试文件（`tests/unit/{type_traits,typeindex,move,smart_ptr,cxx14}`、`tests/regression/{type_traits,cxx14,smart_ptr}`、`tests/cxx14/{type_traits,smart_ptr,move,typeindex}`）在 `-std=c++98|c++14 -Wall -Wextra -Werror -pedantic-errors -fsyntax-only` 下 0 告警；`aligned`、`class_matrix`、`compare_order`、`constructible` 复验 23/23、clang 全 smart_ptr/cxx14 子集 45/45。
- 最终集成验证：`g++ 13.3.0` 与 `clang++ 18.1.3` 干净严格档全量 ctest **374/374**（本模块 29 目标：unit 14 + regression 2 + cxx14 13，共 140 TEST）；负向 type_traits 46/46。
- 门禁：新铁面版 `tools/test_purity.py --gate` 15 项 0 FAIL（R1–R15 命中 0）；`check_test_includes.py` PASS；`platform_guard --gate` PASS；`layer_guard --gate` PASS；`check_license_headers.py` bad=0；`check_contract_refs.py` PASS。

## 7. 后续交接与残余风险

1. **B-1（C++98 `is_nothrow_destructible` 近似）**：C++98 无表达式探针，非平凡但 `throw()` 析构的成员类判 0；无假阳性，保留保守边界。
2. **B-2（GCC 5–9 多参构造）**：`is_nothrow_constructible` 多参保守假随 `is_constructible` 多参近似；若未来为 `is_constructible` 扩多参表达式探针，本族可同步精确化（届时复验 535 项矩阵与 B-2 计数）。
3. **B-3/B-4（旧前端/C++98 档）**：不进新表达式探针档；行为与 1.1.4 一致，无回归。真实旧编译器（GCC 4.4–4.9/5–12）不在本机验证范围（无本机实测，不伪造）；本报告只给库内档位模拟矩阵与标准真值结论。
4. **B-5/B-6（宿主 std 分裂项）**：cv 限定函数类型 `is_convertible` 与不可访问析构数组构造性在 libstdc++ 与 libc++ 间 std 真值分歧；本库保守取 0，测试直接 `EXPECT_FALSE`，不做 std 对拍；若未来统一语义需在库侧对应 trait 层评估。
5. **库内平台归一化宏**：`include/cxx14/detail/platform/compiler/type_traits_probe.hpp` 的 `CXX14_TT_*` 与 `CXX14_TT_NOTHROW_EXPR_PROBE` 属库内能力归一化实现；测试侧不引用、零分档。`is_nothrow_destructible`、`__underlying_type` 等未改行为。
6. **未改文件**：`detail/platform/**`、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`tests/support/**`、版本/伞头/`src/**`、CHANGELOG/根文档；无跨模块未决问题。

## 8. 整改历史（已废止）

- 1.1.5 早期报告中「三机/九机」「GCC 5–9 / 10–12 能力档模拟」「档位门控（`CXX14_STD14_VALUE_EQ_IF`/`CXX14_EXPECT_TRAIT_*`/`CXX14_TT_*` 分支）」「C++98 std oracle / 仅断言本库侧」「删除或跳过能力不足断言」「五机汇总轮补充」等测试侧过程叙述均已废止，不作为结论依据；对应测试实现已删除。
- 最终口径以正文为准：测试侧零能力/平台/配置宏、零档位门控、零 `#if`（include guard 除外）、零跳过/放宽；C++14 std 对拍统一在 `tests/cxx14/type_traits/`（13 TU/35 TEST，含类类型精确矩阵），C++98 unit 只保留基础类型与语言契约断言（97 TEST）；库内能力档实现与 `CXX14_DETAIL_NOEXCEPT` 统一映射仅为库实现细节，不作为测试判定分支。
- 旧「C++98 档模拟宏命令行」「`-DCXX14_TEST_TT_*` 编译旗标」「旧探针目录/构建目录」记录随整改废止；当前验证以本机 g++13.3/clang18.1 与集成最终 374/374 ctest 为准。
