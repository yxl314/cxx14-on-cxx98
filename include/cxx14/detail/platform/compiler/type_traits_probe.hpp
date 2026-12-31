// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP 1

#include <cxx14/detail/platform/compiler/compiler.hpp>

// 编译器能力探测宏（CXX14_DETAIL_*）：只探测编译器是否提供对应 __is_* trait
// 内建或 GNU 扩展（如 __typeof__ 表达式 SFINAE），与语言标准档位无关；
// 这些能力在 -std=c++98 下即可使用。

#if defined(__clang__)
#define CXX14_DETAIL_CLASSIC 1
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_DETAIL_CLASSIC 1
# if CXX14_COMPILER_MSVC_BEFORE_1900
#  define CXX14_DETAIL_IS_CONVERTIBLE(From, To) __is_convertible_to(From, To)
# else
#  define CXX14_DETAIL_TRIVIAL 1
#  define CXX14_DETAIL_STANDARD_LAYOUT 1
#  define CXX14_DETAIL_TRIVIALLY_COPYABLE 1
#  define CXX14_DETAIL_CONSTRUCTIBLE 1
#  define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE 1
#  define CXX14_DETAIL_ASSIGNABLE 1
#  define CXX14_DETAIL_TRIVIALLY_ASSIGNABLE 1
#  define CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE 1
#  define CXX14_DETAIL_NOTHROW_ASSIGNABLE 1
#  define CXX14_DETAIL_DESTRUCTIBLE 1
#  define CXX14_DETAIL_NOTHROW_DESTRUCTIBLE 1
#  define CXX14_DETAIL_TRIVIALLY_DESTRUCTIBLE 1
#  define CXX14_DETAIL_UNDERLYING_TYPE 1
#  define CXX14_DETAIL_IS_CONVERTIBLE(From, To) __is_convertible_to(From, To)
# endif
#endif
#if CXX14_COMPILER_CLANG_BEFORE_3003
/* clang 3.2 的 __has_builtin 尚属实验期实现，类型特征关键字实参会在预处理
   阶段被拒；这里只声明 clang 3.2 直接支持的内建，其余能力走下方的可移植
   SFINAE 回退。 */
#define CXX14_DETAIL_TRIVIAL 1
#define CXX14_DETAIL_STANDARD_LAYOUT 1
#define CXX14_DETAIL_TRIVIALLY_COPYABLE 1
#define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE 1
#define CXX14_DETAIL_TRIVIALLY_ASSIGNABLE 1
#define CXX14_DETAIL_IS_CONVERTIBLE(From, To) __is_convertible(From, To)
#define CXX14_DETAIL_UNDERLYING_TYPE 1
#elif defined(__has_builtin)
#if __has_builtin(__is_class) && __has_builtin(__is_union)                       \
	&& __has_builtin(__is_enum) && __has_builtin(__is_pod)                       \
	&& __has_builtin(__is_empty) && __has_builtin(__is_polymorphic)              \
	&& __has_builtin(__is_abstract)
#define CXX14_DETAIL_CLASSIC 1
#endif
#if __has_builtin(__is_trivial)
#define CXX14_DETAIL_TRIVIAL 1
#endif
#if __has_builtin(__is_standard_layout)
#define CXX14_DETAIL_STANDARD_LAYOUT 1
#endif
#if __has_builtin(__is_trivially_copyable)
#define CXX14_DETAIL_TRIVIALLY_COPYABLE 1
#endif
#if __has_builtin(__is_constructible)
#define CXX14_DETAIL_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_constructible)
#define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE 1
#endif
/* 2.0.0 P5（win11 clang 实测 macro-redefined）：clang×MSVC-ABI 目标同时置位
   _MSC_VER 与 __has_builtin，上方 MSVC 能力块与下方探测链都会定义本函数式宏，
   token 序列不同触发重定义告警且后者静默覆盖前者（对象式 =1 的同 token 重复
   定义按标准被静默允许，故本宏是唯一显形项）。前文已定义时保持
   __is_convertible_to 口径——两内建在 clang/cl 语义等价。 */
#if !defined(CXX14_DETAIL_IS_CONVERTIBLE) && __has_builtin(__is_convertible)
#define CXX14_DETAIL_IS_CONVERTIBLE(From, To) __is_convertible(From, To)
#endif
#if __has_builtin(__is_assignable)
#define CXX14_DETAIL_ASSIGNABLE 1
#endif
#if __has_builtin(__is_trivially_assignable)
#define CXX14_DETAIL_TRIVIALLY_ASSIGNABLE 1
#endif
#if __has_builtin(__is_nothrow_constructible)
#define CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_assignable)
#define CXX14_DETAIL_NOTHROW_ASSIGNABLE 1
#endif
#if __has_builtin(__is_destructible)
#define CXX14_DETAIL_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_destructible)
#define CXX14_DETAIL_NOTHROW_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_destructible)
#define CXX14_DETAIL_TRIVIALLY_DESTRUCTIBLE 1
#endif
#if __has_builtin(__underlying_type)
#define CXX14_DETAIL_UNDERLYING_TYPE 1
#endif
#if defined(__GNUC__) && !defined(__clang__)
#define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
#define CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE 1
#endif
#elif defined(__GNUC__) && __GNUC__ >= 5
#define CXX14_DETAIL_CLASSIC 1
#define CXX14_DETAIL_TRIVIAL 1
#define CXX14_DETAIL_STANDARD_LAYOUT 1
#define CXX14_DETAIL_TRIVIALLY_COPYABLE 1
#define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE 1
#define CXX14_DETAIL_TRIVIALLY_ASSIGNABLE 1
#define CXX14_DETAIL_UNDERLYING_TYPE 1
#define CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
#define CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE 1
#elif defined(__GNUC__) && __GNUC__ >= 4
#define CXX14_DETAIL_CLASSIC 1
#if (__GNUC__ > 4) || (defined(__GNUC_MINOR__) && (__GNUC_MINOR__ >= 8))
#define CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE 1
#endif
#endif

#if !defined(CXX14_DETAIL_CONSTRUCTIBLE) && defined(__GNUC__) \
    && (__GNUC__ >= 4)
# define CXX14_DETAIL_DIRECT_INIT_EXPR_SFINAE 1
#endif
#if CXX14_COMPILER_MSVC && !CXX14_COMPILER_MSVC_BEFORE_1900
# define CXX14_DETAIL_FUNCTION_SIZE_PROBE 1
#endif

#endif
