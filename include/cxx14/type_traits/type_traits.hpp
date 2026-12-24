// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_TYPE_TRAITS_HPP
#define CXX14_TYPE_TRAITS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

/**
 * @file type_traits.hpp
 * @brief 类型萃取模块：判定（is_*）、变换（remove_* / add_*）、
 *        编译期常量与静态断言。
 *
 * 标准版本策略（用户裁决，A1/A2/A3/A4/B5）：本模块是**唯一**允许按语言标准
 * 版本提供 C++11/14 精确语义的模块（其他模块/层面继续纯 C++98）。C++98 档保持
 * 原纯 C++98 语义（零回归）；以 `-std=c++11/-std=c++14` 编译本头时，平台层的
 * 标准版本分支（`CXX14_TT_CXX11`）打开「标准模式精确路径」：T&& 形态 trait、
 * char16_t/char32_t、noexcept 析构、move 族按 T&& 语义、integral_constant
 * constexpr 成员与 std 逐值一致。语言标准守卫
 * 只允许出现在 type_traits 的 platform 层（唯一文件
 * detail/platform/compiler/type_traits_language.hpp）与本头内由 CXX14_TT_*
 * 平台宏包裹的最小区域；其它模块/层面不得出现语言标准分支。
 *
 * A 类（可模拟）：判定/变换/常量与 C++14 语义等价（C++98 档无右值引用，
 *   add_rvalue_reference 与 add_lvalue_reference 同值；C++11+ 档精确 T&&）。
 * B 类（近似）：可构造/可赋值/trivial 族依赖编译器内建 `__is_*`/`__alignof__`/
 *   `__underlying_type`；无内建时降级近似，误差以假阴性为主（宁可不判定）。
 * C 类（不提供）：`_t` 别名模板、is_null_pointer、is_final、constexpr 求值语义。
 * D 类（不提供）：is_pod、is_literal_type、result_of、has_trivial_* 族。
 * 平台：统一经 <cxx14/detail/platform/platform.hpp> 的 CXX14_ALIGNOF/
 *   ALIGNAS/TYPEOF/EXTENSION 宏；MSVC 走 __alignof / __declspec / decltype。
 * 头文件自足：只依赖 <cstddef>，namespace cxx14。
 */

#include <cstddef>

/* 编译器设施统一封装（__alignof__ / __attribute__ / __extension__ / __typeof__
 * 的跨后端写法；MSVC 走 __alignof / __declspec / decltype）。 */
#include <cxx14/detail/platform/platform.hpp>

/* 平台层 P6b：编译器内建 trait 探测（原本文件内联的 __GNUC__/__clang__/
 * __has_builtin 分档）整体搬入 <cxx14/detail/platform/compiler/type_traits_probe.hpp>，
 * 本头只消费归一化实现选择宏 CXX14_TT_*（能力事实由平台后端探测）。 */
#include <cxx14/detail/platform/platform.hpp>

/* P22（D12）：CXX14_DETAIL_PP_CAT 的唯一来源是 detail/variadic_pp.hpp
 * （该头自 P6b 起已 include compiler.hpp，不再是零 include 头）；本头不再
 * 复制一份拼接宏。 */
#include <cxx14/type_traits/detail/variadic_pp_include.hpp>

/* ── 表达式 SFINAE 探针能力门（1.1.4，与“是否有 __is_constructible 内建”解耦）──
 * GCC 10–12 有 __is_constructible / __is_assignable 内建（CONSTRUCTIBLE /
 * ASSIGNABLE = 1），却没有 __is_convertible（GCC 13+ 才有），所以平台层的
 * CXX14_TT_CONSTRUCT_EXPR_SFINAE（仅在“无 __is_constructible 内建”时打开）
 * 在 GCC 10–12 上是关闭的：is_convertible 仍走 1.1.2 之前的引用/按值探针，导致
 *   * move-only 右值、显式拷贝构造、deleted 移动、volatile 源、按值/右值目标
 *     等隐式转换判定偏离 std；
 *   * 歧义转换（如 operator int()+operator double() → bool）在按值探针里是
 *     **硬编译错误**（GCC 11.5 实测：`is_convertible<AmbiguousConv, bool>`）。
 * GCC 5+ 非 Clang 的表达式 SFINAE 对访问/歧义错误均折叠为替换失败
 * （GCC 5.4/7.5/9.5/11.5 实测）；Clang/MSVC 有内建不走这些近似路径；
 * GCC 4.4–4.9 无表达式 SFINAE，保持旧探针（B 类边界）。本宏供本头内表达式
 * 探针分派使用，不改变平台层能力事实（CXX14_TT_* 仍由平台头给出）。 */
/* 仅消费平台层归一化能力宏（不出现原始编译器标识宏）：
 *   有 __is_convertible 内建的档（GCC 13+/Clang/MSVC）走内建精确路径，不需要表达式
 *   探针；无 __is_convertible、但有 __is_constructible 的 GCC 10–12 档（CLASSIC +
 *   CONSTRUCTIBLE、无 IS_CONVERTIBLE）与既有 CXX14_TT_CONSTRUCT_EXPR_SFINAE 档
 *   （GCC 5–9）都具备安全的表达式 SFINAE；GCC 4.4–4.9 两者皆无（保持旧探针）。 */
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE) \
    || (defined(CXX14_TT_CLASSIC) && defined(CXX14_TT_CONSTRUCTIBLE) \
        && !defined(CXX14_TT_IS_CONVERTIBLE))
# define CXX14_TT_EXPR_SFINAE_SAFE 1
#endif

/* 1.1.5 P0：nothrow 族表达式探针档。
 * GCC 5–12（回退档 GCC 5–9、中间档 GCC 10–12）的 C++11+ 模式没有
 * __is_nothrow_constructible/__is_nothrow_assignable 内建，但具备安全的表达式
 * SFINAE（CXX14_TT_EXPR_SFINAE_SAFE）与 noexcept 运算符 → 用
 * `noexcept(T(declval<Args>()...))`、`noexcept(declval<T>() = declval<U>())`
 * 精确判定“不抛”（口径同 libstdc++ GCC 6.4）。C++98 档无 noexcept/decltype
 * 保持既有近似；GCC 4.4–4.9 无 EXPR_SFINAE_SAFE 保持旧近似。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE) && CXX14_TT_CXX11
# define CXX14_TT_NOTHROW_EXPR_PROBE 1
#else
# define CXX14_TT_NOTHROW_EXPR_PROBE 0
#endif

/* 1.1.4 真实老编译器修复：GCC 5.4 的 C++98 档 `__is_trivially_constructible(T,
 * const T&)` 在 T 的隐式拷贝构造因“私有/不可访问基类拷贝”而 ill-formed 时
 * 是**硬编译错误**（GCC 4.4/4.8、GCC 7+ 与 GCC 5 的 C++11/14 档均正常；实测
 * g++-5.4 `is_trivially_copy_constructible<PrivCopyDerived>` 2 条 error）。
 * 该档（GCC 5–9 C++98；GCC 4.4–4.9 走既有 CLASSIC 分支）对类/联合的拷贝形态
 * （同型/派生源）改用 legacy `__has_trivial_copy` 并与 `is_destructible` 取交
 * （对齐 GCC 内建「trivially constructible 亦要求析构平凡」口径；不硬错误，
 * 对私有基类拷贝派生类给出 std 一致的 0），非拷贝形态仍用
 * `__is_trivially_constructible`；公共 trait 已与 is_constructible 取交，
 * 保持「平凡构造 ⇒ 可构造」蕴含。C++11/14 档不启用（GCC5 该档不触发硬错误，
 * 且需保留 `__is_trivially_constructible(T, T&&)` 对 move-only 的精确判定）。 */
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE) && !CXX14_TT_CXX11
# define CXX14_TT_TRIVIAL_COPY_LEGACY_CXX98 1
#endif

/* B-3（1.1.5 P1-1 遗留，1.1.6 收尾）：`integral_constant` 两成员在 C++11+ 档
 * 带 `noexcept`（与 std / GCC 6.4 一致）；C++98 档展开为空，保持 C++98 声明与
 * 预处理输出逐字不变。不复用 CXX14_DETAIL_NOEXCEPT：该宏在 C++98 展开为
 * `throw()`，会改变 C++98 声明（本模块要求 C++98 档逐字不变）。 */
#if CXX14_TT_CXX11
# define CXX14_TT_CXX11_NOEXCEPT noexcept
#else
# define CXX14_TT_CXX11_NOEXCEPT
#endif

namespace cxx14
{

/* ────────────────────────────── 编译期常量 ────────────────────────────── */

/* 编译期常量载体（[meta.help]）。value 在标准中为 `static constexpr T value`：
   C++11+ 档经 CXX14_TT_CXX11_CONSTEXPR 具 constexpr 语义（`const` + `constexpr`
   与标准 `static constexpr T value` 等价），可承载指针/成员指针/nullptr_t 等
   字面类型非类型模板实参（如 `integral_constant<int*, &obj>`）；C++98 档保持
   `static const T`（in-class 初始化只允许整型/枚举）。 */
template <typename T, T V>
struct integral_constant
{
	static const CXX14_TT_CXX11_CONSTEXPR T value = V;
	typedef T value_type;
	typedef integral_constant<T, V> type;

	/* B5：C++11+ 档成员函数 constexpr（Trait{}() 参与常量表达式，与 std 一致）；
	   C++98 档 CXX14_TT_CXX11_CONSTEXPR 展开为空，声明与改造前逐字相同。
	   B-3（1.1.6 收尾）：C++11+ 档同时补 `noexcept`（[meta.help] 要求两成员
	   `noexcept`；GCC 6.4 同）；C++98 档 CXX14_TT_CXX11_NOEXCEPT 展开为空，
	   不引入 `throw()`，保持 C++98 声明与预处理输出逐字不变。 */
	CXX14_TT_CXX11_CONSTEXPR operator value_type() const CXX14_TT_CXX11_NOEXCEPT
	{
		return value;
	}

	/* C++14 起 integral_constant 可调用：operator() 返回 value（更高语言版本
	   的标准提供；本库在 C++98 语义下也补上该重载，C++11+ 档 constexpr）。 */
	CXX14_TT_CXX11_CONSTEXPR value_type operator()() const CXX14_TT_CXX11_NOEXCEPT
	{
		return value;
	}
};

/* 类外定义（BUG-TT-014）：`static const` / `static constexpr` 成员被 odr-use 时
   （绑定 `const T&` 形参、取地址、按引用捕获等）链接器需要符号；类内初始化
   不隐含定义。-O0 / ASan/UBSan 构建不做常量折叠，缺定义会让用户代码直接链接
   失败（-O2 常量折叠会掩盖问题）。C++11+ 档定义带 constexpr（与 GCC 6.4
   `constexpr _Tp integral_constant<_Tp, __v>::value;` 同形）。 */
template <typename T, T V>
const CXX14_TT_CXX11_CONSTEXPR T integral_constant<T, V>::value;

/* std::true_type / std::false_type 就是 integral_constant<bool, true/false>
 * 本身（类型身份一致），不是派生类。 */
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

/* 前向声明：文件前部（add_lvalue_reference / is_function / is_convertible 等
   附近的细节探针）需要这些判定，但它们的定义为避免循环依赖放在文件后部；
   类模板体内的使用是依赖名，实例化发生在整份头解析完成之后，前向声明足够。 */
template <typename T>
struct is_void;

template <typename T>
struct is_reference;

template <typename T>
struct is_member_pointer;

template <typename T>
struct is_class;

template <typename T>
struct is_union;

template <typename T>
struct is_abstract;

template <typename T>
struct is_enum;

template <typename B, typename D>
struct is_base_of;

/* 前向声明（1.1.3 特殊成员/访问控制修复）：is_trivially_destructible 的实现
   需要与 is_destructible 取交（见 detail::trivial_dtor_impl_base 注释）；定义在
   文件后部，类模板体内的使用是依赖名，实例化发生在整份头解析完成之后。 */
template <typename T>
struct is_destructible;

/* 前向声明（1.1.4）：非类目标的构造近似探针在文件前部回退到 is_convertible。 */
template <typename From, typename To>
struct is_convertible;

namespace detail
{
/* T* 能否构成：void、引用类型、cv/ref 限定函数类型不能构成指针。 */
template <typename T>
struct is_pointer_formable
{
	template <typename U>
	static char test(U *);

	template <typename U>
	static char (&test(...))[2];

	/* value 必须是 bool（std 的 integral_constant 语义）：匿名 enum 常量被
	 * 模板实参推导/跨实例 EXPECT_EQ 比较时会触发 -Wunnamed-type-template-args
	 * 与 -Wenum-compare（旧 gcc 4.4.7 / clang 3.4/3.8 实测）。旧 g++ 在 -O0 下
	 * 对 `static const bool` 成员做 ODR 使用需要类外定义，故在类后给出模板
	 * 定义（见 integral_constant 同一做法）。 */
	static const bool value = (sizeof(test<T>(0)) == 1);
};

template <typename T>
const bool is_pointer_formable<T>::value;

/* cv/ref 限定函数类型（C++11 术语 abominable function）的签名形态匹配。
   形态无关判定「T* 能否构成」在多数编译器可用，但个别老编译器在模板实参
   替换阶段接受对 cv 限定函数类型取指针（实测 GCC 4.4.7 会忽略 cv 而成功），
   MSVC 对这类类型也可能是硬错误而非 SFINAE；故签名形态匹配作**主判定**
   （0~16 元），形态无关判定只作 >16 元 / ref 限定形态的兜底。
   C++98 交付口径下 abominable function 只能经成员函数指针的 pointee 取得，
   0~16 元覆盖实际可拼写范围（ref 限定是 C++11 独占语法）。 */
template <typename T>
struct is_cv_function_probe : false_type
{
};

/* 0~16 元 × const / volatile / const volatile。 */
template <typename R>
struct is_cv_function_probe<R() const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const volatile> : true_type
{
};

/* 纯省略号 + 混合省略号（C 风格 varargs）的 cv 限定版本。 */
template <typename R>
struct is_cv_function_probe<R(...) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const volatile> : true_type
{
};

/* 不可引用函数类型（C++11 术语 abominable function）：cv 限定或 ref 限定的
   函数类型。标准语义：这类类型不能加引用/取指针，变换类 trait 返回自身
   （add_lvalue_reference / add_pointer；C++14 std 同语义）。旧实现按 0~8 元
   签名逐条偏特化枚举，>8 元漏判（BUG-TT-001），这里形态匹配扩到 0~16 元并
   辅以形态无关兜底。 */
template <typename T, bool = is_cv_function_probe<T>::value>
struct is_abominable_function_dispatch
	: integral_constant<bool, !is_pointer_formable<T>::value
	                && !is_void<T>::value && !is_reference<T>::value>
{
};

template <typename T>
struct is_abominable_function_dispatch<T, true> : true_type
{
};

template <typename T>
struct is_abominable_function : is_abominable_function_dispatch<T>
{
};

/* 指针类型 P 的右值能否隐式转（带 cv 的）void*：对象指针总可以（含
   const/volatile 指向对象，走限定转换到对应 cv 的 void*），函数指针一律
   不可以。用于 is_function 的"函数指针不是对象指针"判定（不依赖内建 trait）。
   注意必须同时提供四种 cv void* 形参：`const int*` 不能转 `void*`（会丢
   const），但可转 `const void*`。 */
template <typename P>
struct pointer_converts_to_voidp
{
	static char test(void *);

	static char test(const void *);

	static char test(volatile void *);

	static char test(const volatile void *);

	static char (&test(...))[2];

	static const bool value = sizeof(test(*static_cast<P *>(0))) == 1;
};

/* 类外定义（odr-use 链接期需要单一强符号；1.1.9 BUG-TT-017）。 */
template <typename P>
const bool pointer_converts_to_voidp<P>::value;

/* 抽象类判定（按值构造/转换场景先分派，避免对抽象类直接实例化按值探针
   造成硬错误，BUG-TT-008/BUG-TT-010）。先 is_class 分派，绝不对非类类型
   实例化 is_abstract（is_abstract 要求完整类类型）。 */
template <typename T, bool = is_class<T>::value>
struct is_abstract_class_impl : false_type
{
};

template <typename T>
struct is_abstract_class_impl<T, true>
	: integral_constant<bool, is_abstract<T>::value>
{
};

template <typename T>
struct is_abstract_class : is_abstract_class_impl<T>
{
};
} // namespace detail

/* ── C++17 逻辑 trait：不提供 ──
   std::conjunction / disjunction / negation / bool_constant 均为 C++17 接口，
   不在目标范围内；C++98 定长模拟无法诚实对齐（不短路实例化），提供即误导。
   全库统一使用 integral_constant<bool, B>。 */

/* ────────────────────────────── 条件选择 ────────────────────────────── */

/* 条件启用：仅当 B 为真时提供 type，否则空类（配合 SFINAE 使用）。
   实现唯一来源：detail::minimal（低层模块共用，避免重复实现）。 */
template <bool B, typename T = void>
struct enable_if : detail::minimal::enable_if<B, T>
{
};

/* 二选一类型。 */
template <bool B, typename T, typename F>
struct conditional : detail::minimal::conditional<B, T, F>
{
};

/* ────────────────────────────── 类型判定 ────────────────────────────── */

/* 注意（BUG-TT-002）：不能直接继承 detail::minimal::is_same 等——低层模块的
   bool_constant 是独立类型，与公开 integral_constant<bool, V> 不同一。C++14
   [meta.unary]/[meta.rel] 要求这些 trait 派生自 integral_constant<bool, …>，
   且 ::type 必须恰为 true_type/false_type 本身；故用 value 包一层。 */
template <typename T, typename U>
struct is_same : integral_constant<bool, detail::minimal::is_same<T, U>::value>
{
};

/* 注意：引用类型自身的顶层 const 不归 is_const（引用本身不能被 cv 限定）。
   CXX14_TT_BUILTIN_IS_CONST/_VOLATILE=1 的档位（platform 层逐项探测，见
   type_traits_probe.hpp）用内建（精确，含扩展类型）；否则走 detail::minimal
   通用模板实现（C++98 全档）。 */
#if CXX14_TT_BUILTIN_IS_CONST
template <typename T>
struct is_const : integral_constant<bool, __is_const(T)>
{
};
#else
template <typename T>
struct is_const : integral_constant<bool, detail::minimal::is_const<T>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_VOLATILE
template <typename T>
struct is_volatile : integral_constant<bool, __is_volatile(T)>
{
};
#else
template <typename T>
struct is_volatile : integral_constant<bool, detail::minimal::is_volatile<T>::value>
{
};
#endif

/* ────────────────────────────── cv 变换 ────────────────────────────── */

template <typename T>
struct remove_const : detail::minimal::remove_const<T>
{
};

template <typename T>
struct remove_volatile : detail::minimal::remove_volatile<T>
{
};

/* 先剥 volatile 再剥 const，两种顺序等价。 */
template <typename T>
struct remove_cv : detail::minimal::remove_cv<T>
{
};

/* ────────────────────────────── 引用变换 ────────────────────────────── */

template <typename T>
struct remove_reference
{
	typedef T type;
};

template <typename T>
struct remove_reference<T &>
{
	typedef T type;
};

/* A1（C++11+ 档）：`T&&` 形态精确匹配。C++98 档不出现该偏特化（语言里不存在
   右值引用类型，类型空间无需覆盖）。 */
#if CXX14_TT_CXX11
template <typename T>
struct remove_reference<T &&>
{
	typedef T type;
};
#endif

/* add_lvalue_reference：C++98 没有引用折叠，且 void 不可引用。
   引用类型原样返回（`int &` -> `int &`），void 及其 cv 形态按标准返回自身。
   函数类型可以加引用（`int()` -> `int (&)()`），与标准一致。
   cv/ref 限定函数类型（abominable function）不可引用：标准要求返回自身，
   直接写 `T &` 会成为硬错误，故用 is_abominable_function 分派。 */
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_lvalue_reference_impl
{
	typedef T &type;
};

template <typename T>
struct add_lvalue_reference_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_lvalue_reference : detail::add_lvalue_reference_impl<T>
{
};

template <typename T>
struct add_lvalue_reference<T &>
{
	typedef T &type;
};

template <>
struct add_lvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_lvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_lvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_lvalue_reference<const volatile void>
{
	typedef const volatile void type;
};

/* add_rvalue_reference（A1：C++11+ 档 T&& 精确；C++98 档语言边界近似）
 *
 * C++11+ 档按标准语义返回 `T&&`：
 *   - 引用类型经引用折叠原样返回（`int&` -> `int&`，`int&&` -> `int&&`）；
 *   - void 及其 cv 形态返回自身；
 *   - cv/ref 限定函数类型（abominable function）不可引用，返回自身；
 *   - 其余 T 返回 `T&&`（函数类型得到函数右值引用，数组类型得到数组右值引用）。
 * 用偏特化分派避免对 void/abominable 直接拼 `T&&` 的硬错误。
 *
 * C++98 档：类型空间不存在右值引用，本库“右值”用 move 模块的载体
 * cxx14::tag<T> 表达，类型层面唯一可表达的是左值引用，故与
 * add_lvalue_reference 同值（void/不可引用函数返回自身），文档化、不假装 T&&。 */
#if CXX14_TT_CXX11
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_rvalue_reference_impl
{
	typedef T &&type;
};

template <typename T>
struct add_rvalue_reference_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_rvalue_reference : detail::add_rvalue_reference_impl<T>
{
};

template <>
struct add_rvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_rvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_rvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_rvalue_reference<const volatile void>
{
	typedef const volatile void type;
};
#else
template <typename T>
struct add_rvalue_reference : add_lvalue_reference<T>
{
};
#endif

/* ────────────────────────────── 指针变换 ────────────────────────────── */

template <typename T>
struct remove_pointer
{
	typedef T type;
};

/* 标准语义：`int *const` 的 remove_pointer 仍是 `int`，故指针自身的 cv
   四种形态都要单独剥（否则顶层 cv 会落进主模板，结果原样返回）。 */
template <typename T>
struct remove_pointer<T *>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *volatile>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const volatile>
{
	typedef T type;
};

/* add_pointer：先剥引用再加星（void -> void*，函数类型 -> 函数指针）。
   cv/ref 限定函数类型不可取指针（标准要求返回自身），用
   is_abominable_function 分派避免硬错误。 */
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_pointer_impl
{
	typedef typename remove_reference<T>::type *type;
};

template <typename T>
struct add_pointer_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_pointer : detail::add_pointer_impl<T>
{
};

/* ────────────────────────────── 复合类型判定 ────────────────────────────── */

namespace detail
{
template <typename T>
struct is_pointer_impl : false_type
{
};

template <typename T>
struct is_pointer_impl<T *> : true_type
{
};
} // namespace detail

/* 先剥顶层 cv 再判：is_pointer<int *const> 为真（标准要求）。
   CXX14_TT_BUILTIN_IS_POINTER=1 的档位（platform 层逐项探测到 __is_pointer）时
   直接用内建（精确、含成员指针覆盖之外的扩展类型）；否则用模板偏特化回退。 */
#if CXX14_TT_BUILTIN_IS_POINTER
template <typename T>
struct is_pointer
	: integral_constant<bool,
	    __is_pointer(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_pointer
	: integral_constant<bool, detail::is_pointer_impl<typename remove_cv<T>::type>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_REFERENCE
/* 内建直接把引用类别（含 C++11 的 T&&）判全，C++98 档值不变。 */
template <typename T>
struct is_reference : integral_constant<bool, __is_reference(T)>
{
};
#else
template <typename T>
struct is_reference : false_type
{
};

template <typename T>
struct is_reference<T &> : true_type
{
};

#if CXX14_TT_CXX11
template <typename T>
struct is_reference<T &&> : true_type
{
};
#endif
#endif // CXX14_TT_BUILTIN_IS_REFERENCE

#if CXX14_TT_BUILTIN_IS_ARRAY
template <typename T>
struct is_array : integral_constant<bool, __is_array(T)>
{
};
#else
template <typename T>
struct is_array : false_type
{
};

template <typename T>
struct is_array<T[]> : true_type
{
};

template <typename T, ::std::size_t N>
struct is_array<T[N]> : true_type
{
};
#endif // CXX14_TT_BUILTIN_IS_ARRAY

/* is_void：CXX14_TT_BUILTIN_IS_VOID（Clang）时用内建；否则剥 cv 后与 void
   比较（C++98 类型范围内精确）。 */
#if CXX14_TT_BUILTIN_IS_VOID
template <typename T>
struct is_void : integral_constant<bool, __is_void(T)>
{
};
#else
template <typename T>
struct is_void
	: integral_constant<bool, is_same<typename remove_cv<T>::type, void>::value>
{
};
#endif

/* ────────────────────── 基础类别判定 ──────────────────────
 *
 * 判定表逐类型全特化：C++98 没有内建 trait，也没有 std::is_* 可用。
 * 公开层先剥 cv（std::is_integral<const int> 为真）。
 *
 * 覆盖范围（C++98 语言 + GNU/Clang 扩展）：
 *   - 标准 C++98 整型：bool、char、signed char、unsigned char、wchar_t、
 *     short、unsigned short、int、unsigned int、long、unsigned long；
 *   - 扩展整型 long long / unsigned long long：GCC/Clang 在 -std=c++98
 *     -pedantic 下对这两个类型名告警，用 guarded diagnostic pragma +
 *     __extension__ 分档压住（编译器设施，见文件头部宏注释）；
 *   - char16_t / char32_t 是 C++11 类型，C++98 编译模式下不存在，不纳入。 */
namespace detail
{
template <typename T>
struct is_integral_impl : false_type
{
};

template <>
struct is_integral_impl<bool> : true_type
{
};

template <>
struct is_integral_impl<char> : true_type
{
};

template <>
struct is_integral_impl<signed char> : true_type
{
};

template <>
struct is_integral_impl<unsigned char> : true_type
{
};

template <>
struct is_integral_impl<wchar_t> : true_type
{
};

template <>
struct is_integral_impl<short> : true_type
{
};

template <>
struct is_integral_impl<unsigned short> : true_type
{
};

template <>
struct is_integral_impl<int> : true_type
{
};

template <>
struct is_integral_impl<unsigned int> : true_type
{
};

template <>
struct is_integral_impl<long> : true_type
{
};

template <>
struct is_integral_impl<unsigned long> : true_type
{
};

/* long long 拼写经平台层别名 platform::compiler::long_long /
   unsigned_long_long 表达：GCC 5.x 的 -Wlong-long 不受本头 pragma 抑制，
   __extension__ 也不覆盖模板实参里的 long long 记号。类型同一性不变，
   无需本头再维护 pragma push/pop 区段。 */
template <>
struct is_integral_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_integral_impl<platform::compiler::unsigned_long_long> : true_type
{
};

#if CXX14_TT_CXX11
/* A2（C++11+ 档）：char16_t / char32_t 是 C++11 整型；std::is_integral 为真。
   只在 C++11+ 档进入类型空间（C++98 编译模式下这两个名字不可拼写，特化不
   出现——C++98 档行为与改造前逐字相同）。make_signed/make_unsigned 的衍生
   映射见本文件 make_* 段。 */
template <>
struct is_integral_impl<char16_t> : true_type
{
};

template <>
struct is_integral_impl<char32_t> : true_type
{
};
#endif // CXX14_TT_CXX11
} // namespace detail

/* CXX14_TT_BUILTIN_IS_INTEGRAL=1 的档位时直接用内建：它按 std 语义给出
   char16_t/char32_t 与全部整型（含实现扩展整型）的精确判定；其余编译器
   走上面的字符表（C++98 类型空间内精确 + C++11 档补 char16_t/char32_t）。 */
#if CXX14_TT_BUILTIN_IS_INTEGRAL
template <typename T>
struct is_integral
	: integral_constant<bool,
	    __is_integral(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_integral
	: integral_constant<bool, 
		  detail::is_integral_impl<typename remove_cv<T>::type>::value>
{
};
#endif

namespace detail
{
template <typename T>
struct is_floating_point_impl : false_type
{
};

template <>
struct is_floating_point_impl<float> : true_type
{
};

template <>
struct is_floating_point_impl<double> : true_type
{
};

template <>
struct is_floating_point_impl<long double> : true_type
{
};
} // namespace detail

#if CXX14_TT_BUILTIN_IS_FLOATING_POINT
template <typename T>
struct is_floating_point
	: integral_constant<bool,
	    __is_floating_point(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_floating_point
	: integral_constant<bool, 
		  detail::is_floating_point_impl<typename remove_cv<T>::type>::value>
{
};
#endif

#if CXX14_TT_CXX11
/* R2 修复（BUG-TT-R2-002）：C++11+ 档 std::nullptr_t 是基本类型（[basic.fundamental]）
   且是标量类型（[basic.types]），故 std::is_fundamental/is_scalar<nullptr_t> 为真、
   is_compound<nullptr_t> 为假；而无 __is_* 内建的回退路径（GCC/MSVC）按 C++98 类型
   空间组合判定会漏掉 nullptr_t（fundamental/scalar 判假、compound 判真），与 std
   逐值不一致。本判定只给 is_fundamental/is_scalar 的回退组合使用；is_compound 由
   !is_fundamental 自动修正。cv 形态按 [meta.unary.comp]（对 cv T 与 T 结果相同）
   与 std 一致判真；C++98 档 nullptr_t 不可拼写，特化不出现，行为逐字不变。 */
namespace detail
{
template <typename T>
struct is_null_pointer_cxx11 : false_type
{
};
template <>
struct is_null_pointer_cxx11< ::std::nullptr_t> : true_type
{
};
template <>
struct is_null_pointer_cxx11<const ::std::nullptr_t> : true_type
{
};
template <>
struct is_null_pointer_cxx11<volatile ::std::nullptr_t> : true_type
{
};
template <>
struct is_null_pointer_cxx11<const volatile ::std::nullptr_t> : true_type
{
};
} // namespace detail
#endif // CXX14_TT_CXX11

#if CXX14_TT_BUILTIN_IS_ARITHMETIC
template <typename T>
struct is_arithmetic : integral_constant<bool, __is_arithmetic(T)>
{
};
#else
template <typename T>
struct is_arithmetic
	: integral_constant<bool, is_integral<T>::value || is_floating_point<T>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_FUNDAMENTAL
template <typename T>
struct is_fundamental : integral_constant<bool, __is_fundamental(T)>
{
};
#else
#if CXX14_TT_CXX11
template <typename T>
struct is_fundamental
	: integral_constant<bool, is_arithmetic<T>::value || is_void<T>::value
				  || detail::is_null_pointer_cxx11<T>::value>
{
};
#else
template <typename T>
struct is_fundamental
	: integral_constant<bool, is_arithmetic<T>::value || is_void<T>::value>
{
};
#endif
#endif

/* ────────────────────── 有符号 / 无符号判定 ──────────────────────
 *
 * std 语义：is_signed<T> 为真当且仅当 T 是算术类型且 T(-1) < T(0)——因此
 * **浮点类型也判有符号**（is_signed<float> 为真、is_unsigned<float> 为假）。
 * C++98 没有内建的有符号性判定，整型按表逐项给出；char / wchar_t 的有符号性
 * 由实现定义，用常量表达式 ((char)-1 < 0) / ((wchar_t)-1 < 0) 在编译期取当前
 * 实现的事实（与 std 行为一致，不写死平台假设）。
 * bool 是无符号整型（::std::is_unsigned<bool> 为真）。 */
namespace detail
{
template <typename T>
struct is_signed_impl : false_type
{
};

template <>
struct is_signed_impl<signed char> : true_type
{
};

template <>
struct is_signed_impl<short> : true_type
{
};

template <>
struct is_signed_impl<int> : true_type
{
};

template <>
struct is_signed_impl<long> : true_type
{
};

template <>
struct is_signed_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_signed_impl<char> : integral_constant<bool, ((char)-1 < 0)>
{
};

template <>
struct is_signed_impl<wchar_t> : integral_constant<bool, ((wchar_t)-1 < 0)>
{
};
} // namespace detail

#if CXX14_TT_BUILTIN_IS_SIGNED
/* CXX14_TT_BUILTIN_IS_SIGNED=1 的档位：内建按 std 语义（浮点也判有符号、
   char/wchar_t 按实现符号。 */
template <typename T>
struct is_signed : integral_constant<bool, __is_signed(T)>
{
};
#else
template <typename T>
struct is_signed
	: integral_constant<bool, is_floating_point<T>::value
	                || detail::is_signed_impl<
	                       typename remove_cv<T>::type>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_UNSIGNED
template <typename T>
struct is_unsigned : integral_constant<bool, __is_unsigned(T)>
{
};
#else
/* char16_t/char32_t 是无符号整型：is_unsigned = is_integral && !is_signed
   已自动成立（is_signed 表不列二者）。 */
template <typename T>
struct is_unsigned
	: integral_constant<bool, is_integral<T>::value && !is_signed<T>::value>
{
};
#endif

/* ────────────────────── 左值 / 右值引用 ──────────────────────
 *
 * A1：C++11+ 档按 `T&` / `T&&` 形态精确判定（is_lvalue_reference<int&&> 为假、
 * is_rvalue_reference<int&&> 为真）；C++98 档只有左值引用，is_rvalue_reference
 * 恒 false——这是语言范围的等价判定（C++98 类型空间里不存在右值引用类型），
 * 文档记为“语言范围等价”。有内建的档（CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE /
 * _RVALUE_REFERENCE=1，platform 层逐项探测）直接用内建。 */
#if CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE
template <typename T>
struct is_lvalue_reference
	: integral_constant<bool, __is_lvalue_reference(T)>
{
};
#elif CXX14_TT_CXX11
template <typename T>
struct is_lvalue_reference : false_type
{
};

template <typename T>
struct is_lvalue_reference<T &> : true_type
{
};
#else
template <typename T>
struct is_lvalue_reference : is_reference<T>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE
template <typename T>
struct is_rvalue_reference
	: integral_constant<bool, __is_rvalue_reference(T)>
{
};
#elif CXX14_TT_CXX11
template <typename T>
struct is_rvalue_reference : false_type
{
};

template <typename T>
struct is_rvalue_reference<T &&> : true_type
{
};
#else
template <typename T>
struct is_rvalue_reference : false_type
{
};
#endif

/* ────────────────────────────── 数组变换 ────────────────────────────── */

template <typename T>
struct remove_extent
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_extent<T[N]>
{
	typedef T type;
};

template <typename T>
struct remove_extent<T[]>
{
	typedef T type;
};

/* remove_all_extents：沿数组维度递归到底。 */
template <typename T>
struct remove_all_extents
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_all_extents<T[N]>
{
	typedef typename remove_all_extents<T>::type type;
};

template <typename T>
struct remove_all_extents<T[]>
{
	typedef typename remove_all_extents<T>::type type;
};

/* extent<T, Dim>：第 Dim 维的长度；非数组、维度越界、无界数组均为 0。 */
template <typename T, unsigned Dim = 0>
struct extent : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N, unsigned Dim>
struct extent<T[N], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? N : extent<T, Dim - 1>::value>
{
};

/* 无界数组：第 0 维未知，取 0；更高维继续剥一层向内取
   （例如 extent<int[][4], 1> == 4；旧实现一律给 0，是 bug）。 */
template <typename T, unsigned Dim>
struct extent<T[], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? 0 : extent<T, Dim - 1>::value>
{
};

/* ────────────────────── rank（数组维数）────────────────────── */
template <typename T>
struct rank : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N>
struct rank<T[N]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

template <typename T>
struct rank<T[]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

/* ────────────────────────────── is_function ──────────────────────────────
 *
 * 判据（与 C++14 std 语义等价，**不枚举签名形态**，因此没有形参个数上限）：
 *   1) 引用、void、成员指针不是函数类型；
 *   2) 能构成 T* 的类型：T* 可隐式转 void*（对象指针）→ 非函数；否则 → 函数；
 *   3) 不能构成 T* 的类型（C++98 只剩 cv/ref 限定函数类型）→ 函数。
 * cv/ref 限定函数类型走 0~16 元签名形态匹配（老编译器对"对 cv 限定函数类型
 * 取指针"不是 SFINAE，不能只靠 T* 判定）；其余类型形态无关判定，任意元数
 * 一次判对。不依赖任何内建 trait。 */
namespace detail
{
#if defined(CXX14_TT_FUNCTION_SIZE_PROBE)
/* MSVC：函数指针→void* 是编译器隐式扩展（CXX14_TT_FUNCTION_SIZE_PROBE），
   指针转 void* 探针无法区分对象指针/函数指针；改用 sizeof 探针（只对完整
   对象类型合法，非 void/引用/数组/类/联合/枚举的不可 sizeof 类型只剩函数
   类型，含 cv 限定/省略号全部形态）。 */
template <typename T>
struct is_function_size_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = sizeof(test<T>(0)) == 1;
};

/* 类外定义（odr-use 链接期需要单一强符号；1.1.9 BUG-TT-017）。 */
template <typename T>
const bool is_function_size_probe<T>::value;

template <typename T>
struct is_function_dispatch
	: integral_constant<bool,
	    !is_void<T>::value && !is_reference<T>::value
	        && !is_array<T>::value && !is_function_size_probe<T>::value
	        && !__is_class(T) && !__is_union(T) && !__is_enum(T)>
{
};
#else
/* 形态无关判定：能构成 T* 时看它是否是对象指针（函数指针不能转 void*）；
   不能构成 T* 的类型（C++98 类型空间里只剩 cv/ref 限定函数类型）→ 函数。 */
template <typename T, bool = is_pointer_formable<T>::value>
struct is_function_dispatch
	: integral_constant<bool, !pointer_converts_to_voidp<T *>::value>
{
};

template <typename T>
struct is_function_dispatch<T, false> : true_type
{
};
#endif

/* 先走签名形态匹配（cv 限定函数类型），再落形态无关判定：GCC 4.4.7 的
   `U*` 替换对 cv 限定函数类型会忽略 cv 而成功（无法区分），MSVC 可能是
   硬错误而非 SFINAE，所以这类形态不能直接交给 T* 判定。 */
template <typename T, bool = is_cv_function_probe<T>::value>
struct is_function_shape_dispatch : is_function_dispatch<T>
{
};

template <typename T>
struct is_function_shape_dispatch<T, true> : true_type
{
};
} // namespace detail

#if CXX14_TT_BUILTIN_IS_FUNCTION
/* CXX14_TT_BUILTIN_IS_FUNCTION=1 的档位时精确判定（含 cv/ref 限定函数的
   abominable 形态）；无内建时走下面的形态匹配/指针转换探针（C++98 全档）。 */
template <typename T>
struct is_function : integral_constant<bool, __is_function(T)>
{
};
#else
template <typename T>
struct is_function
	: integral_constant<bool, !is_reference<T>::value && !is_void<T>::value
	                && !is_member_pointer<T>::value
	                && detail::is_function_shape_dispatch<T>::value>
{
};
#endif

/* ────────────────────── 成员指针 / 对象类型 ────────────────────── */

namespace detail
{
template <typename T>
struct is_member_pointer_impl : false_type
{
};

template <typename M, typename C>
struct is_member_pointer_impl<M C::*> : true_type
{
};

template <typename T>
struct is_member_function_pointer_impl : false_type
{
};

/* M C::* 中 M 为函数类型时即成员函数指针；M 为对象类型时即成员对象指针。 */
template <typename M, typename C>
struct is_member_function_pointer_impl<M C::*>
	: integral_constant<bool, is_function<M>::value>
{
};
} // namespace detail

#if CXX14_TT_BUILTIN_IS_MEMBER_POINTER
template <typename T>
struct is_member_pointer
	: integral_constant<bool,
	    __is_member_pointer(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_member_pointer
	: integral_constant<bool, 
		  detail::is_member_pointer_impl<typename remove_cv<T>::type>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_MEMBER_FUNCTION_POINTER
template <typename T>
struct is_member_function_pointer
	: integral_constant<bool,
	    __is_member_function_pointer(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_member_function_pointer
	: integral_constant<bool, detail::is_member_function_pointer_impl<
		  typename remove_cv<T>::type>::value>
{
};
#endif

#if CXX14_TT_BUILTIN_IS_MEMBER_OBJECT_POINTER
template <typename T>
struct is_member_object_pointer
	: integral_constant<bool,
	    __is_member_object_pointer(typename remove_cv<T>::type)>
{
};
#else
template <typename T>
struct is_member_object_pointer
	: integral_constant<bool, is_member_pointer<T>::value
					&& !is_member_function_pointer<T>::value>
{
};
#endif

/* is_object：非函数、非引用、非 void（数组/类/联合/标量都算对象类型）。
   C++98 没有 nullptr_t，无需特别排除；CXX14_TT_BUILTIN_IS_OBJECT=1 的档位
   （platform 层逐项探测）直接用内建。 */
#if CXX14_TT_BUILTIN_IS_OBJECT
template <typename T>
struct is_object : integral_constant<bool, __is_object(T)>
{
};
#else
template <typename T>
struct is_object
	: integral_constant<bool, !is_function<T>::value && !is_reference<T>::value
					&& !is_void<T>::value>
{
};
#endif

/* ────────────────────── cv 变换（add_*）──────────────────────
 *
 * 函数类型的 cv 限定无意义（标准 add_const 对函数类型返回 T 本身）。直接写
 * `const T` 在 Clang 上会触发 -Wignored-qualifiers（-Werror 下失败），故先按
 * is_function 分派。引用类型加 cv 会被语言忽略（const T& 仍是 T&），无需特判。 */
namespace detail
{
template <typename T, bool = is_function<T>::value>
struct add_const_impl
{
	typedef const T type;
};

template <typename T>
struct add_const_impl<T, true>
{
	typedef T type;
};

template <typename T, bool = is_function<T>::value>
struct add_volatile_impl
{
	typedef volatile T type;
};

template <typename T>
struct add_volatile_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_const : detail::add_const_impl<T>
{
};

template <typename T>
struct add_volatile : detail::add_volatile_impl<T>
{
};

template <typename T>
struct add_cv
{
	typedef typename add_const<typename add_volatile<T>::type>::type type;
};

/* ── make_signed / make_unsigned ──
 * 只覆盖整型表：枚举仅当有 __underlying_type 内建（CXX14_TT_UNDERLYING_TYPE）
 * 时按底层类型映射，无内建时诚实失败（无 type）；bool 被标准排除；
 * long long 族按扩展类型纳入；wchar_t 按**宽度**映射为 int / unsigned int
 * （与 libstdc++ 一致；按 is_signed<wchar_t> 映射在部分平台会错）；
 * 公开层保留 cv。 */
namespace detail
{
template <typename T>
struct make_signed_impl
{
};

template <>
struct make_signed_impl<char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<signed char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<unsigned char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<short>
{
	typedef short type;
};

template <>
struct make_signed_impl<unsigned short>
{
	typedef short type;
};

template <>
struct make_signed_impl<int>
{
	typedef int type;
};

template <>
struct make_signed_impl<unsigned int>
{
	typedef int type;
};

template <>
struct make_signed_impl<long>
{
	typedef long type;
};

template <>
struct make_signed_impl<unsigned long>
{
	typedef long type;
};

template <>
struct make_signed_impl<platform::compiler::long_long>
{
	typedef platform::compiler::long_long type;
};

template <>
struct make_signed_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::long_long type;
};

/* wchar_t 按**宽度**映射到同宽带符号类型（BUG-TT-007）：4 字节实现
   （Linux/macOS 等 LP64 平台）→ int；2 字节实现（Windows/MSVC/MinGW、
   -fshort-wchar）→ short。libstdc++ 的 __make_signed(wchar_t) 在 Linux
   两端恒为 int（wchar_t 32 位），4 字节分支与之对齐；16 位分支对齐
   MSVC/MinGW 的 std::make_signed<wchar_t>（short）。旧实现硬编码 int，
   在 16 位 wchar_t 上是 4 字节错误结果。 */
template <>
struct make_signed_impl<wchar_t>
{
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), int, short>::type
		type;
};

#if CXX14_TT_CXX11
/* A2 衍生（C++11+ 档）：char16_t / char32_t 是整型，std::make_signed 按**宽度**
   映射到同宽有符号整型（libstdc++/libc++ 实测：char16_t -> short、
   char32_t -> int；二者本身就是无符号整型，但不重新映射到自身，标准按
   「同宽有符号整型」给出）。C++98 档不出现这两个名字。 */
template <>
struct make_signed_impl<char16_t>
{
	typedef short type;
};

template <>
struct make_signed_impl<char32_t>
{
	typedef int type;
};
#endif // CXX14_TT_CXX11

template <typename T>
struct make_unsigned_impl
{
};

template <>
struct make_unsigned_impl<char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<signed char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<unsigned char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<unsigned short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<unsigned int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<unsigned long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<platform::compiler::long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<wchar_t>
{
	/* 与 make_signed<wchar_t> 同理（BUG-TT-007）：4 字节 → unsigned int，
	   2 字节 → unsigned short。 */
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), unsigned int,
	                    unsigned short>::type type;
};

#if CXX14_TT_CXX11
/* A2 衍生（C++11+ 档）：见 make_signed_impl<char16_t/char32_t> 的说明。 */
template <>
struct make_unsigned_impl<char16_t>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<char32_t>
{
	typedef unsigned int type;
};
#endif // CXX14_TT_CXX11

/* 枚举支持（BUG-TT-006）：C++14 std 的 make_signed/make_unsigned 接受枚举，
   按底层类型映射（GCC 6.4 libstdc++：__make_signed(__underlying_type(T))）。
   C++98 没有标准手段取底层类型；仅当平台层探测到 __underlying_type 内建
   （CXX14_TT_UNDERLYING_TYPE）时支持，否则 make_signed<Enum>::type 仍是
   "无 type"的诚实失败（文档记录）。注意必须先按 is_enum 分派再碰
   make_*_impl：枚举在 impl 主模板里没有 type，直接实例化 ::type 是硬错误。 */
template <typename T, bool = is_enum<T>::value>
struct make_signed_dispatch : make_signed_impl<T>
{
};

#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct make_signed_dispatch<T, true> : make_signed_impl<__underlying_type(T)>
{
};
#endif

template <typename T, bool = is_enum<T>::value>
struct make_unsigned_dispatch : make_unsigned_impl<T>
{
};

#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct make_unsigned_dispatch<T, true>
	: make_unsigned_impl<__underlying_type(T)>
{
};
#endif
} // namespace detail

template <typename T>
struct make_signed : detail::make_signed_dispatch<T>
{
};

/* cv 形态：在基础类型结果上原样恢复 cv（标准语义）。 */
template <typename T>
struct make_signed<const T>
{
	typedef typename make_signed<T>::type const type;
};

template <typename T>
struct make_signed<volatile T>
{
	typedef typename make_signed<T>::type volatile type;
};

template <typename T>
struct make_signed<const volatile T>
{
	typedef typename make_signed<T>::type const volatile type;
};

template <typename T>
struct make_unsigned : detail::make_unsigned_dispatch<T>
{
};

template <typename T>
struct make_unsigned<const T>
{
	typedef typename make_unsigned<T>::type const type;
};

template <typename T>
struct make_unsigned<volatile T>
{
	typedef typename make_unsigned<T>::type volatile type;
};

template <typename T>
struct make_unsigned<const volatile T>
{
	typedef typename make_unsigned<T>::type const volatile type;
};

/* ────────────────────── decay ──────────────────────
 *
 * 规则（[meta.trans.other]）：
 *   1) 先 remove_reference；
 *   2) 数组类型 → 去掉最外层维度后加指针（int[3] -> int*，
 *      int[3][4] -> int(*)[4]，const int[3] -> const int*）；
 *   3) 函数类型 → 函数指针；
 *   4) 其它 → remove_cv。 */
namespace detail
{
/* decay 分派：数组 -> 元素指针；函数 -> 加指针（cv 限定函数类型返回自身，
   由 add_pointer 分派）；其它 -> 去 cv。
   注意不能用 conditional 一次性写出三个分支——conditional 的类型实参不是
   惰性的，对 cv 限定函数类型会构造非法的"指向 cv 函数的指针"而硬错误。 */
template <typename T, bool = is_array<typename remove_reference<T>::type>::value,
          bool = is_function<typename remove_reference<T>::type>::value>
struct decay_impl
{
	typedef typename remove_cv<typename remove_reference<T>::type>::type type;
};

template <typename T>
struct decay_impl<T, true, false>
{
	typedef typename remove_extent<typename remove_reference<T>::type>::type
		*type;
};

template <typename T>
struct decay_impl<T, false, true>
{
	typedef typename add_pointer<typename remove_reference<T>::type>::type type;
};
} // namespace detail

template <typename T>
struct decay : detail::decay_impl<T>
{
};

/* ────────────────────────────── declval ────────────────────────────── */

namespace detail
{
/* declval 的返回形态：
   - 普通类型 T -> T &（C++98 没有右值引用，统一给左值引用，**这是近似**）；
   - 引用类型 T -> 剥引用后再加 &（`declval<const T &>()` 这种调用点形态很常见，
     直接 `T &` 会形成"引用的引用"硬错误）；
   - void 及其 cv 形态 -> void（`void &` 非法，标准里 declval<void>() 也是 void）。 */
template <typename T>
struct declval_result
{
	typedef typename remove_reference<T>::type &type;
};

template <>
struct declval_result<void>
{
	typedef void type;
};

template <>
struct declval_result<const void>
{
	typedef void type;
};

template <>
struct declval_result<volatile void>
{
	typedef void type;
};

template <>
struct declval_result<const volatile void>
{
	typedef void type;
};
} // namespace detail

/* 只声明不定义：declval 只能在 sizeof / 模板实参等**未求值**场景使用。
   C++98 里 `declval<T>()` 给的是左值引用（C++11 declval 是 xvalue）；该差异
   会影响"目标是引用"的判定，is_convertible 已对"非 const 左值引用目标"在
   内部改用"按值返回制造 prvalue"的探针修正（见 is_convertible 注释）。 */
/* C++98 单一语义：declval 声明为 `CXX14_DETAIL_NOEXCEPT`（C++98 的“不抛”规格）。
   更高版本编译器按语言规则把 CXX14_DETAIL_NOEXCEPT 视为 noexcept(true)，消费方的 noexcept
   传播链同样可依赖「declval 不抛」这一性质（不改变库声明与语义）。 */
template <typename T>
typename detail::declval_result<T>::type declval() CXX14_DETAIL_NOEXCEPT;

/* ────────────────────── common_type（B 项：1~8 元定长）──────────────────────
 *
 * C++14 变参模板；C++98 用「哨兵 + 定长偏特化」模拟 1~8 元（>8 元编译失败
 * = 诚实失败；0 元形态只用于 SFINAE，C++98 无法表达）。
 * 2 元语义与 std 一致：decay 后条件表达式的公共类型；两边都是 void 时结果
 * 为 void。实现用 __typeof__（GNU/Clang 设施）。
 * B 边界：无公共类型时 std 可用于 SFINAE，本实现实例化 ::type 时硬错误；
 * 元数上限 8；0 元形态不可表达（落到未定义主模板）。 */
namespace detail
{
/* 哨兵类型：表示尾随实参未使用。用户不应显式使用。 */
struct none
{
};
/* R2 修复（BUG-TT-R2-001 二期）：GCC -Wextra 对「枚举 + 非枚举」操作数条件表达式告警
   （项目 -Werror 下使 common_type<枚举, 算术> 实例化即失败）。首版用「定义处最小诊断
   pragma 窗」在 GCC 4.4/4.8 上对模板实例化点无效（实例化告警取实例化点 pragma 状态），
   故改为结构等价、无告警的表达式：对含枚举操作数的条件表达式，先对两操作数做一元
   `+`（触发整型提升/通常一元转换，即标准常规算术转换的第一步），再取条件表达式类型；
   非枚举路径保持原表达式（指针/类类型等语义不变）。 */
/* 分派条件：仅当「涉及枚举」且「两侧不是同一类型」时走一元 + 提升路径。
   同一枚举类型（decay 后相同）必须保持枚举类型（std：common_type<E,E>::type = E），
   且同型枚举的条件表达式不触发 GCC -Wextra；两侧不同枚举（如 E1/E2）走提升路径
   同时消掉 GCC -Wenum-compare（该告警在基线同样存在）。 */
template <typename A, typename B,
          bool = (is_enum<A>::value || is_enum<B>::value)
                 && !is_same<A, B>::value>
struct common_type2_expr
{
	typedef typename decay<CXX14_TYPEOF(false ? declval<A>() : declval<B>())>::type type;
};

template <typename A, typename B>
struct common_type2_expr<A, B, true>
{
	typedef typename decay<CXX14_TYPEOF(false ? +declval<A>() : +declval<B>())>::type type;
};

template <typename A, typename B, bool = is_void<A>::value && is_void<B>::value>
struct common_type2_impl
{
	// 与 std 定义一致：条件表达式结果再 decay。C++98 的 declval<A>() 返回
	// A&（左值），条件表达式因此是左值——MSVC 的 CXX14_TYPEOF=decltype 会给出
	// 「T&」（如 int*&），而 GNU __typeof__ 给出 T；统一 decay 后两端一致，
	// 否则 common_type<int*,int*>::type 在 MSVC 上是 int*&，unique_ptr 的
	// std::less<common_type<...>> 比较会因参数类型不匹配而编译失败。
	typedef typename common_type2_expr<A, B>::type type;
};

/* 两边（decay 后）都是 void：结果是 void。 */
template <typename A, typename B>
struct common_type2_impl<A, B, true>
{
	typedef void type;
};

template <typename A, typename B>
struct common_type2
	: common_type2_impl<typename decay<A>::type, typename decay<B>::type>
{
};
} // namespace detail

template <typename T1 = detail::none, typename T2 = detail::none,
          typename T3 = detail::none, typename T4 = detail::none,
          typename T5 = detail::none, typename T6 = detail::none,
          typename T7 = detail::none, typename T8 = detail::none>
struct common_type
	: detail::common_type2<
		  typename common_type<T1, T2, T3, T4, T5, T6, T7>::type, T8>
{
};

/* 1~7 元：左结合递归（1 元 = decay<T1>）。 */
template <typename T1>
struct common_type<T1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: decay<T1>
{
};

template <typename T1, typename T2>
struct common_type<T1, T2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<T1, T2>
{
};

template <typename T1, typename T2, typename T3>
struct common_type<T1, T2, T3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2>::type, T3>
{
};

template <typename T1, typename T2, typename T3, typename T4>
struct common_type<T1, T2, T3, T4, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3>::type, T4>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5>
struct common_type<T1, T2, T3, T4, T5, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4>::type, T5>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
struct common_type<T1, T2, T3, T4, T5, T6, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5>::type, T6>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
struct common_type<T1, T2, T3, T4, T5, T6, T7, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5, T6>::type, T7>
{
};

/* 0 元形态不可表达（std 仅供 SFINAE）：common_type<> 落到全哨兵特化，
   只声明不定义（诚实失败）。 */
template <>
struct common_type<detail::none, detail::none, detail::none, detail::none,
                   detail::none, detail::none, detail::none, detail::none>;

/* ────────────────────────────── is_convertible ────────────────────────────── */

/* ── 构造/转换/赋值近似的共享部件 ──
 * constructible1_expr_id：__typeof__ 表达式 SFINAE 的载体。
 * copy_construct_probe：目标类是否可拷贝构造 —— CXX14_TT_EXPR_SFINAE_SAFE
 *   （GCC 5.x）用表达式 SFINAE 精确判定（私有构造/抽象类型为替换失败）；
 *   其它编译器乐观判真（C++98 无法安全判定可访问性，保守判假会禁掉 pair/
 *   容器的元素构造与赋值，B 类近似）。
 * constructible1_same_source<To, From>：From 退化后是否为 To 或其派生类。
 * constructible_ref_probe：用引用绑定代替按值形参，避免目标拷贝构造不可访问
 *   时的硬错误。 */
namespace detail
{
namespace type_traits
{
/* 1.0.3 公开面收缩（extra-audit L8）：构造/转换近似所需的 SFINAE 探针
 * 只在 detail::type_traits 内可见，公开 trait 名不变。 */
template <typename T>
struct constructible1_expr_id
{
	typedef T type;
};

template <typename T>
struct copy_construct_probe
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
{
	template <typename T2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(T2(*(const T2 *)0))>::type *);

	template <typename T2>
	static char (&test(...))[2];

	/* bool 化的 value（同 is_pointer_formable）：消除匿名 enum 作模板实参的
	 * -Wunnamed-type-template-args；类外定义避免旧 g++ -O0 的 ODR 未定义引用。 */
	static const bool value = (sizeof(test<T>(0)) == 1);
};

template <typename T>
const bool copy_construct_probe<T>::value;
#else
	: true_type
{
};
#endif

/* 访问无关的“基类关系”判定（A-R4-TRAITS-001 修复）。
 *
 * 为什么不能直接用库内 is_base_of：其实现是 C++98 指针转换探针
 * （`static_cast<D *>(0)` → `B *` 形参），而**访问/歧义检查不参与 SFINAE**，
 * 私有/保护/歧义基类在 GCC 4.4–12 上是**硬编译错误**（见 is_base_of 注释
 * 的“已知局限”）。而 constructible1_same_source 需要的只是“是否同型/派生
 * 的**关系**”（决定走拷贝构造探针还是引用探针），与可访问性无关；这里改用
 * 编译器经典集内建 `__is_base_of`（GCC 4.4+/Clang/MSVC 均提供，访问无关，
 * 对私有/保护/歧义基类一律判真），把 is_convertible/is_constructible 的
 * 类目标路径从“硬错误”降级为“假阳性优先”的可判定近似（契约 §2.2/§7 #10）。
 * 无经典集内建的未知编译器回退库内 is_base_of 探针（残余硬错误边界，
 * 文档登记）。 */
#if defined(CXX14_TT_CLASSIC)
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_access_agnostic : false_type
{
};

template <typename B, typename D>
struct is_base_of_access_agnostic<B, D, true>
	: integral_constant<bool,
	    __is_base_of(typename remove_cv<B>::type,
	                 typename remove_cv<D>::type)>
{
};
#else
template <typename B, typename D>
struct is_base_of_access_agnostic
	: is_base_of<typename remove_cv<B>::type,
	             typename remove_cv<D>::type>
{
};
#endif

template <typename T, typename A1>
struct constructible1_same_source
	: integral_constant<bool,
	    is_same<typename remove_cv<
	                typename remove_reference<A1>::type>::type,
	            typename remove_cv<T>::type>::value
	        || (is_class<typename remove_cv<
	                 typename remove_reference<A1>::type>::type>::value
	            && is_class<typename remove_cv<T>::type>::value
	            && is_base_of_access_agnostic<
	                   typename remove_cv<T>::type,
	                   typename remove_cv<
	                       typename remove_reference<A1>::type>::type>::value)>
{
};

template <typename From, typename To>
struct constructible_ref_probe
{
	static char test(const To &);

	static char (&test(...))[2];

	/* bool 化的 value（同 is_pointer_formable）：匿名 enum 常量在旧编译器上作
	 * 模板实参/跨实例比较会触发 -Wunnamed-type-template-args / 无匹配
	 * AssertionResult；类外定义避免旧 g++ -O0 的 ODR 未定义引用。 */
	static const bool value = (sizeof(test(declval<From>())) == 1);
};

template <typename From, typename To>
const bool constructible_ref_probe<From, To>::value;

/* 探针安全入口（1.1.2 左右值探针修复）：源为 cv/ref 限定函数类型
   （abominable）时，declval<From>() 既不能形成“引用限定函数类型的引用”，
   也不存在任何可构造/可转换的表达式；C++14 std 对这类源的
   is_constructible / is_convertible 恒为 false。旧探针直接实例化
   declval<abominable> 会硬错误（老编译器无 __is_convertible/__is_constructible
   内建、走模板探针时必现），故先按 is_abominable_function 分派为假。 */
template <typename From, typename To,
          bool = is_abominable_function<From>::value>
struct constructible_ref_probe_safe : constructible_ref_probe<From, To>
{
};

template <typename From, typename To>
struct constructible_ref_probe_safe<From, To, true> : false_type
{
};

/* ── 可访问性感知的类目标构造/隐式转换探针（1.1.3 特殊成员/访问控制修复）──
 *
 * 背景：旧近似用 `test(const To&)` 引用绑定探针判断"源不同型 → 转换构造函数
 * 场景"。当转换为 **不可访问（私有/受保护）转换构造函数** 时，重载决议中的
 * 访问错误在 GCC 4.4–12 等无 __is_constructible 内建档**不参与替换失败**，
 * 是硬编译错误——与 N1/N2「假阳性优先、绝不硬错误」策略矛盾（1.1.3 实测：
 * `is_constructible<私有转换构造类, int>` 在模拟回退档直接编译失败）。
 *
 * 有表达式 SFINAE 的档（CXX14_TT_EXPR_SFINAE_SAFE，GCC 5+ 无内建档/有内建但无 __is_convertible 的 GCC 10–12 档）：
 *   * direct-init 探针 `To(declval<From>())`（explicit 构造参与、访问检查在
 *     __typeof__ 直接上下文中为替换失败）→ is_constructible 语义；
 *   * implicit 探针 `implicit_conversion_sink<To>(declval<From>())`（实参按值
 *     传递 = 复制初始化，explicit 构造不参与、访问检查参与）→ is_convertible
 *     语义。
 * 无表达式 SFINAE 的档（GCC 4.4–4.9）：保持旧引用绑定探针（残余访问硬错误
 * 边界，见契约 §2.2 与 docs/验证/1.1.3/type_traits.md 登记）。
 * abominable（cv/ref 限定函数类型）源不存在构造/转换表达式，分派为假（同
 * 1.1.2 修复）。 */
template <typename To>
void implicit_conversion_sink(To);

/* ── 值类别感知的探针源表达式（1.1.4 explicit/safe-bool/隐式转换/move-only 修复）──
 *
 * 1.1.3 的表达式探针仍用 `declval<From>()` 作源；cxx14 的 declval 在 C++98 单一
 * 语义下恒返左值（A52）。在 C++11+ 标准模式里 std 的 declval<From>() 对非引用源
 * 是 rvalue（From&&）、对右值引用源是 xvalue，导致：
 *   * move-only 类型：`is_move_constructible<MoveOnly>`、`is_convertible<MoveOnly&&,
 *     MoveOnly>`、`is_constructible<T, T&&>` 走拷贝探针/左值源 → 判假（std 判真）；
 *   * 只接受非 const 左值引用的构造/转换（`C(int&)`、`C(volatile int&)`）对右值源
 *     被误判真；只接受右值引用的构造（`C(int&&)`）被误判假；
 *   * 显式拷贝构造/删除移动等重载决议差异被掩盖。
 * 本辅助按 From 的值类别产出源表达式：lvalue 引用源 → 左值；其余源（C++11+）→
 * rvalue（`remove_reference<From>::type&&`）。C++98 档无右值引用，保持左值近似。
 * void / abominable 源在调用点先行分派为假，不实例化本辅助。 */
template <typename From, bool = is_lvalue_reference<From>::value>
struct probe_source_expr
{
#if CXX14_TT_CXX11
	static typename remove_reference<From>::type &&make();
#else
	static From &make();
#endif
};

template <typename From>
struct probe_source_expr<From, true>
{
	static From make();
};

#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
template <typename From, typename To>
struct constructible1_direct_init_expr_impl
{
	template <typename F, typename T2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(T2(probe_source_expr<F>::make()))>::type *);

	template <typename F, typename T2>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<From, To>(0)) == 1);
};

template <typename From, typename To>
const bool constructible1_direct_init_expr_impl<From, To>::value;

template <typename From, typename To>
struct is_convertible_implicit_expr_impl
{
	template <typename F, typename T2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(implicit_conversion_sink<T2>(
	                         probe_source_expr<F>::make()))>::type *);

	template <typename F, typename T2>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<From, To>(0)) == 1);
};

template <typename From, typename To>
const bool is_convertible_implicit_expr_impl<From, To>::value;

/* 标量/指针/枚举等非类目标（1.1.4）：direct-init 表达式。非枚举目标用
   `static_cast<To>(源)`（与 direct-init 对 explicit 转换函数、数组/函数退化、
   指针标准转换的判定一致；实测 static_cast 探针与 std::is_constructible 在
   非枚举非引用目标上逐项一致）；枚举目标不能用 static_cast（int→enum 的显式
   转换会被误判真），故枚举目标仅对类/联合源用 static_cast（explicit 转换函数
   到枚举），其余源回退 is_convertible。 */
template <typename From, typename To>
struct static_cast_expr_probe
{
	template <typename F, typename T2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(static_cast<T2>(
	                         probe_source_expr<F>::make()))>::type *);

	template <typename F, typename T2>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<From, To>(0)) == 1);
};

template <typename From, typename To>
const bool static_cast_expr_probe<From, To>::value;

/* 枚举目标且源为类/联合：允许显式转换函数；其余枚举目标回退 is_convertible。 */
template <typename From, typename To,
          bool = is_abominable_function<From>::value || is_void<From>::value
                 || (is_enum<To>::value
                     && !(is_class<typename remove_cv<
                              typename remove_reference<From>::type>::type>::value
                          || is_union<typename remove_cv<
                              typename remove_reference<From>::type>::type>::value))>
struct constructible_target_expr_select
	: static_cast_expr_probe<From, To>
{
};

template <typename From, typename To>
struct constructible_target_expr_select<From, To, true>
	: integral_constant<bool, is_convertible<From, To>::value>
{
};
#else
template <typename From, typename To>
struct constructible1_direct_init_expr_impl
	: constructible_ref_probe_safe<From, To>
{
};

template <typename From, typename To>
struct is_convertible_implicit_expr_impl
	: constructible_ref_probe_safe<From, To>
{
};
#endif

template <typename From, typename To,
          bool = is_abominable_function<From>::value || is_void<From>::value>
struct constructible1_direct_init_expr
	: constructible1_direct_init_expr_impl<From, To>
{
};

template <typename From, typename To>
struct constructible1_direct_init_expr<From, To, true> : false_type
{
};

template <typename From, typename To,
          bool = is_abominable_function<From>::value || is_void<From>::value>
struct is_convertible_implicit_expr
	: is_convertible_implicit_expr_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_implicit_expr<From, To, true> : false_type
{
};
} // namespace type_traits
} // namespace detail

namespace detail
{
/* 尺寸探针：To 形参可接受 declval<From>() 时返回 char（尺寸 1），
   否则落到省略号版本（尺寸 2）。这就是 C++98 下判断"是否能隐式转换"的
   标准技巧，不依赖任何内建 trait。 */
template <typename From, typename To>
struct is_convertible_probe
{
	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(declval<From>())) == 1;
};

/* 类外定义（odr-use 链接期需要单一强符号；1.1.9 BUG-TT-017）。 */
template <typename From, typename To>
const bool is_convertible_probe<From, To>::value;

/* 探针安全入口（1.1.2 左右值探针修复）：abominable（cv/ref 限定函数类型）
   作为转换源时 std::is_convertible 恒为 false；旧探针的 declval<From>() 对这种
   类型是硬错误（引用限定函数类型不能形成引用），故分派为假。 */
template <typename From, typename To,
          bool = is_abominable_function<From>::value>
struct is_convertible_probe_safe : is_convertible_probe<From, To>
{
};

template <typename From, typename To>
struct is_convertible_probe_safe<From, To, true> : false_type
{
};

/* 目标为“非 const 左值引用”（含 volatile）时，C++11 的 declval<From>() 是
   xvalue/prvalue，不能绑定非 const 左值引用；旧左值 declval 近似判得过宽。
   修正：用“只声明不定义、按值返回 From”制造 prvalue，再交给 To 形参做引用
   绑定判定。按源类别分派：
     0 = 标量/指针/成员指针/数组：非 const 左值引用目标一律不可绑定，直接假；
     1 = 非抽象类/联合：用按值返回制造 prvalue，走引用绑定探针；
     2 = 抽象类：不能作返回类型，回退旧左值探针（无法消除的近似，不引入假阴性）；
     3 = 函数类型 / 右值引用源：回退旧左值探针，不新增假阴性。
   仅在提供经典集内建（CXX14_TT_CLASSIC：GCC 4.4+/Clang/MSVC）时启用。 */
/* rvalue 只能绑定到“const 且非 volatile”的左值引用（const T&）；
   volatile 限定（含 const volatile）左值引用不能绑定临时量。故目标为
   const T&（T 无 volatile）时旧左值探针与 std 一致，其它引用目标走右值源。 */
template <typename T>
struct is_const_nonvolatile
	: integral_constant<bool, is_const<T>::value && !is_volatile<T>::value>
{
};

template <typename From, typename To>
struct is_convertible_needs_rvalue_probe
	: integral_constant<bool,
	    is_lvalue_reference<To>::value
	    && !is_const_nonvolatile<
	           typename remove_reference<To>::type>::value
	    && !is_lvalue_reference<From>::value>
{
};

/* T 是按值返回制造出来的 prvalue 静态类型（非引用源即 From 本身）。 */
template <typename T, typename To>
struct is_convertible_prvalue_probe
{
	/* 只声明不定义：仅在 sizeof 未求值场景使用。 */
	static T make_rvalue();

	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(make_rvalue())) == 1;
};

/* 类外定义（odr-use 链接期需要单一强符号；1.1.9 BUG-TT-017）。 */
template <typename T, typename To>
const bool is_convertible_prvalue_probe<T, To>::value;

#if defined(CXX14_TT_CLASSIC)
/* 右值源类别（0/1/2/3 见 is_convertible_rvalue_dispatch 注释）。C++98 里
   不存在“引用但非左值引用”的类型；更高版本编译器下若出现右值引用源，
   它不在本库 C++98 语义模型内（不保证判定精度，保持旧左值探针）。 */
template <typename From, bool = is_reference<From>::value>
struct is_convertible_rvalue_category_ref : integral_constant<int, 3>
{
};

template <typename From>
struct is_convertible_rvalue_category_ref<From, false>
	: integral_constant<int,
	    is_array<From>::value
	        ? 0
	        : (is_function<From>::value
	               ? 3
	               : ((__is_class(From) || __is_union(From))
	                      ? (__is_abstract(From) ? 2 : 1)
	                      : 0))>
{
};

template <typename From>
struct is_convertible_rvalue_category
	: is_convertible_rvalue_category_ref<From>
{
};

/* 分派取值：
   0 = 非类/非联合且非函数（标量、指针、成员指针、数组）：直接假；
   1 = 类/联合且非抽象：按值返回制造 prvalue 后走引用绑定探针；
   2 = 抽象类：不能按值返回，回退旧左值探针（剩余近似，只可能假阳性）；
   3 = 函数类型 / 更高版本编译器下的右值引用源：回退旧左值探针（C++98 函数
       表达式恒为左值，与 std 对函数引用目标的结果一致；右值引用源不在本库
       C++98 语义模型内，不保证）。 */
template <typename From, typename To,
          int = is_convertible_rvalue_category<From>::value>
struct is_convertible_rvalue_dispatch;

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 0> : false_type
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 1>
	: integral_constant<bool, is_convertible_prvalue_probe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 2>
	: integral_constant<bool, is_convertible_probe_safe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 3>
	: integral_constant<bool, is_convertible_probe_safe<From, To>::value>
{
};
#endif

/* 值目标（非“非 const 左值引用”目标）的隐式转换探针选择（1.1.3 修复）：
   有表达式 SFINAE（GCC 5+ 无 __is_convertible 内建档）时统一走
   `implicit_conversion_sink<To>(declval<From>())`（复制初始化语义：explicit
   转换不参与、访问检查参与且在 __typeof__ 直接上下文中为替换失败）——修复
   私有/受保护转换运算符（`is_convertible<PrivConvOp, int>` 等）在旧按值探针
   `test(To)` 中“访问错误 = 硬错误”的形态（1.1.3 实测 GCC5–9 回退档）。
   无表达式 SFINAE 档（GCC 4.4–4.9）保持旧按值探针。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
template <typename From, typename To>
struct is_convertible_value_probe
	: detail::type_traits::is_convertible_implicit_expr<From, To>
{
};
#else
template <typename From, typename To>
struct is_convertible_value_probe : is_convertible_probe_safe<From, To>
{
};
#endif

template <typename From, typename To,
          bool = is_convertible_needs_rvalue_probe<From, To>::value>
struct is_convertible_probe_select : is_convertible_value_probe<From, To>
{
};

#if defined(CXX14_TT_CLASSIC)
template <typename From, typename To>
struct is_convertible_probe_select<From, To, true>
	: is_convertible_rvalue_dispatch<From, To>
{
};
#endif

/* 按"源/目标是否为（可 cv）void"分派：
   0 = 普通情形，走探针；
   1 = 源为 void、目标非 void：不存在从 void 表达式到非 void 的转换，假；
   2 = 目标为 void、源非 void：没有"转换为 void"的隐式转换，假；
   3 = 两边都是 void（可带 cv）：真（std::is_convertible<void, void> 为真）。

   不能省掉 void 的直接原因：`char test(void)` / `char test(To)`（To 为 void）
   这种形参表达式本身就是硬错误，探针无法成形。 */
template <typename From, typename To,
          int = (is_void<From>::value ? 1 : 0) + (is_void<To>::value ? 2 : 0)>
struct is_convertible_impl;

/* 目标形态分派（BUG-TT-008）：目标为函数/数组类型时标准判假；目标为抽象类
   （按值）时抽象类不能作按值形参、std 判假。旧实现把这两种目标直接交给
   探针实例化：`static char test(Abstract)` 是硬错误（实测 g++15/g++5.4），
   函数/数组目标虽靠 && 求值短路为假、探针仍会被实例化。先分派再进探针。 */
template <typename From, typename To,
          bool = is_function<To>::value || is_array<To>::value
                 || is_abstract_class<To>::value>
struct is_convertible_impl_0 : false_type
{
};

/* 类/联合目标的转换探针（N1 修复）：按值形参 `test(To)` 在“From 是 To
   同型/派生”时需要 To 的拷贝构造，其不可访问在 GCC 4.4.7/5.4 上是硬错误
   （如 pair 的隐式转换 SFINAE 会实例化 is_convertible<const NonCopy&,NonCopy>）。
   分派：
     - 源为同型/派生 → copy_construct_probe（拷贝构造判定，GCC5 精确、
       老编译器乐观真）；
     - 源不同型 → 引用绑定探针（转换到 const To&，不触碰 To 的拷贝构造；
       语义与“隐式转换到 To”等价，排除 explicit 转换构造函数）。
   非类目标仍走原按值探针（标量/指针/引用转换与访问无关）。 */
template <typename From, typename To,
          bool = is_class<To>::value || is_union<To>::value>
struct is_convertible_class_impl : is_convertible_probe_select<From, To>
{
};

/* 1.1.4 move-only/explicit 修复：表达式 SFINAE 档上，同型/派生源也统一走
   implicit 表达式探针（复制初始化语义：explicit 拷贝/移动与 deleted 移动参与
   重载决议、访问错误为替换失败、源值类别按 From 区分）。旧实现同型/派生源走
   copy_construct_probe（只看 `const T&` 拷贝形态）：对 move-only 右值源判假、
   对显式拷贝构造判真、对 deleted 移动判真。无表达式 SFINAE 档（GCC 4.4–4.9）
   保持旧分派（N1 乐观近似）。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
template <typename From, typename To,
          bool = detail::type_traits::constructible1_same_source<To, From>::value>
struct is_convertible_class_same_source_impl
	: detail::type_traits::is_convertible_implicit_expr<From, typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_same_source_impl<From, To, true>
	: detail::type_traits::is_convertible_implicit_expr<From, typename remove_cv<To>::type>
{
};
#else
template <typename From, typename To,
          bool = detail::type_traits::constructible1_same_source<To, From>::value>
struct is_convertible_class_same_source_impl
	: detail::type_traits::constructible_ref_probe_safe<From, typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_same_source_impl<From, To, true>
	: detail::type_traits::copy_construct_probe<typename remove_cv<To>::type>
{
};
#endif

template <typename From, typename To>
struct is_convertible_class_impl<From, To, true>
	: is_convertible_class_same_source_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl_0<From, To, false>
	: is_convertible_class_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 0> : is_convertible_impl_0<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 1> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 2> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 3> : true_type
{
};
} // namespace detail

/* owner 内部契约：common_type/is_constructible 的尾随占位类型需跨模块共用
 * （chrono 的 common_type 偏特化要匹配 type_traits 自动补齐的 none）。
 * 以 cxx14::none 显式公开为内部契约；实体仍是 detail::none，ABI/语义不变。 */
using detail::none;

/* is_convertible<From, To>：From 能否隐式转换为 To（尺寸探针 + declval，
   覆盖隐式转换序列）。目标为“非 const 左值引用”（含 volatile）时按 C++11
   xvalue/prvalue 语义判定（标量/指针/数组/函数源判假，类源用 prvalue 探针）；
   const T&（T 非 volatile）目标仍走左值探针，与 std 一致。
   有 __is_convertible 内建（CXX14_TT_IS_CONVERTIBLE，GCC 13+/Clang/MSVC）时
   所有目标形态直接走内建，访问/歧义检查参与判定，语义与 std 一致。
   无内建（GCC 4.4–12、老 Clang）走 C++98 探针近似，B 类边界：抽象类源→非
   const 左值引用目标可能偏宽；私有/保护/歧义基类的引用/指针转换属风险形态，
   不实例化探针、假阳性优先判真但绝不硬错误；目标为函数/数组类型一律判假；
   To 必须完整类型；访问检查不参与 SFINAE（私有转换构造/运算符可能硬错误）。
   C++98 语言边界：无 deleted 函数，派生类隐式拷贝构造不可访问时
   is_convertible<Der&, Der>/is_copy_constructible<Der> 在 C++98 口径判真。 */
namespace detail
{
#if defined(CXX14_TT_IS_CONVERTIBLE)
/* 有内建：所有目标形态（值/引用/指针、cv 限定、引用包装）一律走内建。
   例外：cv/ref 限定函数类型（abominable function）作为 From 或 To 时标准
   一律判假；但 GCC 13 的 __is_convertible 对 abominable From 误报真，Clang 18
   对 abominable 实参直接硬错误，故先按 is_abominable_function 分派为假，不
   实例化内建（GCC 15 / 新 Clang 已对齐标准，此分派不改变其结论）。 */
template <typename From, typename To,
          bool = is_abominable_function<From>::value ||
                 is_abominable_function<To>::value>
struct is_convertible_builtin_select
	/* 必须经 integral_constant 中转：is_convertible_impl 只是 value 载体，
	   直接继承会让 is_convertible<T,U>::type 消失（C++11 契约要求
	   integral_constant::type；type_traits 模块测试 unary_test.cpp 当场抓到）。 */
	: integral_constant<bool, CXX14_TT_IS_CONVERTIBLE(From, To)>
{
};

template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true> : false_type
{
};
#else
/* 无内建：访问风险预分类（细节见公共 is_convertible 注释）。
   形态编号：0 = 无风险；1 = 类引用目标；2 = 类指针目标。 */
template <typename From, typename To>
struct is_convertible_access_risk_shape
{
	typedef typename remove_cv<
	    typename remove_reference<From>::type>::type from_object;
	typedef typename remove_cv<
	    typename remove_reference<To>::type>::type to_object;
	typedef typename remove_cv<
	    typename remove_pointer<from_object>::type>::type from_core;
	typedef typename remove_cv<
	    typename remove_pointer<to_object>::type>::type to_core;

	enum
	{
		/* 目标为“类引用”（T& / const T& / volatile T& / const volatile T&）
		   且源对象为**不同**类类型：派生→基类的引用绑定可能触发访问硬错误。
		   同型源（含 const T& → T& 这类 cv 方向）由内建/同型分支判定，不算
		   访问风险：旧编译器无内建时 __is_base_of<T,T> 为真，若计为风险会
		   把 ``const T* -> T*`` / ``const T& -> T&`` 误判为 true
		   （GCC 4.4.7 / Clang 3.4.2 实测 is_convertible<const movable*,
		   movable*> == true，进而让 tag<const T>→T 的转发构造被启用）。 */
		ref_class = is_reference<To>::value && is_class<to_object>::value
		            && is_class<from_object>::value
		            && !is_same<from_object, to_object>::value,
		/* 目标为“指向类的指针”（T* / const T* / T* const / T* const& 等，
		   含顶层 cv 与引用包装）且源为“不同类指针”：派生类指针→基类指针。 */
		ptr_class = is_pointer<to_object>::value && is_class<to_core>::value
		            && is_pointer<from_object>::value
		            && is_class<from_core>::value
		            && !is_same<from_core, to_core>::value,
		value = ref_class ? 1 : (ptr_class ? 2 : 0)
	};
};

#if defined(CXX14_TT_CLASSIC)
template <typename From, typename To,
          int = is_convertible_access_risk_shape<From, To>::value>
struct is_convertible_access_risk : false_type
{
};

/* 类引用目标：源（去引用/cv 后）为类且与被引用类存在基类关系 → 风险。
   __is_base_of 访问无关：公开单继承时判真正确，私有/保护/歧义基类时为
   假阳性（契约 §2.2/§7 #10 登记的保守近似）。非 const 左值引用目标由
   “右值源”探针安全处理（is_convertible_needs_rvalue_probe），保持原精确
   路径，避免把已正确的值改成假阳性。 */
template <typename From, typename To>
struct is_convertible_access_risk<From, To, 1>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_reference<To>::type>::type,
	           typename remove_cv<
	               typename remove_reference<From>::type>::type)>
{
};

/* 类指针目标：源/目标被指类存在基类关系 → 风险（同上，假阳性优先）。 */
template <typename From, typename To>
struct is_convertible_access_risk<From, To, 2>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<To>::type>::type>::type>::type,
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<From>::type>::type>::type>::type)>
{
};
#else
/* 无经典集内建（未知编译器）：无法做访问无关的基类关系预判，保留旧探针
   （残余硬错误边界，文档登记）。 */
template <typename From, typename To>
struct is_convertible_access_risk : false_type
{
};
#endif

template <typename From, typename To,
          bool = is_convertible_access_risk<From, To>::value>
struct is_convertible_builtin_select
	: integral_constant<bool, is_convertible_impl<From, To>::value>
{
};

/* 访问风险形态：宽判真（假阳性优先），不实例化转换探针 → 绝不硬错误。 */
template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true> : true_type
{
};
#endif
} // namespace detail

template <typename From, typename To>
struct is_convertible : detail::is_convertible_builtin_select<From, To>
{
};

/* ────────────────────── is_class / is_union（A 项：类别判定）──────────────────────
 *
 * 语义：std::is_class（**排除 union**）/ std::is_union（只判联合）。
 *
 * 精度分档：
 *   - 有经典集内建（GCC 4.4+ / Clang，CXX14_TT_CLASSIC）：用 __is_class /
 *     __is_union，**精确**（含 cv 剥离、完整/不完整类类型、union 区分）；
 *   - 无内建的编译器：is_class 回退成员数据指针探针（`int U::*` 对类与联合都
 *     合法），is_union **恒 false 近似**（C++98 标准手段无法区分类与联合）——
 *     即无内建时 `is_class<union>` 可能误判真、`is_union<union>` 误判假，
 *     回退前端不可用时文档记录为已知近似（P4：不假装精确）。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_class_impl : integral_constant<bool, __is_class(T)>
{
};

template <typename T>
struct is_union_impl : integral_constant<bool, __is_union(T)>
{
};
#else
/* 成员数据指针重载技巧：
   - 若 U 是类（或联合）类型，`int U::*` 是合法类型，第一个重载可行，
     返回 char（尺寸 1）；
   - 否则 `int U::*` 在模板实参替换阶段失败（SFINAE），落到省略号重载，
     返回 char(&)[2]（尺寸 2）。 */
template <typename U>
char is_class_probe(int U::*);

template <typename U>
char (&is_class_probe(...))[2];

template <typename T>
struct is_class_impl : integral_constant<bool, sizeof(is_class_probe<T>(0)) == 1>
{
};

/* 无 __is_union 内建：恒 false（近似，误判风险见上）。 */
template <typename T>
struct is_union_impl : false_type
{
};
#endif
} // namespace detail

/* 先剥 cv：标准 ::std::is_class<const C> / is_union<const U> 与去 cv 同值。 */
template <typename T>
struct is_class : detail::is_class_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_union : detail::is_union_impl<typename remove_cv<T>::type>
{
};

/* ────────────────────── is_enum / is_scalar / is_compound ──────────────────────
 *
 * is_enum 精度分档：
 *   - 有 __is_enum 内建（CXX14_TT_CLASSIC，GCC 4.4+/Clang）：精确判定；
 *   - 无内建：C++98 **排除法近似**——在 C++98 类型空间里去掉 void、算术、指针、
 *     引用、数组、函数、成员指针、类/联合之后，剩下的只可能是枚举（实现私有的
 *     扩展类型可能被误判为枚举）；回退路径里 is_class 探针对 union 判真，故
 *     union 不会被误判成枚举。 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_enum_impl : integral_constant<bool, __is_enum(T)>
{
};
#else
template <typename T>
struct is_enum_impl
	: integral_constant<bool, !is_void<T>::value && !is_arithmetic<T>::value
					&& !is_pointer<T>::value && !is_reference<T>::value
					&& !is_array<T>::value && !is_function<T>::value
					&& !is_member_pointer<T>::value && !is_class<T>::value>
{
};
#endif
} // namespace detail

template <typename T>
struct is_enum : detail::is_enum_impl<typename remove_cv<T>::type>
{
};

/* is_scalar：算术、枚举、指针、成员指针（C++98 无 nullptr_t）。
   CXX14_TT_BUILTIN_IS_SCALAR=1 时用内建；否则按上述类别组合（C++98
   类型空间内精确）。 */
#if CXX14_TT_BUILTIN_IS_SCALAR
template <typename T>
struct is_scalar : integral_constant<bool, __is_scalar(T)>
{
};
#else
#if CXX14_TT_CXX11
template <typename T>
struct is_scalar
	: integral_constant<bool, is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value
					|| detail::is_null_pointer_cxx11<T>::value>
{
};
#else
template <typename T>
struct is_scalar
	: integral_constant<bool, is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value>
{
};
#endif
#endif

/* is_compound：非基本类型且非 void（::std::is_compound<void> 为假）。 */
#if CXX14_TT_BUILTIN_IS_COMPOUND
template <typename T>
struct is_compound : integral_constant<bool, __is_compound(T)>
{
};
#else
template <typename T>
struct is_compound
	: integral_constant<bool, !is_fundamental<T>::value && !is_void<T>::value>
{
};
#endif

/* ────────────────────────────── is_base_of ────────────────────────────── */

namespace detail
{
/* 访问无关的「是基类」判定（不依赖任何编译器内建）。
 *
 * 旧 C++98 指针转换尺寸探针在私有/保护基类上触发访问检查、歧义基类上触发
 * 歧义检查，二者不参与模板替换失败 → 硬编译错误，而 [meta.rel] 要求
 * is_base_of 对这些形态返回 true。
 * 现用「双重转换函数 + 重载消歧」：Host 只声明 operator B cv*() 与
 * operator D cv*()；test(Host(), 0) 的两候选里，B 是 D 基类时模板候选按
 * [over.ics.rank]「最短子序列」规则胜出判真，否则落省略号兜底判假。候选比较
 * 不真正完成 D*→B* 转换，故访问/歧义检查不参与诊断：私有/保护/歧义/虚基
 * 一律判真且零硬错误。不完整 D 返回假（前置条件：D 需完整）。 */
template <typename B, typename D>
struct is_base_relation_probe
{
	struct Host
	{
		operator B const volatile *() const;
		operator D const volatile *();
	};

	template <typename T>
	static char test(D const volatile *, T);

	static char (&test(B const volatile *, int))[2];

	enum
	{
		value = ((sizeof(test(Host(), 0)) == 1) ? 1 : 0)
	};
};

/* 先用 is_class 把非类类型挡掉：Host 的双转换函数对非类 B/D 不可声明
   （`operator int const volatile *` 非法），必须分派为假；
   同型（含 cv 差异）由 is_same 单独判真（[meta.rel]：同一非联合类为真，
   且对不完整同型也成立）。B/D 已在下层剥 cv。 */
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_impl : false_type
{
};

template <typename B, typename D>
struct is_base_of_impl<B, D, true>
	: integral_constant<bool,
	    is_base_relation_probe<B, D>::value || is_same<B, D>::value>
{
};

/* 标准 is_base_of 忽略 cv：`is_base_of<const B, const D>` 与 <B, D> 同值。
   先剥 cv 再进判定，否则 cv 限定会拼出非法转换函数形态。
   类完整性探针：sizeof(T) 在替换期失败 → 假（不完整类/函数等）。
   只用于 is_base_of 的内建路径——标准要求 D 完整，本库既有行为对不完整 D
   返回假；守卫后保持该行为（__is_base_of 对不完整类型是硬错误而非 SFINAE）。 */
template <typename T>
struct is_complete_class_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<T>(0)) == 1);
};

template <typename T>
const bool is_complete_class_probe<T>::value;

#if defined(CXX14_TT_CLASSIC)
/* CXX14_TT_CLASSIC（GCC 4.4+/Clang/MSVC）档：完整类目标直接用 __is_base_of
   内建（访问无关；私有/保护/虚基/歧义基与 std 同值）；不完整/非类目标落到
   既有 C++98 重载消歧探针（不完整 D 返回假，保持原行为，不引入硬错误）。 */
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value
                 && is_complete_class_probe<B>::value
                 && is_complete_class_probe<D>::value>
struct is_base_of_cv_dispatch : is_base_of_impl<B, D>
{
};

template <typename B, typename D>
struct is_base_of_cv_dispatch<B, D, true>
	: integral_constant<bool, __is_base_of(B, D)>
{
};

template <typename B, typename D>
struct is_base_of_cv
	: is_base_of_cv_dispatch<typename remove_cv<B>::type,
	                         typename remove_cv<D>::type>
{
};
#else
template <typename B, typename D>
struct is_base_of_cv : is_base_of_impl<typename remove_cv<B>::type,
                                       typename remove_cv<D>::type>
{
};
#endif
} // namespace detail

/* is_base_of<B, D>：B 是否为 D 的基类（B == D 时为真，cv 限定忽略）。
 *
 * 访问无关：私有/保护/歧义基类以及虚基均判真（[meta.rel] 要求），不再硬错误
 * （A-R5-TT-001 修复）。精度分档：
 *   - CXX14_TT_CLASSIC 档（GCC 4.4+/Clang/MSVC）：完整类目标用 __is_base_of
 *     内建（**精确**，与 std 同值）；
 *   - 无内建档：纯 C++98 重载消歧探针（标准类型范围内等价）。
 *
 * 已知局限（如实登记，分档实现共同保持）：
 *   - 对不完整 D：无法完成基类关系判定，返回**假**（标准要求 D 完整，属前置
 *     条件；旧实现同样返回假，无回归）；
 *   - B == D 且两者为非类类型时按标准判假（如 is_base_of<int, int>）；
 *   - B 或 D 非类类型（含引用/数组/void/联合）一律判假（is_class 前置过滤），
 *     与 std 一致。 */
template <typename B, typename D>
struct is_base_of
	: integral_constant<bool, detail::is_base_of_cv<B, D>::value>
{
};

/* ────────────────────── is_empty（A 项：属性判定）──────────────────────
 *
 * 精度分档：
 *   - 有 __is_empty 内建（CXX14_TT_CLASSIC）：精确判定（空类、空基类派生类、
 *     cv 剥离；union 按标准判假）；
 *   - 无内建：回退「是类类型且 sizeof(T) == 1」的**近似**——只有 char 成员的类
 *     也会判真（假阳性），文档化（P4：不隐藏误判风险）。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_empty_impl : integral_constant<bool, __is_empty(T)>
{
};
#else
template <typename T, bool = is_class<T>::value>
struct is_empty_impl : false_type
{
};

template <typename T>
struct is_empty_impl<T, true> : integral_constant<bool, sizeof(T) == 1>
{
};
#endif
} // namespace detail

template <typename T>
struct is_empty : detail::is_empty_impl<typename remove_cv<T>::type>
{
};

/* ──────── is_polymorphic / is_abstract / has_virtual_destructor（B 项）────────
 *
 * 语义：类是否多态（含虚函数）/ 是否抽象类 / 是否有虚析构函数。
 *
 * 精度分档：
 *   - 三者都需要内建（__is_polymorphic / __is_abstract /
 *     __has_virtual_destructor），GCC 4.4+ 与 Clang 均提供
 *     （CXX14_TT_CLASSIC）→ **精确**；
 *   - 无内建的编译器：**恒 false 近似**（假阴性——多态/抽象/虚析构类会被判
 *     false；不会返回误导性 true）。C++98 标准模板技巧无法探测虚函数表。
 *   - 要求 T 为**完整类型**（标准要求；不完整类是硬错误），cv 先剥离。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_polymorphic_impl : integral_constant<bool, __is_polymorphic(T)>
{
};

template <typename T>
struct is_abstract_impl : integral_constant<bool, __is_abstract(T)>
{
};

template <typename T>
struct has_virtual_destructor_impl : integral_constant<bool, __has_virtual_destructor(T)>
{
};
#else
template <typename T>
struct is_polymorphic_impl : false_type
{
};

template <typename T>
struct is_abstract_impl : false_type
{
};

template <typename T>
struct has_virtual_destructor_impl : false_type
{
};
#endif
} // namespace detail

template <typename T>
struct is_polymorphic : detail::is_polymorphic_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_abstract : detail::is_abstract_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct has_virtual_destructor
	: detail::has_virtual_destructor_impl<typename remove_cv<T>::type>
{
};

/* ═══════════════════════════════════════════════════════════════════════════
 * B 类：构造 / 赋值 / 析构可用性、trivial / nothrow 家族、underlying_type
 *
 * 「B 有边界」= 必须提供同名接口但依赖编译器内建；无内建时只能近似且可能
 * 误判，边界逐项写在各 trait 注释里（不隐藏）；B 不是 A 的“精确等价物”。
 * 精度分档（CXX14_TT_*）：__is_constructible/_assignable 等（GCC 5+/Clang）
 * 精确；GCC 4.4–4.9 无内建也无表达式 SFINAE，按保守子集近似，误差以假阴性
 * 为主（宁可不判定，不返回误导性 true）。nothrow 族有现代内建时按 C++98 异常
 * 规格判定（隐式构造/析构无 CXX14_DETAIL_NOEXCEPT 规格 → 判 false，与 C++14 语义有差，属
 * B 类近似）；析构族在 GCC 无内建时退化为保守近似（非 void/函数即真，类仅
 * 平凡析构判真——非平凡但可析构的类会误判 false）。
 * C++98 的「移动即拷贝」约定：无右值引用/移动构造，全部 *_move_* trait 与
 * 对应 *_copy_* trait 同值。 */

namespace detail
{
/* ── 公共小工具 ── */

/* 可形成引用的类型：void 与函数类型（含 cv 限定函数类型）不可引用。 */
template <typename T>
struct is_referenceable
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

/* copy_arg<T>：std::is_copy_constructible 里的 `const T&`。
   C++98 没有引用折叠，T 本身是引用时不能拼 `const T&`（引用的引用非法），
   按 C++11 折叠规则取 T 本身（const 对引用无意义）。 */
template <typename T, bool = is_reference<T>::value>
struct copy_arg
{
	typedef const T &type;
};

template <typename T>
struct copy_arg<T, true>
{
	/* T 为引用时，`const T&` 的引用折叠结果统一为 remove_reference<T>::type&：
	   U& & -> U&；U&& & -> U&（const 对引用类型无意义）。 */
	typedef typename remove_reference<T>::type &type;
};

/* copy_arg_safe<T>：对不可引用类型（void/函数）给出 void 占位，供模式匹配用。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_arg_safe
{
	typedef void type;
};

template <typename T>
struct copy_arg_safe<T, true>
{
	typedef typename copy_arg<T>::type type;
};

/* lref_arg<T>：is_assignable 左操作数的 `T&`，引用 T 时按折叠规则取 T 本身。 */
template <typename T, bool = is_reference<T>::value>
struct lref_arg
{
	typedef T &type;
};

template <typename T>
struct lref_arg<T, true>
{
	/* `T&` 的引用折叠结果：U& & -> U&；U&& & -> U&。 */
	typedef typename remove_reference<T>::type &type;
};

/* ── 近似原语（无对应内建时使用；误差方向以假阴性为主）── */

#if !defined(CXX14_TT_CONSTRUCTIBLE)
/* 可默认构造（无 __is_constructible 时）：
   标量/枚举/指针/成员指针 → 真；类/联合 → POD 或平凡默认构造；其余 → 假。
   假阴性：用户提供普通（非平凡）默认构造的非 POD 类、带虚函数的类、数组。 */
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct default_constructible_approx_impl
	: integral_constant<bool, is_scalar<T>::value>
{
};

template <typename T>
struct default_constructible_approx_impl<T, true>
#if defined(CXX14_TT_CLASSIC)
	: integral_constant<bool, __is_pod(T) || __has_trivial_constructor(T)>
#else
	: false_type
#endif
{
};

/* 抽象类不能按值默认构造（std 判假）。旧近似交给 __has_trivial_constructor
   仍可能对"平凡默认构造的抽象类"误判真；这里统一先分派为假。 */
template <typename T, bool = is_abstract_class<T>::value>
struct default_constructible_approx : default_constructible_approx_impl<T>
{
};

template <typename T>
struct default_constructible_approx<T, true> : false_type
{
};

/* 可由 1 个实参构造（无 __is_constructible 时）。
   假阴性：explicit 构造函数（转换不允许而直接初始化允许）。
   抽象类/void/函数/数组先分派为假（BUG-TT-010）：抽象类不能按值构造，
   旧实现把抽象类直接交给按值探针是硬错误（g++ 5.4/4.4.7 实测）；
   void/函数/数组同样不能作按值构造目标。

   C++98 的按值探针 `is_convertible<A1,T>::test(T)` 在“源退化后就是 T（或其
   派生类）”的拷贝/基类按值构造场景需要 T 的拷贝构造，其不可访问在 GCC 4.4/5.4
   上是硬错误而非替换失败。分派规则：
     - 目标非类/联合：is_convertible（标量/指针/引用转换与访问无关）；
     - 目标类/联合：源不同型 → is_convertible（转换构造函数场景）；
       源同型/派生 → 拷贝构造判定：CXX14_TT_EXPR_SFINAE_SAFE（GCC 5+）
       用表达式 SFINAE 精确判定，其它编译器乐观判真（B 类近似，假阳性优先）。 */
/* 1.1.4 move-only/explicit 修复：表达式 SFINAE 档上，类/联合目标（含同型/派生
   源）统一走值类别感知的 direct-init 表达式探针。旧实现的同型/派生源拷贝探针
   只看 `const T&` 形态，导致 move-only 右值构造/移动构造判假、deleted 移动与显式
   拷贝构造/volatile 源判真；统一 direct-init 后与 std::is_constructible 的重载
   决议一致。无表达式 SFINAE 档（GCC 4.4–4.9）保持旧分派（N1 乐观近似）。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
template <typename T, typename A1,
          bool = detail::type_traits::constructible1_same_source<T, A1>::value>
struct constructible1_class_approx
	: detail::type_traits::constructible1_direct_init_expr<A1, typename remove_cv<T>::type>
{
};

template <typename T, typename A1>
struct constructible1_class_approx<T, A1, true>
	: detail::type_traits::constructible1_direct_init_expr<A1, typename remove_cv<T>::type>
{
};
#else
template <typename T, typename A1,
          bool = detail::type_traits::constructible1_same_source<T, A1>::value>
struct constructible1_class_approx
	: detail::type_traits::constructible_ref_probe_safe<A1, typename remove_cv<T>::type>
{
};

template <typename T, typename A1>
struct constructible1_class_approx<T, A1, true>
	: detail::type_traits::copy_construct_probe<typename remove_cv<T>::type>
{
};
#endif

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct constructible1_target_approx : constructible1_class_approx<T, A1>
{
};

/* 非类目标：表达式 SFINAE 档用 direct-init 语义探针（explicit 转换函数、数组/
   函数退化、指针/标量标准转换；枚举目标特殊处理见 constructible_target_expr_select）；
   无表达式 SFINAE 档保持 is_convertible 近似。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
template <typename T, typename A1>
struct constructible1_target_approx<T, A1, false>
	: detail::type_traits::constructible_target_expr_select<A1, T>
{
};
#else
template <typename T, typename A1>
struct constructible1_target_approx<T, A1, false>
	: integral_constant<bool, is_convertible<A1, T>::value>
{
};
#endif

template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value || is_abstract_class<T>::value>
struct constructible1_approx : false_type
{
};

template <typename T, typename A1>
struct constructible1_approx<T, A1, false>
	: constructible1_target_approx<T, A1>
{
};
#endif /* !CXX14_TT_CONSTRUCTIBLE */

/* 平凡默认构造（trivial default ctor）。
 * 精度分档：
 * - 有 0 元安全内建（CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 且（非
 *   _0ARG_UNSAFE 或 C++11+ 标准模式），即 Clang/MSVC 以及 GCC 5+ 的
 *   -std=c++11/14 档）时内建精确判定（GCC 6.4 标准模式与宿主 std 均由
 *   __is_trivially_constructible(T) 直接给出精确值）；
 * - GCC 5+ 的 -std=c++98 档 0 元内建会实例化隐式默认构造（GCC 5–9 对不可
 *   默认构造的类硬错误，GCC 10–13 把 const/引用成员类判真），故仅 C++98 档
 *   类/联合改用 __is_trivial 的安全保守判定（代价：「隐式平凡默认构造 + 用户
 *   自定义拷贝赋值」类假阴性，B 类近似 B40），非类仍走内建；
 * - 经典集（GCC 4.4–4.9）用 __has_trivial_constructor（假阳性优先）。
 * 另一既有 B 类近似：Clang 的 -std=c++98 档对「含 const 非类成员」类返回真，
 * 与 std C++14 不符（Clang 无安全探针可用），保持内建值并登记。 */
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) \
	&& (!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE) \
	    || CXX14_TT_CXX11)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __is_trivially_constructible(T)>
{
};
#elif defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
/* GCC 5+ 的 -std=c++98 档（0 元内建不安全）：类/联合用 __is_trivial 安全
 * 判定；非类仍用内建。 */
template <typename T,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_default_ctor_unsafe_impl
	: integral_constant<bool, __is_trivially_constructible(T)>
{
};

template <typename T>
struct trivial_default_ctor_unsafe_impl<T, true>
#if defined(CXX14_TT_TRIVIAL)
	: integral_constant<bool, __is_trivial(T)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_default_ctor_impl : trivial_default_ctor_unsafe_impl<T>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __has_trivial_constructor(T)>
{
};
#else
template <typename T>
struct trivial_default_ctor_impl : false_type
{
};
#endif

/* 平凡拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_ctor_impl : false_type
{
};

#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
template <typename T>
struct trivial_copy_ctor_impl<T, true>
#if defined(CXX14_TT_TRIVIAL_COPY_LEGACY_CXX98)
	/* 与 GCC 内建口径对齐：GCC 的「trivially constructible」同时要求析构平凡
	   （UserDtor 等非平凡析构类的拷贝构造判假），故与析构平凡性取交。 */
	: integral_constant<bool, __has_trivial_copy(T)
	                && is_destructible<T>::value>
#else
	: integral_constant<bool, __is_trivially_constructible(
		  T, typename copy_arg<T>::type)>
#endif
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_copy_ctor_impl<T, true> : integral_constant<bool, __has_trivial_copy(T)>
{
};
#endif

/* 平凡拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_assign_impl : false_type
{
};

#if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __is_trivially_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __has_trivial_assign(T)>
{
};
#endif

/* 平凡析构（1.1.3 特殊成员/访问控制修复）：
   C++14 [meta.unary.prop] 的 is_trivially_destructible<T> 语义是
   「is_destructible<T> 为真 **且** 析构平凡」；旧实现只看平凡性内建，导致
   不可析构类型被误判平凡：
     * GCC 的 legacy `__has_trivial_destructor` 对「析构 = delete / 不可访问的
       默认化析构」返回**真**（实测 GCC 15：deleted/private-defaulted dtor 均 1，
       std 为 0）——这是本缺陷在 C++14 标准模式下仍可复现的根因；
     * `__is_trivially_destructible`（Clang/MSVC 档）对 deleted 析构返回假，
       但按标准定义与 is_destructible 取交才能同时覆盖「私有/受保护默认析构」。
   故对类/联合类型与 is_destructible 取交集；非类类型（标量/指针/函数）保持
   原内建语义。数组在 trivial_dtor_dispatch 中按元素递归（已知界），无界数组
   属标准 UB 域、按契约 §2.3 保持判真（与旧行为一致）。 */
#if defined(CXX14_TT_TRIVIALLY_DESTRUCTIBLE)
template <typename T>
struct trivial_dtor_impl_base
	: integral_constant<bool,
	    (!(is_class<T>::value || is_union<T>::value)
	     || is_destructible<T>::value)
	    && __is_trivially_destructible(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_dtor_impl_base
	: integral_constant<bool,
	    (!(is_class<T>::value || is_union<T>::value)
	     || is_destructible<T>::value)
	    && __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivial_dtor_impl_base : false_type
{
};
#endif

/* 已知界数组按元素递归（标准语义：数组可平凡析构 ⇔ 元素可平凡析构）；
   未知界数组是不完整类型、属标准 UB 域，保持契约登记的判真行为。 */
template <typename T, bool = is_array<T>::value>
struct trivial_dtor_dispatch : trivial_dtor_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct trivial_dtor_dispatch<T[N], true> : trivial_dtor_dispatch<T>
{
};

template <typename T>
struct trivial_dtor_dispatch<T[], true> : true_type
{
};

#if CXX14_TT_NOTHROW_EXPR_PROBE
/* 1.1.5 P0：不抛构造/赋值的 C++11 表达式探针（GCC 5–12 C++11+ 回退/中间档）。
 * 口径逐形对齐 libstdc++ GCC 6.4（<type_traits> 1120–1235）：
 *   - 0 元构造：`noexcept(T())`（值初始化；定界数组按元素递归）；
 *   - 1 元构造：`noexcept(static_cast<T>(declval<A1>()))`；
 *   - 2–8 元构造：`noexcept(T(declval<A1>(), ..., declval<AN>()))`；
 *   - 赋值：`noexcept(declval<T>() = declval<U>())`。
 * 用函数模板 + decltype 做 SFINAE 包装：不可构造/不可赋值/访问受限/抽象/void/
 * 函数/数组等形态折叠为 false，不产生硬错误（与既有表达式探针同门槛）。
 * 公开 trait 仍与 is_constructible/is_assignable 取交，保持“不抛 ⇒ 可用”。
 *
 * 实参形态用本地的 std::declval 等价物 nothrow_declval（add_rvalue_reference
 * 口径：非引用 A → A&&、左值引用 A& → A&），**不能**用公开 cxx14::declval：
 * 后者按 C++98 单语义恒返回左值引用，会把 `T(NxMover&&)` 误解析为已删除的拷贝
 * 构造而假阴性（GCC 5–12 回退档 `is_nothrow_move_constructible` 的 P0 根因）。
 * 1 元用 static_cast（同 GCC 6.4；也避免标量→指针 `T(int)` 功能转换的
 * -Wint-to-pointer-cast 告警）。 */
template <typename T>
struct nothrow_declval_result
{
	typedef T &&type;
};

template <typename T>
struct nothrow_declval_result<T &>
{
	typedef T &type;
};

template <>
struct nothrow_declval_result<void>
{
	typedef void type;
};

template <>
struct nothrow_declval_result<const void>
{
	typedef void type;
};

template <>
struct nothrow_declval_result<volatile void>
{
	typedef void type;
};

template <>
struct nothrow_declval_result<const volatile void>
{
	typedef void type;
};

template <typename T>
typename nothrow_declval_result<T>::type nothrow_declval() CXX14_DETAIL_NOEXCEPT;

template <typename T>
auto nothrow_ctor0_expr_test(int) -> decltype(
	static_cast<void>(T()),
	integral_constant<bool, noexcept(T())>());

template <typename T>
false_type nothrow_ctor0_expr_test(...);

template <typename T, typename A1>
auto nothrow_ctor1_expr_test(int) -> decltype(
	static_cast<void>(static_cast<T>(nothrow_declval<A1>())),
	integral_constant<bool, noexcept(static_cast<T>(nothrow_declval<A1>()))>());

template <typename T, typename A1>
false_type nothrow_ctor1_expr_test(...);

template <typename T, typename A1, typename A2, typename... Rest>
auto nothrow_ctor_multi_expr_test(int) -> decltype(
	static_cast<void>(T(nothrow_declval<A1>(), nothrow_declval<A2>(),
	                    nothrow_declval<Rest>()...)),
	integral_constant<bool, noexcept(T(nothrow_declval<A1>(),
	                                   nothrow_declval<A2>(),
	                                   nothrow_declval<Rest>()...))>());

template <typename T, typename A1, typename A2, typename... Rest>
false_type nothrow_ctor_multi_expr_test(...);

/* 构造探针：按实参元数分派到 0/1/2–8 元测试。 */
template <typename T, typename... Args>
struct nothrow_ctor_expr_probe;

template <typename T>
struct nothrow_ctor_expr_probe<T> : decltype(nothrow_ctor0_expr_test<T>(0))
{
};

template <typename T, typename A1>
struct nothrow_ctor_expr_probe<T, A1>
	: decltype(nothrow_ctor1_expr_test<T, A1>(0))
{
};

template <typename T, typename A1, typename A2, typename... Rest>
struct nothrow_ctor_expr_probe<T, A1, A2, Rest...>
	: decltype(nothrow_ctor_multi_expr_test<T, A1, A2, Rest...>(0))
{
};

/* 0 元定界数组按元素递归（std: is_nothrow_constructible<T[N]> ==
   is_nothrow_constructible<T>）；不定界数组不完整 → 假。 */
template <typename T, ::std::size_t N>
struct nothrow_ctor_expr_probe<T[N]> : nothrow_ctor_expr_probe<T>
{
};

template <typename T>
struct nothrow_ctor_expr_probe<T[]> : false_type
{
};

template <typename T, typename U>
auto nothrow_assign_expr_test(int) -> decltype(
	static_cast<void>(nothrow_declval<T>() = nothrow_declval<U>()),
	integral_constant<bool, noexcept(nothrow_declval<T>() = nothrow_declval<U>())>());

template <typename T, typename U>
false_type nothrow_assign_expr_test(...);

template <typename T, typename U>
struct nothrow_assign_expr_probe : decltype(nothrow_assign_expr_test<T, U>(0))
{
};
#endif /* CXX14_TT_NOTHROW_EXPR_PROBE */

/* 不抛默认构造。 */
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_default_ctor_impl : integral_constant<bool, __is_nothrow_constructible(T)>
{
};
#elif CXX14_TT_NOTHROW_EXPR_PROBE
template <typename T>
struct nothrow_default_ctor_impl : nothrow_ctor_expr_probe<T>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_default_ctor_impl
	: integral_constant<bool, __has_nothrow_constructor(T)>
{
};
#else
template <typename T>
struct nothrow_default_ctor_impl : false_type
{
};
#endif

/* 不抛拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_ctor_impl : false_type
{
};

#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_nothrow_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif CXX14_TT_NOTHROW_EXPR_PROBE
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: nothrow_ctor_expr_probe<T, typename copy_arg<T>::type>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_copy_ctor_impl<T, true> : integral_constant<bool, __has_nothrow_copy(T)>
{
};
#endif

/* 不抛拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_assign_impl : false_type
{
};

#if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __is_nothrow_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif CXX14_TT_NOTHROW_EXPR_PROBE
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: nothrow_assign_expr_probe<typename lref_arg<T>::type,
	                            typename copy_arg<T>::type>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __has_nothrow_assign(T)>
{
};
#endif

/* ── A3：析构族（可析构 / 不抛析构）精度分档 ──
 *
 * C++11+ 档（CXX14_TT_CXX11_EXPR_PROBE=1，GCC 标准模式）用表达式探针精确判定：
 *   - 可析构 ⇔ `declval<T&>().~T()` 良构（类访问检查参与替换失败）；
 *   - 不抛析构 ⇔ 该表达式良构且 `noexcept(...)` 为真。
 * GCC 没有 __is_destructible/__is_nothrow_destructible 关键字（实测 GCC 15
 * __has_builtin 诚实返回 0），故 GCC 的标准模式走表达式探针；Clang/MSVC 有
 * 该内建则优先内建（不启用表达式探针）。void/函数类型判假、引用/标量判真
 * （与外层数组递归分派一致，与 libstdc++ 同口径）。
 *
 * C++98 档保持改造前的近似（非类类型恒真；类类型仅平凡析构判真——非平凡但
 * noexcept 的析构会误判 false），作为老编译器回退，文档登记 B 类边界。
 * C++98 档不进表达式探针：C++98 没有 decltype/noexcept。 */
#if CXX14_TT_CXX11_EXPR_PROBE
/* 本段位于 namespace cxx14::detail 内（勿再嵌套 detail，否则内部名不可见）。
 * 只声明不定义的 rvalue declval：仅在未求值表达式探针中使用；模板形参
 * 引用折叠保证 `tt_declval_rvalue<T &>()` 得到 `T&`。 */
template <typename T>
T &&tt_declval_rvalue() noexcept;

/* 表达式探针（与 libstdc++ 同口径）：
 *   - 可析构 ⇔ `declval<T&>().~T()` 良构（类访问检查参与替换失败）；
 *   - 不抛析构 ⇔ 该表达式良构且 `noexcept(...)` 为真。
 * 重载返回 integral_constant，直接作为基类使用。 */
template <typename U, typename = decltype(tt_declval_rvalue<U &>().~U())>
true_type destructible_expr_test(int);

template <typename>
false_type destructible_expr_test(...);

template <typename U, typename = decltype(tt_declval_rvalue<U &>().~U())>
integral_constant<bool, noexcept(tt_declval_rvalue<U &>().~U())>
nothrow_dtor_expr_test(int);

template <typename>
false_type nothrow_dtor_expr_test(...);

template <typename T>
struct destructible_expr_probe : decltype(destructible_expr_test<T>(0))
{
};

template <typename T>
struct nothrow_dtor_expr_probe : decltype(nothrow_dtor_expr_test<T>(0))
{
};

/* 分派：void/函数 → 假；引用/标量 → 真；其余（类/联合）→ 表达式探针。
   数组由 destructible_array_impl/nothrow_dtor_array_impl 在外层按元素递归。 */
template <typename T, bool = is_void<T>::value || is_function<T>::value,
          bool = is_reference<T>::value || is_scalar<T>::value>
struct destructible_cxx11_safe : destructible_expr_probe<T>
{
};

template <typename T>
struct destructible_cxx11_safe<T, true, false> : false_type
{
};

template <typename T>
struct destructible_cxx11_safe<T, false, true> : true_type
{
};

template <typename T, bool = is_void<T>::value || is_function<T>::value,
          bool = is_reference<T>::value || is_scalar<T>::value>
struct nothrow_dtor_cxx11_safe : nothrow_dtor_expr_probe<T>
{
};

template <typename T>
struct nothrow_dtor_cxx11_safe<T, true, false> : false_type
{
};

template <typename T>
struct nothrow_dtor_cxx11_safe<T, false, true> : true_type
{
};
#endif // CXX14_TT_CXX11_EXPR_PROBE

#if defined(CXX14_TT_NOTHROW_DESTRUCTIBLE)
template <typename T>
struct nothrow_dtor_impl_base : integral_constant<bool, __is_nothrow_destructible(T)>
{
};
#elif CXX14_TT_CXX11_EXPR_PROBE
template <typename T>
struct nothrow_dtor_impl_base : detail::nothrow_dtor_cxx11_safe<T>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

#if defined(CXX14_TT_DESTRUCTIBLE)
template <typename T>
struct destructible_impl_base : integral_constant<bool, __is_destructible(T)>
{
};
#elif CXX14_TT_CXX11_EXPR_PROBE
template <typename T>
struct destructible_impl_base : detail::destructible_cxx11_safe<T>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

/* 数组（BUG-TT-004）：C++14 std 对数组的析构语义按元素递归——
   已知界数组可析构 ⇔ 元素可析构；未知界数组（int[]）是不完整类型 → 假。
   旧实现把数组当"非类类型恒真"：is_destructible<int[]> / <PrivDtor[2]> 都
   错真（全 GCC 平台；Clang 的 __is_destructible 路径本身正确，但仍统一走
   数组分派，数组语义与实现选择无关）。 */
template <typename T, bool = is_array<T>::value>
struct destructible_array_impl : destructible_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct destructible_array_impl<T[N], true> : destructible_array_impl<T>
{
};

template <typename T>
struct destructible_array_impl<T[], true> : false_type
{
};

template <typename T>
struct destructible_impl : destructible_array_impl<T>
{
};

/* is_nothrow_destructible 的数组分派：同 is_destructible（BUG-TT-004）。
   元素析构是否 noexcept 由 nothrow_dtor_impl_base 的既有内建/近似决定。 */
template <typename T, bool = is_array<T>::value>
struct nothrow_dtor_array_impl : nothrow_dtor_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct nothrow_dtor_array_impl<T[N], true> : nothrow_dtor_array_impl<T>
{
};

template <typename T>
struct nothrow_dtor_array_impl<T[], true> : false_type
{
};

template <typename T>
struct nothrow_dtor_impl : nothrow_dtor_array_impl<T>
{
};

#if !defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
/* 1 元平凡构造的近似（无内建时）：只认拷贝形态 `const T&`/`T&`。 */
template <typename T, typename A1>
struct trivial_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && trivial_copy_ctor_impl<T>::value>
{
};
#endif /* !CXX14_TT_TRIVIALLY_CONSTRUCTIBLE */

#if !defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
/* 1 元不抛构造：表达式探针档（GCC 5–12 C++11+）用 `noexcept(T(declval<A1>()))`
   精确判定；其余无内建档只认拷贝形态 `const T&`/`T&`。 */
# if CXX14_TT_NOTHROW_EXPR_PROBE
template <typename T, typename A1>
struct nothrow_construct1_approx : nothrow_ctor_expr_probe<T, A1>
{
};
# else
template <typename T, typename A1>
struct nothrow_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && nothrow_copy_ctor_impl<T>::value>
{
};
# endif
#endif /* !CXX14_TT_NOTHROW_CONSTRUCTIBLE */

/* 可赋值：有 __is_assignable 时用内建；无内建时为"左操作数须为左值引用、
   referent 非 const、右操作数可隐式转换为 referent"的近似。

   C++98 语言边界：C++14 std 对含 const/引用成员的类判假（C++11 起隐式拷贝赋值
   定义为 deleted）；C++98 没有 deleted 函数，隐式拷贝赋值“使用即 ill-formed”，
   未求值表达式 `declval<T&>() = declval<const T&>()` 合法，故内建与表达式探针
   都返回 true —— 语言范围差异，不是实现可修的缺陷。保留内建优先（库头无语言
   标准分支）；该差异由 README「已知差异」与 type_traits_cxx14_diff_test 固化。
   无内建近似另有两处 B 边界：自定义 operator= 可接受不可转换类型（假阴性）；
   右操作数按左值 declval 近似（C++98 无右值引用）。 */
#if defined(CXX14_TT_ASSIGNABLE)
template <typename T, typename U>
struct assign_impl : integral_constant<bool, __is_assignable(T, U)>
{
};
#else
/* 赋值可用性近似（无 __is_assignable 内建时）。原公式
   `!is_const<referent> && is_convertible<U, referent>` 的 && 不短路实例化，
   且同型/派生赋值的按值探针需要 referent 拷贝构造（不可访问是硬错误）。
   分派：referent 为 const → 恒假，不实例化转换探针；类/联合 → GCC 5.x 用
   赋值表达式 __typeof__ SFINAE 精确判定（私有/受限 operator= 为替换失败），
   其它编译器同型/派生源乐观判真（B 类近似）、不同型源保守判假；非类 →
   is_convertible（标量/指针/引用转换与访问无关）。 */
/* 赋值右操作数的源表达式（1.1.4 值类别修复）：按 U 的值类别产出。C++11+ 下
   std 的 `declval<U>()` 对左值引用源为左值、对右值引用源与非引用源为 rvalue；
   旧实现一律取左值（`*(const T*)0`），使 `is_assignable<T&, T&&>`、
   `is_move_assignable<MoveOnly>`、`is_assignable<C&, U>`（U 非引用）等在
   老编译器回退档误判假；且不能直接 `*(U*)0`（U 为引用时指向引用的指针非法）。 */
template <typename U, bool = is_lvalue_reference<U>::value>
struct assign_probe_source
{
#if CXX14_TT_CXX11
	static typename remove_reference<U>::type &&make();
#else
	static typename remove_reference<U>::type &make();
#endif
};

template <typename U>
struct assign_probe_source<U, true>
{
	static U make();
};

/* 右值目标表达式（1.1.4）：`T&&` xvalue（T 可带 cv；仅 C++11+ 类/联合目标路径实例化）。 */
#if CXX14_TT_CXX11
template <typename T>
struct assign_target_rvalue
{
	static typename remove_reference<T>::type &&make();
};
#endif

/* 左值目标赋值表达式探针（T 为 referent 对象类型）：`*(T*)0 = rhs`。 */
template <typename T, typename U,
          bool = is_void<U>::value || is_abominable_function<U>::value>
struct assign_probe
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
{
	template <typename T2, typename U2>
	static char test(typename detail::type_traits::constructible1_expr_id<
	                     __typeof__(*(T2 *)0
	                                = assign_probe_source<U2>::make())>::type *);

	template <typename T2, typename U2>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<T, U>(0)) == 1);
};

template <typename T, typename U, bool B>
const bool assign_probe<T, U, B>::value;
#else
	: false_type
{
};
#endif

template <typename T, typename U>
struct assign_probe<T, U, true> : false_type
{
};

/* 右值/非引用目标赋值表达式探针（1.1.4）：`T&& = rhs`（T 为对象类型，可 cv）。
   用于 is_assignable<T&&, U> 与 is_assignable<T, U>（T 非引用）：std 以
   `declval<T>() = declval<U>()` 判定，目标为 xvalue，ref-qualified operator=
   按 & / && 限定正确分派。void/abominable 源分派为假。 */
#if defined(CXX14_TT_EXPR_SFINAE_SAFE) && CXX14_TT_CXX11
template <typename T, typename U,
          bool = is_void<U>::value || is_abominable_function<U>::value>
struct assign_rvalue_probe
{
	template <typename T2, typename U2>
	static char test(typename detail::type_traits::constructible1_expr_id<
	                     __typeof__(assign_target_rvalue<T2>::make()
	                                = assign_probe_source<U2>::make())>::type *);

	template <typename T2, typename U2>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<T, U>(0)) == 1);
};

template <typename T, typename U, bool B>
const bool assign_rvalue_probe<T, U, B>::value;

template <typename T, typename U>
struct assign_rvalue_probe<T, U, true> : false_type
{
};
#else
template <typename T, typename U,
          bool = is_void<U>::value || is_abominable_function<U>::value>
struct assign_rvalue_probe : false_type
{
};

template <typename T, typename U>
struct assign_rvalue_probe<T, U, true> : false_type
{
};
#endif

/* 类/联合 referent 的赋值近似：源同型/派生 → 拷贝赋值形态。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value,
          bool = detail::type_traits::constructible1_same_source<R, U>::value>
struct assign_class_approx
	: detail::type_traits::constructible_ref_probe_safe<U, typename remove_cv<R>::type>
{
};

template <typename R, typename U>
struct assign_class_approx<R, U, false, true>
#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
	: assign_probe<R, U>
#else
	: true_type /* 乐观判真：见上方说明（B 类近似） */
#endif
{
};

#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
/* 精确路径：类 referent 一律用赋值表达式探针（非类回退 is_convertible）。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value>
struct assign_referent_approx
	: integral_constant<bool, is_convertible<U, R>::value>
{
};

template <typename R, typename U>
struct assign_referent_approx<R, U, true>
	: assign_probe<R, U>
{
};
#else
/* 非精确路径：见上。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value>
struct assign_referent_approx
	: integral_constant<bool, is_convertible<U, R>::value>
{
};

template <typename R, typename U>
struct assign_referent_approx<R, U, true>
	: assign_class_approx<R, U>
{
};
#endif

template <typename R, typename U, bool = is_const<R>::value>
struct assign_referent_const : false_type
{
};

template <typename R, typename U>
struct assign_referent_const<R, U, false> : assign_referent_approx<R, U>
{
};

#if defined(CXX14_TT_EXPR_SFINAE_SAFE)
/* 1.1.4：按 T 的引用类别分派。0 = 左值引用目标（沿用既有 referent 路径）；
   1 = 右值引用目标（T&&）；2 = 非引用目标（T）。后两者：类/联合 → 右值目标
   赋值表达式探针；非类恒假（内建赋值要求可修改左值）。 */
template <typename T, typename U,
          bool = is_class<typename remove_cv<
                     typename remove_reference<T>::type>::type>::value
                 || is_union<typename remove_cv<
                     typename remove_reference<T>::type>::type>::value>
struct assign_rvalue_target_impl : false_type
{
};

template <typename T, typename U>
struct assign_rvalue_target_impl<T, U, true>
	: assign_rvalue_probe<T, U>
{
};

template <typename T, typename U,
          int = is_reference<T>::value
                  ? (is_lvalue_reference<T>::value ? 0 : 1)
                  : 2>
struct assign_impl : false_type
{
};

template <typename T, typename U>
struct assign_impl<T, U, 0>
	: assign_referent_const<typename remove_reference<T>::type, U>
{
};

template <typename T, typename U>
struct assign_impl<T, U, 1>
	: assign_rvalue_target_impl<T, U>
{
};

template <typename T, typename U>
struct assign_impl<T, U, 2>
	: assign_rvalue_target_impl<T, U>
{
};
#else
template <typename T, typename U, bool = is_reference<T>::value>
struct assign_impl : false_type
{
};

template <typename T, typename U>
struct assign_impl<T, U, true>
	: assign_referent_const<typename remove_reference<T>::type, U>
{
};
#endif
#endif

/* 平凡赋值 / 不抛赋值（无内建时恒 false：保守假阴性，不返回误导性 true）。 */
#if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
template <typename T, typename U>
struct trivial_assign_impl : integral_constant<bool, __is_trivially_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct trivial_assign_impl : false_type
{
};
#endif

#if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
template <typename T, typename U>
struct nothrow_assign_impl : integral_constant<bool, __is_nothrow_assignable(T, U)>
{
};
#elif CXX14_TT_NOTHROW_EXPR_PROBE
template <typename T, typename U>
struct nothrow_assign_impl : nothrow_assign_expr_probe<T, U>
{
};
#else
template <typename T, typename U>
struct nothrow_assign_impl : false_type
{
};
#endif

/* ── trivial / 标准布局（无内建时保守近似）── */

#if defined(CXX14_TT_TRIVIAL)
template <typename T>
struct trivial_impl : integral_constant<bool, __is_trivial(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：POD ⇒ trivial（充分不必要；非 POD 的 trivial 类会误判 false）。 */
template <typename T>
struct trivial_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct trivial_impl : false_type
{
};
#endif

#if defined(CXX14_TT_TRIVIALLY_COPYABLE)
template <typename T>
struct trivially_copyable_impl : integral_constant<bool, __is_trivially_copyable(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构（C++98 无移动操作）。
   对 C++11 的“trivially copyable 但默认构造非平凡”类会误判 false。 */
template <typename T>
struct trivially_copyable_impl
	: integral_constant<bool, __has_trivial_copy(T) && __has_trivial_assign(T)
	                && __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivially_copyable_impl : false_type
{
};
#endif

#if defined(CXX14_TT_STANDARD_LAYOUT)
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_standard_layout(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：POD ⇒ standard-layout（充分不必要；非 POD 的 standard-layout 类会
   误判 false，例如用户提供了构造函数的普通布局类）。 */
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct standard_layout_impl : false_type
{
};
#endif

/* ── 0~8 元定长分派原语 ── */

/* is_default_constructible 的 C++98「默认初始化」探针。
 *
 * 背景：GCC 的 __is_constructible(T) 在 -std=c++98 档按值初始化口径判定
 * （`struct A { const int a; };` 判真），而 std C++14 要求 `T t;`（默认初始化）
 * 良构 → 假。故 GCC 档改用本探针（CXX14_TT_DEFAULT_CONSTRUCT_PROBE）；Clang
 * 的 C++98 档对私有构造在替换期做访问检查会硬错误、MSVC 恒 C++14 语义，
 * 二者保持内建。
 * 探针组成（全部在 sizeof 不求值上下文）：construct_probe 用 `new X` 表示默认
 * 初始化（`new X()` 是值初始化、偏松）；dtor_probe 要求析构可达；两个探针的
 * 兜底重载必须是模板（显式模板实参调用）。先剥顶层 cv，数组按元素递归。
 * 启用档位：GCC 4.8+（访问检查参与替换失败），GCC 10+ 再与 __is_constructible
 * 取交；GCC 4.4–4.7 / Clang 不启用（探针会硬错误），保留旧近似。
 * 已知 B 边界：隐式默认构造因基类/成员不可默认构造而非法时，不求值上下文不
 * 报诊断 → 假阳性；Clang 档 const 非类成员类与 GCC 4.4–4.7 档假阳性仍在。 */

/* 定界数组探针：`sizeof(T)` 对不定界数组（int[]）非法 → 替换失败 → 假。 */
template <typename T>
struct is_bounded_array_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	enum
	{
		value = ((sizeof(test<T>(0)) == 1) ? 1 : 0)
	};
};

template <typename T, bool = is_array<T>::value>
struct default_construct_probe_dispatch;

/* 主体：默认初始化 + 析构可达双探针。 */
template <typename T>
struct default_construct_probe
{
	typedef typename remove_cv<T>::type subject;

	template <typename U>
	static char construct_probe(int (*)[sizeof(new U)]);

	template <typename U>
	static char (&construct_probe(...))[2];

	template <typename U>
	static char dtor_probe(int (*)[sizeof((static_cast<U *>(0)->~U(), 0))]);

	template <typename U>
	static char (&dtor_probe(...))[2];

	enum
	{
		construct_ok = ((sizeof(construct_probe<subject>(0)) == 1) ? 1 : 0),
		dtor_ok = ((sizeof(dtor_probe<subject>(0)) == 1) ? 1 : 0),
		value = ((construct_ok && dtor_ok) ? 1 : 0)
	};
};

template <typename T>
struct default_construct_probe_dispatch<T, false> : default_construct_probe<T>
{
};

/* 数组：仅定界数组按元素递归；不定界数组恒假（std 口径）。 */
template <typename T, bool = is_bounded_array_probe<T>::value>
struct default_construct_array_dispatch : false_type
{
};

template <typename T>
struct default_construct_array_dispatch<T, true>
	: default_construct_probe_dispatch<typename remove_extent<T>::type>
{
};

template <typename T>
struct default_construct_probe_dispatch<T, true>
	: default_construct_array_dispatch<T>
{
};

template <typename T>
struct construct_impl_0_dispatch
#if defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE) \
	&& defined(CXX14_TT_CONSTRUCTIBLE)
	/* 同时有内建的档（GCC 10+）：内建在 C++98 档按值初始化口径**偏松**，
	   探针在「基类/成员不可默认构造」形态**偏松**（见 probe 注释的 B 边界）；
	   两者取交：任一判假即假，既修掉 const/引用成员的假阳性，又不把
	   「成员/基类不可默认构造」类重新判真。 */
	: integral_constant<bool,
	    __is_constructible(T) && default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE)
	: integral_constant<bool, default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T)>
#else
	: default_constructible_approx<T>
#endif
{
};

template <typename T>
struct construct_impl_0 : construct_impl_0_dispatch<T>
{
};

template <typename T, typename A1>
struct construct_impl_1
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1)>
#else
	: constructible1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct construct_impl_2
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct construct_impl_3
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct_impl_4
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct construct_impl_5
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct construct_impl_6
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct construct_impl_7
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct construct_impl_8
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_construct_impl_0
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) \
	&& (!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE) \
	    || CXX14_TT_CXX11)
	: integral_constant<bool, __is_trivially_constructible(T)>
#else
	/* 与 trivial_default_ctor_impl 同条件：标准模式用 0 元内建；GCC 5+ 仅
	 * 在 C++98 档回落 __is_trivial 保守近似（B40）。 */
	: trivial_default_ctor_impl<T>
#endif
{
};

/* 1 元平凡构造的非类/联合路径（BUG-TT-005）：GCC 5.x 的
   __is_trivially_constructible(T, A1) 对非类类型忽略实参、一律返回 1
   （实测 g++ 5.4：<void,int> / <int&,int> / <int[3],int> / <void(*)(),void(*)()>
   全为 1，C++14 std 均为 0）。非类类型的"可构造 ⇒ 平凡"（标量/枚举/指针/
   成员指针/引用的单参构造是一次平凡转换或引用绑定），故用构造可用性
   construct_impl_1 判定；void/函数/数组恒不可构造。类/联合继续用内建
   （g++ 5.4 对类类型实测正确）。 */
template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value>
struct trivial_construct_impl_1_nonclass : false_type
{
};

/* A-R5-TT-002：非类目标的「可构造 ⇒ 平凡」只有转换序列是**标准转换**时才
   成立。实参退化（去引用/去 cv）后是类/联合类型 ⇒ 构造标量目标必须经用户
   定义转换函数（如 `operator int()`），调用的是非平凡操作 ——
   std::is_trivially_constructible<int, HasOp> 为假，旧实现漏判该形态返回 1
   （假阳性）。union 源在无经典集内建的编译器上 is_union 恒假近似，但此时
   is_class 回退探针把 union 也判为类 → 仍被 is_class 拦住，不会漏判。 */
template <typename A1>
struct trivial_construct_1_standard_source
{
	typedef typename remove_cv<
	    typename remove_reference<A1>::type>::type source_type;

	enum
	{
		value = ((!is_class<source_type>::value
		          && !is_union<source_type>::value)
		             ? 1
		             : 0)
	};
};

/* 引用目标的平凡构造（1.1.5 铁面矩阵发现的假阴性）：
   `T t(declval<A1>())` 是引用绑定时，只有绑定所需的转换序列属于标准转换
   （同型/派生/限定/标量等）才平凡；类源经用户定义转换（如转换函数）绑定到
   标量或其它类引用属非平凡操作。旧实现把任何类源都当成非平凡，导致
   `const MutableBox&` ← `MutableBox&`、`const Base&` ← `Derived&` 误判为假
   （GCC/Clang 的 std 均为真）。此处仅对非类目标分支的引用 T 使用。 */
template <typename T, typename A1>
struct trivial_construct_ref_binding
{
	typedef typename remove_cv<
	    typename remove_reference<T>::type>::type target_type;
	typedef typename remove_cv<
	    typename remove_reference<A1>::type>::type source_type;

	enum
	{
		value = ((is_class<target_type>::value || is_union<target_type>::value)
		             ? ((is_same<target_type, source_type>::value
		                 || is_base_of<target_type, source_type>::value)
		                    ? 1
		                    : 0)
		             : ((!is_class<source_type>::value
		                 && !is_union<source_type>::value)
		                    ? 1
		                    : 0))
	};
};

template <typename T, typename A1>
struct trivial_construct_impl_1_nonclass<T, A1, false>
	: integral_constant<bool,
	    construct_impl_1<T, A1>::value
	        && (is_reference<T>::value
	                ? trivial_construct_ref_binding<T, A1>::value
	                : trivial_construct_1_standard_source<A1>::value)>
{
};

#if defined(CXX14_TT_TRIVIAL_COPY_LEGACY_CXX98)
/* GCC 5.4 C++98 档：类/联合的同型/派生源（拷贝形态）走 legacy
   __has_trivial_copy，避免 __is_trivially_constructible 硬错误；其余源仍用内建。 */
template <typename T, typename A1,
          bool = detail::type_traits::constructible1_same_source<T, A1>::value>
struct trivial_construct_impl_1_class
	: integral_constant<bool, __is_trivially_constructible(T, A1)>
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1_class<T, A1, true> : trivial_copy_ctor_impl<T>
{
};

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_construct_impl_1_dispatch
	: trivial_construct_impl_1_class<T, A1>
{
};
#else
template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_construct_impl_1_dispatch
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1)>
#else
	: trivial_construct1_approx<T, A1>
#endif
{
};
#endif

/* 非类/联合路径与是否有 __is_trivially_constructible 内建无关：没有内建时
   旧近似（trivial_construct1_approx）只认拷贝形态，对非类类型恒假；这里让
   非类类型统一走"可构造即平凡"（对 GCC 4.4.7 也修正了一批假阴性）。 */
template <typename T, typename A1>
struct trivial_construct_impl_1_dispatch<T, A1, false>
	: trivial_construct_impl_1_nonclass<T, A1>
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1 : trivial_construct_impl_1_dispatch<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct trivial_construct_impl_2
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct trivial_construct_impl_3
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct trivial_construct_impl_4
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct trivial_construct_impl_5
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct trivial_construct_impl_6
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct trivial_construct_impl_7
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct trivial_construct_impl_8
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct nothrow_construct_impl_0
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T)>
#else
	: nothrow_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1>
struct nothrow_construct_impl_1
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1)>
#else
	: nothrow_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct nothrow_construct_impl_2
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct nothrow_construct_impl_3
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct nothrow_construct_impl_4
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3, A4>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct nothrow_construct_impl_5
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3, A4, A5>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct nothrow_construct_impl_6
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3, A4, A5, A6>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct nothrow_construct_impl_7
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3, A4, A5, A6, A7>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct nothrow_construct_impl_8
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#elif CXX14_TT_NOTHROW_EXPR_PROBE
	: nothrow_ctor_expr_probe<T, A1, A2, A3, A4, A5, A6, A7, A8>
#else
	: false_type
#endif
{
};

/* 拷贝构造 / 拷贝赋值（复用 1 元分派原语；引用折叠见 copy_arg/lref_arg）。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_construct_impl : false_type
{
};

template <typename T>
struct copy_construct_impl<T, true>
	: construct_impl_1<T, typename copy_arg<T>::type>
{
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_assign_impl : false_type
{
};

template <typename T>
struct copy_assign_impl<T, true>
	: assign_impl<typename lref_arg<T>::type, typename copy_arg<T>::type>
{
};

} // namespace detail

/* ────────────────────── 构造 / 赋值 / 析构可用性公开名 ────────────────────── */

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_constructible
	: detail::construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};

template <typename T>
struct is_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};

/* is_default_constructible（B）：std 定义为 is_constructible<T>。
   精度同 is_constructible：有内建精确；无内建时假阴性见
   default_constructible_approx。 */
template <typename T>
struct is_default_constructible : is_constructible<T>
{
};

/* is_copy_constructible（B）：非可引用类型（void/函数）恒假；
   其余为 is_constructible<T, const T&>（引用 T 按折叠取 T 本身）。
   有 __is_constructible 时精确；无内建时为 is_convertible 近似（显式拷贝
   构造函数会假阴性；private 拷贝构造是硬错误——继承 is_convertible 的边界）。 */
template <typename T>
struct is_copy_constructible : detail::copy_construct_impl<T>
{
};

/* is_move_constructible（A4）
 *
 * C++11+ 档按 std 定义 `is_constructible<T, T&&>`（`T&&` 走
 * add_rvalue_reference<T>，void/函数/引用形态经返回自身/引用折叠避免硬错误；
 * move-only 类型判真、copy-only 类型若 move 构造可用也判真）。
 * C++98 档保持“移动即拷贝”约定：C++98 没有移动构造，移动操作退化为拷贝，
 * 故与 is_copy_constructible 同值（文档化差异，契约 B10 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_move_constructible
	: is_constructible<T, typename add_rvalue_reference<T>::type>
{
};
#else
template <typename T>
struct is_move_constructible : is_copy_constructible<T>
{
};
#endif

/* is_assignable<T, U>（B）：T 为左操作数类型（std 语义，通常写引用形态）。
   有 __is_assignable 时用内建；无内建时近似为“T 是左值引用 + referent 非 const +
   U 可隐式转换为 referent”（假阴性：类类型自定义赋值运算符）。
   C++98 语言边界（BUG-TT-003）：含 const/引用成员的类按 C++98 语义判真、
   C++14 std 判假（C++11 的 deleted 隐式赋值在 C++98 中不可表达），详见
   detail::assign_impl 的说明。 */
template <typename T, typename U>
struct is_assignable : detail::assign_impl<T, U>
{
};

/* is_copy_assignable（B）：等价 is_assignable<T&, const T&>（引用折叠）。
   无内建时近似，见 assign_impl；含 const/引用成员的类受 BUG-TT-003 的
   C++98 语言边界影响（C++98 语义判真、C++14 std 判假）。 */
template <typename T>
struct is_copy_assignable : detail::copy_assign_impl<T>
{
};

/* is_move_assignable（A4）
 *
 * C++11+ 档按 std 定义 `is_assignable<T&, T&&>`（T&/T&& 走
 * add_lvalue_reference/add_rvalue_reference，void/函数/引用形态安全折叠）；
 * C++98 档保持“移动即拷贝”，与 is_copy_assignable 同值（契约 B19 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_move_assignable
	: is_assignable<typename add_lvalue_reference<T>::type,
	                typename add_rvalue_reference<T>::type>
{
};
#else
template <typename T>
struct is_move_assignable : is_copy_assignable<T>
{
};
#endif

/* is_destructible（B）：void/函数类型恒假，引用/标量为真；**数组按元素递归**
   （已知界数组 ⇔ 元素可析构，未知界 int[] 为假——BUG-TT-004）；类类型有内建
   （Clang）时精确，GCC 无该内建时保守近似（仅平凡析构判真，非平凡公共析构类
   会误判 false——假阴性，文档化）。 */
template <typename T>
struct is_destructible : detail::destructible_impl<T>
{
};

/* ── trivially 族（B）── */

/* is_trivially_constructible<T, A...>（0~8 元）：有
   __is_trivially_constructible 时精确；无内建时只认 0 元（平凡默认构造）与
   1 元拷贝形态（`const T&`/`T&`），其余恒假（保守假阴性）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_trivially_constructible
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7, A8>::value && detail::trivial_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>::value>
{
};

template <typename T>
struct is_trivially_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T>::value && detail::trivial_construct_impl_0<T>::value>
{
};

template <typename T, typename A1>
struct is_trivially_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1>::value && detail::trivial_construct_impl_1<T, A1>::value>
{
};

template <typename T, typename A1, typename A2>
struct is_trivially_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2>::value && detail::trivial_construct_impl_2<T, A1, A2>::value>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_trivially_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3>::value && detail::trivial_construct_impl_3<T, A1, A2, A3>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_trivially_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4>::value && detail::trivial_construct_impl_4<T, A1, A2, A3, A4>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5>::value && detail::trivial_construct_impl_5<T, A1, A2, A3, A4, A5>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6>::value && detail::trivial_construct_impl_6<T, A1, A2, A3, A4, A5, A6>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7>::value && detail::trivial_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>::value>
{
};

/* is_trivially_default_constructible（B）= is_trivially_constructible<T>。
   1.1.3：与 is_default_constructible 取交（平凡构造必须蕴含可构造；老编译器
   legacy 内建对不可访问析构/抽象类会假阳性）。 */
template <typename T>
struct is_trivially_default_constructible
	: integral_constant<bool,
	    is_default_constructible<T>::value
	        && is_trivially_constructible<T>::value>
{
};

/* is_trivially_copy_constructible（B）：见 trivial_copy_ctor_impl 的近似边界。
   1.1.3：与 is_copy_constructible 取交（std 定义：可构造且构造平凡；老编译器
   legacy __has_trivial_copy 对私有析构/抽象类等不可构造类型会假阳性）。 */
template <typename T>
struct is_trivially_copy_constructible
	: integral_constant<bool,
	    is_copy_constructible<T>::value
	        && detail::trivial_copy_ctor_impl<T>::value>
{
};

/* is_trivially_move_constructible（A4 衍生）
 *
 * C++11+ 档按 std 定义 `is_trivially_constructible<T, T&&>`；C++98 档
 * 「移动即拷贝」，与 is_trivially_copy_constructible 同值（契约 B11 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_trivially_move_constructible
	: integral_constant<bool,
	    is_move_constructible<T>::value
	        && is_trivially_constructible<T,
	               typename add_rvalue_reference<T>::type>::value>
{
};
#else
template <typename T>
struct is_trivially_move_constructible : is_trivially_copy_constructible<T>
{
};
#endif

/* is_trivially_assignable<T, U>（B）：有 __is_trivially_assignable 时精确；
   无内建时恒假（保守假阴性）。1.1.3：与 is_assignable 取交（std 定义：
   平凡赋值必须蕴含可赋值；老编译器 legacy 内建对不可赋值形态——数组、
   const/引用成员、私有赋值——会假阳性）。 */
template <typename T, typename U>
struct is_trivially_assignable
	: integral_constant<bool,
	    is_assignable<T, U>::value
	        && detail::trivial_assign_impl<T, U>::value>
{
};

/* is_trivially_copy_assignable（B）= is_trivially_assignable<T&, const T&>
   （引用折叠）；无内建时用 __has_trivial_assign 近似。
   1.1.3：与 is_copy_assignable 取交（不可赋值形态判假）。 */
template <typename T>
struct is_trivially_copy_assignable
	: integral_constant<bool,
	    is_copy_assignable<T>::value
	        && detail::trivial_copy_assign_impl<T>::value>
{
};

/* is_trivially_move_assignable（A4 衍生）
 *
 * C++11+ 档按 std 定义 `is_trivially_assignable<T&, T&&>`；C++98 档
 * 「移动即拷贝」，与 is_trivially_copy_assignable 同值（契约 B20 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_trivially_move_assignable
	: integral_constant<bool,
	    is_move_assignable<T>::value
	        && is_trivially_assignable<typename add_lvalue_reference<T>::type,
	                                   typename add_rvalue_reference<T>::type>::value>
{
};
#else
template <typename T>
struct is_trivially_move_assignable : is_trivially_copy_assignable<T>
{
};
#endif

/* is_trivially_destructible（B）：见 trivial_dtor_impl_base 的近似边界。
   1.1.3 起对类/联合与 is_destructible 取交（deleted/私有默认析构判假），
   数组按元素递归（已知界）。 */
template <typename T>
struct is_trivially_destructible : detail::trivial_dtor_dispatch<T>
{
};

/* is_trivial（B，C++11 定义 = 平凡默认构造 + 平凡拷贝/析构等）：有 __is_trivial
   精确；无内建时用 POD 近似（假阴性：非 POD 的 trivial 类）。
   注：C++11 的 is_trivial 是接口（非废弃名），D 类 has_trivial_* 不提供。 */
template <typename T>
struct is_trivial : detail::trivial_impl<T>
{
};

/* is_trivially_copyable（B，C++11 语义）：有 __is_trivially_copyable 精确；
   无内建时用“平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构”近似。 */
template <typename T>
struct is_trivially_copyable : detail::trivially_copyable_impl<T>
{
};

/* is_standard_layout（B）：有 __is_standard_layout 精确；无内建时用 POD 近似
   （假阴性：非 POD 的 standard-layout 类）。 */
template <typename T>
struct is_standard_layout : detail::standard_layout_impl<T>
{
};

/* ────────────────────── nothrow 族（B）────────────────────── */

/* is_nothrow_constructible<T, A...>（0~8 元）：
   * 有 __is_nothrow_constructible 内建（Clang/MSVC/GCC 13+）时用内建；
   * 1.1.5 起 GCC 5–12 的 C++11+ 模式（无该内建但有安全表达式 SFINAE）走
     `noexcept(...)` 表达式探针档（CXX14_TT_NOTHROW_EXPR_PROBE）：0 元 `T()`、
     1 元 `static_cast<T>(A1)`、2+ 元 `T(A1, ..., AN)`，与 libstdc++ GCC 6.4 口径
     一致，move-only/显式/多实参构造精确；公开值仍与 is_constructible 取交；
   * 更老的档（C++98、GCC 4.4–4.9）用经典 __has_nothrow_* 覆盖 0 元与 1 元
     拷贝形态，其余恒假（保守假阴性，契约 B 类边界）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_nothrow_constructible
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7, A8>::value && detail::nothrow_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>::value>
{
};

template <typename T>
struct is_nothrow_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T>::value && detail::nothrow_construct_impl_0<T>::value>
{
};

template <typename T, typename A1>
struct is_nothrow_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1>::value && detail::nothrow_construct_impl_1<T, A1>::value>
{
};

template <typename T, typename A1, typename A2>
struct is_nothrow_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2>::value && detail::nothrow_construct_impl_2<T, A1, A2>::value>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_nothrow_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3>::value && detail::nothrow_construct_impl_3<T, A1, A2, A3>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_nothrow_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4>::value && detail::nothrow_construct_impl_4<T, A1, A2, A3, A4>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5>::value && detail::nothrow_construct_impl_5<T, A1, A2, A3, A4, A5>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6>::value && detail::nothrow_construct_impl_6<T, A1, A2, A3, A4, A5, A6>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7>::value && detail::nothrow_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>::value>
{
};

/* is_nothrow_default_constructible（B）= is_nothrow_constructible<T>。
   1.1.3：与 is_default_constructible 取交（不抛构造必须蕴含可构造；老编译器
   legacy __has_nothrow_constructor 对抽象类/不可访问析构会假阳性）。 */
template <typename T>
struct is_nothrow_default_constructible
	: integral_constant<bool,
	    is_default_constructible<T>::value
	        && is_nothrow_constructible<T>::value>
{
};

/* is_nothrow_copy_constructible（B）：见 nothrow_copy_ctor_impl 的近似边界。
   1.1.3：与 is_copy_constructible 取交（std 定义：可拷贝且不抛；老编译器
   legacy __has_nothrow_copy 对私有析构/抽象类等不可构造类型会假阳性）。 */
template <typename T>
struct is_nothrow_copy_constructible
	: integral_constant<bool,
	    is_copy_constructible<T>::value
	        && detail::nothrow_copy_ctor_impl<T>::value>
{
};

/* is_nothrow_move_constructible（A4）
 *
 * C++11+ 档按 std 定义 `is_nothrow_constructible<T, T&&>`（noexcept move
 * 构造判真、可能抛出的 move 构造判假；move-only noexcept 类型与 std 同值）；
 * C++98 档「移动即拷贝」，与 is_nothrow_copy_constructible 同值
 * （契约 B12 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_nothrow_move_constructible
	: integral_constant<bool,
	    is_move_constructible<T>::value
	        && is_nothrow_constructible<T,
	               typename add_rvalue_reference<T>::type>::value>
{
};
#else
template <typename T>
struct is_nothrow_move_constructible : is_nothrow_copy_constructible<T>
{
};
#endif

/* is_nothrow_assignable<T, U>（B）：有 __is_nothrow_assignable 内建时精确；
   1.1.5 起 GCC 5–12 的 C++11+ 模式（CXX14_TT_NOTHROW_EXPR_PROBE）用
   `noexcept(declval<T>() = declval<U>())` 表达式探针精确；更老的档（C++98、
   GCC 4.4–4.9）恒假（保守假阴性）。1.1.3 起与 is_assignable 取交（不抛赋值
   必须蕴含可赋值；老编译器 legacy 内建对数组/const 成员等会假阳性）。 */
template <typename T, typename U>
struct is_nothrow_assignable
	: integral_constant<bool,
	    is_assignable<T, U>::value
	        && detail::nothrow_assign_impl<T, U>::value>
{
};

/* is_nothrow_copy_assignable（B）：有内建/表达式探针档时精确；仅经典档用
   __has_nothrow_assign 近似。1.1.3 起与 is_copy_assignable 取交（不可赋值
   形态判假）。 */
template <typename T>
struct is_nothrow_copy_assignable
	: integral_constant<bool,
	    is_copy_assignable<T>::value
	        && detail::nothrow_copy_assign_impl<T>::value>
{
};

/* is_nothrow_move_assignable（A4）
 *
 * C++11+ 档按 std 定义 `is_nothrow_assignable<T&, T&&>`；C++98 档
 * 「移动即拷贝」，与 is_nothrow_copy_assignable 同值（契约 B21 边界）。 */
#if CXX14_TT_CXX11
template <typename T>
struct is_nothrow_move_assignable
	: integral_constant<bool,
	    is_move_assignable<T>::value
	        && is_nothrow_assignable<typename add_lvalue_reference<T>::type,
	                                 typename add_rvalue_reference<T>::type>::value>
{
};
#else
template <typename T>
struct is_nothrow_move_assignable : is_nothrow_copy_assignable<T>
{
};
#endif

/* is_nothrow_destructible（B）：见 nothrow_dtor_impl 的近似边界。 */
template <typename T>
struct is_nothrow_destructible : detail::nothrow_dtor_impl<T>
{
};

/* ─────────────────── underlying_type（B：依赖 __underlying_type）───────────────────
 *
 * std 语义：underlying_type<T>::type 是枚举 T 的底层整型；T 非枚举时无 type。
 * 精度：
 *   - 有 __underlying_type 内建（GCC 4.6+/Clang，
 *     CXX14_TT_UNDERLYING_TYPE）：精确；
 *   - 无内建（GCC 4.4）：**不提供 type**——C++98 标准手段无法取得枚举底层
 *     类型，伪造成 int 会误导（P3 诚实原则）；实例化 ::type 是编译错误 =
 *     诚实失败。负向测试 neg_type_traits_underlying_type.cpp 分别覆盖
 *     “非枚举必须失败”。
 */
#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct underlying_type
{
	typedef __underlying_type(T) type;
};
#else
template <typename T>
struct underlying_type
{
};
#endif

/* ────────────────────── 对齐设施 ──────────────────────
 *
 * C++98 没有标准对齐设施。本组实现依赖三个编译器设施（GCC/Clang 扩展，
 * 非标准 C++98 手段；三端 GCC 4.4.7 / GCC 15.2 / Clang 22 实测零告警）：
 *   - __alignof__(T)：alignof 表达式；
 *   - __attribute__((aligned(N)))：给存储类型强制对齐；
 *   - 默认对齐取 __alignof__(long double)（实现的最严格标量对齐；与 GCC 6.4
 *     的默认（最大标量对齐）在常见平台一致，文档记为可配置差异）。
 *
 * 标准语义要求：alignment_of<T> 的 T 是完整对象类型（void/函数/不完整类型
 * 为硬错误，与 std 一致）；aligned_storage 的 Len > 0；aligned_union 的类型
 * 实参须为完整对象类型。
 */

namespace detail
{
/* i386 的 ABI 对齐探针 CXX14_ALIGNOF 需要一个 T 数据成员（GCC/Clang 的
   __alignof__ 在 C++98/i386 返回“首选对齐”而非 ABI 对齐，见
   detail/platform/compiler/attributes.hpp）；抽象类不能作数据成员，探针
   实例化即硬错误，而 std 的 alignment_of<抽象类> 合法。抽象类改用编译器
   直接 __alignof__（类类型上即 ABI 对齐；-m32 实测与 std 同值）。
   1.0.8 B 收口 BUG-108-META-02（B33 平台边界）。 */
template <typename T, bool /*_Abstract*/>
struct alignment_of_abstract
	: integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <typename T>
struct alignment_of_abstract<T, true>
	: integral_constant< ::std::size_t, CXX14_ALIGNOF_DIRECT(T)>
{
};

/* is_abstract 只对类类型实例化；非类（标量/指针/数组/联合）仍走 ABI 探针
   （联合/数组成员可以作成员，探针有效）。 */
template <typename T, bool = is_class<T>::value>
struct alignment_of_impl : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <typename T>
struct alignment_of_impl<T, true>
	: alignment_of_abstract<T, is_abstract<T>::value>
{
};
} // namespace detail

template <typename T>
struct alignment_of : detail::alignment_of_impl<T>
{
};

/* void 及其 cv 形态（BUG-TT-009）：C++14 std 里 alignment_of<void> 是硬错误
   （libstdc++ 直接对 void 应用 alignof，实测 GCC 15/Clang 22 均报错）。旧实现
   经 __alignof__(void) 返回 1 并触发 -Wpointer-arith/-Wpedantic 告警；这里显式
   特化为"无 value"：实例化本身可完成、读取 ::value 时编译期报错（与
   underlying_type 无 type 的诚实失败口径一致），且不再对 void 展开
   CXX14_ALIGNOF（i386 的 ABI 探针结构体也无法容纳 void 成员）。 */
template <>
struct alignment_of<void>
{
};

template <>
struct alignment_of<const void>
{
};

template <>
struct alignment_of<volatile void>
{
};

template <>
struct alignment_of<const volatile void>
{
};

namespace detail
{
/* 构造“大小 >= Len、对齐为 Align”的 POD 存储。
   GCC 4.4.7 不接受依赖模板参数的 __attribute__((aligned(Align)))（"要求的对齐
   边界不是常量"），故按对齐档位做偏特化，每个特化用字面量对齐：
   支持 1/2/4/8/16/32/64/128/256（覆盖所有常见对象类型的对齐）；其它 Align
   值落入只声明不定义的主模板，实例化 ::type 时是编译错误（文档记录边界）。
   __attribute__((aligned(N))) 是编译器设施（GNU/Clang 扩展），非标准 C++98。 */
template < ::std::size_t Len, ::std::size_t Align>
struct aligned_storage_impl;

#define CXX14_DETAIL_ALIGNED_STORAGE_SPEC(ALIGN)                              \
CXX14_DIAGNOSTIC_PUSH_MSVC()                                                  \
CXX14_DIAGNOSTIC_IGNORE_MSVC(4324)                                            \
template < ::std::size_t Len>                                                    \
struct aligned_storage_impl<Len, ALIGN>                                       \
{                                                                             \
	/* 标准要求 Len > 0；用负数组尺寸在编译期拒绝，报错落在本头内。 */          \
	typedef char _cxx14_size_check[(Len > 0) ? 1 : -1];                        \
	/* R18（C4324）：对齐器与 data 都声明为「按 ALIGN 补齐的整块字节」，        \
	 * 使 union 两个成员同尺寸同对齐 —— 既满足 aligned_storage 的            \
	 * 「size = round_up(Len, Align)、alignment = Align」语义（尺寸与改写前     \
	 * 逐字节一致），又不产生「由于对齐说明符，结构被填充」的 C4324 告警。     \
	 * 原先对齐器只有一个 char，MSVC /W4 会报 aligner 与外层 union 被填充。     \
	 * R2：Len 不是 ALIGN 整数倍时（如 aligned_storage<3, 2>），MSVC 仍按        \
	 * C4324 报 union 因对齐说明符被填充（标准要求 size=round_up，填充是语义     \
	 * 必需）；用 MSVC 诊断窗口定点关闭 C4324（非 MSVC 展开为空，宏定义体内     \
	 * 作用域，size/align/member 布局逐字节不变）。 */                           \
	union type                                                                 \
	{                                                                          \
		unsigned char data[Len > ALIGN ? Len : ALIGN];                         \
		struct CXX14_ALIGNAS(ALIGN) aligner                                 \
		{                                                                      \
			char _cxx14_pad[ALIGN];                                            \
		} helper;                                                              \
	};                                                                         \
};                                                                            \
CXX14_DIAGNOSTIC_POP_MSVC()

CXX14_DETAIL_ALIGNED_STORAGE_SPEC(1)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(2)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(4)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(8)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(16)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(32)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(64)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(128)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(256)

#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC

template < ::std::size_t A, ::std::size_t B>
struct max_size : integral_constant< ::std::size_t, (A > B ? A : B)>
{
};
} // namespace detail

template < ::std::size_t Len, ::std::size_t Align = CXX14_ALIGNOF(long double)>
struct aligned_storage : detail::aligned_storage_impl<Len, Align>
{
};

/* ────────────────────── aligned_union（B 项：1~8 元定长）──────────────────────
 *
 * C++11 起为变参模板；C++98 用「哨兵 + 定长」模拟 1~8 元（与全库 0~8 变参上限
 * 一致；超过 8 元编译失败 = 诚实失败）。std 语义：
 *   _M_size_value   = max(Len, sizeof(Ts)...)
 *   alignment_value = max(alignof(Ts)...)
 *   type            = 大小/对齐足够的 POD 存储（aligned_storage 的 1/2/4/8/16/
 *                     32/64/128/256 对齐桶限制同样适用）。
 * 尾随未使用实参（none 哨兵）按 0 计入 max，不影响结果；T1..T8 必须是完整
 * 对象类型（sizeof/alignof 对不完整类型是硬错误，与 std 一致）。
 * 0 元形态按标准要求至少 1 个类型：aligned_union<Len> 无 type（诚实失败）。
 */
namespace detail
{
template <typename T>
struct union_size_of : integral_constant< ::std::size_t, sizeof(T)>
{
};

template <>
struct union_size_of<none> : integral_constant< ::std::size_t, 0>
{
};

template <typename T>
struct union_align_of : alignment_of_impl<T>
{
};

template <>
struct union_align_of<none> : integral_constant< ::std::size_t, 0>
{
};

/* 8 元 max 链（尾随 none 为 0，不改变 max 结果）。 */
template < ::std::size_t A, ::std::size_t B, ::std::size_t C, ::std::size_t D,
          ::std::size_t E, ::std::size_t F, ::std::size_t G, ::std::size_t H>
struct max8
	: integral_constant<
		  ::std::size_t,
		  max_size<
			  max_size<
				  max_size<
					  max_size<max_size<max_size<max_size<A, B>::value, C>::value,
					           D>::value,
				           E>::value,
				  F>::value,
			  G>::value,
		  H>::value>
{
};
} // namespace detail

template < ::std::size_t Len, typename T1 = detail::none,
          typename T2 = detail::none, typename T3 = detail::none,
          typename T4 = detail::none, typename T5 = detail::none,
          typename T6 = detail::none, typename T7 = detail::none,
          typename T8 = detail::none>
struct aligned_union
{
 private:
	/* 1.0.3 公开面收缩（extra-audit L9）：内部尺寸成员非标准面，降为
	 * private 并改用 _M_ 内部名；std 公开成员只有 type 与 alignment_value。 */
	static const ::std::size_t _M_size_value =
		detail::max_size<
			detail::max8<Len, detail::union_size_of<T1>::value,
			             detail::union_size_of<T2>::value,
			             detail::union_size_of<T3>::value,
			             detail::union_size_of<T4>::value,
			             detail::union_size_of<T5>::value,
			             detail::union_size_of<T6>::value,
			             detail::union_size_of<T7>::value>::value,
			detail::union_size_of<T8>::value>::value;
 public:
	static const ::std::size_t alignment_value =
		detail::max8<detail::union_align_of<T1>::value,
		             detail::union_align_of<T2>::value,
		             detail::union_align_of<T3>::value,
		             detail::union_align_of<T4>::value,
		             detail::union_align_of<T5>::value,
		             detail::union_align_of<T6>::value,
		             detail::union_align_of<T7>::value,
		             detail::union_align_of<T8>::value>::value;
	typedef typename aligned_storage<_M_size_value, alignment_value>::type type;
};

/* 类外定义（1.1.8，与 BUG-TT-014 同类）：`static const` 成员被 odr-use 时
   （绑定 `const std::size_t&` 形参、取地址、按引用捕获等）链接器需要符号；
   类内初始化不隐含定义。-O0 / ASan/UBSan 构建不做常量折叠，缺定义会让用户
   代码直接链接失败（-O2 常量折叠会掩盖问题）。标准把 alignment_value 列为
   aligned_union 的公开成员，GCC 6.4 亦在 type_traits:2105-2106 提供同形
   类外定义；`static const`（非 constexpr）形态与 GCC 6.4 逐字一致。 */
template < ::std::size_t Len, typename T1, typename T2, typename T3, typename T4,
           typename T5, typename T6, typename T7, typename T8>
const ::std::size_t aligned_union<Len, T1, T2, T3, T4, T5, T6, T7, T8>::alignment_value;

/* 0 元形态（std 要求至少 1 个类型）：只声明不定义，实例化 ::type 是诚实失败。 */
template < ::std::size_t Len>
struct aligned_union<Len, detail::none, detail::none, detail::none,
                     detail::none, detail::none, detail::none, detail::none,
                     detail::none>;

/* ── C / D 类：不提供 ──
 * C 类（不可诚实模拟）：23 个 `_t` 别名模板（C++98 无 alias template）、
 * is_null_pointer（无 nullptr_t，恒 false 属误导）、is_final（无 final 语义）、
 * 编译期求值型 trait（不承诺 constexpr 求值语义）。
 * D 类（C++11/14 后被废弃/移除，P6 不模拟，本模块从未提供）：is_pod、
 * is_literal_type、result_of、has_trivial_* 族。内部实现仍用内建 __is_pod 做
 * B 类近似（内建不是公开接口名），公开面不出现这些名字。 */

} // namespace cxx14

/* ── 编译期静态断言 ──
 * 用法 CXX14_STATIC_ASSERT((cond), tag)：
 *   - cond 为 false 时：detail::static_assertion<false> 不完整，取 ::type 触发错误；
 *   - cond 为 true 时：定义 typedef 并加 __attribute__((unused)) 压
 *     -Wunused-local-typedefs（函数作用域内使用也不告警）；
 *   - 用数组尺寸 1 而非负尺寸，避免 -Wvla / 负数组尺寸诊断噪声；
 *   - tag 是标识符片段，与 __LINE__ 拼接以避免同一作用域重名；
 *   - cond 含逗号（模板实参）时用括号包一层，例如
 *     CXX14_STATIC_ASSERT((is_same<int, int>::value), tag)。 */
namespace cxx14
{
namespace detail
{
template <bool B>
struct static_assertion;

template <>
struct static_assertion<true>
{
	typedef char type;
};
} // namespace detail
} // namespace cxx14

#define CXX14_STATIC_ASSERT(cond, tag)                                       \
	typedef ::cxx14::detail::static_assertion<(bool)(cond)>::type           \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_ATTRIBUTE_UNUSED

// 依赖上下文版本：条件依赖模板参数（类模板内部）时，类型名是依赖名，
// C++98 要求加 typename。非依赖上下文请用 CXX14_STATIC_ASSERT。
#define CXX14_STATIC_ASSERT_DEPENDENT(cond, tag)                             \
	typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type  \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_ATTRIBUTE_UNUSED

// 内部宏清理（F7）：只清「仅在本头内展开」的宏；CXX14_ATTRIBUTE_UNUSED /
// CXX14_STATIC_ASSERT* 会被其它模块头在展开点使用，保留。
// CXX14_DETAIL_PP_CAT 由 detail/variadic_pp.hpp 提供（P22/D12），在本头不再定义。
// 其余跨头内部宏统一收敛到 CXX14_DETAIL_ 前缀（见 cxx14.hpp 的宏纪律说明）。
#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC
/* 本头已不再需要平台层 long long 诊断窗口别名（long long 拼写全部下沉到
 * platform::compiler 别名，BUG-TT-012）；平台层的宏仍保留给其它业务头。 */

#endif // CXX14_TYPE_TRAITS_HPP
