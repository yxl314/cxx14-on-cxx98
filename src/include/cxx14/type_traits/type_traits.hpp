#ifndef _CXX14_TYPE_TRAITS_HPP
#define _CXX14_TYPE_TRAITS_HPP 1

/**
 * @file type_traits.hpp
 * @brief 纯 C++98 类型萃取模块：判定（is_*）、变换（remove_* / add_*）
 *        与编译期静态断言。
 *
 * 本模块是智能指针移植的基础设施。与原子模块不同，这里**不使用任何编译器
 * 内建 trait**（__is_class / __is_base_of / __is_empty / __is_convertible /
 * __is_final / __is_pod 等），全部用标准 C++98 技巧实现：
 *
 *   - is_class      ：成员数据指针重载技巧，`int U::*` 仅在 U 为类（或联合）
 *                     类型时成形；
 *   - is_base_of    ：`test(B *)` / `test(...)` 尺寸探针，以 `(D *)0` 为实参；
 *   - is_convertible：`test(To)` / `test(...)` 尺寸探针 + declval；
 *   - is_function   ：0~8 元固定元数偏特化（另加 C 风格省略号形态）；
 *   - is_empty      ：C++98 无标准手段，取"是类类型且 sizeof == 1"的**近似**。
 *
 * C++98 固有边界（各 trait 处另有说明）：
 *   - 访问检查不参与 SFINAE：探测私有/歧义基类、私有拷贝构造会变成硬错误；
 *   - is_class 对 union 判真（成员指针技巧的已知副作用），is_empty 随之继承；
 *   - is_base_of 要求 D 为完整类型；is_empty 要求 T 为完整类型；
 *   - is_convertible 的目标类型 To 必须完整或为 void。
 *
 *
 *
 * C++14 <type_traits> 公开面对齐（2026-11 扩展）
 * ------------------------------------------------------------------
 * GCC 6.4 libstdc++ 的 C++14 <type_traits> 公开名在本模块逐项处理，矩阵见
 * docs/类型萃取_C++14对齐.md：
 *   - 等价/近似实现：常量与逻辑、条件选择、基础类别判定（is_*）、cv/指针/
 *     引用变换、数组变换、make_signed/make_unsigned、对齐设施；
 *   - 不模拟（文档逐项写明原因）：is_union、is_polymorphic、is_abstract、
 *     is_pod、is_trivial、is_standard_layout、is_literal_type、
 *     is_trivially_copyable、is_nothrow_*、is_trivially_*、has_trivial_*、
 *     has_virtual_destructor、underlying_type、result_of、add_rvalue_reference、
 *     is_constructible/is_assignable/is_destructible 族（C++98 无表达式 SFINAE，
 *     GCC 4.4.7 上实测硬错误，无法三端一致）、C++14 *_t 别名模板；
 *   - 近似实现（差异已记录）：is_final（恒 false）、is_null_pointer（恒 false）、
 *     is_empty（sizeof==1）、is_class（union 误真）、is_enum（排除法）、
 *     is_function（0~8 元）、is_convertible（To 为引用时偏宽松）。
 *
 * 编译器设施声明：__alignof__ / __attribute__((aligned(N))) / __typeof__ /
 * __extension__ 均为 GCC/Clang 扩展（**非**标准 C++98 手段），仅在标准 C++98
 * 无法表达的场景使用（对齐设施、common_type 推导、long long 族抑制告警），
 * 三端实测零告警，对应 trait 注释与对齐文档中逐项标注。
 * 头文件自足：只依赖 <cstddef>，namespace cxx14。
 */

#include <cstddef>

/* ── long long 族的 -pedantic 告警抑制（编译器设施，按编译器/版本分档）──
 *
 * long long / unsigned long long 是 C++11 扩展类型，在 -std=c++98 -pedantic 下
 * 会告警，但各编译器/版本的行为不一致（三端 + honor 主机 GCC 13.3 实测）：
 *   - GCC 4.4.7：`__extension__` 可抑制，但不支持 diagnostic push/pop；
 *   - GCC 13.3：`__extension__` **不**抑制，必须 `#pragma GCC diagnostic
 *     ignored "-Wlong-long"`；GCC 15.2 已放宽（无需抑制）；
 *   - Clang 22：告警名是 `-Wc++11-long-long`，需要 clang 专属 pragma。
 * 因此统一用“guarded pragma + __extension__”：GCC 4.4 只靠 __extension__，
 * GCC 4.6+ / Clang 用 diagnostic push/ignored/pop 把告警限定在 long long 表
 * 的四段区域内（is_integral / is_signed / make_signed / make_unsigned）。
 * 这两个宏是本模块内部设施，随文件结束不清理（宏名带 CXX14_DETAIL_ 前缀）。 */
#if defined(__clang__)
#define CXX14_DETAIL_LONG_LONG_PUSH                                           \
	_Pragma("clang diagnostic push")                                          \
		_Pragma("clang diagnostic ignored \"-Wc++11-long-long\"")
#define CXX14_DETAIL_LONG_LONG_POP _Pragma("clang diagnostic pop")
#elif defined(__GNUC__)                                                       \
	&& (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
#define CXX14_DETAIL_LONG_LONG_PUSH                                           \
	_Pragma("GCC diagnostic push")                                            \
		_Pragma("GCC diagnostic ignored \"-Wlong-long\"")
#define CXX14_DETAIL_LONG_LONG_POP _Pragma("GCC diagnostic pop")
#else
#define CXX14_DETAIL_LONG_LONG_PUSH
#define CXX14_DETAIL_LONG_LONG_POP
#endif

namespace cxx14
{

/* ────────────────────────────── 编译期常量 ────────────────────────────── */

/* 编译期整型常量载体。value 是静态常量成员（C++98 的 in-class 初始化只允许
   整型/枚举，故本模块只服务 T = bool / size_t / int 这类整型场景）。 */
template <typename T, T V>
struct integral_constant
{
	static const T value = V;
	typedef T value_type;
	typedef integral_constant<T, V> type;

	operator value_type() const
	{
		return value;
	}

	/* C++14 起 integral_constant 可调用：operator() 返回 value（GCC 6.4 在
	   __cplusplus > 201103L 时提供，这里等价补上）。 */
	value_type operator()() const
	{
		return value;
	}
};

/* 布尔常量。C++98 没有 alias template，用派生类给出 true_type/false_type。 */
template <bool B>
struct bool_constant : integral_constant<bool, B>
{
};

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

namespace detail
{
/* ─────────── cv 限定函数类型的探针（C++11 术语 abominable function）───────────
 *
 * `R() const` 这类 cv 限定函数类型在 C++98 里没有独立拼写，但它是成员函数
 * 指针的 pointee 类型，模板实参能够取到它；GCC/Clang 在 -std=c++98 -pedantic
 * 下接受这种偏特化写法（三端实测：GCC 4.4.7 / 13.3 / 15.2、Clang 22 零告警）。
 * 标准语义：is_function 对 cv 限定函数类型判真，但这些类型不可加引用/指针
 * （add_lvalue_reference/add_pointer 返回自身）；成员函数指针的 pointee 也可能
 * 是 cv 限定函数类型。
 *
 * 覆盖：0~8 元 × {const, volatile, const volatile} ×
 *       {无省略号, 纯省略号 R(...), 混合省略号 R(A1, ..., An, ...)}。
 * 超出覆盖：ref 限定（`R() &` / `R() &&`）是 C++11 独占语法，C++98 编译器不
 * 接受，无法在此拼出——文档记为语言范围差异（C++11+ 差分中 is_function 对
 * ref 限定函数类型仍判假）。 */
template <typename T>
struct is_cv_function_probe : false_type
{
};

/* 0~8 元 × const / volatile / const volatile。 */
template <typename R> struct is_cv_function_probe<R() const> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) const> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type {};
template <typename R> struct is_cv_function_probe<R() volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type {};
template <typename R> struct is_cv_function_probe<R() const volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) const volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type {};

/* 纯省略号 + 混合省略号（C 风格 varargs）的 cv 限定版本。 */
template <typename R> struct is_cv_function_probe<R(...) const> : true_type {};
template <typename R> struct is_cv_function_probe<R(...) volatile> : true_type {};
template <typename R> struct is_cv_function_probe<R(...) const volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) const> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const volatile> : true_type {};
} // namespace detail

/* ────────────────────── 逻辑运算（conjunction / disjunction / negation）────────────────────── */

/* C++17 的逻辑 trait（GCC 6.4 头里按 __cplusplus > 201402L 门控）也在本次
   对齐清单中，这里按 C++98 定长形态提供。

   C++17 语义要求短路实例化：conjunction<Bs...> 只在前驱为真时才实例化后驱。
   C++98 既没有变参模板也没有惰性实例化手段，故**不短路**——所有实参的
   ::value 都会被实例化。对正常的 trait 实参没有可观察差异，文档记为差异项。

   元数：默认实参补齐到 5 个；超过 5 个的形态编译报错（C++98 定长模拟的
   已知边界）。 */
template <typename B1, typename B2 = true_type, typename B3 = true_type,
		  typename B4 = true_type, typename B5 = true_type>
struct conjunction
	: bool_constant<B1::value && B2::value && B3::value && B4::value
					&& B5::value>
{
};

template <typename B1, typename B2 = false_type, typename B3 = false_type,
		  typename B4 = false_type, typename B5 = false_type>
struct disjunction
	: bool_constant<B1::value || B2::value || B3::value || B4::value
					|| B5::value>
{
};

template <typename B>
struct negation : bool_constant<!B::value>
{
};


/* ────────────────────────────── 条件选择 ────────────────────────────── */

/* 条件启用：仅当 B 为真时提供 type，否则空类（配合 SFINAE 使用）。 */
template <bool B, typename T = void>
struct enable_if
{
};

template <typename T>
struct enable_if<true, T>
{
	typedef T type;
};

/* 二选一类型。 */
template <bool B, typename T, typename F>
struct conditional
{
	typedef T type;
};

template <typename T, typename F>
struct conditional<false, T, F>
{
	typedef F type;
};

/* ────────────────────────────── 类型判定 ────────────────────────────── */

template <typename T, typename U>
struct is_same : false_type
{
};

template <typename T>
struct is_same<T, T> : true_type
{
};

/* 注意：引用类型自身的顶层 const 不归 is_const（引用本身不能被 cv 限定）。 */
template <typename T>
struct is_const : false_type
{
};

template <typename T>
struct is_const<const T> : true_type
{
};

template <typename T>
struct is_volatile : false_type
{
};

template <typename T>
struct is_volatile<volatile T> : true_type
{
};

/* ────────────────────────────── cv 变换 ────────────────────────────── */

template <typename T>
struct remove_const
{
	typedef T type;
};

template <typename T>
struct remove_const<const T>
{
	typedef T type;
};

template <typename T>
struct remove_volatile
{
	typedef T type;
};

template <typename T>
struct remove_volatile<volatile T>
{
	typedef T type;
};

/* 先剥 volatile 再剥 const，两种顺序等价。 */
template <typename T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<T>::type>::type type;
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

/* add_lvalue_reference：C++98 没有引用折叠，且 void 不可引用。
   引用类型原样返回（`int &` -> `int &`），void 及其 cv 形态按标准返回自身。
   函数类型可以加引用（`int()` -> `int (&)()`），与标准一致。
   cv 限定函数类型（abominable function）不可引用：标准要求返回自身，
   直接写 `T &` 会成为硬错误，故用 is_cv_function_probe 分派。 */
namespace detail
{
template <typename T, bool = is_cv_function_probe<T>::value>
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
   cv 限定函数类型不可取指针（标准要求返回自身），用 is_cv_function_probe
   分派避免硬错误。 */
namespace detail
{
template <typename T, bool = is_cv_function_probe<T>::value>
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

/* 先剥顶层 cv 再判：is_pointer<int *const> 为真（标准要求）。 */
template <typename T>
struct is_pointer
	: bool_constant<detail::is_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_reference : false_type
{
};

template <typename T>
struct is_reference<T &> : true_type
{
};

template <typename T>
struct is_array : false_type
{
};

template <typename T>
struct is_array<T[]> : true_type
{
};

template <typename T, std::size_t N>
struct is_array<T[N]> : true_type
{
};

/* is_void：剥 cv 后与 void 比较即可，不需要专门的内建。 */
template <typename T>
struct is_void
	: bool_constant<is_same<typename remove_cv<T>::type, void>::value>
{
};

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

CXX14_DETAIL_LONG_LONG_PUSH
__extension__ template <>
struct is_integral_impl<long long> : true_type
{
};

__extension__ template <>
struct is_integral_impl<unsigned long long> : true_type
{
};
CXX14_DETAIL_LONG_LONG_POP
} // namespace detail

template <typename T>
struct is_integral
	: bool_constant<
		  detail::is_integral_impl<typename remove_cv<T>::type>::value>
{
};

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

template <typename T>
struct is_floating_point
	: bool_constant<
		  detail::is_floating_point_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_arithmetic
	: bool_constant<is_integral<T>::value || is_floating_point<T>::value>
{
};

template <typename T>
struct is_fundamental
	: bool_constant<is_arithmetic<T>::value || is_void<T>::value>
{
};

/* ────────────────────── 有符号 / 无符号判定 ──────────────────────
 *
 * std 语义：is_signed<T> 为真当且仅当 T 是算术类型且 T(-1) < T(0)——因此
 * **浮点类型也判有符号**（is_signed<float> 为真、is_unsigned<float> 为假）。
 * C++98 没有内建的有符号性判定，整型按表逐项给出；char / wchar_t 的有符号性
 * 由实现定义，用常量表达式 ((char)-1 < 0) / ((wchar_t)-1 < 0) 在编译期取当前
 * 实现的事实（与 std 行为一致，不写死平台假设）。
 * bool 是无符号整型（std::is_unsigned<bool> 为真）。 */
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

CXX14_DETAIL_LONG_LONG_PUSH
__extension__ template <>
struct is_signed_impl<long long> : true_type
{
};
CXX14_DETAIL_LONG_LONG_POP

template <>
struct is_signed_impl<char> : bool_constant<((char)-1 < 0)>
{
};

template <>
struct is_signed_impl<wchar_t> : bool_constant<((wchar_t)-1 < 0)>
{
};
} // namespace detail

template <typename T>
struct is_signed
	: bool_constant<is_floating_point<T>::value
	                || detail::is_signed_impl<
	                       typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_unsigned
	: bool_constant<is_integral<T>::value && !is_signed<T>::value>
{
};

/* ────────────────────── 左值 / 右值引用 ──────────────────────
 *
 * C++98 只有左值引用，因此 is_rvalue_reference 恒 false——这是语言范围的
 * 等价判定（C++98 类型空间里不存在右值引用类型），文档记为“语言范围等价”。 */
template <typename T>
struct is_lvalue_reference : is_reference<T>
{
};

template <typename T>
struct is_rvalue_reference : false_type
{
};

/* ────────────────────────────── 数组变换 ────────────────────────────── */

template <typename T>
struct remove_extent
{
	typedef T type;
};

template <typename T, std::size_t N>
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

template <typename T, std::size_t N>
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
struct extent : integral_constant<std::size_t, 0>
{
};

template <typename T, std::size_t N, unsigned Dim>
struct extent<T[N], Dim>
	: integral_constant<std::size_t,
	                    Dim == 0 ? N : extent<T, Dim - 1>::value>
{
};

/* 无界数组：第 0 维未知，取 0；更高维继续剥一层向内取
   （例如 extent<int[][4], 1> == 4；旧实现一律给 0，是 bug）。 */
template <typename T, unsigned Dim>
struct extent<T[], Dim>
	: integral_constant<std::size_t,
	                    Dim == 0 ? 0 : extent<T, Dim - 1>::value>
{
};

/* ────────────────────── rank（数组维数）────────────────────── */
template <typename T>
struct rank : integral_constant<std::size_t, 0>
{
};

template <typename T, std::size_t N>
struct rank<T[N]> : integral_constant<std::size_t, 1 + rank<T>::value>
{
};

template <typename T>
struct rank<T[]> : integral_constant<std::size_t, 1 + rank<T>::value>
{
};

/* ────────────────────────────── is_function ────────────────────────────── */

namespace detail
{
/* 主模板：非函数类型一律假。 */
template <typename T>
struct is_function_probe : false_type
{
};

/* 函数类型只能按"签名形态"逐个偏特化匹配（C++98 没有别的标准手段）。
   这里覆盖 0~8 个形参、C 风格纯省略号形态 `R(...)`，以及混合省略号形态
   `R(A1, ..., An, ...)`（C++98 同样可表达）。cv 限定函数类型由
   is_cv_function_probe 覆盖（见文件前部）。
   超出范围的形态（>8 个形参、ref 限定 `R() &`）会落到主模板判假——这是
   C++98 语法表达的覆盖上限，文档记录。 */
template <typename R>
struct is_function_probe<R()> : true_type
{
};

template <typename R, typename A1>
struct is_function_probe<R(A1)> : true_type
{
};

template <typename R, typename A1, typename A2>
struct is_function_probe<R(A1, A2)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3>
struct is_function_probe<R(A1, A2, A3)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_function_probe<R(A1, A2, A3, A4)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5>
struct is_function_probe<R(A1, A2, A3, A4, A5)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7, typename A8>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8)> : true_type
{
};

template <typename R>
struct is_function_probe<R(...)> : true_type
{
};

/* 混合省略号：R(A1, ..., An, ...)，1~8 个具名形参。 */
template <typename R, typename A1>
struct is_function_probe<R(A1, ...)> : true_type
{
};

template <typename R, typename A1, typename A2>
struct is_function_probe<R(A1, A2, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3>
struct is_function_probe<R(A1, A2, A3, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_function_probe<R(A1, A2, A3, A4, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5>
struct is_function_probe<R(A1, A2, A3, A4, A5, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7, typename A8>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...)> : true_type
{
};
} // namespace detail

/* is_function：标准语义含 cv 限定函数类型（0~8 元 + 省略号 + 混合省略号），
   ref 限定形态是 C++11 独占语法，C++98 无法表达（文档记为语言范围差异）。 */
template <typename T>
struct is_function
	: bool_constant<detail::is_function_probe<T>::value
	                || detail::is_cv_function_probe<T>::value>
{
};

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
	: bool_constant<is_function<M>::value>
{
};
} // namespace detail

template <typename T>
struct is_member_pointer
	: bool_constant<
		  detail::is_member_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_function_pointer
	: bool_constant<detail::is_member_function_pointer_impl<
		  typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_object_pointer
	: bool_constant<is_member_pointer<T>::value
					&& !is_member_function_pointer<T>::value>
{
};

/* is_object：非函数、非引用、非 void（数组/类/联合/标量都算对象类型）。
   C++98 没有 nullptr_t，无需特别排除。 */
template <typename T>
struct is_object
	: bool_constant<!is_function<T>::value && !is_reference<T>::value
					&& !is_void<T>::value>
{
};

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

/* ────────────────────── make_signed / make_unsigned ──────────────────────
 *
 * 只覆盖整型表：
 *   - 枚举不支持：C++98 无法取得枚举的底层类型（标准靠 __underlying_type
 *     内建，本模块不使用内建 trait），文档记为差异；
 *   - bool 是标准明确排除的类型（make_signed<bool> 无 type）；
 *   - long long 族按扩展类型纳入（guarded pragma + __extension__ 压 -pedantic）；
 *   - wchar_t 映射为 int / unsigned int（与 libstdc++ __make_signed(wchar_t)
     的实测行为一致：x86_64 上 wchar_t 有符号、aarch64 上无符号，std 两端都
     返回 int / unsigned int；按 is_signed<wchar_t> 映射会在 x86_64 上错给
     wchar_t，是 bug）；
 *   - 公开层保留 cv（std::make_signed<const int>::type 为 const int）。 */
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

CXX14_DETAIL_LONG_LONG_PUSH
__extension__ template <>
struct make_signed_impl<long long>
{
	typedef long long type;
};

__extension__ template <>
struct make_signed_impl<unsigned long long>
{
	typedef long long type;
};
CXX14_DETAIL_LONG_LONG_POP

/* wchar_t 映射到与自身同宽的带符号类型：有符号实现取自身，无符号实现取 int
   （Linux 上是 32 位，int 同宽）。 */
/* libstdc++ __make_signed(wchar_t) 实测两端（x86_64 / aarch64）均返回 int，
   即使 wchar_t 自身就是有符号类型；__make_unsigned(wchar_t) 返回 unsigned int。
   本实现与之对齐（目标平台 Linux 上 wchar_t 与 int 同宽）。 */
template <>
struct make_signed_impl<wchar_t>
{
	typedef int type;
};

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

CXX14_DETAIL_LONG_LONG_PUSH
__extension__ template <>
struct make_unsigned_impl<long long>
{
	typedef unsigned long long type;
};

__extension__ template <>
struct make_unsigned_impl<unsigned long long>
{
	typedef unsigned long long type;
};
CXX14_DETAIL_LONG_LONG_POP

template <>
struct make_unsigned_impl<wchar_t>
{
	typedef unsigned int type;
};
} // namespace detail

template <typename T>
struct make_signed
{
	typedef typename detail::make_signed_impl<T>::type type;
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
struct make_unsigned
{
	typedef typename detail::make_unsigned_impl<T>::type type;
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
   C++98 里 `declval<T>()` 给的是左值引用，因此 is_convertible 对"目标是引用"
   的判定与 C++11 的 std::declval 存在差异（见 is_convertible 注释）。 */
template <typename T>
typename detail::declval_result<T>::type declval();

/* ────────────────────── common_type ──────────────────────
 *
 * C++14 的 common_type 是变参模板（1/2/N 元；0 元形态只用于 SFINAE，C++98
 * 无法表达，文档记边界）。C++98 用“哨兵 + 定长偏特化”模拟 1~5 元。
 *
 * 2 元语义与 std 一致：对 decay 后的两个类型求条件表达式
 *     false ? declval<A>() : declval<B>()
 * 的公共类型；两边都是 void 时结果为 void（[meta.trans.other]）。
 * C++98 没有 decltype，这里用 __typeof__（GNU/Clang 编译器设施，非标准
 * C++98 手段；三端实测零告警）。
 *
 * 差异：
 *   - 无公共类型时，std 的 common_type 没有 type 成员（可用于 SFINAE），
 *     本实现在实例化 ::type 时是硬错误；
 *   - 超过 5 元的形态无法表达；0 元形态无法表达。
 */
namespace detail
{
/* 哨兵类型：表示尾随实参未使用。用户不应显式使用。 */
struct none
{
};

template <typename A, typename B, bool = is_void<A>::value && is_void<B>::value>
struct common_type2_impl
{
	typedef __typeof__(false ? declval<A>() : declval<B>()) type;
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
          typename T5 = detail::none>
struct common_type
	: detail::common_type2<typename common_type<T1, T2, T3, T4>::type, T5>
{
};

/* 1 元：decay<T>。 */
template <typename T1>
struct common_type<T1, detail::none, detail::none, detail::none, detail::none>
	: decay<T1>
{
};

template <typename T1, typename T2>
struct common_type<T1, T2, detail::none, detail::none, detail::none>
	: detail::common_type2<T1, T2>
{
};

template <typename T1, typename T2, typename T3>
struct common_type<T1, T2, T3, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2>::type, T3>
{
};

template <typename T1, typename T2, typename T3, typename T4>
struct common_type<T1, T2, T3, T4, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3>::type, T4>
{
};


/* ────────────────────────────── is_convertible ────────────────────────────── */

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

template <typename From, typename To>
struct is_convertible_impl<From, To, 0>
	: bool_constant<!is_function<To>::value && !is_array<To>::value
	                && is_convertible_probe<From, To>::value>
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

/* is_convertible<From, To>：From 能否隐式转换为 To。
 *
 * 实现：尺寸探针 + declval。判定的是"以 To 形参调用 test 是否可行"，
 * 因而覆盖隐式转换序列（算术转换、派生到基类指针、用户定义转换、数组/函数
 * 到指针退化）。
 *
 * 已知局限（C++98 固有，无法用标准手段完全对齐 std::is_convertible）：
 *   - declval 返回左值引用：判断"目标为引用"时比 C++11 宽松，例如
 *     is_convertible<int, int &> 判真（C++11 std 判假）；
 *   - 目标为函数/数组类型时按标准一律判假（否则形参调整会把
 *     `int (*)()` -> `int ()` 这类错误判真），已显式屏蔽；
 *   - 访问检查不参与 SFINAE：To 的拷贝构造私有 / 有歧义转换时是**硬错误**，
 *     不是 false；To 必须完整类型（按值传参需要完整类型）；
 *   - 目标为不可引用函数的 cv 形态不在 C++98 表达范围内。 */
template <typename From, typename To>
struct is_convertible : bool_constant<detail::is_convertible_impl<From, To>::value>
{
};

/* ────────────────────────────── is_class ────────────────────────────── */

namespace detail
{
/* 成员数据指针重载技巧：
   - 若 U 是类（或联合）类型，`int U::*` 是合法类型，第一个重载可行，
     返回 char（尺寸 1）；
   - 否则 `int U::*` 在模板实参替换阶段失败（SFINAE），落到省略号重载，
     返回 char(&)[2]（尺寸 2）。
   注意：该技巧对 union 也成立，而标准 std::is_class<union> 判假——这是
   标准 C++98 手段无法区分类与联合的已知局限（union 的成员指针同样合法）。 */
template <typename U>
char is_class_probe(int U::*);

template <typename U>
char (&is_class_probe(...))[2];
} // namespace detail

/* 先剥 cv：标准 std::is_class<const C> 为真。指针到成员的声明本身允许
   cv 限定类类型，但先剥掉更稳妥、也与标准语义一致。
   对不完整类类型 `int T::*` 仍可成形，本实现判真（标准要求 T 完整，
   该情形属实现细节）。 */
template <typename T>
struct is_class
	: bool_constant<
		  sizeof(detail::is_class_probe<typename remove_cv<T>::type>(0)) == 1>
{
};

/* ────────────────────── is_enum / is_scalar / is_compound ──────────────────────
 *
 * is_enum 是**近似实现**：C++98 没有判定枚举的标准手段。这里用排除法——在
 * C++98 的类型空间里，去掉 void、算术、指针、引用、数组、函数、成员指针、
 * 类/联合之后，剩下的只可能是枚举类型（或实现私有的扩展类型）。边界：
 *   - 依赖本库的 is_class：本库的 is_class 对 union 判真，因此 union 在这里
 *     被判非枚举——这与 std 一致（std::is_enum<union> 为假），但 is_class
 *     自身对 union 的偏差仍然存在（见 is_class 注释）；
 *   - 实现私有的扩展类型可能被误判为枚举；
 *   - 不使用任何内建 trait。 */
template <typename T>
struct is_enum
	: bool_constant<!is_void<T>::value && !is_arithmetic<T>::value
					&& !is_pointer<T>::value && !is_reference<T>::value
					&& !is_array<T>::value && !is_function<T>::value
					&& !is_member_pointer<T>::value && !is_class<T>::value>
{
};

/* is_scalar：算术、枚举、指针、成员指针（C++98 无 nullptr_t）。 */
template <typename T>
struct is_scalar
	: bool_constant<is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value>
{
};

/* is_compound：非基本类型且非 void（std::is_compound<void> 为假）。 */
template <typename T>
struct is_compound
	: bool_constant<!is_fundamental<T>::value && !is_void<T>::value>
{
};

/* ────────────────────────────── is_base_of ────────────────────────────── */

namespace detail
{
/* 尺寸探针：`test(B *)` 接受 `(D *)0` 说明 D* 能隐式转换为 B*，即 B 是 D 的
   基类（含 B == D 的退化情形）。否则落到省略号版本。
   先用 is_class 把非类类型挡掉：否则 is_base_of<int, int> 会因为
   `(int *)0` 精确匹配 `test(int *)` 而误判为真。 */
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_probe : false_type
{
};

template <typename B, typename D>
struct is_base_of_probe<B, D, true>
{
	static char test(B *);
	static char (&test(...))[2];

	static const bool value = sizeof(test(static_cast<D *>(0))) == 1;
};

/* 标准 is_base_of 忽略 cv：`is_base_of<const B, const D>` 与 <B, D> 同值。
   先剥 cv 再进探针，否则 `const D *` 无法转换为 `B *` 会误判为假。 */
template <typename B, typename D>
struct is_base_of_impl
	: is_base_of_probe<typename remove_cv<B>::type,
	                   typename remove_cv<D>::type>
{
};
} // namespace detail

/* is_base_of<B, D>：B 是否为 D 的基类（B == D 时为真，cv 限定忽略）。
 *
 * 强制要求 D 是**完整类型**：`D *` 到 `B *` 的基类转换必须在 D 完整时才能
 * 完成，因此对不完整 D 使用本 trait 是硬错误。
 *
 * 已知局限（标准 C++98 手段无法规避）：
 *   - 私有/保护/歧义基类：访问与歧义检查不参与 SFINAE，直接硬错误；
 *   - 不完整类型：B 可以是不完整指针目标，D 必须完整；
 *   - 非类类型一律判假（用 is_class 前置过滤，避免退化情形误真）；
 *   - B == D 且两者为非类类型时按标准判假（如 is_base_of<int, int>）。 */
template <typename B, typename D>
struct is_base_of : bool_constant<detail::is_base_of_impl<B, D>::value>
{
};

/* ────────────────────────────── is_empty ────────────────────────────── */

namespace detail
{
/* C++98 没有"空类"的标准判定手段，这里退化为：
   "是类类型且 sizeof(T) == 1"。
   对只有一个 char 成员的类也会判真——**这是近似**，标准 std::is_empty
   判假。真正移植智能指针时该 trait 主要用于优化路径，近似可接受。 */
template <typename T, bool = is_class<T>::value>
struct is_empty_probe : false_type
{
};

template <typename T>
struct is_empty_probe<T, true> : bool_constant<sizeof(T) == 1>
{
};
} // namespace detail

/* 近似实现（见 detail::is_empty_probe 注释）；要求 T 为完整类型。
   union 会先被 is_class 判真，再按 sizeof == 1 判定，故单字节 union
   也可能误判为真。 */
template <typename T>
struct is_empty : bool_constant<detail::is_empty_probe<T>::value>
{
};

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

template <typename T>
struct alignment_of : integral_constant<std::size_t, __alignof__(T)>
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
template <std::size_t Len, std::size_t Align>
struct aligned_storage_impl;

#define CXX14_DETAIL_ALIGNED_STORAGE_SPEC(ALIGN)                              \
template <std::size_t Len>                                                    \
struct aligned_storage_impl<Len, ALIGN>                                       \
{                                                                             \
	/* 标准要求 Len > 0；用负数组尺寸在编译期拒绝，报错落在本头内。 */          \
	typedef char _cxx14_size_check[(Len > 0) ? 1 : -1];                        \
	union type                                                                 \
	{                                                                          \
		unsigned char data[Len];                                               \
		struct __attribute__((aligned(ALIGN))) aligner                         \
		{                                                                      \
			char _cxx14_pad;                                                   \
		} helper;                                                              \
	};                                                                         \
};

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

template <std::size_t A, std::size_t B>
struct max_size : integral_constant<std::size_t, (A > B ? A : B)>
{
};
} // namespace detail

template <std::size_t Len, std::size_t Align = __alignof__(long double)>
struct aligned_storage : detail::aligned_storage_impl<Len, Align>
{
};

/* aligned_union：C++11 起为变参模板；C++98 用哨兵 + 定长偏特化模拟 1~5 元
   （std 语义：size_value = max(Len, sizeof(Ts)...)，
   alignment_value = max(alignof(Ts)...)，type 是大小/对齐足够的 POD 存储）。 */
template <std::size_t Len, typename T1 = detail::none,
          typename T2 = detail::none, typename T3 = detail::none,
          typename T4 = detail::none, typename T5 = detail::none>
struct aligned_union
{
	static const std::size_t size_value =
		detail::max_size<
			detail::max_size<
				detail::max_size<
					detail::max_size<detail::max_size<Len, sizeof(T1)>::value,
                                     sizeof(T2)>::value,
					sizeof(T3)>::value,
				sizeof(T4)>::value,
			sizeof(T5)>::value;
	static const std::size_t alignment_value =
		detail::max_size<
			detail::max_size<
				detail::max_size<detail::max_size<__alignof__(T1), __alignof__(T2)>::value,
                                 __alignof__(T3)>::value,
				__alignof__(T4)>::value,
			__alignof__(T5)>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

template <std::size_t Len, typename T1>
struct aligned_union<Len, T1, detail::none, detail::none, detail::none,
					 detail::none>
{
	static const std::size_t size_value =
		detail::max_size<Len, sizeof(T1)>::value;
	static const std::size_t alignment_value = __alignof__(T1);
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

template <std::size_t Len, typename T1, typename T2>
struct aligned_union<Len, T1, T2, detail::none, detail::none, detail::none>
{
	static const std::size_t size_value =
		detail::max_size<detail::max_size<Len, sizeof(T1)>::value,
						 sizeof(T2)>::value;
	static const std::size_t alignment_value =
		detail::max_size<__alignof__(T1), __alignof__(T2)>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

template <std::size_t Len, typename T1, typename T2, typename T3>
struct aligned_union<Len, T1, T2, T3, detail::none, detail::none>
{
	static const std::size_t size_value =
		detail::max_size<detail::max_size<detail::max_size<Len, sizeof(T1)>::value,
										  sizeof(T2)>::value,
						 sizeof(T3)>::value;
	static const std::size_t alignment_value =
		detail::max_size<detail::max_size<__alignof__(T1), __alignof__(T2)>::value,
						 __alignof__(T3)>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

template <std::size_t Len, typename T1, typename T2, typename T3, typename T4>
struct aligned_union<Len, T1, T2, T3, T4, detail::none>
{
	static const std::size_t size_value =
		detail::max_size<
			detail::max_size<
				detail::max_size<detail::max_size<Len, sizeof(T1)>::value,
								 sizeof(T2)>::value,
				sizeof(T3)>::value,
			sizeof(T4)>::value;
	static const std::size_t alignment_value =
		detail::max_size<
			detail::max_size<detail::max_size<__alignof__(T1), __alignof__(T2)>::value,
							 __alignof__(T3)>::value,
			__alignof__(T4)>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};


/* ────────────────────── 近似判定（恒 false 的两个）──────────────────────
 *
 * is_final：C++98 没有任何标准手段判定“类是否为 final”。本库**不使用**
 * __is_final 内建（维持本模块“零内建 trait”约束，且 GCC 4.4.7 没有该内建，
 * 用了会导致三端行为不一致），故恒 false。这是**假阴性近似**：对 final 类
 * 返回 false；不会返回误导性 true。文档记录该差异。
 *
 * is_null_pointer：C++98 没有 nullptr_t 类型，C++98 类型空间里不存在
 * nullptr_t，故恒 false 是“语言范围等价”；若把本头放进 C++11+ 的 TU 使用，
 * 对 nullptr_t 会误判（本库只承诺 C++98 编译），文档记录。 */
template <typename T>
struct is_final : false_type
{
};

template <typename T>
struct is_null_pointer : false_type
{
};

} // namespace cxx14

/* ──────────────────────── 编译期静态断言 ────────────────────────
 *
 * 用法：CXX14_STATIC_ASSERT((cond), tag);
 *   - cond 为 false 时：detail::static_assertion<false> 是不完整类型，
 *     取 ::type 触发编译错误；
 *   - cond 为 true 时：定义 typedef，并加 __attribute__((unused)) 压住
 *     -Wunused-local-typedefs（函数作用域内使用也不告警）；
 *   - 用数组尺寸 1 而非负尺寸，避免 -Wvla / 负数组尺寸诊断噪声；
 *   - tag 是标识符片段，与 __LINE__ 拼接以避免同一作用域重名；
 *   - cond 含逗号（模板实参）时用括号包一层，例如
 *     CXX14_STATIC_ASSERT((is_same<int, int>::value), tag);
 */
#define CXX14_DETAIL_PP_CAT_(a, b) a##b
#define CXX14_DETAIL_PP_CAT(a, b) CXX14_DETAIL_PP_CAT_(a, b)

#if defined(__GNUC__) || defined(__clang__)
#define CXX14_DETAIL_UNUSED __attribute__((unused))
#else
#define CXX14_DETAIL_UNUSED
#endif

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
			CXX14_DETAIL_UNUSED

// 依赖上下文版本：条件依赖模板参数（类模板内部）时，类型名是依赖名，
// C++98 要求加 typename。非依赖上下文请用 CXX14_STATIC_ASSERT。
#define CXX14_STATIC_ASSERT_DEPENDENT(cond, tag)                             \
	typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type  \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_DETAIL_UNUSED

// ---------------------------------------------------------------------------
// 内部宏清理（F7）：只清「仅在本头内展开」的宏；CXX14_DETAIL_UNUSED /
// CXX14_DETAIL_PP_CAT / CXX14_STATIC_ASSERT* 会被其它模块头在展开点使用，保留。
// 其余跨头内部宏统一收敛到 CXX14_DETAIL_ 前缀（见 cxx14.hpp 的宏纪律说明）。
// ---------------------------------------------------------------------------
#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC
#undef CXX14_DETAIL_LONG_LONG_PUSH
#undef CXX14_DETAIL_LONG_LONG_POP

#endif // _CXX14_TYPE_TRAITS_HPP
