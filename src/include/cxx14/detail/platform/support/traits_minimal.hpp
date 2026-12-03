#ifndef _CXX14_DETAIL_TRAITS_MINIMAL_HPP
#define _CXX14_DETAIL_TRAITS_MINIMAL_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/traits_minimal.hpp —— 低层模块共用的最小 type traits
//
// P21（分析 D7）：move / atomic / msvc_atomic 原先各自重造 bool_constant /
// true_type / false_type / is_same / remove_cv / enable_if / conditional 等
// 最小元编程设施；本文件提供唯一最小集，低层模块只 include 本头（不拉完整
// type_traits），避免多份实现漂移。
//
// 为什么放在 detail::minimal 而不是公开 cxx14::：
//   * 公开 type_traits 的 `bool_constant` 按 C++17 口径**有意不提供**（见
//     type_traits.hpp 的 C++17 说明与负向测试）；本头是低层实现设施，不能
//     因此把 `cxx14::bool_constant` 变成公开 API。
//   * 公开 `true_type`/`is_same` 等仍以 type_traits.hpp 为唯一公开定义；
//     这里的同名设施只服务 detail 低层模块，互不构成公开面重复。
//
// 本头零依赖：不 include 任何库头/系统头（保持 move 等模块的低编译开销）。
// ===========================================================================

namespace cxx14
{
namespace detail
{
namespace minimal
{

/* 编译期布尔常量（低层模块的布尔 trait 基座）。
   同时提供 integral_constant 的公开成员面（value/value_type/type/转换/调用），
   使 type_traits.hpp 的公开 trait 可复用本实现而无需复制代码。 */
template<bool _B>
struct bool_constant
{
	static const bool value = _B;
	typedef bool value_type;
	typedef bool_constant type;

	operator value_type() const
	{
		return value;
	}

	value_type operator()() const
	{
		return value;
	}
};

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

/* 条件启用：仅当 B 为真时提供 type（SFINAE 用）。 */
template<bool _B, typename _T = void>
struct enable_if
{
};

template<typename _T>
struct enable_if<true, _T>
{
	typedef _T type;
};

/* 二选一类型（C++98 无 std::conditional）。 */
template<bool _B, typename _T, typename _F>
struct conditional
{
	typedef _T type;
};

template<typename _T, typename _F>
struct conditional<false, _T, _F>
{
	typedef _F type;
};

/* 类型相同判定。 */
template<typename _T, typename _U>
struct is_same : false_type
{
};

template<typename _T>
struct is_same<_T, _T> : true_type
{
};

/* 顶层 cv 判定。 */
template<typename _T>
struct is_const : false_type
{
};

template<typename _T>
struct is_const<const _T> : true_type
{
};

template<typename _T>
struct is_volatile : false_type
{
};

template<typename _T>
struct is_volatile<volatile _T> : true_type
{
};

/* 顶层 cv 变换。 */
template<typename _T>
struct remove_const
{
	typedef _T type;
};

template<typename _T>
struct remove_const<const _T>
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile<volatile _T>
{
	typedef _T type;
};

template<typename _T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<_T>::type>::type type;
};

} // namespace minimal
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_TRAITS_MINIMAL_HPP
