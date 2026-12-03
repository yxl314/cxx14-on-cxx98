// -*- C++ -*-
// cxx14/detail/platform/os/thread_ops.hpp —— 线程相关平台操作收口（P3）
//
// 平台层 P3：`concurrency/thread.hpp` 里原本散落的平台分支（无法用 gthread
// 通用原语表达的 5 类线程操作）集中到本文件，作为 **os/ 后端轴** 的实现文件
// （允许系统头/归一化宏/编译器扩展；由 P3 独占，P2a/P2b 的 gthread/clock/
// wait_address 文件不动）。
//
// 收口内容（`thread_ops` 的静态成员）：
//   * hardware_concurrency()      POSIX sysconf(_SC_NPROCESSORS_ONLN)；
//                                 Win32 GetSystemInfo；SINGLE 恒 0（标准允许，
//                                 不猜测——既有 B 边界）。
//   * sleep_ns(nanoseconds)       POSIX/MinGW nanosleep（EINTR 重试）；Win32 复用
//                                 win32::sleep_for_ns（Sleep 毫秒向上取整）；
//                                 SINGLE 无原语（has_native_sleep==0，上层按
//                                 chrono 忙等降级，不伪造阻塞）。
//   * hash_id(const __gthread_t&) hash<thread::id> 的底层哈希。Win32 的
//                                 __gthread_t 是 { 句柄, 线程 id, 状态 } 值类型且
//                                 含 padding，故只哈希线程 id（相等语义只看它）；
//                                 POSIX/SINGLE 哈希值本身（标量）。
//   * this_id()                   this_thread::get_id() 的原生句柄。glibc 上未链接
//                                 libpthread 时 pthread_self() 返回 0，故 inactive
//                                 时返回哨兵 1（等价 GCC 的 thread::id(1)）；
//                                 SINGLE 恒 1；Win32 直接 __gthread_self()。
//   * start_thread_proxy()        thread::_M_start_thread 的 GTHR_ACTIVE_PROXY
//                                 对 pthread_create 的取址代理（libstdc++ 弱符号
//                                 兼容场景）；其它后端返回 0。
//
// 实现口径：本文件是 **os 后端轴**，按归一化宏（CXX14_GTHREAD_WIN32/PTHREAD，
// 由 detail/concurrency/gthread.hpp 薄转发层唯一选定）在同一 struct 内用 #if
// 给出各后端实现；公开头只写 platform::thread_ops::xxx(...)，不含平台宏/系统头/
// 能力分支。为什么不模板特化：成员函数体里的 `::sysconf`/`nanosleep` 等名字是
// 非依赖名，C++ 两阶段查找在**定义处**就要求可见，临时特化并不延迟检查——
// 这点与 gthread 薄转发层按宏选择 include 同一原因。
//
// 本目录是 OS 后端轴：允许系统头/归一化宏；业务头不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_THREAD_OPS_HPP
#define _CXX14_DETAIL_PLATFORM_OS_THREAD_OPS_HPP 1

#include <cstddef>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/chrono/chrono.hpp>

/* 系统头只按选中的后端展开（归一化宏由 gthread 薄转发层唯一选定）。 */
#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/clock.hpp>	/* win32::sleep_for_ns */
# include <windows.h>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <unistd.h>	/* sysconf（MinGW 无此扩展，见 hardware_concurrency） */
# include <time.h>	/* nanosleep/timespec */
# include <errno.h>	/* EINTR */
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{

struct thread_ops
{
#if defined(CXX14_GTHREAD_WIN32) || defined(CXX14_GTHREAD_PTHREAD)
  enum
  {
    has_native_sleep = 1
  };
#else
  enum
  {
    has_native_sleep = 0
  };
#endif

  /* 硬件并发现程数；0 = 不提供/不猜测（标准允许）。 */
  static unsigned
  hardware_concurrency ()
  {
#if defined(CXX14_GTHREAD_WIN32)
    ::SYSTEM_INFO __si;
    ::GetSystemInfo (&__si);
    return static_cast<unsigned> (__si.dwNumberOfProcessors);
#elif defined(CXX14_GTHREAD_PTHREAD)
    /* MinGW/winpthreads 的 unistd.h 没有 sysconf/_SC_NPROCESSORS_ONLN（MinGW 不是
     * POSIX，chrono 也走 Windows 分支），返回 0 = 不提供/不猜测，与旧
     * thread.hpp 的 `CXX14_PLATFORM_POSIX && defined(_SC_NPROCESSORS_ONLN)` 口径
     * 一致；Cygwin/macOS/Linux 等 POSIX 平台有该宏，走 sysconf。 */
# if defined(_SC_NPROCESSORS_ONLN)
    const long __n = ::sysconf (_SC_NPROCESSORS_ONLN);
    return __n > 0 ? static_cast<unsigned> (__n) : 0u;
# else
    return 0u;
# endif
#else
    return 0u;
#endif
  }

  /* 睡眠；SINGLE 下为不可达的空实现（thread.hpp 按 has_native_sleep 走
   * chrono 忙等降级，分支是编译期常量，优化后无开销）。 */
  static void
  sleep_ns (::cxx14::chrono::nanoseconds __ns)
  {
#if defined(CXX14_GTHREAD_WIN32)
    ::cxx14::detail::platform::win32::sleep_for_ns (__ns.count ());
#elif defined(CXX14_GTHREAD_PTHREAD)
    struct timespec __ts;
    const ::cxx14::chrono::nanoseconds::rep __n = __ns.count ();
    __ts.tv_sec = static_cast< ::time_t> (__n / 1000000000);
    __ts.tv_nsec = static_cast<long> (__n % 1000000000);
    while (::nanosleep (&__ts, &__ts) == -1 && errno == EINTR)
      { }
#else
    (void) __ns;
#endif
  }

  /* hash<thread::id> 的底层字节哈希（见文件头：Win32 只哈希稳定字段）。 */
  static ::std::size_t
  hash_id (const ::cxx14::detail::concurrency::__gthread_t &__id)
  {
#if defined(CXX14_GTHREAD_WIN32)
    return ::cxx14::detail::container::_Hash_impl::hash (__id._M_id);
#else
    return ::cxx14::detail::container::_Hash_impl::hash (__id);
#endif
  }

  /* this_thread::get_id() 的原生句柄。 */
  static ::cxx14::detail::concurrency::__gthread_t
  this_id ()
  {
#if defined(CXX14_GTHREAD_WIN32)
    return ::cxx14::detail::concurrency::__gthread_self ();
#elif defined(CXX14_GTHREAD_PTHREAD)
# if defined(__GLIBC__)
    /* glibc：未链接 libpthread 时 pthread_self() 返回 0，不能用来区分
     * “无线程”与当前线程；inactive 时用哨兵 1（GCC libstdc++ 同口径）。 */
    if (!::cxx14::detail::concurrency::CXX14_PLATFORM_THREAD_ACTIVE_P ())
      {
	typedef ::cxx14::detail::concurrency::__gthread_t __native_type;
	return __native_type (1);
      }
# endif
    return ::cxx14::detail::concurrency::__gthread_self ();
#else
    /* SINGLE：CXX14_PLATFORM_THREAD_ACTIVE_P() 恒 0，等价 GCC 的
     * this_thread::get_id() == thread::id(1)（!= thread::id{}）。 */
    typedef ::cxx14::detail::concurrency::__gthread_t __native_type;
    return __native_type (1);
#endif
  }

  /* 线程启动代理：libstdc++ 的 GTHR_ACTIVE_PROXY 场景需要对 pthread_create
   * 取址以强制引用真实实现；其余后端返回 0。 */
  static void (*start_thread_proxy ()) ()
  {
#if defined(CXX14_GTHREAD_PTHREAD) && defined(GTHR_ACTIVE_PROXY)
    return reinterpret_cast<void (*) ()> (&::pthread_create);
#else
    return 0;
#endif
  }
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_OS_THREAD_OPS_HPP
