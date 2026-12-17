// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_TRAITS_MINIMAL_HPP
#define CXX14_DETAIL_TRAITS_MINIMAL_HPP 1

// cxx14/detail/platform/support/traits_minimal.hpp —— 低层模块共用的最小 type traits
//
// 低层模块（move / atomic / msvc_atomic）共用的最小元编程设施：bool_constant /
// true_type / false_type / is_same / remove_cv / enable_if / conditional；
// 本文件是唯一最小集，只 include 本头、不拉完整 type_traits，避免多份实现漂移。
//
// 为什么放在 detail::minimal 而不是公开 cxx14::：
//   * 公开 type_traits 的 `bool_constant` 按 C++17 口径**有意不提供**（见
//     type_traits.hpp 的 C++17 说明与负向测试）；本头是低层实现设施，不能
//     因此把 `cxx14::bool_constant` 变成公开 API。
//   * 公开 `true_type`/`is_same` 等仍以 type_traits.hpp 为唯一公开定义；
//     这里的同名设施只服务 detail 低层模块，互不构成公开面重复。
//
// 本头零依赖：不 include 任何库头/系统头（保持 move 等模块的低编译开销）。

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

/* 类外定义：`bool_constant<V>::value` 被 odr-use 时（绑定
   `const bool&` 形参、取地址等）需要符号；C++98 的 static const 整型成员
   类内初始化不隐含定义，-O0 / ASan 构建下缺失会链接失败。注意本类型与
   公开 cxx14::integral_constant 是不同模板，各需一份定义、不会重复。 */
template<bool _B>
const bool bool_constant<_B>::value;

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

#endif // CXX14_DETAIL_TRAITS_MINIMAL_HPP
