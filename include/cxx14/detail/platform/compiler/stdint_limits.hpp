// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP 1

// cxx14/detail/platform/compiler/stdint_limits.hpp —— 定宽整型 MIN/MAX/常量宏
// （C++98 版 <cstdint> 宏面；内部 detail，公开面见 <cxx14/cstdint.hpp>）
//
// 取值来源（B13-AUDIT-01/02/03 修正后）：
//   * **主路径：宿主 <stdint.h>**。stdint.hpp 已 include 宿主 C99 定宽类型头
//     （旧 glibc C++98 由 __STDC_LIMIT_MACROS/__STDC_CONSTANT_MACROS 门控补齐），
//     55 个 MIN/MAX/常量构造宏由宿主提供 —— 与 std::int_*_t / 宿主宏同源同型、
//     定义点告警面与宿主一致（glibc 系统头抑制 -Wlong-long）。
//   * **兜底路径：编译器内建宏**。仅当「宿主 <stdint.h> 未提供 limits 宏但编译器
//     提供完整 __INT*_MAX__ 内建集」（如 freestanding / 非 C99 库）时才定义；
//     `#ifndef` 守卫保证不重定义宿主已定义项（正常平台该分支不执行）。
//   * 两种来源取值等价（同一编译器内建宏/同一 C 库），不存在「同名不同类型」。
//
// 告警面（B13-AUDIT-03）：本头按系统头处理（GNU/Clang），任何定义点告警与
// glibc 等系统头同口径；macros 的值/类型不受影响。
//
// 与宿主头的共存（两种 include 顺序都无告警）：
//   * 本头在前：宿主头的 `#define` 位于系统头 → 重定义诊断被抑制；
//   * 宿主头在前：本头 `#ifndef` 守卫跳过。
//
// 不提供（C 类，见 docs/test-contract/cxx14.md）：WCHAR_MIN/WCHAR_MAX、
//   SIG_ATOMIC_MIN/SIG_ATOMIC_MAX（属 wchar/信号原子域，非定宽整型）。
//
// 本目录是 compiler 轴后端：允许出现编译器预定义宏拼写；业务头只消费公开宏。

/* B13-AUDIT-03：本头的宏定义点按系统头处理，使 -Wlong-long 等告警与宿主
 * <stdint.h> 同形（仅 GNU/Clang 有该 pragma；MSVC 无对应告警）。必须放在
 * 任何 token 之前。 */
#if defined(__GNUC__) || defined(__clang__)
# pragma GCC system_header
#endif

#include <cxx14/detail/platform/compiler/stdint.hpp>

/* 兜底定义：仅当宿主 <stdint.h> 未提供 limits 宏（非 C99 库 / freestanding）
 * 且编译器提供完整 __INT*_MAX__ 内建集（GCC 4.5+ / Clang 的 __INT*_TYPE__ 与
 * __*_MAX__ 两族同批引入）时执行。正常平台（glibc/libc++/MSVC/mingw）宿主宏
 * 已定义 → 全部 `#ifndef` 守卫跳过，宏值与定义点归宿主 <stdint.h>。
 * 缺失任一内建宏（GCC 4.4 等）则整块跳过；此时宏面取决于宿主 C 库（旧 glibc
 * 已由 stdint.hpp 定义 __STDC_*_MACROS 补齐）。 */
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

/* 定宽整型（exact-width） */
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

/* 最小宽度整型（least-width） */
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

/* 最快最小宽度整型（fast-width） */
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

/* 指针宽度 / 最大宽度整型 */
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

/* 尺寸类型（C99 <stdint.h> / C++11 <cstdint> 的 PTRDIFF/SIZE 族） */
# ifndef PTRDIFF_MIN
#  define PTRDIFF_MIN (-__PTRDIFF_MAX__ - 1)
# endif
# ifndef PTRDIFF_MAX
#  define PTRDIFF_MAX __PTRDIFF_MAX__
# endif
# ifndef SIZE_MAX
#  define SIZE_MAX __SIZE_MAX__
# endif

/* 整型常量构造宏（C++11 <cstdint> 的同名族；保证字面量类型与目标类型一致，
 * 例如 INT64_C(1) 在 LP64 上是 long 而非 int）。 */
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

#endif // 编译器内建定宽 limits 宏齐备

#endif // CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP
