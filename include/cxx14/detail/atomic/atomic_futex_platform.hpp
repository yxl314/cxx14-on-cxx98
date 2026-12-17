// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_ATOMIC_FUTEX_PLATFORM_HPP
#define CXX14_DETAIL_ATOMIC_FUTEX_PLATFORM_HPP 1

// cxx14/detail/atomic/atomic_futex_platform.hpp —— atomic 模块私有平台胶水
//
// 平台等待/时钟能力只在本模块私有 detail 内选择一次，公开语义由 atomic_futex
// 组合；本头不直呼 backend_*，也不直接 include detail/platform/{arch,compiler,os}/**。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/detail/platform/arch/cache_line.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/os/backend.hpp>

namespace cxx14
{
namespace detail
{
namespace atomic_futex_platform
{

typedef ::cxx14::detail::platform::compiler::long_long futex_ll;

inline bool
wait(unsigned *__addr, unsigned __val, bool __has_timeout, long __s, long __ns)
{
	return ::cxx14::detail::platform::backend_wait_address::wait(
	    __addr, __val, __has_timeout, __s, __ns);
}

inline void
notify_all(unsigned *__addr)
{
	::cxx14::detail::platform::backend_wait_address::notify_all(__addr);
}

inline void
notify_one(unsigned *__addr)
{
	::cxx14::detail::platform::backend_wait_address::notify_one(__addr);
}

template<unsigned _Size>
struct is_native_atomic_width
    : ::cxx14::detail::platform::arch::is_native_atomic_width<_Size>
{
};

inline futex_ll
now_realtime_ns()
{
	/* 走 chrono 模块公开时钟接口；system_clock 的稳定语义由 chrono 提供。 */
	const ::cxx14::chrono::nanoseconds __ns =
	    ::cxx14::chrono::duration_cast< ::cxx14::chrono::nanoseconds>(
		::cxx14::chrono::system_clock::now().time_since_epoch());
	return (futex_ll) __ns.count();
}

} // namespace atomic_futex_platform
} // namespace detail
} // namespace cxx14

#endif
