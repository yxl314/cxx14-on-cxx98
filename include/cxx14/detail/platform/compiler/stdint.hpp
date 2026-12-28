// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP 1

#include <cstddef>

#if !defined(__STDC_LIMIT_MACROS)
# define CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED 1
# define __STDC_LIMIT_MACROS 1
#endif
#if !defined(__STDC_CONSTANT_MACROS)
# define CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED 1
# define __STDC_CONSTANT_MACROS 1
#endif

#include <stdint.h>

#if defined(CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED)
# undef __STDC_LIMIT_MACROS
# undef CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED
#endif
#if defined(CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED)
# undef __STDC_CONSTANT_MACROS
# undef CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED
#endif

// 2.0.0 P5 修正（centos6 -m32 实测）：若本 TU 之前已有系统头（gtest 等）在无
// __STDC_LIMIT_MACROS 的 C++98 模式下拉入过 <stdint.h>，其 include guard 会
// 挡住我们这次带宏的包含，INT*/UINT* 极限宏全部缺失。按 C99 值表逐项兜底
// （仅补真正未定义者；宽度经 gcc/clang 预定义 __*_TYPE__ 表达式求值，与平台
// 位模一致；后缀经两段串接展开，与 glibc 语义等价）。
// 兜底无条件启用（gcc 4.4.7 实测【无】__UINT8_TYPE__ 等预定义宏，不能以
// 其为门；依赖仅 stdint.h typedef，本头顶部已无条件包含）。
# ifndef INT8_MIN
#  define INT8_MIN (-128)
# endif
# ifndef INT8_MAX
#  define INT8_MAX 127
# endif
# ifndef UINT8_MAX
#  define UINT8_MAX 255
# endif
# ifndef INT16_MIN
#  define INT16_MIN (-32768)
# endif
# ifndef INT16_MAX
#  define INT16_MAX 32767
# endif
# ifndef UINT16_MAX
#  define UINT16_MAX 65535
# endif
# ifndef INT32_MIN
#  define INT32_MIN (-2147483647 - 1)
# endif
# ifndef INT32_MAX
#  define INT32_MAX 2147483647
# endif
# ifndef UINT32_MAX
#  define UINT32_MAX (4294967295U)
# endif
# ifndef INT64_MIN
#  define INT64_MIN (-9223372036854775807LL - 1)
# endif
# ifndef INT64_MAX
#  define INT64_MAX 9223372036854775807LL
# endif
# ifndef UINT64_MAX
#  define UINT64_MAX (18446744073709551615ULL)
# endif
# ifndef INT_LEAST8_MAX
#  define INT_LEAST8_MAX \
     ((::int_least8_t)(((::uint_least8_t)(-1)) / 2))
#  define INT_LEAST8_MIN (-INT_LEAST8_MAX - 1)
# endif
# ifndef UINT_LEAST8_MAX
#  define UINT_LEAST8_MAX ((::uint_least8_t)(-1))
# endif
# ifndef INT_LEAST16_MAX
#  define INT_LEAST16_MAX \
     ((::int_least16_t)(((::uint_least16_t)(-1)) / 2))
#  define INT_LEAST16_MIN (-INT_LEAST16_MAX - 1)
# endif
# ifndef UINT_LEAST16_MAX
#  define UINT_LEAST16_MAX ((::uint_least16_t)(-1))
# endif
# ifndef INT_LEAST32_MAX
#  define INT_LEAST32_MAX \
     ((::int_least32_t)(((::uint_least32_t)(-1)) / 2))
#  define INT_LEAST32_MIN (-INT_LEAST32_MAX - 1)
# endif
# ifndef UINT_LEAST32_MAX
#  define UINT_LEAST32_MAX ((::uint_least32_t)(-1))
# endif
# ifndef INT_LEAST64_MAX
#  define INT_LEAST64_MAX \
     ((::int_least64_t)(((::uint_least64_t)(-1)) / 2))
#  define INT_LEAST64_MIN (-INT_LEAST64_MAX - 1)
# endif
# ifndef UINT_LEAST64_MAX
#  define UINT_LEAST64_MAX ((::uint_least64_t)(-1))
# endif
# ifndef INT_FAST8_MAX
#  define INT_FAST8_MAX \
     ((::int_fast8_t)(((::uint_fast8_t)(-1)) / 2))
#  define INT_FAST8_MIN (-INT_FAST8_MAX - 1)
# endif
# ifndef UINT_FAST8_MAX
#  define UINT_FAST8_MAX ((::uint_fast8_t)(-1))
# endif
# ifndef INT_FAST16_MAX
#  define INT_FAST16_MAX \
     ((::int_fast16_t)(((::uint_fast16_t)(-1)) / 2))
#  define INT_FAST16_MIN (-INT_FAST16_MAX - 1)
# endif
# ifndef UINT_FAST16_MAX
#  define UINT_FAST16_MAX ((::uint_fast16_t)(-1))
# endif
# ifndef INT_FAST32_MAX
#  define INT_FAST32_MAX \
     ((::int_fast32_t)(((::uint_fast32_t)(-1)) / 2))
#  define INT_FAST32_MIN (-INT_FAST32_MAX - 1)
# endif
# ifndef UINT_FAST32_MAX
#  define UINT_FAST32_MAX ((::uint_fast32_t)(-1))
# endif
# ifndef INT_FAST64_MAX
#  define INT_FAST64_MAX \
     ((::int_fast64_t)(((::uint_fast64_t)(-1)) / 2))
#  define INT_FAST64_MIN (-INT_FAST64_MAX - 1)
# endif
# ifndef UINT_FAST64_MAX
#  define UINT_FAST64_MAX ((::uint_fast64_t)(-1))
# endif
# ifndef INTPTR_MAX
#  define INTPTR_MAX ((::intptr_t)(((::uintptr_t)(-1)) / 2))
#  define INTPTR_MIN (-INTPTR_MAX - 1)
# endif
# ifndef UINTPTR_MAX
#  define UINTPTR_MAX ((::uintptr_t)(-1))
# endif
# ifndef INTMAX_MAX
#  define INTMAX_MAX ((::intmax_t)(((::uintmax_t)(-1)) / 2))
#  define INTMAX_MIN (-INTMAX_MAX - 1)
# endif
# ifndef UINTMAX_MAX
#  define UINTMAX_MAX ((::uintmax_t)(-1))
# endif
# ifndef SIZE_MAX
#  define SIZE_MAX ((::size_t)(-1))
# endif
# ifndef PTRDIFF_MAX
#  define PTRDIFF_MAX ((::ptrdiff_t)(((::uintptr_t)(-1)) / 2))
#  define PTRDIFF_MIN (-PTRDIFF_MAX - 1)
# endif

// 常量宏（*_C）兜底，与上同门控。注意：gcc/clang 在 GNU 平台【不】预定义
// __INT64_C_SUFFIX__ 一族（实测本机 g++15/clang22；那是 MSVC target 才有的
// 一族），故不能以 SUFFIX 宏为门；优先用 SUFFIX 串接（等价系统头形态），
// 缺失时退化为 ::intN_t 强制转换式——在本头之后展开，stdint.h 的 typedef
// 必已可见，语义等价于精确类型常量（唯一差异：不可用于 #if 预处理算式，
// 本库用例无此用法）。CAT 两级串接供展开期使用，故保留不 undef。
#define CXX14_DETAIL_STDINT_CAT_(a, b) a##b
#define CXX14_DETAIL_STDINT_CAT(a, b) CXX14_DETAIL_STDINT_CAT_(a, b)
# ifndef INT8_C
#  define INT8_C(c) ((::int8_t)(c))
# endif
# ifndef INT16_C
#  define INT16_C(c) ((::int16_t)(c))
# endif
# ifndef INT32_C
#  if defined(__INT32_C_SUFFIX__)
#   define INT32_C(c) CXX14_DETAIL_STDINT_CAT(c, __INT32_C_SUFFIX__)
#  else
#   define INT32_C(c) ((::int32_t)(c))
#  endif
# endif
# ifndef INT64_C
#  if defined(__INT64_C_SUFFIX__)
#   define INT64_C(c) CXX14_DETAIL_STDINT_CAT(c, __INT64_C_SUFFIX__)
#  else
#   define INT64_C(c) ((::int64_t)(c))
#  endif
# endif
# ifndef UINT8_C
#  define UINT8_C(c) ((::uint8_t)(c))
# endif
# ifndef UINT16_C
#  define UINT16_C(c) ((::uint16_t)(c))
# endif
# ifndef UINT32_C
#  if defined(__UINT32_C_SUFFIX__)
#   define UINT32_C(c) CXX14_DETAIL_STDINT_CAT(c, __UINT32_C_SUFFIX__)
#  else
#   define UINT32_C(c) ((::uint32_t)(c))
#  endif
# endif
# ifndef UINT64_C
#  if defined(__UINT64_C_SUFFIX__)
#   define UINT64_C(c) CXX14_DETAIL_STDINT_CAT(c, __UINT64_C_SUFFIX__)
#  else
#   define UINT64_C(c) ((::uint64_t)(c))
#  endif
# endif
# ifndef INTMAX_C
#  if defined(__INTMAX_C_SUFFIX__)
#   define INTMAX_C(c) CXX14_DETAIL_STDINT_CAT(c, __INTMAX_C_SUFFIX__)
#  else
#   define INTMAX_C(c) ((::intmax_t)(c))
#  endif
# endif
# ifndef UINTMAX_C
#  if defined(__UINTMAX_C_SUFFIX__)
#   define UINTMAX_C(c) CXX14_DETAIL_STDINT_CAT(c, __UINTMAX_C_SUFFIX__)
#  else
#   define UINTMAX_C(c) ((::uintmax_t)(c))
#  endif
# endif

namespace cxx14
{
namespace detail
{

typedef ::int8_t int8_t;
typedef ::int16_t int16_t;
typedef ::int32_t int32_t;
typedef ::int64_t int64_t;
typedef ::uint8_t uint8_t;
typedef ::uint16_t uint16_t;
typedef ::uint32_t uint32_t;
typedef ::uint64_t uint64_t;

typedef ::int_least8_t int_least8_t;
typedef ::int_least16_t int_least16_t;
typedef ::int_least32_t int_least32_t;
typedef ::int_least64_t int_least64_t;
typedef ::uint_least8_t uint_least8_t;
typedef ::uint_least16_t uint_least16_t;
typedef ::uint_least32_t uint_least32_t;
typedef ::uint_least64_t uint_least64_t;
typedef ::int_fast8_t int_fast8_t;
typedef ::int_fast16_t int_fast16_t;
typedef ::int_fast32_t int_fast32_t;
typedef ::int_fast64_t int_fast64_t;
typedef ::uint_fast8_t uint_fast8_t;
typedef ::uint_fast16_t uint_fast16_t;
typedef ::uint_fast32_t uint_fast32_t;
typedef ::uint_fast64_t uint_fast64_t;

typedef ::intptr_t intptr_t;
typedef ::uintptr_t uintptr_t;

typedef ::intmax_t intmax_t;
typedef ::uintmax_t uintmax_t;

}
}

#endif
