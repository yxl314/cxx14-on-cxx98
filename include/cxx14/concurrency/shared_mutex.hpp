// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <shared_mutex>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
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
// -*- C++ -*-
// cxx14/concurrency/shared_mutex.hpp —— <shared_mutex>（C++14 新增头）的 C++98 改造版
//
// 来源（GCC 6.4 libstdc++，只读参考）：third_party/gcc-6.4/include/c++/6/shared_mutex
// —— 保留 __shared_mutex_pthread（pthread_rwlock 实现）/shared_timed_mutex/
// shared_lock 的类名、成员名与控制流，只做 C++98 词汇替换。
//
// 公开面（B 类，需读写锁原语；docs/cxx14差分-04-并发套件.md §7）：shared_timed_mutex、
// shared_lock<_Mutex> 与 swap(shared_lock&, shared_lock&)；C++17 的 shared_mutex
// （无超时版）按「C++17 及以后排除」口径**不提供**；无读写锁原语的平台不伪造 ——
// 单线程退化后端（CXX14_GTHREAD_SINGLE）下所有加锁恒成功、超时立即成功（语义诚实）。
//
// C++98 词汇替换（与 mutex.hpp/condition_variable.hpp 同口径）：namespace std→cxx14；
// noexcept→CXX14_DETAIL_NOEXCEPT；constexpr 删除；`= delete`→私有未声明定义；nullptr→0；移动用
// move 模块的 tag 载体（O(1) 接管）；`std::swap`→逐成员临时变量交换；平台原语收在
// detail/concurrency/gthread.hpp 的 __gthread_rwlock_*/native_rwlock_*（公共头不直接
// 写平台 API，红线 §12-6）；超时接口用 cxx14::chrono 表达——try_lock_for/
// try_lock_shared_for 用 steady 语义（无单调时钟后端诚实降级 system_clock），
// try_lock_until 按传入 Clock 计算，时间点→后端绝对值的换算统一在
// concurrency_backend.hpp 的唯一入口 to_backend_abs_ns()。
//
// B 边界（必须知道的平台前提）：
//   1) pthread 后端（el6/MinGW winpthreads 等）用 pthread_rwlock_t；Win32 后端
//      （MSVC，CXX14_GTHREAD_WIN32）用 CRITICAL_SECTION + CONDITION_VARIABLE + 计数
//      自实现（写者优先）；单线程退化后端（CXX14_GTHREAD_SINGLE）编译通过，但
//      加锁/解锁是无并发语义的空操作；
//   2) **系统时间被调整时超时长度会偏离请求值**（B 类边界，与 std::timed_mutex
//      的 CLOCK_REALTIME 前提相同）；
//   3) 无 pthread_rwlock_timed* 的平台（CXX14_GTHREAD_HAS_RWLOCK_TIMED==0）退化为
//      trylock + 让出 CPU 轮询到截止时间（不保证精确阻塞）；
//   4) 公平性由平台 rwlock 决定（pthread 默认实现可能读者饿死写者），标准不要求。
#ifndef CXX14_CONCURRENCY_SHARED_MUTEX_HPP
#define CXX14_CONCURRENCY_SHARED_MUTEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <cerrno>

/* 读写锁原语统一经 detail/concurrency/gthread.hpp 的 __gthread_rwlock_*（三套 OS
 * 后端都提供），带超时的差异（真实 timed rwlock / 无 timed 平台的轮询回退 / SINGLE
 * 单线程即刻成功）统一走 concurrency_backend.hpp 的胶水。本头不包含系统头、不写
 * 平台能力 #if，故不需要运行期/预处理能力守卫。 */
#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/concurrency/mutex.hpp>

namespace cxx14
{

namespace __shared_mutex_detail
{

// __shared_mutex_pthread（GCC 6.4 <shared_mutex> 的 pthread_rwlock 实现）
//
// GCC 原文直接调 pthread_rwlock_*；本库按「平台原语集中在 gthread.hpp」纪律改调
// detail::concurrency::native_rwlock_*（语义/控制流逐条对照）。
class __shared_mutex_pthread
{
public:
  __shared_mutex_pthread()
  {
    int __ret = detail::concurrency::native_rwlock_init(&_M_rwlock);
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
    detail::concurrency::native_rwlock_destroy(&_M_rwlock);
  }

  void
  lock()
  {
    int __ret = detail::concurrency::native_rwlock_wrlock(&_M_rwlock);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    // 其它错误（EINVAL）不处理
  }

  bool
  try_lock()
  {
    int __ret = detail::concurrency::native_rwlock_trywrlock(&_M_rwlock);
    if (__ret == EBUSY)
      return false;
    return true;
  }

  void
  unlock()
  {
    detail::concurrency::native_rwlock_unlock(&_M_rwlock);
  }

  // ---- 共享（读者）所有权 ----

  void
  lock_shared()
  {
    int __ret;
    // 读锁数超过 POSIX 实现上限（EAGAIN）时重试；标准允许忙等。
    do
      __ret = detail::concurrency::native_rwlock_rdlock(&_M_rwlock);
    while (__ret == EAGAIN);
    if (__ret == EDEADLK)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    // 其它错误（EINVAL）不处理
  }

  bool
  try_lock_shared()
  {
    int __ret = detail::concurrency::native_rwlock_tryrdlock(&_M_rwlock);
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
  // ---- 带超时的读写锁（输入 chrono::time_point，任意 Clock）----
  // 真实 timed rwlock（POSIX/Win32）、无 timed rwlock 平台的轮询回退、SINGLE 单线程
  // 即刻成功，全部由 current_concurrency_backend 按后端兑现；时间点→后端绝对时间的
  // 换算在胶水的唯一入口 to_backend_abs_ns()。返回 true = 取得，false = 超时等失败。
  template <typename _Clock, typename _Duration>
  bool
  _M_timed_wrlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      rwlock_timedwrlock_until(&_M_rwlock, __atime);
  }

  template <typename _Clock, typename _Duration>
  bool
  _M_timed_rdlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      rwlock_timedrdlock_until(&_M_rwlock, __atime);
  }

private:
  // GCC: = delete → C++98 私有未定义
  __shared_mutex_pthread(const __shared_mutex_pthread &);
  __shared_mutex_pthread &operator=(const __shared_mutex_pthread &);

  detail::concurrency::native_rwlock_t _M_rwlock;
};

} // namespace __shared_mutex_detail

// shared_timed_mutex（C++14）
class shared_timed_mutex
  : private __shared_mutex_detail::__shared_mutex_pthread
{
  typedef __shared_mutex_detail::__shared_mutex_pthread _Base;

  // 相对超时基准——优先单调时钟（steady 语义）；无单调时钟后端（SINGLE 诚实
  // 降级）退 system_clock 墙钟（B 边界，与 thread.hpp 同口径）。
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock __wait_for_clock_t;
#else
  typedef chrono::system_clock __wait_for_clock_t;
#endif

public:
  shared_timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~shared_timed_mutex() CXX14_DETAIL_NOEXCEPT { }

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

  // 相对量经胶水饱和/钳制后折成绝对时刻：极值相对时长不会在 now()+rel 处
  // int64 溢出而立即返回失败。
  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    return try_lock_until(detail::concurrency::native_backend::
			      to_backend_deadline_from_now<__wait_for_clock_t>(
				  __rel_time));
  }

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
  {
    return try_lock_shared_until(
	detail::concurrency::native_backend::
	  to_backend_deadline_from_now<__wait_for_clock_t>(__rel_time));
  }

  // try_lock_until / try_lock_shared_until 按**传入 Clock**计算；时间点直接交给
  // 胶水唯一换算入口。
  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return _Base::_M_timed_wrlock(__atime); }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_shared_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return _Base::_M_timed_rdlock(__atime); }

private:
  // GCC: = delete → C++98 私有未定义
  shared_timed_mutex(const shared_timed_mutex &);
  shared_timed_mutex &operator=(const shared_timed_mutex &);
};

// shared_lock（C++14；基于 unique_lock 的 tag 移动载体形式）
//
// 写法对照 GCC 6.4 <shared_mutex> 的 shared_lock 模板；移动构造/赋值用本库
// move 模块（tag/rvalue），其余接口逐条保留。
template <typename _Mutex>
class shared_lock
{
public:
  typedef _Mutex mutex_type;

  shared_lock() CXX14_DETAIL_NOEXCEPT
    : _M_pm(0), _M_owns(false)
  { }

  explicit
  shared_lock(mutex_type &__m)
    : _M_pm(&__m), _M_owns(true)
  { __m.lock_shared(); }

  shared_lock(mutex_type &__m, defer_lock_t) CXX14_DETAIL_NOEXCEPT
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
    // R23：`_M_owns` 为真蕴含 `_M_pm` 非空（各构造函数的建立不变式），但
    // GCC 15 在 -O3 的早期内联 + 值域传播下不认这个跨成员不变式，会对
    // `_M_pm->unlock_shared()` 报 -Wnonnull（见下方各成员函数的显式守卫）。
    if (_M_owns && _M_pm != 0)
      _M_pm->unlock_shared();
  }

  // C++14 shared_lock(shared_lock&&) → tag 载体（O(1) 接管）。
  shared_lock(const cxx14::tag<shared_lock> &__sl) CXX14_DETAIL_NOEXCEPT
    : _M_pm(__sl.get()._M_pm), _M_owns(__sl.get()._M_owns)
  {
    __sl.get()._M_pm = 0;
    __sl.get()._M_owns = false;
  }

  // C++14 shared_lock& operator=(shared_lock&&) → tag 载体。
  shared_lock &
  operator=(const cxx14::tag<shared_lock> &__sl) CXX14_DETAIL_NOEXCEPT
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
  operator=(cxx14::rvalue<shared_lock> __sl) CXX14_DETAIL_NOEXCEPT
  { return *this = __sl.get(); }

  void
  lock()
  {
    _M_lockable();
    // R23：`_M_lockable()` 已保证 `_M_pm` 非空，但 GCC 15 的 -O3 早期内联
    // 会把默认构造的 `_M_pm == 0` 传播进被调者并报 -Wnonnull 假阳性（`goto`
    // 型 EXPECT_THROW 展开下必现）。在**调用点**再显式判空：语义上不可达，
    // 仅把「非空」这一不变式摆在本函数内，使告警消失。
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    __pm->lock_shared();
    _M_owns = true;
  }

  bool
  try_lock()
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared();
  }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rel_time)
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared_for(__rel_time);
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__abs_time)
  {
    _M_lockable();
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::operation_not_permitted));
    return _M_owns = __pm->try_lock_shared_until(__abs_time);
  }

  void
  unlock()
  {
    if (!_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    mutex_type *__pm = _M_pm;
    if (__pm == 0)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    __pm->unlock_shared();
    _M_owns = false;
  }

  void
  swap(shared_lock &__u) CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__tmp_pm = _M_pm;
    _M_pm = __u._M_pm;
    __u._M_pm = __tmp_pm;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__ret = _M_pm;
    _M_pm = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns; }

  // C++11 explicit operator bool → C++98 安全 bool（与 unique_lock 同形）。
  typedef void (shared_lock::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns ? &shared_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const CXX14_DETAIL_NOEXCEPT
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
  // GCC: shared_lock& operator=(const shared_lock&) = delete;（C++98 私有声明）
  shared_lock &operator=(const shared_lock &);
};

/// Swap overload for shared_lock objects（GCC 原文同形）。
template <typename _Mutex>
inline void
swap(shared_lock<_Mutex> &__x, shared_lock<_Mutex> &__y) CXX14_DETAIL_NOEXCEPT
{ __x.swap(__y); }

} // namespace cxx14

#endif // CXX14_CONCURRENCY_SHARED_MUTEX_HPP
