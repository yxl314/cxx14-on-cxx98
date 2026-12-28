// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPES_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPES_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>

#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC system_header
#endif

#if CXX14_COMPILER_CLANG
# define CXX14_LONG_LONG_DIAG_PUSH                                            \
	_Pragma("clang diagnostic push")                                          \
		_Pragma("clang diagnostic ignored \"-Wc++11-long-long\"")
# define CXX14_LONG_LONG_DIAG_POP _Pragma("clang diagnostic pop")
#elif CXX14_COMPILER_GNU_AT_LEAST_4006
# define CXX14_LONG_LONG_DIAG_PUSH                                            \
	_Pragma("GCC diagnostic push")                                            \
		_Pragma("GCC diagnostic ignored \"-Wlong-long\"")
# define CXX14_LONG_LONG_DIAG_POP _Pragma("GCC diagnostic pop")
#else
# define CXX14_LONG_LONG_DIAG_PUSH
# define CXX14_LONG_LONG_DIAG_POP
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{

#if CXX14_COMPILER_MSVC
typedef long long long_long;
typedef unsigned long long unsigned_long_long;
#else
CXX14_LONG_LONG_DIAG_PUSH
__extension__ typedef long long long_long;
__extension__ typedef unsigned long long unsigned_long_long;
CXX14_LONG_LONG_DIAG_POP
#endif

}
}
}
}

#endif
