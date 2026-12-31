// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_BUILTINS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_BUILTINS_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>

#ifndef CXX14_HAS_BUILTIN
# if defined(__has_builtin)
#  define CXX14_HAS_BUILTIN(x) __has_builtin(x)
# else
#  define CXX14_HAS_BUILTIN(x) 0
# endif
#endif

#if CXX14_COMPILER_MSVC
# define CXX14_BUILTIN_EXPECT(x, c) (x)
#else
# define CXX14_BUILTIN_EXPECT(x, c) __builtin_expect((x), (c))
#endif

#if CXX14_COMPILER_MSVC
# include <cstring>
# include <cmath>
# include <cstdlib>

# define CXX14_BUILTIN_ABORT() ::std::abort()
# define CXX14_BUILTIN_MEMSET(p, v, n) ::std::memset((p), (v), (n))
# define CXX14_BUILTIN_CEIL(x) ::std::ceil((x))

namespace cxx14
{
namespace detail
{
namespace compiler_port
{

inline int
clz32(unsigned int __x)
{
	if (__x == 0)
	{
		return 32;
	}
	int __n = 0;
	for (unsigned int __m = 1u << 31; (__x & __m) == 0; __m >>= 1)
	{
		++__n;
	}
	return __n;
}

inline int
ctz32(unsigned int __x)
{
	if (__x == 0)
	{
		return 32;
	}
	int __n = 0;
	for (unsigned int __m = 1u; (__x & __m) == 0; __m <<= 1)
	{
		++__n;
	}
	return __n;
}

inline int
popcount32(unsigned int __x)
{
	int __n = 0;
	while (__x != 0)
	{
		__n += static_cast<int>(__x & 1u);
		__x >>= 1;
	}
	return __n;
}

}
}
}

# define CXX14_BUILTIN_CLZ(x) ::cxx14::detail::compiler_port::clz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_CLZL(x) ::cxx14::detail::compiler_port::clz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_CTZL(x) ::cxx14::detail::compiler_port::ctz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_POPCOUNTL(x) ::cxx14::detail::compiler_port::popcount32(static_cast<unsigned int>(x))
#else
# define CXX14_BUILTIN_ABORT() __builtin_abort()
# define CXX14_BUILTIN_MEMSET(p, v, n) __builtin_memset((p), (v), (n))
# define CXX14_BUILTIN_CEIL(x) __builtin_ceil((x))
# define CXX14_BUILTIN_CLZ(x) __builtin_clz(x)
# define CXX14_BUILTIN_CLZL(x) __builtin_clzl(x)
# define CXX14_BUILTIN_CTZL(x) __builtin_ctzl(x)
# define CXX14_BUILTIN_POPCOUNTL(x) __builtin_popcountl(x)
#endif


#ifndef CXX14_HAS_FEATURE
# if defined(__has_feature)
#  define CXX14_HAS_FEATURE(x) __has_feature(x)
# else
#  define CXX14_HAS_FEATURE(x) 0
# endif
#endif

#define CXX14_COMPILER_HAS_BUILTIN(x) CXX14_HAS_BUILTIN(x)

#if CXX14_COMPILER_CLANG_BEFORE_3003
# define CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE 0
#elif CXX14_COMPILER_CLANG \
    && CXX14_COMPILER_HAS_BUILTIN(__is_trivially_destructible)
# define CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE 1
#else
# define CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE 0
#endif

#if CXX14_COMPILER_MSVC
# include <intrin.h>
# define CXX14_COMPILER_MEMORY_BARRIER() ::_ReadWriteBarrier()
#else
# define CXX14_COMPILER_MEMORY_BARRIER() __asm__ __volatile__("" ::: "memory")
#endif

#endif
