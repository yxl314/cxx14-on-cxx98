// -*- C++ -*-
// cxx14/concurrency/shared_mutex.hpp —— <shared_mutex>（C++14 新增头）的 C++98 改造版
//
// 来源（GCC 6.4 libstdc++，只读参考）：
//   src/third_party/gcc-6.4/include/c++/6/shared_mutex —— 保留
//   `__shared_mutex_pthread`（pthread_rwlock 实现）/`shared_timed_mutex`/
//   `shared_lock` 的类名、成员名、注释与控制流，只做 C++98 词汇替换。
//
// 公开面判定（权威：docs/cxx14差分-04-并发套件.md §7、
// docs/cxx14模拟-04-并发套件.md §2）：
//   * 提供（B 类，需读写锁原语）：
//       shared_timed_mutex：lock/try_lock/try_lock_for/try_lock_until/
//         lock_shared/try_lock_shared/try_lock_shared_for/try_lock_shared_until/
//         unlock/unlock_shared；
//       shared_lock<_Mutex>：lock/try_lock/try_lock_for/try_lock_until/unlock/
//         release/owns_lock/operator bool/mutex/swap + 对应构造族；
//       swap(shared_lock&, shared_lock&)。
//   * C++17 的 shared_mutex（无超时版本）按「C++17 及以后排除」口径**不提供**；
//   * 无读写锁原语的平台：本库不伪造——单线程退化后端（CXX14_GTHREAD_SINGLE）
//     下所有加锁恒成功、超时立即成功（无并发能力，语义诚实）。
//
// C++98 词汇替换（与 mutex.hpp/condition_variable.hpp 口径一致）：
//   * namespace std → cxx14；noexcept→throw()；constexpr 删除；`= delete` →
//     私有未声明定义；`auto`/decltype → 显式类型；`using _Base =` → typedef；
//     nullptr → 0；std::exchange → 显式临时变量；
//   * 右值/移动 → 本库 move 模块：`shared_lock(shared_lock&&)` →
//     `shared_lock(const cxx14::tag<shared_lock>&)`（O(1) 接管），移动赋值同；
//   * `std::swap` → 逐成员临时变量交换（避免依赖 <algorithm> 的 swap 可见性）；
//   * 平台原语：pthread_rwlock_* 收在 detail/concurrency/gthread.hpp 的
//     `__gthread_rwlock_*`（公共头不直接写平台 API，红线 §12-6）；
//   * 超时接口用本库 cxx14::chrono 的 system_clock（与 GCC 6.4 原文一致：
//     pthread_rwlock_timed* 使用绝对 CLOCK_REALTIME），不依赖 steady_clock。
//
// B 边界（必须知道的平台前提）：
//   1) 平台层：真实线程后端都提供读写锁原语——pthread 后端（el6/MinGW
//      winpthreads 等）用 pthread_rwlock_t；Win32 后端（MSVC，
//      CXX14_GTHREAD_WIN32）用 CRITICAL_SECTION + CONDITION_VARIABLE + 计数
//      自实现（写者优先，见 detail/concurrency/win32_thread.hpp）。单线程
//      退化后端（CXX14_GTHREAD_SINGLE / CXX14_PLATFORM_NO_POSIX）编译通过，
//      但加锁/解锁是无并发语义的空操作，带超时接口立即返回成功；
//   2) 超时前提：try_lock_for/until 用 system_clock 墙钟绝对时间
//      （pthread_rwlock_timed* 的 POSIX 语义）；**系统时间被调整时超时长度会
//      偏离请求值**（B 类边界，与 std::timed_mutex 的 CLOCK_REALTIME 前提相同）；
//   3) 无 pthread_rwlock_timed* 的 pthread 平台（CXX14_GTHREAD_HAS_RWLOCK_TIMED
//      == 0）：退化为「trylock + 让出 CPU 轮询到截止时间」，不保证精确阻塞；
//      已验证平台（Linux/Apple/FreeBSD/Cygwin/MinGW winpthreads）都有 timed 接口；
//   4) 公平性：读写优先级由平台 rwlock 决定（pthread 默认实现可能读者饿死写者），
//      标准不要求公平性。
// ===========================================================================
#ifndef _CXX14_CONCURRENCY_SHARED_MUTEX_HPP
#define _CXX14_CONCURRENCY_SHARED_MUTEX_HPP 1

#include <cstddef>
#include <ctime>
#include <cerrno>

/* 平台层纪律（probe S1 / 红线 §12-6）：本头**不直接包含/调用平台 API**——
 * pthread_rwlock_* 统一经 detail/concurrency/gthread.hpp 的 __gthread_rwlock_*
 * 包装（该头是该平台的登记平台层文件）。因此这里既不 include <pthread.h>，
 * 也不直接出现 pthread_* 名字。 */
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/concurrency/mutex.hpp>

/* 平台层必须提供读写锁原语（gthread.hpp 的 pthread 后端 / 单线程退化都会定义）。 */
#if !defined(CXX14_GTHREAD_HAS_RWLOCK) || !CXX14_GTHREAD_HAS_RWLOCK
# error "cxx14/shared_mutex：当前平台层没有读写锁原语（__gthread_rwlock_*）"
#endif

namespace cxx14
{

namespace __shared_mutex_detail
{

// ---------------------------------------------------------------------------
// __shared_mutex_pthread（GCC 6.4 <shared_mutex> 的 pthread_rwlock 实现）
//
// GCC 原文直接调 pthread_rwlock_*；本库按「平台原语集中在 gthread.hpp」纪律
// 改调 detail::concurrency::__gthread_rwlock_*（语义/控制流逐条对照）。
// ---------------------------------------------------------------------------
class __shared_mutex_pthread
{
public:
  __shared_mutex_pthread()
  {
    int __ret = detail::concurrency::__gthread_rwlock_init(&_M_rwlock);
    if (__ret == ENOMEM)
      __throw_system_error(int(errc::not_enough_memory));
    else if (__ret == EAGAIN)
      __throw_system_error(int(errc::resource_unavailable_try_again));
    else if (__ret == EPERM)
      __throw_system_error(int(errc::operation_not_permitted));
    // 其它错误（EBUSY/EINVAL）不处理：POSIX 保证新初始化的 rwlock 不会返回它们
  }

  ~__shared_mutex_pthread()
  {
    detail::concurrency::__gthread_rwlock_destroy(&_M_rwlock);
  }

  void
  lock()
  {
    int __ret = detail::concurrency::__gthread_rwlock_wrlock(&_M_rwlock);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    // 其它错误（EINVAL）不处理
  }

  bool
  try_lock()
  {
    int __ret = detail::concurrency::__gthread_rwlock_trywrlock(&_M_rwlock);
    if (__ret == EBUSY)
      return false;
    return true;
  }

  void
  unlock()
  {
    detail::concurrency::__gthread_rwlock_unlock(&_M_rwlock);
  }

  // ---- 共享（读者）所有权 ----

  void
  lock_shared()
  {
    int __ret;
    // 读锁数超过 POSIX 实现上限（EAGAIN）时重试；标准允许忙等。
    do
      __ret = detail::concurrency::__gthread_rwlock_rdlock(&_M_rwlock);
    while (__ret == EAGAIN);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    // 其它错误（EINVAL）不处理
  }

  bool
  try_lock_shared()
  {
    int __ret = detail::concurrency::__gthread_rwlock_tryrdlock(&_M_rwlock);
    // 读锁数超上限时按标准要求"失败"而不是抛异常（与 GCC 原文一致）。
    if (__ret == EBUSY || __ret == EAGAIN)
      return false;
    return true;
  }

  void
  unlock_shared()
  {
    unlock();
  }

protected:
#if (defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)) \
    && CXX14_GTHREAD_HAS_RWLOCK_TIMED
  // ---- 带超时的读写锁（绝对 CLOCK_REALTIME；由 shared_timed_mutex 换算） ----
  bool
  _M_timed_wrlock(const detail::concurrency::__gthread_time_t &__abs_timeout)
  {
    int __ret = detail::concurrency::__gthread_rwlock_timedwrlock(
        &_M_rwlock, &__abs_timeout);
    // 自死锁按"获取失败"返回（标准规定调用方已违反前置条件）
    if (__ret == ETIMEDOUT || __ret == EDEADLK)
      return false;
    // 其它错误（EINVAL）不处理
    return true;
  }

  bool
  _M_timed_rdlock(const detail::concurrency::__gthread_time_t &__abs_timeout)
  {
    int __ret;
    // 与 GCC 原文一致：读锁上限/自死锁按"再试一次"处理（最终仍会超时）。
    do
      __ret = detail::concurrency::__gthread_rwlock_timedrdlock(
          &_M_rwlock, &__abs_timeout);
    while (__ret == EAGAIN || __ret == EDEADLK);
    if (__ret == ETIMEDOUT)
      return false;
    // 其它错误（EINVAL）不处理
    return true;
  }
#endif // 真实线程后端 && CXX14_GTHREAD_HAS_RWLOCK_TIMED

private:
  // GCC: = delete → C++98 私有未定义
  __shared_mutex_pthread(const __shared_mutex_pthread &);
  __shared_mutex_pthread &operator=(const __shared_mutex_pthread &);

  detail::concurrency::__gthread_rwlock_t _M_rwlock;
};

} // namespace __shared_mutex_detail

// ---------------------------------------------------------------------------
// shared_timed_mutex（C++14）
// ---------------------------------------------------------------------------
class shared_timed_mutex
  : private __shared_mutex_detail::__shared_mutex_pthread
{
  typedef __shared_mutex_detail::__shared_mutex_pthread _Base;

  // 与 GCC 6.4 原文一致：超时用 system_clock（pthread_rwlock_timed* 是
  // CLOCK_REALTIME 绝对时间），因此**不依赖** chrono::steady_clock。
  typedef chrono::system_clock __clock_t;

public:
  shared_timed_mutex() throw() { }
  ~shared_timed_mutex() throw() { }

  // 独占所有权
  void
  lock()
  { _Base::lock(); }

  bool
  try_lock()
  { return _Base::try_lock(); }

  void
  unlock()
  { _Base::unlock(); }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  { return try_lock_until(__clock_t::now() + __rel_time); }

  // 共享所有权
  void
  lock_shared()
  { _Base::lock_shared(); }

  bool
  try_lock_shared()
  { return _Base::try_lock_shared(); }

  void
  unlock_shared()
  { _Base::unlock_shared(); }

  template <typename _Rep, typename _Period>
  bool
  try_lock_shared_for(const chrono::duration<_Rep, _Period> &__rel_time)
  { return try_lock_shared_until(__clock_t::now() + __rel_time); }

  // 同 __clock_t 的绝对时刻重载（GCC 原文：先换算到 system_clock 秒+纳秒）
  template <typename _Duration>
  bool
  try_lock_until(const chrono::time_point<__clock_t, _Duration> &__atime)
  { return _M_timed_wr_(__atime); }

  template <typename _Duration>
  bool
  try_lock_shared_until(const chrono::time_point<__clock_t, _Duration> &__atime)
  { return _M_timed_rd_(__atime); }

  // DR 887：任意时钟 → 同步到 __clock_t 后再试（GCC 原文同形）。
  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__abs_time)
  {
    const typename _Clock::time_point __c_entry = _Clock::now();
    const __clock_t::time_point __s_entry = __clock_t::now();
    return try_lock_until(__s_entry + (__abs_time - __c_entry));
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_shared_until(const chrono::time_point<_Clock, _Duration> &__abs_time)
  {
    const typename _Clock::time_point __c_entry = _Clock::now();
    const __clock_t::time_point __s_entry = __clock_t::now();
    return try_lock_shared_until(__s_entry + (__abs_time - __c_entry));
  }

private:
  // GCC: = delete → C++98 私有未定义
  shared_timed_mutex(const shared_timed_mutex &);
  shared_timed_mutex &operator=(const shared_timed_mutex &);

  // 绝对时刻换算（GCC 原文用 auto）：秒部分 time_point_cast<seconds>，
  // 纳秒余数 duration_cast<nanoseconds>。
  template <typename _Duration>
  static void
  _M_split_atime(const chrono::time_point<__clock_t, _Duration> &__atime,
                 chrono::seconds &__s, chrono::nanoseconds &__ns)
  {
    typedef chrono::time_point<__clock_t, chrono::seconds> __seconds_point;
    __seconds_point __sp = chrono::time_point_cast<chrono::seconds>(__atime);
    __s = __sp.time_since_epoch();
    __ns = chrono::duration_cast<chrono::nanoseconds>(__atime - __sp);
  }

  template <typename _Duration>
  bool
  _M_timed_wr_(const chrono::time_point<__clock_t, _Duration> &__atime)
  {
    chrono::seconds __s;
    chrono::nanoseconds __ns;
    _M_split_atime(__atime, __s, __ns);
#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_WIN32)
    // 单线程退化后端：无并发 → 读写锁恒可获得；超时接口立即成功（语义诚实）。
    (void)__s;
    (void)__ns;
    lock();
    return true;
#elif CXX14_GTHREAD_HAS_RWLOCK_TIMED
    detail::concurrency::__gthread_time_t __ts;
    __ts.tv_sec = static_cast< ::std::time_t>(__s.count());
    __ts.tv_nsec = static_cast<long>(__ns.count());
    return _Base::_M_timed_wrlock(__ts);
#else
    return _M_poll_wr_(__s, __ns);
#endif
  }

  template <typename _Duration>
  bool
  _M_timed_rd_(const chrono::time_point<__clock_t, _Duration> &__atime)
  {
    chrono::seconds __s;
    chrono::nanoseconds __ns;
    _M_split_atime(__atime, __s, __ns);
#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_WIN32)
    (void)__s;
    (void)__ns;
    lock_shared();
    return true;
#elif CXX14_GTHREAD_HAS_RWLOCK_TIMED
    detail::concurrency::__gthread_time_t __ts;
    __ts.tv_sec = static_cast< ::std::time_t>(__s.count());
    __ts.tv_nsec = static_cast<long>(__ns.count());
    return _Base::_M_timed_rdlock(__ts);
#else
    return _M_poll_rd_(__s, __ns);
#endif
  }

#if (defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)) \
    && !CXX14_GTHREAD_HAS_RWLOCK_TIMED
  // 无 timed rwlock 的 pthread 平台退化：trylock + 让出 CPU，轮询到截止时间
  // （B 边界：不保证精确阻塞，仅保证不早于截止时间放弃）。
  static chrono::nanoseconds
  _M_deadline(chrono::seconds __s, chrono::nanoseconds __ns)
  {
    typedef chrono::nanoseconds::rep __rep;
    return chrono::nanoseconds(static_cast<__rep>(
        static_cast<__rep>(__s.count()) * 1000000000 + __ns.count()));
  }

  bool
  _M_poll_wr_(chrono::seconds __s, chrono::nanoseconds __ns)
  {
    bool __ret = try_lock();
    while (!__ret)
      {
        if (__clock_t::now().time_since_epoch() >= _M_deadline(__s, __ns))
          return false;
        detail::concurrency::__gthread_yield();
        __ret = try_lock();
      }
    return true;
  }

  bool
  _M_poll_rd_(chrono::seconds __s, chrono::nanoseconds __ns)
  {
    bool __ret = try_lock_shared();
    while (!__ret)
      {
        if (__clock_t::now().time_since_epoch() >= _M_deadline(__s, __ns))
          return false;
        detail::concurrency::__gthread_yield();
        __ret = try_lock_shared();
      }
    return true;
  }
#endif
};

// ---------------------------------------------------------------------------
// shared_lock（C++14；基于 unique_lock 的 tag 移动载体形式）
//
// 写法对照 GCC 6.4 <shared_mutex> 的 shared_lock 模板；移动构造/赋值用本库
// move 模块（tag/rvalue），其余接口逐条保留。
// ---------------------------------------------------------------------------
template <typename _Mutex>
class shared_lock
{
public:
  typedef _Mutex mutex_type;

  shared_lock() throw()
    : _M_pm(0), _M_owns(false)
  { }

  explicit
  shared_lock(mutex_type &__m)
    : _M_pm(&__m), _M_owns(true)
  { __m.lock_shared(); }

  shared_lock(mutex_type &__m, defer_lock_t) throw()
    : _M_pm(&__m), _M_owns(false)
  { }

  shared_lock(mutex_type &__m, try_to_lock_t)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared())
  { }

  shared_lock(mutex_type &__m, adopt_lock_t)
    : _M_pm(&__m), _M_owns(true)
  { }

  template <typename _Clock, typename _Duration>
  shared_lock(mutex_type &__m,
              const chrono::time_point<_Clock, _Duration> &__abs_time)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared_until(__abs_time))
  { }

  template <typename _Rep, typename _Period>
  shared_lock(mutex_type &__m,
              const chrono::duration<_Rep, _Period> &__rel_time)
    : _M_pm(&__m), _M_owns(__m.try_lock_shared_for(__rel_time))
  { }

  ~shared_lock()
  {
    if (_M_owns)
      _M_pm->unlock_shared();
  }

  // C++14 shared_lock(shared_lock&&) → tag 载体（O(1) 接管）。
  shared_lock(const cxx14::tag<shared_lock> &__sl) throw()
    : _M_pm(__sl.get()._M_pm), _M_owns(__sl.get()._M_owns)
  {
    __sl.get()._M_pm = 0;
    __sl.get()._M_owns = false;
  }

  // C++14 shared_lock& operator=(shared_lock&&) → tag 载体。
  shared_lock &
  operator=(const cxx14::tag<shared_lock> &__sl) throw()
  {
    if (_M_owns)
      unlock();

    shared_lock __tmp(__sl);
    swap(__tmp);

    __sl.get()._M_pm = 0;
    __sl.get()._M_owns = false;
    return *this;
  }

  shared_lock &
  operator=(cxx14::rvalue<shared_lock> __sl) throw()
  { return *this = __sl.get(); }

  void
  lock()
  {
    _M_lockable();
    _M_pm->lock_shared();
    _M_owns = true;
  }

  bool
  try_lock()
  {
    _M_lockable();
    return _M_owns = _M_pm->try_lock_shared();
  }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    _M_lockable();
    return _M_owns = _M_pm->try_lock_shared_for(__rel_time);
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__abs_time)
  {
    _M_lockable();
    return _M_owns = _M_pm->try_lock_shared_until(__abs_time);
  }

  void
  unlock()
  {
    if (!_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    _M_pm->unlock_shared();
    _M_owns = false;
  }

  void
  swap(shared_lock &__u) throw()
  {
    mutex_type *__tmp_pm = _M_pm;
    _M_pm = __u._M_pm;
    __u._M_pm = __tmp_pm;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() throw()
  {
    mutex_type *__ret = _M_pm;
    _M_pm = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const throw()
  { return _M_owns; }

  // C++11 explicit operator bool → C++98 安全 bool（与 unique_lock 同形）。
  typedef void (shared_lock::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_owns ? &shared_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const throw()
  { return _M_pm; }

private:
  void
  _M_lockable() const
  {
    if (_M_pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
  }

  mutex_type *_M_pm;
  bool _M_owns;

  // GCC: shared_lock(const shared_lock&) = delete;（C++98 私有声明）
  shared_lock(const shared_lock &);
};

/// Swap overload for shared_lock objects（GCC 原文同形）。
template <typename _Mutex>
inline void
swap(shared_lock<_Mutex> &__x, shared_lock<_Mutex> &__y) throw()
{ __x.swap(__y); }

} // namespace cxx14

#endif // _CXX14_CONCURRENCY_SHARED_MUTEX_HPP
