// -*- C++ -*- header.

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2015-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//

#ifndef CXX14_DETAIL_ATOMIC_FUTEX_HPP
#define CXX14_DETAIL_ATOMIC_FUTEX_HPP 1

// cxx14/detail/atomic/atomic_futex.hpp —— GCC 6.4 bits/atomic_futex.h 的 C++98 改造
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/atomic_futex.h（290 行）；
// 按 C++14 语义逐段拷贝参考实现（docs/cxx14差分-02-STL.md §0），只替换 C++98
// 不可表达的设施。本文件不带等待后端分支：统一委托 detail/platform/os/backend.hpp
// （backend_wait_address / backend_clock），后端由 CXX14_GTHREAD_* 归一化宏选择；
// -DCXX14_ATOMIC_FUTEX_NO_LINUX 经 detect.hpp 关掉 HAS_FUTEX，POSIX 后端自动落到
// pthread condvar 回退。
//
// 关键约束：_M_data 必须是原生 4 字节原子宽度且位于对象偏移 0（futex/WaitOnAddress
// 直接按 32 位字地址等待，编译期自检）；等待语义与 GCC 6.4 一致（seq_cst、waiter
// bit、超时返回 false、伪唤醒重读）；无 futex 平台改由 OS 后端地址哈希等待池实现
// （对象布局不变），SINGLE 后端 wait 为显式忙等退化（非静默降级）；时间参数仍是
// 纳秒整数，chrono 接线后在前缀适配；GCC 8+ 的 _M_wait/_M_wait_until/_M_notify_one/
// _M_notify_all 提供兼容别名，_M_futex_wait_until 落为 inline 转发。

#include <limits>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/atomic/atomic_futex_platform.hpp>

/* cxx14 适配：atomic.hpp 末尾会 #undef 内部词法宏；本头独立使用时自备。 */
#ifndef CXX14_FORCE_INLINE
# define CXX14_FORCE_INLINE CXX14_FORCE_INLINE
# define CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE 1
#endif

/* cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错）。平台/编译器
 * typedef 由 atomic 模块私有平台胶水统一提供；该 typedef 仍在全局作用域（既有
 * 测试按 ::__cxx14_futex_ll 引用）。 */
typedef ::cxx14::detail::atomic_futex_platform::futex_ll __cxx14_futex_ll;

namespace cxx14
{
namespace detail
{
namespace atomic_futex
{

// 编译期自检：等待字（32 位）必须是原生原子宽度。futex/WaitOnAddress 直接对
// 对象内 32 位字做原子比较/等待，因此 atomic<unsigned> 必须与 unsigned 同布局
// 且宽度是目标架构的「无撕裂」宽度。失败时这里因
// CXX14_ATOMIC_FUTEX_WORD_CHECK<false> 不完整而在编译期报错（不会运行期算错）。
template <bool>
struct CXX14_ATOMIC_FUTEX_WORD_CHECK;

template <>
struct CXX14_ATOMIC_FUTEX_WORD_CHECK<true>
{
	typedef int type;
};

typedef CXX14_ATOMIC_FUTEX_WORD_CHECK<
    ::cxx14::detail::atomic_futex_platform::is_native_atomic_width<
        (unsigned)sizeof(unsigned)>::value>::type CXX14_ATOMIC_FUTEX_WORD_CHECK_T;

// GCC 6.4 bits/atomic_futex.h: CXX14_ATOMIC_FUTEX_UNSIGNED_BASE（库函数入口）
//
// GCC 原文是两个 out-of-line 库函数（futex.cc 内联汇编/syscall）；本库
// header-only，后端选择在平台层 os/backend.hpp，故这里只做转发。签名/返回值/
// 错误口径与 GCC 6.4 完全一致：
//   _M_futex_wait_until(addr, val, has_timeout, s, ns) -> bool
//     false 当且仅当超时；其它（值已变/EAGAIN/EINTR/伪唤醒/错误）true。
struct CXX14_ATOMIC_FUTEX_UNSIGNED_BASE
{
	// Returns false iff a timeout occurred.
	bool
	_M_futex_wait_until(unsigned* __addr, unsigned __val, bool __has_timeout,
	                    long __s, long __ns)
	{
		// 唯一等待入口——当前 OS 后端（futex / WaitOnAddress / condvar /
		// SINGLE 忙等）由 detail/platform/os/backend.hpp 在编译期选定。
		return ::cxx14::detail::atomic_futex_platform::wait(
		    __addr, __val, __has_timeout, __s, __ns);
	}

	// This can be executed after the object has been destroyed.
	static void
	_M_futex_notify_all(unsigned* __addr)
	{
		::cxx14::detail::atomic_futex_platform::notify_all(__addr);
	}

	static void
	_M_futex_notify_one(unsigned* __addr)
	{
		::cxx14::detail::atomic_futex_platform::notify_one(__addr);
	}
};

// GCC 6.4 bits/atomic_futex.h: CXX14_ATOMIC_FUTEX_UNSIGNED<>（原文 futex 分支）
//
// 控制流/成员名/注释与 GCC 原文逐段对应；只有等待与时钟换成平台后端。
// requires lock-free
template <unsigned _Waiter_bit = 0x80000000>
class CXX14_ATOMIC_FUTEX_UNSIGNED : CXX14_ATOMIC_FUTEX_UNSIGNED_BASE
{
	// This must be lock-free and at offset 0.
	atomic<unsigned> _M_data;

public:
	explicit
	CXX14_ATOMIC_FUTEX_UNSIGNED(unsigned __data) : _M_data(__data)
	{ }

	CXX14_FORCE_INLINE unsigned
	_M_load()
	{
		return _M_data.load() & ~_Waiter_bit;
	}

private:
	// If a timeout occurs, returns a current value after the timeout;
	// otherwise, returns the operand's value if equal is true or a different
	// value if equal is false.
	// The assumed value is the caller's assumption about the current value
	// when making the call.
	// cxx14 适配：chrono::seconds/__ns → long（绝对 CLOCK_REALTIME 秒/纳秒）。
	unsigned
	_M_load_and_test_until(unsigned __assumed, unsigned __operand,
	                       bool __equal, bool __has_timeout,
	                       __cxx14_futex_ll __atime_ns)
	{
		for (;;)
		{
			// Don't bother checking the value again because we expect the
			// caller to have done it recently.
			// cxx14 单序政策：本库只有 seq_cst 语义，fetch_or 无需 order
			// 形参（全栅栏强于原 memory_order_relaxed 用例）。
			_M_data.fetch_or(_Waiter_bit);
			bool __ret;
			if (__has_timeout)
			{
				__cxx14_futex_ll __sec = __atime_ns
				    / (__cxx14_futex_ll)1000000000;
				const __cxx14_futex_ll __max_sec
				    = (__cxx14_futex_ll)
					(::std::numeric_limits<long>::max) ();
				/* 后端等待原语的秒字段是 long；32 位 long 装不下
				 * 远上限绝对时刻，截断成负数会得到 EINVAL/立即
				 * 返回。钳到 long 可表示范围（无平台宏判断）。 */
				if (sizeof(long) < sizeof(__cxx14_futex_ll)
				    && __sec > __max_sec)
					__sec = __max_sec;
				long __s = (long)__sec;
				long __ns = (long)(__atime_ns
				    % (__cxx14_futex_ll)1000000000);
				__ret = _M_futex_wait_until(
				    (unsigned*)(void*)&_M_data,
				    __assumed | _Waiter_bit, true, __s, __ns);
			}
			else
				__ret = _M_futex_wait_until(
				    (unsigned*)(void*)&_M_data,
				    __assumed | _Waiter_bit, false, 0, 0);
			// Fetch the current value after waiting (clears _Waiter_bit).
			__assumed = _M_load();
			if (!__ret || ((__operand == __assumed) == __equal))
				return __assumed;
			/* 后端把「等待被立即判定为不可等待」也报成“值可能已变
			 * （true）”（如无效绝对时刻下的 EINVAL）：值确实未变且
			 * 截止时刻已过时按超时收口，不再无进展空转。 */
			if (__has_timeout
			    && __cxx14_system_now_ns() >= __atime_ns)
				return __assumed;
		}
	}

	// Returns the operand's value if equal is true or a different value if
	// equal is false.
	// The assumed value is the caller's assumption about the current value
	// when making the call.
	unsigned
	_M_load_and_test(unsigned __assumed, unsigned __operand, bool __equal)
	{
		return _M_load_and_test_until(__assumed, __operand, __equal, false,
		                              0);
	}

	// If a timeout occurs, returns a current value after the timeout;
	// otherwise, returns the operand's value if equal is true or a different
	// value if equal is false.
	// The assumed value is the caller's assumption about the current value
	// when making the call.
	unsigned
	_M_load_and_test_until_impl(unsigned __assumed, unsigned __operand,
	                            bool __equal, __cxx14_futex_ll __atime_ns)
	{
		return _M_load_and_test_until(__assumed, __operand, __equal, true,
		                              __atime_ns);
	}

	// 后端绝对时刻可用的安全余量：int64 纳秒表示空间的一半（离上限约 146
	// 年）。后端等待原语把绝对时刻再做「绝对→相对」换算，贴近上限的取值在
	// 其内部放大后可能触发边界处理，故不取满。
	static __cxx14_futex_ll
	__cxx14_max_room_ns()
	{
		const __cxx14_futex_ll __max
		    = (::std::numeric_limits<__cxx14_futex_ll>::max) ();
		return __max / 2;
	}

	static __cxx14_futex_ll
	__cxx14_clamp_atime(__cxx14_futex_ll __atime_ns)
	{
		const __cxx14_futex_ll __max_room = __cxx14_max_room_ns();
		const __cxx14_futex_ll __now = __cxx14_system_now_ns();
		/* 负数/过期绝对时刻会让后端把「立即不可等待」也当成“可能已变”，
		 * 循环里无进展；钳到当前墙钟后按正常超时返回。 */
		if (__atime_ns < __now)
			__atime_ns = __now;
		if (__atime_ns > __max_room)
			__atime_ns = __max_room;
		return __atime_ns;
	}

public:
	CXX14_FORCE_INLINE unsigned
	_M_load_when_not_equal(unsigned __val)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) != __val)
			return (__i & ~_Waiter_bit);
		// TODO Spin-wait first.
		return _M_load_and_test(__i, __val, false);
	}

	CXX14_FORCE_INLINE void
	_M_load_when_equal(unsigned __val)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) == __val)
			return;
		// TODO Spin-wait first.
		_M_load_and_test(__i, __val, true);
	}

	// Returns false iff a timeout occurred.
	// cxx14 适配：chrono::duration<_Rep,_Period> → 相对纳秒（见文件头）。
	CXX14_FORCE_INLINE bool
	_M_load_when_equal_for(unsigned __val, __cxx14_futex_ll __rtime_ns)
	{
		/* 相对时长 → 绝对 CLOCK_REALTIME 纳秒：非正相对量按当前时刻立即
		 * 超时；过大相对量饱和到安全上限，保证「now + rtime」不溢出
		 * （回绕成负绝对时刻会让 futex 持续 EINVAL、循环无进展烧 CPU）。 */
		const __cxx14_futex_ll __now = __cxx14_system_now_ns();
		__cxx14_futex_ll __atime_ns;
		if (__rtime_ns <= 0)
			__atime_ns = __now;
		else
		{
			const __cxx14_futex_ll __max_room
			    = __cxx14_max_room_ns();
			const __cxx14_futex_ll __room
			    = __now > 0 ? (__max_room - __now) : __max_room;
			__atime_ns = (__rtime_ns < __room)
			    ? (__now + __rtime_ns) : __max_room;
		}
		return _M_load_when_equal_until(__val, __atime_ns);
	}

	// Returns false iff a timeout occurred.
	// cxx14 适配：chrono::time_point<_Clock,_Duration> / time_point<system_clock>
	// → 绝对 CLOCK_REALTIME 纳秒（见文件头）。
	CXX14_FORCE_INLINE bool
	_M_load_when_equal_until(unsigned __val, __cxx14_futex_ll __atime_ns)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) == __val)
			return true;
		// TODO Spin-wait first.  Ignore effect on timeout.
		__i = _M_load_and_test_until_impl(__i, __val, true,
		                                  __cxx14_clamp_atime(__atime_ns));
		return (__i & ~_Waiter_bit) == __val;
	}

	CXX14_FORCE_INLINE void
	_M_store_notify_all(unsigned __val)
	{
		unsigned* __futex = (unsigned*)(void*)&_M_data;
		if (_M_data.exchange(__val) & _Waiter_bit)
			_M_futex_notify_all(__futex);
	}

	// ---- GCC 8+ 名字兼容别名（非 GCC 6.4 原文；见文件头）----
	void
	_M_wait(unsigned __old)
	{
		_M_load_when_equal(__old);
	}

	bool
	_M_wait_until(unsigned __old, __cxx14_futex_ll __atime_ns)
	{
		return _M_load_when_equal_until(__old, __atime_ns);
	}

	void
	_M_notify_one()
	{
		_M_futex_notify_one((unsigned*)(void*)&_M_data);
	}

	void
	_M_notify_all()
	{
		_M_futex_notify_all((unsigned*)(void*)&_M_data);
	}

private:
	// 绝对 CLOCK_REALTIME 纳秒（复用平台 clock 后端；POSIX=clock_gettime
	// 口径、Win32=GetSystemTimeAsFileTime、SINGLE=time() 秒级——各后端在其
	// 头内文档化精度与 B 边界；不在这里再判断平台/时钟源）。
	static __cxx14_futex_ll
	__cxx14_system_now_ns()
	{
		return ::cxx14::detail::atomic_futex_platform::now_realtime_ns();
	}
};

} // namespace atomic_futex
} // namespace detail
} // namespace cxx14

#if defined(CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE)
# undef CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE
#endif

#endif // CXX14_DETAIL_ATOMIC_FUTEX_HPP
