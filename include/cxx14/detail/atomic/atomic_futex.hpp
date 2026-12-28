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

#ifndef CXX14_DETAIL_ATOMIC_FUTEX_HPP
#define CXX14_DETAIL_ATOMIC_FUTEX_HPP 1

#include <limits>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/atomic/atomic_futex_platform.hpp>

#ifndef CXX14_FORCE_INLINE
# define CXX14_FORCE_INLINE CXX14_FORCE_INLINE
# define CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE 1
#endif

typedef ::cxx14::detail::atomic_futex_platform::futex_ll __cxx14_futex_ll;

namespace cxx14
{
namespace detail
{
namespace atomic_futex
{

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

struct CXX14_ATOMIC_FUTEX_UNSIGNED_BASE
{
	bool
	_M_futex_wait_until(unsigned* __addr, unsigned __val, bool __has_timeout,
	                    long __s, long __ns)
	{
		return ::cxx14::detail::atomic_futex_platform::wait(
		    __addr, __val, __has_timeout, __s, __ns);
	}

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

template <unsigned _Waiter_bit = 0x80000000>
class CXX14_ATOMIC_FUTEX_UNSIGNED : CXX14_ATOMIC_FUTEX_UNSIGNED_BASE
{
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
	unsigned
	_M_load_and_test_until(unsigned __assumed, unsigned __operand,
	                       bool __equal, bool __has_timeout,
	                       __cxx14_futex_ll __atime_ns)
	{
		for (;;)
		{
			_M_data.fetch_or(_Waiter_bit);
			bool __ret;
			if (__has_timeout)
			{
				__cxx14_futex_ll __sec = __atime_ns
				    / (__cxx14_futex_ll)1000000000;
				const __cxx14_futex_ll __max_sec
				    = (__cxx14_futex_ll)
					(::std::numeric_limits<long>::max) ();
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
			__assumed = _M_load();
			if (!__ret || ((__operand == __assumed) == __equal))
				return __assumed;
			if (__has_timeout
			    && __cxx14_system_now_ns() >= __atime_ns)
				return __assumed;
		}
	}

	unsigned
	_M_load_and_test(unsigned __assumed, unsigned __operand, bool __equal)
	{
		return _M_load_and_test_until(__assumed, __operand, __equal, false,
		                              0);
	}

	unsigned
	_M_load_and_test_until_impl(unsigned __assumed, unsigned __operand,
	                            bool __equal, __cxx14_futex_ll __atime_ns)
	{
		return _M_load_and_test_until(__assumed, __operand, __equal, true,
		                              __atime_ns);
	}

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
		return _M_load_and_test(__i, __val, false);
	}

	CXX14_FORCE_INLINE void
	_M_load_when_equal(unsigned __val)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) == __val)
			return;
		_M_load_and_test(__i, __val, true);
	}

	CXX14_FORCE_INLINE bool
	_M_load_when_equal_for(unsigned __val, __cxx14_futex_ll __rtime_ns)
	{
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

	CXX14_FORCE_INLINE bool
	_M_load_when_equal_until(unsigned __val, __cxx14_futex_ll __atime_ns)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) == __val)
			return true;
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
	static __cxx14_futex_ll
	__cxx14_system_now_ns()
	{
		return ::cxx14::detail::atomic_futex_platform::now_realtime_ns();
	}
};

}
}
}

#if defined(CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE)
# undef CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE
#endif

#endif
