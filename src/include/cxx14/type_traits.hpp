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
 * 头文件自足：只依赖 <cstddef>，namespace cxx14。
 */

#include <cstddef>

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
};

/* 布尔常量。C++98 没有 alias template，用派生类给出 true_type/false_type。 */
template <bool B>
struct bool_constant : integral_constant<bool, B>
{
};

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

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
   函数类型可以加引用（`int()` -> `int (&)()`），与标准一致。 */
template <typename T>
struct add_lvalue_reference
{
	typedef T &type;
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

/* add_pointer：先剥引用再加星。void -> void*，函数类型 -> 函数指针，
   均与标准一致。 */
template <typename T>
struct add_pointer
{
	typedef typename remove_reference<T>::type *type;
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

/* 无界数组任何维度都取不到长度，一律 0。 */
template <typename T, unsigned Dim>
struct extent<T[], Dim> : integral_constant<std::size_t, 0>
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
   这里覆盖 0~8 个形参，以及 C 风格纯省略号形态 `R(...)`。
   超出范围的形态（>8 个形参、`R(A1, ...)` 这种混合省略号、带 cv/ref
   限定的"不可引用函数类型"）会落到主模板判假——这是已知覆盖上限。 */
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
} // namespace detail

template <typename T>
struct is_function : bool_constant<detail::is_function_probe<T>::value>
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

#endif // _CXX14_TYPE_TRAITS_HPP
