// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP
#define CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP 1

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/compiler/compiler.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace arch
{

enum
{
	is_32bit = (CXX14_ARCH_X86 | CXX14_ARCH_ARM) ? 1 : 0,

	pointer_bits = is_32bit ? 32 : 64,

	cache_line_size = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                   | CXX14_ARCH_ARM64)
	                      ? 64
	                      : (CXX14_ARCH_ARM ? 32 : 64),

	max_native_atomic_size = (CXX14_ARCH_X86_64 | CXX14_ARCH_ARM64)
	                             ? 8
	                             : (CXX14_ARCH_X86 | CXX14_ARCH_ARM ? 4 : 4),

	max_native_rmw_size = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                       | CXX14_ARCH_ARM64)
	                          ? 8
	                          : 4,

	has_64bit_cmpxchg = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                     | CXX14_ARCH_ARM64)
	                        ? 1
	                        : 0,

	wait_word_size = 4,
	wait_word_align = 4
};

template <unsigned _Size>
struct is_native_atomic_width
{
	enum
	{
		value = (_Size != 0 && (_Size & (_Size - 1)) == 0
		         && _Size <= (unsigned)::cxx14::detail::platform::arch::
		                max_native_atomic_size)
		            ? 1
		            : 0
	};
};

template <unsigned _Size>
struct is_native_rmw_width
{
	enum
	{
		value = (_Size != 0 && (_Size & (_Size - 1)) == 0
		         && _Size <= (unsigned)::cxx14::detail::platform::arch::
		                max_native_rmw_size)
		            ? 1
		            : 0
	};
};

template <unsigned _Size>
struct requires_rmw_for_teardown_free_load_store
{
	enum
	{
		value = _Size > (unsigned)::cxx14::detail::platform::arch::
		            max_native_atomic_size
		            ? 1
		            : 0
	};
};

template <unsigned _Bytes>
struct cache_line_padding
{
	char _M_pad[_Bytes];
};

struct cache_line
{
	char _M_line[::cxx14::detail::platform::arch::cache_line_size];
};

}
}
}
}

#endif
