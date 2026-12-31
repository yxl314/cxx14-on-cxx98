// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP 1

#if defined(__GNUC__) || defined(__clang__)
# pragma GCC system_header
#endif

#include <cxx14/detail/platform/compiler/stdint.hpp>

#if defined(__INT8_MAX__) && defined(__INT16_MAX__) \
    && defined(__INT32_MAX__) && defined(__INT64_MAX__) \
    && defined(__UINT8_MAX__) && defined(__UINT16_MAX__) \
    && defined(__UINT32_MAX__) && defined(__UINT64_MAX__) \
    && defined(__INT_LEAST8_MAX__) && defined(__INT_LEAST16_MAX__) \
    && defined(__INT_LEAST32_MAX__) && defined(__INT_LEAST64_MAX__) \
    && defined(__UINT_LEAST8_MAX__) && defined(__UINT_LEAST16_MAX__) \
    && defined(__UINT_LEAST32_MAX__) && defined(__UINT_LEAST64_MAX__) \
    && defined(__INT_FAST8_MAX__) && defined(__INT_FAST16_MAX__) \
    && defined(__INT_FAST32_MAX__) && defined(__INT_FAST64_MAX__) \
    && defined(__UINT_FAST8_MAX__) && defined(__UINT_FAST16_MAX__) \
    && defined(__UINT_FAST32_MAX__) && defined(__UINT_FAST64_MAX__) \
    && defined(__INTPTR_MAX__) && defined(__UINTPTR_MAX__) \
    && defined(__INTMAX_MAX__) && defined(__UINTMAX_MAX__) \
    && defined(__PTRDIFF_MAX__) && defined(__SIZE_MAX__)

# ifndef INT8_MIN
#  define INT8_MIN (-__INT8_MAX__ - 1)
# endif
# ifndef INT16_MIN
#  define INT16_MIN (-__INT16_MAX__ - 1)
# endif
# ifndef INT32_MIN
#  define INT32_MIN (-__INT32_MAX__ - 1)
# endif
# ifndef INT64_MIN
#  define INT64_MIN (-__INT64_MAX__ - 1)
# endif
# ifndef INT8_MAX
#  define INT8_MAX __INT8_MAX__
# endif
# ifndef INT16_MAX
#  define INT16_MAX __INT16_MAX__
# endif
# ifndef INT32_MAX
#  define INT32_MAX __INT32_MAX__
# endif
# ifndef INT64_MAX
#  define INT64_MAX __INT64_MAX__
# endif
# ifndef UINT8_MAX
#  define UINT8_MAX __UINT8_MAX__
# endif
# ifndef UINT16_MAX
#  define UINT16_MAX __UINT16_MAX__
# endif
# ifndef UINT32_MAX
#  define UINT32_MAX __UINT32_MAX__
# endif
# ifndef UINT64_MAX
#  define UINT64_MAX __UINT64_MAX__
# endif

# ifndef INT_LEAST8_MIN
#  define INT_LEAST8_MIN (-__INT_LEAST8_MAX__ - 1)
# endif
# ifndef INT_LEAST16_MIN
#  define INT_LEAST16_MIN (-__INT_LEAST16_MAX__ - 1)
# endif
# ifndef INT_LEAST32_MIN
#  define INT_LEAST32_MIN (-__INT_LEAST32_MAX__ - 1)
# endif
# ifndef INT_LEAST64_MIN
#  define INT_LEAST64_MIN (-__INT_LEAST64_MAX__ - 1)
# endif
# ifndef INT_LEAST8_MAX
#  define INT_LEAST8_MAX __INT_LEAST8_MAX__
# endif
# ifndef INT_LEAST16_MAX
#  define INT_LEAST16_MAX __INT_LEAST16_MAX__
# endif
# ifndef INT_LEAST32_MAX
#  define INT_LEAST32_MAX __INT_LEAST32_MAX__
# endif
# ifndef INT_LEAST64_MAX
#  define INT_LEAST64_MAX __INT_LEAST64_MAX__
# endif
# ifndef UINT_LEAST8_MAX
#  define UINT_LEAST8_MAX __UINT_LEAST8_MAX__
# endif
# ifndef UINT_LEAST16_MAX
#  define UINT_LEAST16_MAX __UINT_LEAST16_MAX__
# endif
# ifndef UINT_LEAST32_MAX
#  define UINT_LEAST32_MAX __UINT_LEAST32_MAX__
# endif
# ifndef UINT_LEAST64_MAX
#  define UINT_LEAST64_MAX __UINT_LEAST64_MAX__
# endif

# ifndef INT_FAST8_MIN
#  define INT_FAST8_MIN (-__INT_FAST8_MAX__ - 1)
# endif
# ifndef INT_FAST16_MIN
#  define INT_FAST16_MIN (-__INT_FAST16_MAX__ - 1)
# endif
# ifndef INT_FAST32_MIN
#  define INT_FAST32_MIN (-__INT_FAST32_MAX__ - 1)
# endif
# ifndef INT_FAST64_MIN
#  define INT_FAST64_MIN (-__INT_FAST64_MAX__ - 1)
# endif
# ifndef INT_FAST8_MAX
#  define INT_FAST8_MAX __INT_FAST8_MAX__
# endif
# ifndef INT_FAST16_MAX
#  define INT_FAST16_MAX __INT_FAST16_MAX__
# endif
# ifndef INT_FAST32_MAX
#  define INT_FAST32_MAX __INT_FAST32_MAX__
# endif
# ifndef INT_FAST64_MAX
#  define INT_FAST64_MAX __INT_FAST64_MAX__
# endif
# ifndef UINT_FAST8_MAX
#  define UINT_FAST8_MAX __UINT_FAST8_MAX__
# endif
# ifndef UINT_FAST16_MAX
#  define UINT_FAST16_MAX __UINT_FAST16_MAX__
# endif
# ifndef UINT_FAST32_MAX
#  define UINT_FAST32_MAX __UINT_FAST32_MAX__
# endif
# ifndef UINT_FAST64_MAX
#  define UINT_FAST64_MAX __UINT_FAST64_MAX__
# endif

# ifndef INTPTR_MIN
#  define INTPTR_MIN (-__INTPTR_MAX__ - 1)
# endif
# ifndef INTPTR_MAX
#  define INTPTR_MAX __INTPTR_MAX__
# endif
# ifndef UINTPTR_MAX
#  define UINTPTR_MAX __UINTPTR_MAX__
# endif
# ifndef INTMAX_MIN
#  define INTMAX_MIN (-__INTMAX_MAX__ - 1)
# endif
# ifndef INTMAX_MAX
#  define INTMAX_MAX __INTMAX_MAX__
# endif
# ifndef UINTMAX_MAX
#  define UINTMAX_MAX __UINTMAX_MAX__
# endif

# ifndef PTRDIFF_MIN
#  define PTRDIFF_MIN (-__PTRDIFF_MAX__ - 1)
# endif
# ifndef PTRDIFF_MAX
#  define PTRDIFF_MAX __PTRDIFF_MAX__
# endif
# ifndef SIZE_MAX
#  define SIZE_MAX __SIZE_MAX__
# endif

# ifndef INT8_C
#  define INT8_C(value) __INT8_C(value)
# endif
# ifndef INT16_C
#  define INT16_C(value) __INT16_C(value)
# endif
# ifndef INT32_C
#  define INT32_C(value) __INT32_C(value)
# endif
# ifndef INT64_C
#  define INT64_C(value) __INT64_C(value)
# endif
# ifndef UINT8_C
#  define UINT8_C(value) __UINT8_C(value)
# endif
# ifndef UINT16_C
#  define UINT16_C(value) __UINT16_C(value)
# endif
# ifndef UINT32_C
#  define UINT32_C(value) __UINT32_C(value)
# endif
# ifndef UINT64_C
#  define UINT64_C(value) __UINT64_C(value)
# endif
# ifndef INTMAX_C
#  define INTMAX_C(value) __INTMAX_C(value)
# endif
# ifndef UINTMAX_C
#  define UINTMAX_C(value) __UINTMAX_C(value)
# endif

#endif

#if !defined(INT8_MAX) && !defined(INT64_MAX) \
    && (defined(_LP64) || defined(__LP64__) \
        || (defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 8))
# include <limits.h>

# ifndef INT8_MIN
#  define INT8_MIN SCHAR_MIN
# endif
# ifndef INT8_MAX
#  define INT8_MAX SCHAR_MAX
# endif
# ifndef UINT8_MAX
#  define UINT8_MAX UCHAR_MAX
# endif
# ifndef INT16_MIN
#  define INT16_MIN SHRT_MIN
# endif
# ifndef INT16_MAX
#  define INT16_MAX SHRT_MAX
# endif
# ifndef UINT16_MAX
#  define UINT16_MAX USHRT_MAX
# endif
# ifndef INT32_MIN
#  define INT32_MIN INT_MIN
# endif
# ifndef INT32_MAX
#  define INT32_MAX INT_MAX
# endif
# ifndef UINT32_MAX
#  define UINT32_MAX UINT_MAX
# endif
# ifndef INT64_MIN
#  define INT64_MIN LONG_MIN
# endif
# ifndef INT64_MAX
#  define INT64_MAX LONG_MAX
# endif
# ifndef UINT64_MAX
#  define UINT64_MAX ULONG_MAX
# endif

# ifndef INT_LEAST8_MIN
#  define INT_LEAST8_MIN SCHAR_MIN
# endif
# ifndef INT_LEAST8_MAX
#  define INT_LEAST8_MAX SCHAR_MAX
# endif
# ifndef UINT_LEAST8_MAX
#  define UINT_LEAST8_MAX UCHAR_MAX
# endif
# ifndef INT_LEAST16_MIN
#  define INT_LEAST16_MIN SHRT_MIN
# endif
# ifndef INT_LEAST16_MAX
#  define INT_LEAST16_MAX SHRT_MAX
# endif
# ifndef UINT_LEAST16_MAX
#  define UINT_LEAST16_MAX USHRT_MAX
# endif
# ifndef INT_LEAST32_MIN
#  define INT_LEAST32_MIN INT_MIN
# endif
# ifndef INT_LEAST32_MAX
#  define INT_LEAST32_MAX INT_MAX
# endif
# ifndef UINT_LEAST32_MAX
#  define UINT_LEAST32_MAX UINT_MAX
# endif
# ifndef INT_LEAST64_MIN
#  define INT_LEAST64_MIN LONG_MIN
# endif
# ifndef INT_LEAST64_MAX
#  define INT_LEAST64_MAX LONG_MAX
# endif
# ifndef UINT_LEAST64_MAX
#  define UINT_LEAST64_MAX ULONG_MAX
# endif

# ifndef INT_FAST8_MIN
#  define INT_FAST8_MIN SCHAR_MIN
# endif
# ifndef INT_FAST8_MAX
#  define INT_FAST8_MAX SCHAR_MAX
# endif
# ifndef UINT_FAST8_MAX
#  define UINT_FAST8_MAX UCHAR_MAX
# endif
# ifndef INT_FAST16_MIN
#  define INT_FAST16_MIN LONG_MIN
# endif
# ifndef INT_FAST16_MAX
#  define INT_FAST16_MAX LONG_MAX
# endif
# ifndef UINT_FAST16_MAX
#  define UINT_FAST16_MAX ULONG_MAX
# endif
# ifndef INT_FAST32_MIN
#  define INT_FAST32_MIN LONG_MIN
# endif
# ifndef INT_FAST32_MAX
#  define INT_FAST32_MAX LONG_MAX
# endif
# ifndef UINT_FAST32_MAX
#  define UINT_FAST32_MAX ULONG_MAX
# endif
# ifndef INT_FAST64_MIN
#  define INT_FAST64_MIN LONG_MIN
# endif
# ifndef INT_FAST64_MAX
#  define INT_FAST64_MAX LONG_MAX
# endif
# ifndef UINT_FAST64_MAX
#  define UINT_FAST64_MAX ULONG_MAX
# endif

# ifndef INTPTR_MIN
#  define INTPTR_MIN LONG_MIN
# endif
# ifndef INTPTR_MAX
#  define INTPTR_MAX LONG_MAX
# endif
# ifndef UINTPTR_MAX
#  define UINTPTR_MAX ULONG_MAX
# endif
# ifndef INTMAX_MIN
#  define INTMAX_MIN LONG_MIN
# endif
# ifndef INTMAX_MAX
#  define INTMAX_MAX LONG_MAX
# endif
# ifndef UINTMAX_MAX
#  define UINTMAX_MAX ULONG_MAX
# endif
# ifndef PTRDIFF_MIN
#  define PTRDIFF_MIN LONG_MIN
# endif
# ifndef PTRDIFF_MAX
#  define PTRDIFF_MAX LONG_MAX
# endif
# ifndef SIZE_MAX
#  define SIZE_MAX ULONG_MAX
# endif

# ifndef INT8_C
#  define INT8_C(value) value
# endif
# ifndef INT16_C
#  define INT16_C(value) value
# endif
# ifndef INT32_C
#  define INT32_C(value) value
# endif
# ifndef INT64_C
#  define INT64_C(value) value ## L
# endif
# ifndef UINT8_C
#  define UINT8_C(value) value
# endif
# ifndef UINT16_C
#  define UINT16_C(value) value
# endif
# ifndef UINT32_C
#  define UINT32_C(value) value ## U
# endif
# ifndef UINT64_C
#  define UINT64_C(value) value ## UL
# endif
# ifndef INTMAX_C
#  define INTMAX_C(value) value ## L
# endif
# ifndef UINTMAX_C
#  define UINTMAX_C(value) value ## UL
# endif

#endif

#endif
