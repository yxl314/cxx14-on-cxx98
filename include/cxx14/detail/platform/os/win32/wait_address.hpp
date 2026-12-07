// -*- C++ -*-
// cxx14/detail/platform/os/win32/wait_address.hpp —— Win32 等地址原语（P2b）
//
// 平台层 P2b：Win32 OS 后端的 wait_address 原语。接口按 /tmp/platform-team/
// INTERFACE.md §2 的共享约定（与 os/posix/wait_address.hpp 同名同形）：
//
//   struct wait_address
//   {
//     // expected = 完整 32 位字（含 waiter bit）；返回 false 当且仅当超时。
//     // 其它情况（值已变 / EAGAIN / EINTR / 伪唤醒）返回 true。
//     static bool wait(const unsigned* addr, unsigned expected,
//                      bool has_timeout, long abs_sec, long abs_nsec);
//     static void notify_one(const unsigned* addr);
//     static void notify_all(const unsigned* addr);
//   };
//
// 实现口径：
//   * 主路径：WaitOnAddress / WakeByAddressSingle / WakeByAddressAll
//     （Windows 8+）。为满足方案 §验收「平台接口为 inline，不引入额外链接
//     依赖」，**不经 #pragma comment 链接 Synchronization.lib**，而是用
//     GetProcAddress 运行期解析这三个 API（实测由 KernelBase.dll 导出、
//     kernel32 不转发，故先查 KernelBase 再兜底 kernel32）。解析失败（老系统）
//     时自动落到回退路径。
//     WaitOnAddress 原子地「比较 4 字节并进入等待」，天然无丢失唤醒；唤醒后
//     可能值未变（虚假唤醒），返回 true 由调用方重读判定。
//   * 超时：接口收**绝对 CLOCK_REALTIME 秒+纳秒**（与 pthread_cond_timedwait
//     同口径），换算成相对毫秒（向上取整、至少 1ms）后交给等待原语；deadline
//     已过 → 立即返回 false。语义「不早于 deadline 放弃、可能晚于 deadline
//     返回」（B 边界：系统时间被调整时等待长度会偏离请求值）。
//   * 回退路径：SRWLOCK + CONDITION_VARIABLE + 地址等待链表实现
//     （-DCXX14_WIN32_WAIT_ADDRESS_FALLBACK 强制走它，用于在 Win8+ 上验证）。
//     回退路径的 notify_one 也唤醒全部等待者（多唤醒是合法的虚假唤醒，调用方
//     重读；换来 notify_one 一定能唤醒目标地址的等待者）。
//   * notify 不 deref 地址对象（允许对象销毁后 notify）：只比较指针值。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头（<windows.h> 等）与内建；
// 业务头/select/ 不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_WIN32_WAIT_ADDRESS_HPP
#define _CXX14_DETAIL_PLATFORM_OS_WIN32_WAIT_ADDRESS_HPP 1

// 本头只允许在 Windows（非 Cygwin）上编译；其它平台请走 os/posix 或 os/single。
#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/platform/os/win32/wait_address.hpp: 仅适用于 Windows（Win32 API）；其它平台请走 os/posix 或 os/single 后端"
#endif

// Win32 原语（含 <windows.h> 宏卫生）+ 绝对时间换算（backend-internal）。
#include <cxx14/detail/platform/os/win32/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace win32
{

namespace detail_wait_address
{

// ---------------------------------------------------------------------------
// WaitOnAddress 运行期解析（避免额外链接依赖；Windows 8+ 才导出）
// ---------------------------------------------------------------------------
typedef BOOL (WINAPI *wait_on_address_fn) (volatile void *, void *, SIZE_T,
					   DWORD);
typedef void (WINAPI *wake_by_address_fn) (void *);

/* FARPROC 与具体函数指针在 Win32 ABI 都是 8 字节；GetProcAddress 返回
 * FARPROC，直接函数指针强转会被 -Wextra 的 -Wcast-function-type 判为告警。
 * 用平台层局部 union 做 ABI 转换（MSVC/GCC 均接受；不关闭任何告警）。 */
union wait_on_address_proc
{
  FARPROC _M_raw;
  wait_on_address_fn _M_wait;
  wake_by_address_fn _M_wake;
};

struct wait_on_address_api
{
  wait_on_address_fn _M_wait;
  wake_by_address_fn _M_wake_one;
  wake_by_address_fn _M_wake_all;
  bool _M_available;
};

// inline 函数内函数级 static：C++98 7.1.2/4 保证跨 TU 唯一。初始化竞态是
// 良性的（所有线程解析出相同地址/相同结果）。
static inline wait_on_address_api &
wait_on_address_api_state (void)
{
  static wait_on_address_api __api = { 0, 0, 0, false };
  static bool __resolved = false;
  if (!__resolved)
    {
      // 实测（Windows 11 + SDK 10.0.26100）：WaitOnAddress/WakeByAddress* 由
      // KernelBase.dll 导出，kernel32.dll **不转发**（GetProcAddress(kernel32)
      // 返回 0/ERROR_PROC_NOT_FOUND）。故先解析 KernelBase，再兜底 kernel32
      // （老系统/其它实现上可能由 kernel32 转发）。
      const wchar_t *__mods[2] = { L"KernelBase.dll", L"kernel32.dll" };
      for (int __i = 0; __i < 2 && !__api._M_wait; ++__i)
	{
	  const HMODULE __mod = GetModuleHandleW (__mods[__i]);
	  if (!__mod)
	    continue;
	  union wait_on_address_proc __proc;
	  __proc._M_raw = GetProcAddress (__mod, "WaitOnAddress");
	  __api._M_wait = __proc._M_wait;
	  __proc._M_raw = GetProcAddress (__mod, "WakeByAddressSingle");
	  __api._M_wake_one = __proc._M_wake;
	  __proc._M_raw = GetProcAddress (__mod, "WakeByAddressAll");
	  __api._M_wake_all = __proc._M_wake;
	}
      __api._M_available = __api._M_wait && __api._M_wake_one
			   && __api._M_wake_all;
      __resolved = true;
    }
  return __api;
}

// ---------------------------------------------------------------------------
// 回退实现：单把 SRWLOCK + CONDITION_VARIABLE + 地址等待链表
// ---------------------------------------------------------------------------
struct entry
{
  const unsigned *_M_addr;
  entry *_M_next;
};

static inline SRWLOCK &
fallback_lock (void)
{
  static SRWLOCK __lock = SRWLOCK_INIT;
  return __lock;
}

static inline CONDITION_VARIABLE &
fallback_cond (void)
{
  static CONDITION_VARIABLE __cond = CONDITION_VARIABLE_INIT;
  return __cond;
}

static inline entry *&
fallback_head (void)
{
  static entry *__head = 0;
  return __head;
}

static inline void
fallback_unlink (entry *__e)
{
  entry **__pp = &fallback_head ();
  while (*__pp)
    {
      if (*__pp == __e)
	{
	  *__pp = __e->_M_next;
	  return;
	}
      __pp = &(*__pp)->_M_next;
    }
}

static inline bool
fallback_wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	       long __abs_sec, long __abs_nsec)
{
  const ULONGLONG __deadline
    = deadline_100ns (static_cast<LONGLONG> (__abs_sec),
		      static_cast<LONGLONG> (__abs_nsec));

  AcquireSRWLockExclusive (&fallback_lock ());
  // 二次检查（在锁内）：避免「检查后-入链前」丢失 notify 的窗口。
  if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
    {
      ReleaseSRWLockExclusive (&fallback_lock ());
      return true;
    }

  entry __e;
  __e._M_addr = __addr;
  __e._M_next = fallback_head ();
  fallback_head () = &__e;

  bool __timed_out = false;
  for (;;)
    {
      DWORD __ms = INFINITE;
      if (__has_timeout)
	{
	  __ms = remaining_ms (now_100ns (), __deadline);
	  if (__ms == 0)
	    {
	      __timed_out = true;
	      break;
	    }
	  if (__ms > 1)
	    __ms = 1;	// 轮询 recheck：单条件变量无法定向唤醒校验
	}
      // 返回时锁重新持有（Win32 契约）；超时也重新持有。
      if (!SleepConditionVariableSRW (&fallback_cond (), &fallback_lock (),
				      __ms, 0)
	  && GetLastError () != ERROR_TIMEOUT)
	break;		// 参数/状态错误：按伪唤醒处理（调用方重读后重试）
      if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
	break;
      if (__has_timeout && remaining_ms (now_100ns (), __deadline) == 0)
	{
	  __timed_out = true;
	  break;
	}
    }

  fallback_unlink (&__e);
  ReleaseSRWLockExclusive (&fallback_lock ());
  return !__timed_out;
}

static inline void
fallback_notify_all (void)
{
  AcquireSRWLockExclusive (&fallback_lock ());
  // 单条件变量：唤醒全部，等待者按地址值重判（虚假唤醒合法）。
  WakeAllConditionVariable (&fallback_cond ());
  ReleaseSRWLockExclusive (&fallback_lock ());
}

} // namespace detail_wait_address

// ===========================================================================
// wait_address：平台契约实现（INTERFACE.md §2）
// ===========================================================================
struct wait_address
{
  static bool
  wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	long __abs_sec, long __abs_nsec)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    return detail_wait_address::fallback_wait (__addr, __expected,
					       __has_timeout, __abs_sec,
					       __abs_nsec);
#else
    // 快速路径：调用方通常刚读过值，这里再确认一次（省一次系统调用）。
    if (*reinterpret_cast<const volatile unsigned *> (__addr) != __expected)
      return true;

    DWORD __ms = INFINITE;
    if (__has_timeout)
      {
	const ULONGLONG __deadline
	  = deadline_100ns (static_cast<LONGLONG> (__abs_sec),
			    static_cast<LONGLONG> (__abs_nsec));
	__ms = remaining_ms (now_100ns (), __deadline);
	if (__ms == 0)
	  return false;		// deadline 已过：按超时返回
      }

    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (!__api._M_available)
      return detail_wait_address::fallback_wait (__addr, __expected,
						 __has_timeout, __abs_sec,
						 __abs_nsec);

    const BOOL __ok
      = __api._M_wait (reinterpret_cast<volatile void *> (
			   const_cast<unsigned *> (__addr)),
		       const_cast<unsigned *> (&__expected),
		       sizeof (unsigned), __ms);
    if (__ok)
      return true;		// 被唤醒（可能虚假唤醒：调用方重读）
    // 唯一 false 情形：WAIT_TIMEOUT（ERROR_TIMEOUT==WAIT_TIMEOUT）。
    if (GetLastError () == ERROR_TIMEOUT)
      return false;
    // 其它错误（参数/状态）：按伪唤醒返回 true，调用方重读后重试。
    return true;
#endif
  }

  static void
  notify_one (const unsigned *__addr)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    detail_wait_address::fallback_notify_all ();
#else
    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (__api._M_available)
      __api._M_wake_one (reinterpret_cast<PVOID> (
			     const_cast<unsigned *> (__addr)));
    else
      detail_wait_address::fallback_notify_all ();
#endif
  }

  static void
  notify_all (const unsigned *__addr)
  {
#if defined(CXX14_WIN32_WAIT_ADDRESS_FALLBACK)
    detail_wait_address::fallback_notify_all ();
#else
    detail_wait_address::wait_on_address_api &__api
      = detail_wait_address::wait_on_address_api_state ();
    if (__api._M_available)
      __api._M_wake_all (reinterpret_cast<PVOID> (
			     const_cast<unsigned *> (__addr)));
    else
      detail_wait_address::fallback_notify_all ();
#endif
  }
};

} // namespace win32
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_OS_WIN32_WAIT_ADDRESS_HPP
