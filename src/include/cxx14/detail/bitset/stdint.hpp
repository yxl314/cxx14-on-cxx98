#ifndef _CXX14_DETAIL_BITSET_STDINT_HPP
#define _CXX14_DETAIL_BITSET_STDINT_HPP 1

// ===========================================================================
// cxx14/detail/bitset/stdint.hpp —— 定宽整型别名（内部 detail，不新增公开头）
//
// 背景：C++98 没有 <cstdint>/<stdint.h> 的 C++ 包装，而 GCC 6.4 <bitset> 的
// C++14 分支使用 unsigned long long（to_ullong / _S_do_sanitize_val /
// _Base_bitset 的 64 位构造）。直接在 C++98 源码里写 long long 会触发
// -Wlong-long（-pedantic 下按错误处理），因此用宿主 <stdint.h> 的定宽类型
// 别名承载同一语义（文档化：类型别名而非语言级 long long）。
//
// 说明：
//   - 只用 C++98 已可用的 <stdint.h>（glibc 从早期版本即提供）；不引入
//     <cstdint>（C++11 头）。
//   - 别名只在 cxx14::detail 内部可见；本文件不是公开模块头。
// ===========================================================================
#include <stdint.h>
#include <cstddef>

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

typedef ::intptr_t intptr_t;
typedef ::uintptr_t uintptr_t;

// 最大定宽无符号整型（GCC C++14 <bitset> 的 unsigned long long 语义载体）。
typedef ::uint64_t uintmax_t;

} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_BITSET_STDINT_HPP
