// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_ERROR_THROW_HELPERS_HPP
#define CXX14_DETAIL_ERROR_THROW_HELPERS_HPP 1

// cxx14/detail/error/throw_helpers.hpp —— __throw_* 异常助手唯一实现
//
// GCC 6.4 的 bits/functexcept.h 提供一组 __throw_* 助手（libstdc++ 内部；调用点不依赖
// <stdexcept> 类定义顺序，只在此处集中抛出）。本头是唯一实现，container/bitset/error/
// allocator 等位置只做 using 转发（异常类型/消息与 GCC 原文一致）：
//   std::length_error / out_of_range / logic_error / invalid_argument /
//   overflow_error / runtime_error / bad_alloc。
// system_error 的 __throw_system_error(int) 依赖 cxx14::system_error 类型，仍留在
// error/system_error.hpp（避免 error 模块内循环依赖）。
// cxx14 适配：GCC 原文用 try/throw 宏在 -fno-exceptions 下把 throw
// 退化为 __builtin_abort()；本库同样经 CXX14_COMPILER_HAS_EXCEPTIONS 降级为 abort()
// （保持 CXX14_NORETURN 契约），使 <cxx14/error/error.hpp> 在 -fno-exceptions 下可用。

#include <cstdarg>
#include <cstdio>
#include <new>
#include <stdexcept>

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* 抛异常原语：异常开启 → throw；-fno-exceptions → abort()。
 * 命名遵守 S3（CXX14_ 前缀），文件末尾 #undef（不泄漏）。 */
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

// GCC: std::__throw_out_of_range_fmt（C++11 起带格式串）；C++98 用 vsnprintf
// 组装消息后抛 out_of_range（语义一致，消息文本尽量保持 GCC 形制）。
CXX14_NORETURN inline void
__throw_out_of_range_fmt(const char *__fmt, ...)
{
	char __buf[256];
	va_list __ap;
	va_start(__ap, __fmt);
	::std::vsnprintf(__buf, sizeof(__buf), __fmt, __ap);
	va_end(__ap);
	CXX14_DETAIL_ERROR_THROW(::std::out_of_range(__buf));
}

} // namespace error
} // namespace detail
} // namespace cxx14

#undef CXX14_DETAIL_ERROR_THROW

#endif // CXX14_DETAIL_ERROR_THROW_HELPERS_HPP
