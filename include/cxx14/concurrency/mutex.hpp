// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/std_mutex.h、<mutex>（third_party 只读参考），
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
// <mutex> —— mutex / recursive_mutex / timed_mutex / recursive_timed_mutex /
// lock_guard / unique_lock / once_flag / call_once / lock / try_lock。
//
// 参考源（只读，GCC 6.4 libstdc++ C++14 分支）：third_party/gcc-6.4 的
// <mutex> 与 bits/std_mutex.h；保留类名、成员名、语句顺序与异常结构。
// C++98 化：noexcept→CXX14_DETAIL_NOEXCEPT、constexpr→CXX14_DETAIL_CONSTEXPR
//（C++14 生效、C++98/C++11 为空）、=delete→私有声明、explicit
// operator bool→安全 bool、auto→显式类型、using→typedef、nullptr→0；
// 右值/移动 → cxx14::tag（O(1) 接管）；变参 lock/try_lock/call_once → 0~8 元
// 定长重载；错误路径 → cxx14::__throw_system_error；超时 → cxx14::chrono。
// C++14：mutex/once_flag 走静态初始化 + 平凡析构（对齐 GCC 6.4
// __GTHREAD_MUTEX_INIT/__GTHREAD_ONCE_INIT 路径），constexpr 默认构造使二者成为
// 字面类型；C++98/C++11 仍保留运行期 init/destroy（constexpr 为空）。
// B 边界：mutex 族经 detail/concurrency/gthread.hpp 与 concurrency_backend.hpp
// （P3 胶水）吸收后端差异；无 pthread 平台走单线程退化后端（CXX14_GTHREAD_SINGLE，
// 加锁恒成功、语义诚实）。timed 类型总是提供（C++14 公开面常驻），SINGLE 下
// 加锁/超时加锁即刻成功、不伪造超时。try_lock_for 按 steady 语义（无单调时钟
// 则诚实降级 system_clock），try_lock_until 按传入 Clock；后端 timed 原语按
// CLOCK_REALTIME 绝对时刻判定，等待期间系统时间调整会影响等待长度（与
// pthread timed* 同口径）。gthread 的 __gthread_* 在
// cxx14::detail::concurrency 命名空间，故本文件写全限定名。

#ifndef CXX14_CONCURRENCY_MUTEX_HPP
#define CXX14_CONCURRENCY_MUTEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <exception>

/* P3：平台差异收敛到 detail/concurrency/concurrency_backend.hpp（原生类型 +
 * 差异操作 + 能力常量），本头不再包含系统头、不再写平台能力分支。 */
#include <cxx14/concurrency/detail/native_ops_include.hpp>
// call_once 的 INVOKE 语义分发复用平台 support 层的
// detail::callable::_Invoke_discard（与 thread/future 同一 0~8 元调用框架），
// 模块不再自带第二份 arity 展开。
#include <cxx14/concurrency/detail/callable_invoke_include.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
/* BUG-TW-CONCURRENCY-002：call_once 的 INVOKE 语义（成员函数/成员数据指针）
 * 复用 functional 模块的 cxx14::invoke；is_member_pointer 来自 type_traits。 */
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{

/* P3：recursive/mutex 的初始化差异（POSIX 静态/函数式初始化、Win32 函数式、
 * SINGLE 无操作）已收进 detail::concurrency::native_backend，本头不再
 * 保留平台初始化助手。 */

// __mutex_base（GCC bits/std_mutex.h C++14 分支）
class __mutex_base
{
 protected:
  typedef detail::concurrency::native_backend::native_mutex_type
      __native_type;

  __native_type _M_mutex;

#if CXX14_TT_CXX14
  // C++14：静态初始化 + 平凡析构（对齐 GCC 6.4 __GTHREAD_MUTEX_INIT 路径）——
  // constexpr 默认构造使 mutex 成为字面类型；资源由静态初始化器提供，不调用
  // 运行期 mutex_init/mutex_destroy。
  CXX14_DETAIL_CONSTEXPR __mutex_base() CXX14_DETAIL_NOEXCEPT
    : _M_mutex(detail::concurrency::native_backend::mutex_init_value())
  { }

  ~__mutex_base() = default;
#else
  __mutex_base() CXX14_DETAIL_NOEXCEPT
  {
    // XXX EAGAIN, ENOMEM, EPERM, EBUSY(may), EINVAL(may)
    detail::concurrency::native_backend::mutex_init(&_M_mutex);
  }

  ~__mutex_base() CXX14_DETAIL_NOEXCEPT
  { detail::concurrency::native_backend::mutex_destroy(&_M_mutex); }
#endif

 private:
  // GCC 6.4 bits/std_mutex.h: `__mutex_base(const __mutex_base&) = delete;`
  // C++11+ 用 = delete（错误形态与 GCC 6.4 一致，且不破坏 trivially copyable
  // 语义：私有未定义声明会让 __mutex_base/mutex 的 is_trivially_copyable 假）；
  // C++98 无 = delete，保留私有未定义声明。
#if CXX14_TT_CXX11
  __mutex_base(const __mutex_base &) = delete;
  __mutex_base &operator=(const __mutex_base &) = delete;
#else
  __mutex_base(const __mutex_base &);
  __mutex_base &operator=(const __mutex_base &);
#endif
};

/// The standard mutex type.
class mutex : private __mutex_base
{
 public:
  typedef __native_type *native_handle_type;

#if CXX14_TT_CXX14
  // C++14：无显式析构 → 隐式平凡析构；constexpr 默认构造对齐 std::mutex。
  CXX14_DETAIL_CONSTEXPR mutex() CXX14_DETAIL_NOEXCEPT { }
#else
  mutex() CXX14_DETAIL_NOEXCEPT { }
  ~mutex() CXX14_DETAIL_NOEXCEPT { }
#endif

  void
  lock()
  {
    int __e = detail::concurrency::native_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::native_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EPERM
    detail::concurrency::native_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  // GCC 6.4 bits/std_mutex.h: `mutex(const mutex&) = delete;`（C++11+ 用
  // = delete；C++98 保留私有未定义声明）。
#if CXX14_TT_CXX11
  mutex(const mutex &) = delete;
  mutex &operator=(const mutex &) = delete;
#else
  mutex(const mutex &);
  mutex &operator=(const mutex &);
#endif
};

// __recursive_mutex_base（GCC <mutex> C++14 分支）
class __recursive_mutex_base
{
 protected:
  typedef detail::concurrency::native_backend::
      native_recursive_mutex_type __native_type;

  __native_type _M_mutex;

  __recursive_mutex_base()
  {
    // XXX EAGAIN, ENOMEM, EPERM, EBUSY(may), EINVAL(may)
    detail::concurrency::native_backend::recursive_mutex_init(
      &_M_mutex);
  }

  ~__recursive_mutex_base()
  {
    detail::concurrency::native_backend::recursive_mutex_destroy(
      &_M_mutex);
  }

 private:
  __recursive_mutex_base(const __recursive_mutex_base &);
  __recursive_mutex_base &operator=(const __recursive_mutex_base &);
};

/// The standard recursive mutex type.
class recursive_mutex : private __recursive_mutex_base
{
 public:
  typedef __native_type *native_handle_type;

  recursive_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~recursive_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_recursive_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::native_recursive_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    detail::concurrency::native_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  recursive_mutex(const recursive_mutex &);
  recursive_mutex &operator=(const recursive_mutex &);
};

/* timed 类型**常驻提供**（C++14 <mutex> 的公开面总是存在），平台差异由
 * detail::concurrency::native_backend 兑现：
 *   * POSIX/Win32：真实 timedlock（后端内部换算到各自的 pthread timedlock /
 *     相对毫秒等待）；
 *   * SINGLE：单线程无竞争 → 加锁即刻成功（语义诚实，不伪造超时）。
 * P1 时间口径：try_lock_for = steady 语义、try_lock_until = 传入 Clock 语义；
 * 本头只构造 chrono::time_point，绝对值换算统一在胶水 to_backend_abs_ns()。 */
// __timed_mutex_impl（GCC <mutex> C++14 分支的 timed 实现）
template <typename _Derived>
class __timed_mutex_impl
{
 protected:
  // P1：相对超时基准时钟——优先单调时钟（steady 语义）；当前 OS 后端没有单调
  // 时钟源（SINGLE 诚实降级）时退到 system_clock 墙钟，并在文档标注 B 边界。
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock __wait_for_clock_t;
#else
  typedef chrono::system_clock __wait_for_clock_t;
#endif

  template <typename _Rep, typename _Period>
  bool
  _M_try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  {
    // 相对超时按 steady 语义计算：deadline = 单调时钟 now() + 相对量；随后交给
    // 胶水换算成后端绝对时刻（唯一入口 to_backend_abs_ns）。相对量先在胶水内
    // 饱和为纳秒并钳到该时钟表示空间余量：极值相对时长（nanoseconds::max()、
    // 数百万小时）不再在 now()+rel 处 int64 溢出而立即返回超时。
    // 负/零相对量 = 只尝试一次（与 GCC 的 try_lock 语义一致，不白等）。
    const chrono::nanoseconds __rel
      = detail::concurrency::native_backend::to_backend_rel_ns(__rtime);
    if (__rel <= __rel.zero())
      return static_cast<_Derived *>(this)->_M_try_lock_once();
    return static_cast<_Derived *>(this)->_M_timedlock(
      detail::concurrency::native_backend::
	to_backend_deadline_from_now<__wait_for_clock_t>(__rel));
  }

  template <typename _Clock, typename _Duration>
  bool
  _M_try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    // try_lock_until 按**传入 Clock** 计算：直接把该时钟的时间点交给胶水，
    // 由其唯一换算入口按“atime - _Clock::now()”换到后端绝对时刻。
    return static_cast<_Derived *>(this)->_M_timedlock(__atime);
  }
};

/// The standard timed mutex type.
class timed_mutex
  : private __mutex_base, public __timed_mutex_impl<timed_mutex>
{
 public:
  typedef __native_type *native_handle_type;

  timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~timed_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::native_mutex_trylock(&_M_mutex);
  }

  template <class _Rep, class _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  { return this->_M_try_lock_for(__rtime); }

  template <class _Clock, class _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return this->_M_try_lock_until(__atime); }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    detail::concurrency::native_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<timed_mutex>;

  bool
  _M_try_lock_once()
  { return try_lock(); }

  template <typename _Clock, typename _Duration>
  bool
  _M_timedlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      mutex_timedlock_until(&_M_mutex, __atime);
  }

  timed_mutex(const timed_mutex &);
  timed_mutex &operator=(const timed_mutex &);
};

/// recursive_timed_mutex
class recursive_timed_mutex
  : private __recursive_mutex_base,
    public __timed_mutex_impl<recursive_timed_mutex>
{
 public:
  typedef __native_type *native_handle_type;

  recursive_timed_mutex() CXX14_DETAIL_NOEXCEPT { }
  ~recursive_timed_mutex() CXX14_DETAIL_NOEXCEPT { }

  void
  lock()
  {
    int __e = detail::concurrency::native_recursive_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() CXX14_DETAIL_NOEXCEPT
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::native_recursive_mutex_trylock(&_M_mutex);
  }

  template <class _Rep, class _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  { return this->_M_try_lock_for(__rtime); }

  template <class _Clock, class _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  { return this->_M_try_lock_until(__atime); }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    detail::concurrency::native_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<recursive_timed_mutex>;

  bool
  _M_try_lock_once()
  { return try_lock(); }

  template <typename _Clock, typename _Duration>
  bool
  _M_timedlock(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    return detail::concurrency::native_backend::
      recursive_mutex_timedlock_until(&_M_mutex, __atime);
  }

  recursive_timed_mutex(const recursive_timed_mutex &);
  recursive_timed_mutex &operator=(const recursive_timed_mutex &);
};

// lock tag 类型（GCC bits/std_mutex.h C++14 分支）
/// Do not acquire ownership of the mutex.
struct defer_lock_t
{
#if CXX14_TT_CXX11
  // GCC 6.4 bits/std_mutex.h: `explicit defer_lock_t() = default;`（平凡默认构造
  // → 标签为 trivially copyable/POD/literal，与 GCC 6.4 一致）。
  explicit defer_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR defer_lock_t() { }
#endif
};

/// Try to acquire ownership of the mutex without blocking.
struct try_to_lock_t
{
#if CXX14_TT_CXX11
  // GCC 6.4 bits/std_mutex.h: `explicit try_to_lock_t() = default;`（平凡默认构造
  // → 标签为 trivially copyable/POD/literal，与 GCC 6.4 一致）。
  explicit try_to_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR try_to_lock_t() { }
#endif
};

/// Assume the calling thread has already obtained mutex ownership
/// and manage it.
struct adopt_lock_t
{
#if CXX14_TT_CXX11
  // GCC 6.4 bits/std_mutex.h: `explicit adopt_lock_t() = default;`（平凡默认构造
  // → 标签为 trivially copyable/POD/literal，与 GCC 6.4 一致）。
  explicit adopt_lock_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR adopt_lock_t() { }
#endif
};

/// Tag used to prevent a scoped lock from acquiring ownership of a mutex.
static const CXX14_DETAIL_CONSTEXPR defer_lock_t defer_lock = defer_lock_t();

/// Tag used to prevent a scoped lock from blocking if a mutex is locked.
static const CXX14_DETAIL_CONSTEXPR try_to_lock_t try_to_lock = try_to_lock_t();

/// Tag used to make a scoped lock take ownership of a locked mutex.
static const CXX14_DETAIL_CONSTEXPR adopt_lock_t adopt_lock = adopt_lock_t();

/** @brief A simple scoped lock type.
 *
 * A lock_guard controls mutex ownership within a scope, releasing
 * ownership in the destructor.
 */
template <typename _Mutex>
class lock_guard
{
 public:
  typedef _Mutex mutex_type;

  explicit lock_guard(mutex_type &__m) : _M_device(__m)
  { _M_device.lock(); }

  lock_guard(mutex_type &__m, adopt_lock_t) : _M_device(__m)
  { } // calling thread owns mutex

  ~lock_guard()
  { _M_device.unlock(); }

 private:
  lock_guard(const lock_guard &);
  lock_guard &operator=(const lock_guard &);

  mutex_type &_M_device;
};

/** @brief A movable scoped lock type.
 *
 * A unique_lock controls mutex ownership within a scope. Ownership of the
 * mutex can be delayed until after construction and can be transferred
 * to another unique_lock by move construction or move assignment. If a
 * mutex lock is owned when the destructor runs ownership will be released.
 */
template <typename _Mutex>
class unique_lock
{
 public:
  typedef _Mutex mutex_type;

  unique_lock() CXX14_DETAIL_NOEXCEPT
    : _M_device(0), _M_owns(false)
  { }

  explicit unique_lock(mutex_type &__m)
    : _M_device(&__m), _M_owns(false)
  {
    lock();
    _M_owns = true;
  }

  unique_lock(mutex_type &__m, defer_lock_t) CXX14_DETAIL_NOEXCEPT
    : _M_device(&__m), _M_owns(false)
  { }

  unique_lock(mutex_type &__m, try_to_lock_t)
    : _M_device(&__m), _M_owns(_M_device->try_lock())
  { }

  unique_lock(mutex_type &__m, adopt_lock_t)
    : _M_device(&__m), _M_owns(true)
  {
    // XXX calling thread owns mutex
  }

  template <typename _Clock, typename _Duration>
  unique_lock(mutex_type &__m,
	      const chrono::time_point<_Clock, _Duration> &__atime)
    : _M_device(&__m),
      _M_owns(_M_device->try_lock_until(__atime))
  { }

  template <typename _Rep, typename _Period>
  unique_lock(mutex_type &__m,
	      const chrono::duration<_Rep, _Period> &__rtime)
    : _M_device(&__m),
      _M_owns(_M_device->try_lock_for(__rtime))
  { }

  // C++14 unique_lock(unique_lock&&) → tag 载体（O(1) 接管）。
  unique_lock(const cxx14::tag<unique_lock> &__u) CXX14_DETAIL_NOEXCEPT
    : _M_device(__u.get()._M_device), _M_owns(__u.get()._M_owns)
  {
    __u.get()._M_device = 0;
    __u.get()._M_owns = false;
  }

  ~unique_lock()
  {
    if (_M_owns)
      unlock();
  }

  // C++14 unique_lock& operator=(unique_lock&&) → tag 载体。
  unique_lock &
  operator=(const cxx14::tag<unique_lock> &__u) CXX14_DETAIL_NOEXCEPT
  {
    if (_M_owns)
      unlock();

    unique_lock __tmp(__u);
    swap(__tmp);

    __u.get()._M_device = 0;
    __u.get()._M_owns = false;
    return *this;
  }

  unique_lock &
  operator=(cxx14::rvalue<unique_lock> __u) CXX14_DETAIL_NOEXCEPT
  { return *this = __u.get(); }

  void
  lock()
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_device->lock();
	_M_owns = true;
      }
  }

  bool
  try_lock()
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock();
	return _M_owns;
      }
  }

  template <typename _Clock, typename _Duration>
  bool
  try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock_until(__atime);
	return _M_owns;
      }
  }

  template <typename _Rep, typename _Period>
  bool
  try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  {
    if (!_M_device)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_owns)
      __throw_system_error(int(errc::resource_deadlock_would_occur));
    else
      {
	_M_owns = _M_device->try_lock_for(__rtime);
	return _M_owns;
      }
  }

  void
  unlock()
  {
    if (!_M_owns)
      __throw_system_error(int(errc::operation_not_permitted));
    else if (_M_device)
      {
	_M_device->unlock();
	_M_owns = false;
      }
  }

  void
  swap(unique_lock &__u) CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__tmp_device = _M_device;
    _M_device = __u._M_device;
    __u._M_device = __tmp_device;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() CXX14_DETAIL_NOEXCEPT
  {
    mutex_type *__ret = _M_device;
    _M_device = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns; }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (unique_lock::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_owns ? &unique_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const CXX14_DETAIL_NOEXCEPT
  { return _M_device; }

 private:
  mutex_type *_M_device;
  bool _M_owns; // XXX use atomic_bool

  // GCC: unique_lock(const unique_lock&) = delete;（C++98 私有声明）
  unique_lock(const unique_lock &);
  // GCC: unique_lock& operator=(const unique_lock&) = delete;（C++98 私有声明）
  unique_lock &operator=(const unique_lock &);
};

/// Swap overload for unique_lock objects.
template <typename _Mutex>
inline void
swap(unique_lock<_Mutex> &__x, unique_lock<_Mutex> &__y) CXX14_DETAIL_NOEXCEPT
{ __x.swap(__y); }

// lock(...) / try_lock(...)：GCC <mutex> C++14 的分派算法（0~8 元定长重载）
// GCC 原文用 tuple<_Lock&...> + __try_lock_impl<_Idx> 递归；C++98 无变参，
// 这里按 2~8 元展开同一算法：依次 try_lock，失败/异常时回滚已持有锁。
// 返回 -1 表示全部成功，否则返回首个失败的下标（0-based）。
template <typename _Lock1, typename _Lock2>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6, typename _Lock7>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6, _Lock7 &__l7)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  if (!__l7.try_lock())
    {
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 6;
    }
  return -1;
}

template <typename _Lock1, typename _Lock2, typename _Lock3, typename _Lock4,
	  typename _Lock5, typename _Lock6, typename _Lock7, typename _Lock8>
inline int
try_lock(_Lock1 &__l1, _Lock2 &__l2, _Lock3 &__l3, _Lock4 &__l4,
	 _Lock5 &__l5, _Lock6 &__l6, _Lock7 &__l7, _Lock8 &__l8)
{
  if (!__l1.try_lock())
    return 0;
  if (!__l2.try_lock())
    {
      __l1.unlock();
      return 1;
    }
  if (!__l3.try_lock())
    {
      __l2.unlock();
      __l1.unlock();
      return 2;
    }
  if (!__l4.try_lock())
    {
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 3;
    }
  if (!__l5.try_lock())
    {
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 4;
    }
  if (!__l6.try_lock())
    {
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 5;
    }
  if (!__l7.try_lock())
    {
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 6;
    }
  if (!__l8.try_lock())
    {
      __l7.unlock();
      __l6.unlock();
      __l5.unlock();
      __l4.unlock();
      __l3.unlock();
      __l2.unlock();
      __l1.unlock();
      return 7;
    }
  return -1;
}

// lock(...)：GCC 原文 while(true){ unique_lock first(l1); try_lock(rest...);
// if (idx==-1){first.release(); return;} }。失败时 first 析构自动释放 l1。
template <typename _L1, typename _L2>
inline void
lock(_L1 &__l1, _L2 &__l2)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      if (__l2.try_lock())
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6, typename _L7>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6,
     _L7 &__l7)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6, __l7);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

template <typename _L1, typename _L2, typename _L3, typename _L4, typename _L5,
	  typename _L6, typename _L7, typename _L8>
inline void
lock(_L1 &__l1, _L2 &__l2, _L3 &__l3, _L4 &__l4, _L5 &__l5, _L6 &__l6,
     _L7 &__l7, _L8 &__l8)
{
  while (true)
    {
      unique_lock<_L1> __first(__l1);
      int __idx = try_lock(__l2, __l3, __l4, __l5, __l6, __l7, __l8);
      if (__idx == -1)
	{
	  __first.release();
	  return;
	}
    }
}

// once_flag / call_once（GCC <mutex> C++14 分支）
struct once_flag;

namespace __once_detail
{
/* call_once 的三态机实现（定义在本头 call_once 之前）需要访问 once_flag 的
 * 私有状态；此处前置声明，friend 关系在 once_flag 内声明（1.1.3 访问控制：
 * std::once_flag 内部数据为 private，本库此前把 _M_mutex/_M_cond/_M_state
 * 暴露在公开区，属于内部实现泄漏）。 */
struct _Callable_base;
inline void _M_run(once_flag &__once, _Callable_base &__callable);
} // namespace __once_detail

/// once_flag
struct once_flag
{
 private:
  typedef detail::concurrency::native_mutex_t __native_type;
  // 实现细节：不使用 pthread_once——glibc 2.12 i386 上 callable 抛异常穿过
  // pthread_once 会把 once 控制字留在“进行中”，第二次调用永久死锁；而 C++14
  // 明确要求异常后重试。这里改为 mutex+cond 的三态机（0=未执行，1=执行中，
  // 2=已完成），异常时回滚到 0 并唤醒等待者，语义与标准一致且跨运行库可靠。
  __native_type _M_mutex;
  detail::concurrency::native_cond_t _M_cond;
  int _M_state;

  // GCC 6.4 <mutex>: `once_flag(const once_flag&) = delete;`。C++11+ 用
  // = delete：错误形态与 GCC 6.4 一致，且 is_trivially_copyable 为真
  // （私有未定义声明会让 once_flag 的 is_trivially_copyable 假）。
  // C++98 无 = delete，保留私有未定义声明（BUG-TW-CONCURRENCY-001）。
#if CXX14_TT_CXX11
  once_flag(const once_flag &) = delete;
  once_flag &operator=(const once_flag &) = delete;
#else
  once_flag(const once_flag &);
  once_flag &operator=(const once_flag &);
#endif

 public:
#if CXX14_TT_CXX14
  // C++14：静态初始化 + 平凡析构（对齐 GCC 6.4 __GTHREAD_MUTEX_INIT/
  // __GTHREAD_ONCE_INIT 路径）；constexpr 默认构造使 once_flag 成为字面类型。
  CXX14_DETAIL_CONSTEXPR once_flag() CXX14_DETAIL_NOEXCEPT
    : _M_mutex(detail::concurrency::native_backend::mutex_init_value()),
      _M_cond(detail::concurrency::native_backend::cond_init_value()),
      _M_state(0)
  { }

  ~once_flag() = default;
#else
  once_flag() CXX14_DETAIL_NOEXCEPT
    : _M_state(0)
  {
    detail::concurrency::native_backend::mutex_init(&_M_mutex);
    detail::concurrency::native_backend::cond_init(&_M_cond);
  }

  ~once_flag()
  {
    detail::concurrency::native_backend::cond_destroy(&_M_cond);
    detail::concurrency::native_backend::mutex_destroy(&_M_mutex);
  }
#endif

  // 三态机实现是 call_once 的共享后端（非公开 API），需要访问私有状态。
  friend void __once_detail::_M_run(once_flag &__once,
                                    __once_detail::_Callable_base &__callable);

  template <typename _Callable>
  friend void call_once(once_flag &, _Callable);
  template <typename _Callable, typename _A1>
  friend void call_once(once_flag &, _Callable, _A1 &);
  template <typename _Callable, typename _A1, typename _A2>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6, typename _A7>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &, _A7 &);
  template <typename _Callable, typename _A1, typename _A2, typename _A3,
	    typename _A4, typename _A5, typename _A6, typename _A7,
	    typename _A8>
  friend void call_once(once_flag &, _Callable, _A1 &, _A2 &, _A3 &, _A4 &,
			_A5 &, _A6 &, _A7 &, _A8 &);
};

namespace __once_detail
{

// INVOKE 语义分发（BUG-TW-CONCURRENCY-002）：
// call_once 的 0~8 元「调用并丢弃结果」分派统一复用平台 support 层的
// detail::callable::_Invoke_discard（普通可调用体直接调用；成员函数/成员
// 数据指针走 cxx14::invoke 的 INVOKE 分派，支持对象/对象指针/reference_
// wrapper 等形态；非 void 返回值在语句上下文中丢弃）。原 mutex.hpp 自带
// 的 _Invoke_helper 与 support/callable_invoke.hpp 的 _Invoke_discard 是
// 同一 arity 框架的两份拷贝，已收敛为唯一实现，语义/重载决议不变。

struct _Callable_base
{
  // 1.1.7 审计：析构在 C++14 档隐式 noexcept(true)（与 GCC 6.4 虚基析构一致），
  // 不额外写 CXX14_DETAIL_NOEXCEPT；C++98 档无隐式异常规范，显式补 throw() 会
  // 偏离 GCC 6.4 的 C++98 形态，登记 B-6（见 docs/验证/1.1.7/concurrency.md）。
  virtual ~_Callable_base() { }
  virtual void _M_run() = 0;
};

inline void
_M_run(once_flag &__once, _Callable_base &__callable)
{
  detail::concurrency::native_mutex_t *__m = &__once._M_mutex;
  detail::concurrency::native_cond_t *__c = &__once._M_cond;

  detail::concurrency::native_mutex_lock(__m);
  while (__once._M_state == 1)
    detail::concurrency::native_cond_wait(__c, __m);
  if (__once._M_state == 2)
    {
      detail::concurrency::native_mutex_unlock(__m);
      return;
    }
  __once._M_state = 1;
  detail::concurrency::native_mutex_unlock(__m);

  try
    {
      __callable._M_run();
    }
  catch (...)
    {
      detail::concurrency::native_mutex_lock(__m);
      __once._M_state = 0;      // 回滚，允许后续调用重试
      detail::concurrency::native_cond_broadcast(__c);
      detail::concurrency::native_mutex_unlock(__m);
      throw;
    }

  detail::concurrency::native_mutex_lock(__m);
  __once._M_state = 2;
  detail::concurrency::native_cond_broadcast(__c);
  detail::concurrency::native_mutex_unlock(__m);
}

template <typename _Callable>
struct _Call0 : _Callable_base
{
  _Callable _M_f;
  explicit _Call0(const _Callable &__f) : _M_f(__f) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f); }
};

template <typename _Callable, typename _A1>
struct _Call1 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _Call1(const _Callable &__f, _A1 &__a1) : _M_f(__f), _M_a1(__a1) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1); }
};

template <typename _Callable, typename _A1, typename _A2>
struct _Call2 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _Call2(const _Callable &__f, _A1 &__a1, _A2 &__a2)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3>
struct _Call3 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _Call3(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
struct _Call4 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _Call4(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
struct _Call5 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _Call5(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
struct _Call6 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _Call6(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
struct _Call7 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _A7 &_M_a7;
  _Call7(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6, _A7 &__a7)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7); }
};

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7,
	  typename _A8>
struct _Call8 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _A3 &_M_a3;
  _A4 &_M_a4;
  _A5 &_M_a5;
  _A6 &_M_a6;
  _A7 &_M_a7;
  _A8 &_M_a8;
  _Call8(const _Callable &__f, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
	 _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
      _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  { detail::callable::_Invoke_discard<_Callable>::_M_call(_M_f, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7, _M_a8); }
};

} // namespace __once_detail

/// call_once（0~8 元定长重载）
template <typename _Callable>
inline void
call_once(once_flag &__once, _Callable __f)
{
  __once_detail::_Call0<_Callable> __callable(__f);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1)
{
  __once_detail::_Call1<_Callable, _A1> __callable(__f, __a1);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2)
{
  __once_detail::_Call2<_Callable, _A1, _A2> __callable(__f, __a1, __a2);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3)
{
  __once_detail::_Call3<_Callable, _A1, _A2, _A3> __callable(__f, __a1, __a2,
							     __a3);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4)
{
  __once_detail::_Call4<_Callable, _A1, _A2, _A3, _A4> __callable(
    __f, __a1, __a2, __a3, __a4);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5)
{
  __once_detail::_Call5<_Callable, _A1, _A2, _A3, _A4, _A5> __callable(
    __f, __a1, __a2, __a3, __a4, __a5);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6)
{
  __once_detail::_Call6<_Callable, _A1, _A2, _A3, _A4, _A5, _A6> __callable(
    __f, __a1, __a2, __a3, __a4, __a5, __a6);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6, _A7 &__a7)
{
  __once_detail::_Call7<_Callable, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7,
	  typename _A8>
inline void
call_once(once_flag &__once, _Callable __f, _A1 &__a1, _A2 &__a2, _A3 &__a3,
	  _A4 &__a4, _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
{
  __once_detail::_Call8<_Callable, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  __once_detail::_M_run(__once, __callable);
}

// [BUG-CONCURRENCY-002 修复] call_once 右值实参重载（const 左值引用版本）
//
// C++14 的 call_once(once_flag&, Callable&&, Args&&...) 完美转发实参，右值实参
// （字面量、&obj、this、t::ref(x) 等）合法。原实现的 0~8 元定长重载以非 const
// 左值引用 `_A1&` 收实参，导致上述合法调用编译失败。
//
// C++98 无法表达转发，这里补一组 `const _A1&` 重载：
//   * 非 const 左值实参 → 更特化的 `_A1&` 原重载优先（保持引用语义，无拷贝）；
//   * 右值 / 其余实参 → 本组重载，实参临时量在 call_once 完整表达式内有效，
//     `_CallN<_Callable, const _A1, ...>` 以 const 引用保存（无拷贝）；
//   * 与 C++14 的可观察差异：右值实参在 functor 形参为非 const 左值引用时
//     同样编译失败（C++14 亦然）；非 const 左值实参走原重载，行为不变。

template <typename _Callable, typename _A1>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1)
{
  __once_detail::_Call1<_Callable, const _A1>
    __callable(__f, __a1);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2)
{
  __once_detail::_Call2<_Callable, const _A1, const _A2>
    __callable(__f, __a1, __a2);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3)
{
  __once_detail::_Call3<_Callable, const _A1, const _A2, const _A3>
    __callable(__f, __a1, __a2, __a3);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4)
{
  __once_detail::_Call4<_Callable, const _A1, const _A2, const _A3, const _A4>
    __callable(__f, __a1, __a2, __a3, __a4);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  __once_detail::_Call5<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5>
    __callable(__f, __a1, __a2, __a3, __a4, __a5);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  __once_detail::_Call6<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
	  const _A7 &__a7)
{
  __once_detail::_Call7<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6, const _A7>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  __once_detail::_M_run(__once, __callable);
}

template <typename _Callable, typename _A1, typename _A2, typename _A3,
	  typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
inline void
call_once(once_flag &__once, _Callable __f, const _A1 &__a1, const _A2 &__a2,
	  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
	  const _A7 &__a7, const _A8 &__a8)
{
  __once_detail::_Call8<_Callable, const _A1, const _A2, const _A3, const _A4,
			const _A5, const _A6, const _A7, const _A8>
    __callable(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  __once_detail::_M_run(__once, __callable);
}

} // namespace cxx14

#endif // CXX14_CONCURRENCY_MUTEX_HPP
