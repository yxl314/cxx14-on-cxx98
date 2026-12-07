#ifndef _CXX14_DETAIL_BITSET_STDINT_HPP
#define _CXX14_DETAIL_BITSET_STDINT_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/stdint.hpp —— 定宽整型别名（内部 detail，不新增公开头）
//
// 背景：C++98 没有 <cstdint>/<stdint.h> 的 C++ 包装，而 GCC 6.4 <bitset> 的
// C++14 分支使用 unsigned long long（to_ullong / _S_do_sanitize_val /
// _Base_bitset 的 64 位构造），<atomic> 的别名族用 intptr_t/uintptr_t/
// intmax_t/uintmax_t。直接在 C++98 源码里写 long long 会触发 -Wlong-long
// （-pedantic 下按错误处理）。
//
// 深度扫描 T3：本头改为**优先自包含**——用编译器内建宏
//   __INT8_TYPE__ … __INT64_TYPE__、__UINT8_TYPE__ … __UINT64_TYPE__、
//   __INTPTR_TYPE__/__UINTPTR_TYPE__、__INTMAX_TYPE__/__UINTMAX_TYPE__
//   （GCC/Clang/MinGW 均提供）直接 typedef，**不依赖 C99 <stdint.h>**；
// 只有编译器不提供这些宏时才回退 <stdint.h>（此时 CXX14_HAS_C99_STDINT=1
// 记录走了哪条路）。`__extension__` 用于抑制 64 位类型在 LLP64/32 位目标上
// 展开成 long long 时的 -pedantic 告警。
//
// 说明：
//   - 别名只在 cxx14::detail 内部可见；本文件不是公开模块头。
//   - el6 的 g++ 4.4.7 只提供 __INTMAX_TYPE__/__UINTMAX_TYPE__（没有
//     __INT8_TYPE__ 等）→ 自动走 <stdint.h> 回退，-pedantic 仍 0 警告。
// ===========================================================================

#include <cstddef>

#if defined(__GNUC__) || defined(__clang__)
# define CXX14_DETAIL_STDINT_EXT __extension__
#else
# define CXX14_DETAIL_STDINT_EXT
#endif

#if defined(__INT8_TYPE__) && defined(__INT16_TYPE__) \
    && defined(__INT32_TYPE__) && defined(__INT64_TYPE__) \
    && defined(__UINT8_TYPE__) && defined(__UINT16_TYPE__) \
    && defined(__UINT32_TYPE__) && defined(__UINT64_TYPE__) \
    && defined(__INT_LEAST8_TYPE__) && defined(__INT_LEAST16_TYPE__) \
    && defined(__INT_LEAST32_TYPE__) && defined(__INT_LEAST64_TYPE__) \
    && defined(__UINT_LEAST8_TYPE__) && defined(__UINT_LEAST16_TYPE__) \
    && defined(__UINT_LEAST32_TYPE__) && defined(__UINT_LEAST64_TYPE__) \
    && defined(__INT_FAST8_TYPE__) && defined(__INT_FAST16_TYPE__) \
    && defined(__INT_FAST32_TYPE__) && defined(__INT_FAST64_TYPE__) \
    && defined(__UINT_FAST8_TYPE__) && defined(__UINT_FAST16_TYPE__) \
    && defined(__UINT_FAST32_TYPE__) && defined(__UINT_FAST64_TYPE__) \
    && defined(__INTPTR_TYPE__) && defined(__UINTPTR_TYPE__) \
    && defined(__INTMAX_TYPE__) && defined(__UINTMAX_TYPE__)
/* 优先路径：完全用编译器内建宏，不包含 <stdint.h>（C99 头）。 */
# define CXX14_HAS_C99_STDINT 0

namespace cxx14
{
namespace detail
{

#if defined(__GNUC__) && !defined(__clang__) \
    && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
CXX14_DETAIL_STDINT_EXT typedef __INT8_TYPE__ int8_t;
CXX14_DETAIL_STDINT_EXT typedef __INT16_TYPE__ int16_t;
CXX14_DETAIL_STDINT_EXT typedef __INT32_TYPE__ int32_t;
CXX14_DETAIL_STDINT_EXT typedef __INT64_TYPE__ int64_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT8_TYPE__ uint8_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT16_TYPE__ uint16_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT32_TYPE__ uint32_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT64_TYPE__ uint64_t;

CXX14_DETAIL_STDINT_EXT typedef __INT_LEAST8_TYPE__ int_least8_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_LEAST16_TYPE__ int_least16_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_LEAST32_TYPE__ int_least32_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_LEAST64_TYPE__ int_least64_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_LEAST8_TYPE__ uint_least8_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_LEAST16_TYPE__ uint_least16_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_LEAST32_TYPE__ uint_least32_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_LEAST64_TYPE__ uint_least64_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_FAST8_TYPE__ int_fast8_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_FAST16_TYPE__ int_fast16_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_FAST32_TYPE__ int_fast32_t;
CXX14_DETAIL_STDINT_EXT typedef __INT_FAST64_TYPE__ int_fast64_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_FAST8_TYPE__ uint_fast8_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_FAST16_TYPE__ uint_fast16_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_FAST32_TYPE__ uint_fast32_t;
CXX14_DETAIL_STDINT_EXT typedef __UINT_FAST64_TYPE__ uint_fast64_t;

CXX14_DETAIL_STDINT_EXT typedef __INTPTR_TYPE__ intptr_t;
CXX14_DETAIL_STDINT_EXT typedef __UINTPTR_TYPE__ uintptr_t;

CXX14_DETAIL_STDINT_EXT typedef __INTMAX_TYPE__ intmax_t;
CXX14_DETAIL_STDINT_EXT typedef __UINTMAX_TYPE__ uintmax_t;

} // namespace detail
} // namespace cxx14
#if defined(__GNUC__) && !defined(__clang__) \
    && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
# pragma GCC diagnostic pop
#endif

#undef CXX14_DETAIL_STDINT_EXT

#else
/* 回退路径：编译器不提供定宽类型内建宏（如 g++ 4.4.7），只能用 C99
 * <stdint.h>（glibc 从早期版本即提供；C++98 编译器通常也可用）。 */
# define CXX14_HAS_C99_STDINT 1

#include <stdint.h>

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
// 最大定宽无符号整型（GCC C++14 <bitset> 的 unsigned long long 语义载体）。
typedef ::uintmax_t uintmax_t;

} // namespace detail
} // namespace cxx14

#endif // 编译器内建定宽类型宏

#endif // _CXX14_DETAIL_BITSET_STDINT_HPP
