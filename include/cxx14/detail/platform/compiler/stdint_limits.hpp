#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_LIMITS_HPP 1

// cxx14/detail/platform/compiler/stdint_limits.hpp —— 定宽整型 MIN/MAX 宏（C++98 版 <cstdint> 宏面）
//
// C++98 没有 <cstdint>（GCC 15 的 <cstdint> 在 -std=c++98 下直接 #error），
// 定宽整型的**类型**由 detail/platform/compiler/stdint.hpp 提供；本头只补
// C99/C++11 <cstdint> 的 **MIN/MAX 宏面**，公开面 <cxx14/cstdint.hpp> 转发本头。
//
// 取值来源（单一来源，绝不手写魔数）：
//   * GCC 4.5+ / Clang：编译器预定义 __INT8_MAX__ / __UINT64_MAX__ /
//     __INT_LEAST*_MAX__ / __INT_FAST*_MAX__ / __INTPTR_MAX__ / __INTMAX_MAX__ /
//     __PTRDIFF_MAX__ / __SIZE_MAX__（C++98 模式同样存在）；MIN 由
//     `(-MAX - 1)` 按二进制补码定义计算（与 C99 的 MIN 语义一致）。
//   * GCC 4.4 等没有上述内建宏的编译器：stdint.hpp 走回退分支包含 C99
//     <stdint.h>，由宿主头提供同一组宏；本头的 `#ifndef` 守卫自动跳过，
//     不产生任何重定义。
//   * 只在**完整**内建集齐备时定义，保证同一 TU 内宏值来源单一。
//
// 与宿主头的共存（两种 include 顺序都无告警）：
//   * 本头在前：宿主 <stdint.h>/<cstdint> 的 `#define` 位于系统头，重定义诊断
//     被编译器抑制（-Wmacro-redefined 只报非系统头的重定义点）；
//   * 宿主头在前：本头 `#ifndef` 守卫跳过，直接用宿主定义。
//   * 值与宿主一致（同一编译器内建宏），不存在「同名不同类型的宏」。
//
// 不提供（C 类，见 docs/test-contract/cxx14.md）：WCHAR_MIN/WCHAR_MAX、
//   SIG_ATOMIC_MIN/SIG_ATOMIC_MAX（属 wchar/信号原子域，且 Clang 无
//   __WCHAR_MIN__/__SIG_ATOMIC_MIN__，硬算会在无符号 wchar 目标上给出错误值）。
//
// 本目录是 compiler 轴后端：允许出现编译器预定义宏拼写；业务头只消费公开宏。

#include <cxx14/detail/platform/compiler/stdint.hpp>

/* 完整内建集：类型宏（stdint.hpp 主分支）齐备的编译器必然同时提供这些 MAX
 * 宏（GCC 4.5+ / Clang 的 __INT*_TYPE__ 与 __*_MAX__ 两族同批引入）；缺失任一
 * （GCC 4.4 等）则整块跳过，由 C99 <stdint.h> 回退提供——stdint.hpp 主分支
 * 要求全部 TYPE 宏，两者同源，不存在「类型走内建宏、limits 走宿主头」的半接
 * 状态。 */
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
