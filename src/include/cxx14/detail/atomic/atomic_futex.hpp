// -*- C++ -*- header.

// Copyright (C) 2015-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.

// This library is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and a
// copy of the GCC Runtime Library Exception along with this program; see
// the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

#ifndef CXX14_DETAIL_ATOMIC_FUTEX_HPP
#define CXX14_DETAIL_ATOMIC_FUTEX_HPP 1

// ===========================================================================
// cxx14/detail/atomic/atomic_futex.hpp —— GCC 6.4 bits/atomic_futex.h 的 C++98 改造
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/atomic_futex.h（290 行）。
// 口径（docs/cxx14差分-02-STL.md §0）：按 __cplusplus == 201402L 求值，逐段
// 拷贝 C++14 分支，保留 __atomic_futex_unsigned 的类名/成员名/注释/控制流；
// 只替换 C++98 不可表达的设施。
//
// ★ P5 平台层收拢（本文件的等待后端选择）：
//   GCC 原文件在 <bits/atomic_futex.h> 内部按「Linux futex / pthread condvar /
//   忙等」三分支编译。P5 起本文件**不再自带任何后端分支**，统一委托给平台层
//   detail/platform/os/backend.hpp：
//     * backend_wait_address（os/{posix,win32,single}/wait_address.hpp）
//       —— wait / notify_one / notify_all，语义见 INTERFACE.md §2；
//     * backend_clock（os/{posix,win32,single}/clock.hpp）
//       —— 相对超时 → 绝对 CLOCK_REALTIME 纳秒的换算口径。
//   后端由 CXX14_GTHREAD_* 归一化宏选择；Linux futex / macOS+MinGW pthread
//   回退 / Win32 WaitOnAddress / SINGLE 忙等分别由对应 OS 后端提供实现，
//   本文件不再重复判断平台。既有用户开关 -DCXX14_ATOMIC_FUTEX_NO_LINUX
//   （强制关闭 Linux futex）仍有效：它经 detect.hpp 关掉 HAS_FUTEX，POSIX 后端
//   自动落到 pthread condvar 回退。
//   等待语义（seq_cst、waiter bit、超时返回 false、唤醒丢失/伪唤醒处理）
//   与 GCC 6.4 futex 路径逐项一致：futex 等后端把 expected 当**完整 32 位字**
//   （含 waiter bit）比较；值已变/EAGAIN/EINTR/伪唤醒返回 true，调用方重读。
//
//   语义差异（有意、已验证）：
//     * 无 futex 平台不再在__atomic_futex_unsigned 对象内嵌 pthread mutex/cond，
//       改由 OS 后端的地址哈希等待池实现（与 futex 路径同布局：对象只含
//       atomic<unsigned>；不再因平台改变本 detail 类型布局）。
//     * SINGLE 后端的 wait 是显式忙等退化（P2b 契约）：可编译可运行、占 CPU，
//       超时按墙钟；仅在显式选择 SINGLE 后端时出现，非静默降级。
//
//   等待字约束（arch 轴 P5）：_M_data 必须是「原生 4 字节原子宽度」且位于对象
//   偏移 0——futex/WaitOnAddress 直接按 32 位字地址等待。本文件用
//   detail/platform/arch/cache_line.hpp 的 is_native_atomic_width 做编译期
//   自检（不满足的平台会在编译期拒绝，而不是运行期算错）。
//
// 其它依赖与已知差异（与 GCC 原文/本库历史）：
//   * 时间参数仍是「纳秒整数」：`_M_load_when_equal_for(..., long long
//     __rtime_ns)`（相对）、`_M_load_when_equal_until(..., long long
//     __atime_ns)`（**绝对** CLOCK_REALTIME 纳秒）。chrono 接线后由 future
//     任务在前缀处做 duration/time_point → 纳秒适配（接口名/语义不变）。
//   * GCC 8+ 把公开接口改名为 `_M_wait/_M_wait_until/_M_notify_one/
//     _M_notify_all`；本库以 GCC 6.4 名字为主，另提供这 4 个名字作为兼容别名。
//   * `_M_futex_wait_until` 在 GCC 里是 out-of-line 的库函数（src/c++11/
//     futex.cc）；本库 header-only，落为 inline 并转发到 backend_wait_address。
// ===========================================================================

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/platform/arch/cache_line.hpp>
#include <cxx14/detail/platform/os/backend.hpp>

/* cxx14 适配：atomic.hpp 末尾会 #undef 内部词法宏；本头独立使用时自备。 */
#ifndef CXX14_ALWAYS_INLINE
# if defined(__GNUC__) || defined(__clang__)
#  define CXX14_ALWAYS_INLINE inline __attribute__((__always_inline__))
# else
#  define CXX14_ALWAYS_INLINE inline
# endif
# define CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE 1
#endif

/* cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错），用 __extension__
 * 别名。该 typedef 仍在全局作用域（既有测试/使用方按 ::__cxx14_futex_ll 引用）。 */
#if defined(__clang__)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wc++11-long-long"
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
#if defined(_MSC_VER)
typedef long long __cxx14_futex_ll;
#else
__extension__ typedef long long __cxx14_futex_ll;
#endif
#if defined(__clang__)
# pragma clang diagnostic pop
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic pop
#endif

namespace cxx14
{
namespace detail
{
namespace atomic_futex
{

// ---------------------------------------------------------------------------
// 编译期自检：等待字（32 位）必须是原生原子宽度（arch 轴 P5 提供判据）。
//
// futex/WaitOnAddress 直接对对象内 32 位字做原子比较/等待，因此 atomic<unsigned>
// 必须与 unsigned 同布局且宽度是目标架构的「无撕裂」宽度。失败时这里因
// __atomic_futex_word_check<false> 不完整而在编译期报错（不会运行期算错）。
// ---------------------------------------------------------------------------
template <bool>
struct __atomic_futex_word_check;

template <>
struct __atomic_futex_word_check<true>
{
	typedef int type;
};

typedef __atomic_futex_word_check<
    ::cxx14::detail::platform::arch::is_native_atomic_width<
        (unsigned)sizeof(unsigned)>::value>::type __atomic_futex_word_check_t;

// ===========================================================================
// GCC 6.4 bits/atomic_futex.h: __atomic_futex_unsigned_base（库函数入口）
//
// GCC 原文是两个 out-of-line 库函数（futex.cc 内联汇编/syscall）；本库是
// header-only，且 P5 起后端选择下沉到平台层 os/backend.hpp，故这里只做
// 转发。签名/返回值/错误口径与 GCC 6.4 完全一致：
//   _M_futex_wait_until(addr, val, has_timeout, s, ns) -> bool
//     false 当且仅当超时；其它（值已变/EAGAIN/EINTR/伪唤醒/错误）true。
// ===========================================================================
struct __atomic_futex_unsigned_base
{
	// Returns false iff a timeout occurred.
	bool
	_M_futex_wait_until(unsigned* __addr, unsigned __val, bool __has_timeout,
	                    long __s, long __ns)
	{
		// P5：唯一等待入口——当前 OS 后端（futex / WaitOnAddress / condvar /
		// SINGLE 忙等）由 detail/platform/os/backend.hpp 在编译期选定。
		return ::cxx14::detail::platform::backend_wait_address::wait(
		    __addr, __val, __has_timeout, __s, __ns);
	}

	// This can be executed after the object has been destroyed.
	static void
	_M_futex_notify_all(unsigned* __addr)
	{
		::cxx14::detail::platform::backend_wait_address::notify_all(__addr);
	}

	static void
	_M_futex_notify_one(unsigned* __addr)
	{
		::cxx14::detail::platform::backend_wait_address::notify_one(__addr);
	}
};

// ===========================================================================
// GCC 6.4 bits/atomic_futex.h: __atomic_futex_unsigned<>（原文 futex 分支）
//
// 控制流/成员名/注释与 GCC 原文逐段对应；P5 只把等待与时钟换成平台后端。
// requires lock-free
// ===========================================================================
template <unsigned _Waiter_bit = 0x80000000>
class __atomic_futex_unsigned : __atomic_futex_unsigned_base
{
	// This must be lock-free and at offset 0.
	atomic<unsigned> _M_data;

public:
	explicit
	__atomic_futex_unsigned(unsigned __data) : _M_data(__data)
	{ }

	CXX14_ALWAYS_INLINE unsigned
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
	                       bool __equal, bool __has_timeout, long __s,
	                       long __ns)
	{
		for (;;)
		{
			// Don't bother checking the value again because we expect the
			// caller to have done it recently.
			// cxx14（T1 单序政策）：本库只有 seq_cst 语义，fetch_or 无需 order
			// 形参（全栅栏强于原 memory_order_relaxed 用例）。
			_M_data.fetch_or(_Waiter_bit);
			bool __ret = _M_futex_wait_until(
			    (unsigned*)(void*)&_M_data, __assumed | _Waiter_bit,
			    __has_timeout, __s, __ns);
			// Fetch the current value after waiting (clears _Waiter_bit).
			__assumed = _M_load();
			if (!__ret || ((__operand == __assumed) == __equal))
				return __assumed;
			// TODO adapt wait time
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
		                              0, 0);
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
		long __s = (long)(__atime_ns / (__cxx14_futex_ll)1000000000);
		long __ns = (long)(__atime_ns % (__cxx14_futex_ll)1000000000);
		return _M_load_and_test_until(__assumed, __operand, __equal, true,
		                              __s, __ns);
	}

public:
	CXX14_ALWAYS_INLINE unsigned
	_M_load_when_not_equal(unsigned __val)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) != __val)
			return (__i & ~_Waiter_bit);
		// TODO Spin-wait first.
		return _M_load_and_test(__i, __val, false);
	}

	CXX14_ALWAYS_INLINE void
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
	CXX14_ALWAYS_INLINE bool
	_M_load_when_equal_for(unsigned __val, __cxx14_futex_ll __rtime_ns)
	{
		__cxx14_futex_ll __atime_ns
		    = __cxx14_system_now_ns() + __rtime_ns;
		return _M_load_when_equal_until(__val, __atime_ns);
	}

	// Returns false iff a timeout occurred.
	// cxx14 适配：chrono::time_point<_Clock,_Duration> / time_point<system_clock>
	// → 绝对 CLOCK_REALTIME 纳秒（见文件头）。
	CXX14_ALWAYS_INLINE bool
	_M_load_when_equal_until(unsigned __val, __cxx14_futex_ll __atime_ns)
	{
		unsigned __i = _M_load();
		if ((__i & ~_Waiter_bit) == __val)
			return true;
		// TODO Spin-wait first.  Ignore effect on timeout.
		__i = _M_load_and_test_until_impl(__i, __val, true, __atime_ns);
		return (__i & ~_Waiter_bit) == __val;
	}

	CXX14_ALWAYS_INLINE void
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
	// 绝对 CLOCK_REALTIME 纳秒（P5：复用平台 clock 后端；POSIX=clock_gettime
	// 口径、Win32=GetSystemTimeAsFileTime、SINGLE=time() 秒级——各后端在其
	// 头内文档化精度与 B 边界；不在这里再判断平台/时钟源）。
	static __cxx14_futex_ll
	__cxx14_system_now_ns()
	{
		return (__cxx14_futex_ll)
		    ::cxx14::detail::platform::backend_clock::now_realtime_ns();
	}
};

} // namespace atomic_futex
} // namespace detail
} // namespace cxx14

#if defined(CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE)
# undef CXX14_ALWAYS_INLINE
# undef CXX14_DETAIL_ATOMIC_FUTEX_LOCAL_ALWAYS_INLINE
#endif

#endif // CXX14_DETAIL_ATOMIC_FUTEX_HPP
