// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_ERROR_THROW_HELPERS_HPP
#define CXX14_DETAIL_ERROR_THROW_HELPERS_HPP 1

#include <cstdarg>
#include <cstdio>
#include <new>
#include <stdexcept>

#include <cxx14/detail/platform/compiler/compiler.hpp>

#if CXX14_COMPILER_HAS_EXCEPTIONS
# define CXX14_DETAIL_ERROR_THROW(__exception_object) throw __exception_object
#else
# define CXX14_DETAIL_ERROR_THROW(__exception_object) CXX14_BUILTIN_ABORT()
#endif

namespace cxx14
{
namespace detail
{
namespace error
{

CXX14_NORETURN inline void
__throw_length_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::length_error(__s)); }

CXX14_NORETURN inline void
__throw_out_of_range(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::out_of_range(__s)); }

CXX14_NORETURN inline void
__throw_logic_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::logic_error(__s)); }

CXX14_NORETURN inline void
__throw_invalid_argument(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::invalid_argument(__s)); }

CXX14_NORETURN inline void
__throw_overflow_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::overflow_error(__s)); }

CXX14_NORETURN inline void
__throw_runtime_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::runtime_error(__s)); }

CXX14_NORETURN inline void
__throw_bad_alloc()
{ CXX14_DETAIL_ERROR_THROW(::std::bad_alloc()); }

CXX14_NORETURN inline void
__throw_out_of_range_fmt(const char *__fmt, ...)
{
	char __buf[256];
	va_list __ap;
	va_start(__ap, __fmt);
#if CXX14_COMPILER_MSVC_BEFORE_1900
	::_vsnprintf_s(__buf, sizeof(__buf), sizeof(__buf) - 1, __fmt, __ap);
#else
	::std::vsnprintf(__buf, sizeof(__buf), __fmt, __ap);
#endif
	va_end(__ap);
	CXX14_DETAIL_ERROR_THROW(::std::out_of_range(__buf));
}

}
}
}

#undef CXX14_DETAIL_ERROR_THROW

#endif
