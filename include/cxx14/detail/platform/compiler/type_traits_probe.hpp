// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP 1

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

#if defined(__clang__)
#define CXX14_TT_CLASSIC 1
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_TT_CLASSIC 1
# define CXX14_TT_TRIVIAL 1
# define CXX14_TT_STANDARD_LAYOUT 1
# define CXX14_TT_TRIVIALLY_COPYABLE 1
# define CXX14_TT_CONSTRUCTIBLE 1
# define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
# define CXX14_TT_ASSIGNABLE 1
# define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
# define CXX14_TT_NOTHROW_CONSTRUCTIBLE 1
# define CXX14_TT_NOTHROW_ASSIGNABLE 1
# define CXX14_TT_DESTRUCTIBLE 1
# define CXX14_TT_NOTHROW_DESTRUCTIBLE 1
# define CXX14_TT_TRIVIALLY_DESTRUCTIBLE 1
# define CXX14_TT_UNDERLYING_TYPE 1
# define CXX14_TT_IS_CONVERTIBLE(From, To) __is_convertible_to(From, To)
#endif
#if defined(__has_builtin)
#if __has_builtin(__is_class) && __has_builtin(__is_union)                       \
	&& __has_builtin(__is_enum) && __has_builtin(__is_pod)                       \
	&& __has_builtin(__is_empty) && __has_builtin(__is_polymorphic)              \
	&& __has_builtin(__is_abstract)
#define CXX14_TT_CLASSIC 1
#endif
#if __has_builtin(__is_trivial)
#define CXX14_TT_TRIVIAL 1
#endif
#if __has_builtin(__is_standard_layout)
#define CXX14_TT_STANDARD_LAYOUT 1
#endif
#if __has_builtin(__is_trivially_copyable)
#define CXX14_TT_TRIVIALLY_COPYABLE 1
#endif
#if __has_builtin(__is_constructible)
#define CXX14_TT_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_constructible)
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_convertible)
#define CXX14_TT_IS_CONVERTIBLE(From, To) __is_convertible(From, To)
#endif
#if __has_builtin(__is_assignable)
#define CXX14_TT_ASSIGNABLE 1
#endif
#if __has_builtin(__is_trivially_assignable)
#define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
#endif
#if __has_builtin(__is_nothrow_constructible)
#define CXX14_TT_NOTHROW_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_assignable)
#define CXX14_TT_NOTHROW_ASSIGNABLE 1
#endif
#if __has_builtin(__is_destructible)
#define CXX14_TT_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_destructible)
#define CXX14_TT_NOTHROW_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_destructible)
#define CXX14_TT_TRIVIALLY_DESTRUCTIBLE 1
#endif
#if __has_builtin(__underlying_type)
#define CXX14_TT_UNDERLYING_TYPE 1
#elif defined(__clang__) && CXX14_TT_CXX11 && \
    (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 8))
#define CXX14_TT_UNDERLYING_TYPE 1
#endif
#if defined(__GNUC__) && !defined(__clang__)
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#endif
#elif defined(__GNUC__) && __GNUC__ >= 5
#define CXX14_TT_CLASSIC 1
#define CXX14_TT_TRIVIAL 1
#define CXX14_TT_STANDARD_LAYOUT 1
#define CXX14_TT_TRIVIALLY_COPYABLE 1
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
#define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
#define CXX14_TT_UNDERLYING_TYPE 1
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#elif defined(__GNUC__) && __GNUC__ >= 4
#define CXX14_TT_CLASSIC 1
#if (__GNUC__ > 4) || (defined(__GNUC_MINOR__) && (__GNUC_MINOR__ >= 8))
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#endif
#endif

#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && !defined(__clang__) && (__GNUC__ >= 5)
# define CXX14_TT_CONSTRUCT_EXPR_SFINAE 1
#endif
#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && (__GNUC__ >= 4)
# define CXX14_TT_DIRECT_INIT_EXPR_SFINAE 1
#endif
#if CXX14_COMPILER_MSVC
# define CXX14_TT_FUNCTION_SIZE_PROBE 1
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_TT_BUILTIN_IS_POINTER 0
# define CXX14_TT_BUILTIN_IS_ARRAY 0
# define CXX14_TT_BUILTIN_IS_FUNCTION 0
# define CXX14_TT_BUILTIN_IS_OBJECT 0
# define CXX14_TT_BUILTIN_IS_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_MEMBER_POINTER 0
# define CXX14_TT_BUILTIN_IS_MEMBER_OBJECT_POINTER 0
# define CXX14_TT_BUILTIN_IS_MEMBER_FUNCTION_POINTER 0
# define CXX14_TT_BUILTIN_IS_CONST 0
# define CXX14_TT_BUILTIN_IS_VOLATILE 0
# define CXX14_TT_BUILTIN_IS_VOID 0
# define CXX14_TT_BUILTIN_IS_INTEGRAL 0
# define CXX14_TT_BUILTIN_IS_FLOATING_POINT 0
# define CXX14_TT_BUILTIN_IS_ARITHMETIC 0
# define CXX14_TT_BUILTIN_IS_FUNDAMENTAL 0
# define CXX14_TT_BUILTIN_IS_COMPOUND 0
# define CXX14_TT_BUILTIN_IS_SCALAR 0
# define CXX14_TT_BUILTIN_IS_SIGNED 0
# define CXX14_TT_BUILTIN_IS_UNSIGNED 0
#else
# define CXX14_TT_PROBE_BUILTIN(x) 0
# define CXX14_TT_BUILTIN_IS_POINTER CXX14_TT_PROBE_BUILTIN(__is_pointer)
# define CXX14_TT_BUILTIN_IS_ARRAY CXX14_TT_PROBE_BUILTIN(__is_array)
# define CXX14_TT_BUILTIN_IS_FUNCTION CXX14_TT_PROBE_BUILTIN(__is_function)
# define CXX14_TT_BUILTIN_IS_OBJECT CXX14_TT_PROBE_BUILTIN(__is_object)
# define CXX14_TT_BUILTIN_IS_REFERENCE CXX14_TT_PROBE_BUILTIN(__is_reference)
# define CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE \
	CXX14_TT_PROBE_BUILTIN(__is_lvalue_reference)
# define CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE \
	CXX14_TT_PROBE_BUILTIN(__is_rvalue_reference)
# define CXX14_TT_BUILTIN_IS_MEMBER_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_pointer)
# define CXX14_TT_BUILTIN_IS_MEMBER_OBJECT_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_object_pointer)
# define CXX14_TT_BUILTIN_IS_MEMBER_FUNCTION_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_function_pointer)
# define CXX14_TT_BUILTIN_IS_CONST CXX14_TT_PROBE_BUILTIN(__is_const)
# define CXX14_TT_BUILTIN_IS_VOLATILE CXX14_TT_PROBE_BUILTIN(__is_volatile)
# define CXX14_TT_BUILTIN_IS_VOID CXX14_TT_PROBE_BUILTIN(__is_void)
# define CXX14_TT_BUILTIN_IS_INTEGRAL CXX14_TT_PROBE_BUILTIN(__is_integral)
# define CXX14_TT_BUILTIN_IS_FLOATING_POINT \
	CXX14_TT_PROBE_BUILTIN(__is_floating_point)
# define CXX14_TT_BUILTIN_IS_ARITHMETIC CXX14_TT_PROBE_BUILTIN(__is_arithmetic)
# define CXX14_TT_BUILTIN_IS_FUNDAMENTAL CXX14_TT_PROBE_BUILTIN(__is_fundamental)
# define CXX14_TT_BUILTIN_IS_COMPOUND CXX14_TT_PROBE_BUILTIN(__is_compound)
# define CXX14_TT_BUILTIN_IS_SCALAR CXX14_TT_PROBE_BUILTIN(__is_scalar)
# define CXX14_TT_BUILTIN_IS_SIGNED CXX14_TT_PROBE_BUILTIN(__is_signed)
# define CXX14_TT_BUILTIN_IS_UNSIGNED CXX14_TT_PROBE_BUILTIN(__is_unsigned)
#endif

#endif
