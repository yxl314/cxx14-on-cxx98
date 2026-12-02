// -*- C++ -*-
// <mutex> —— mutex / recursive_mutex / timed_mutex / recursive_timed_mutex /
// lock_guard / unique_lock / once_flag / call_once / lock / try_lock。
//
// 参考源（只读，GCC 6.4 libstdc++ **C++14 分支**）：
//   src/third_party/gcc-6.4/include/c++/6/mutex（633 行）
//   src/third_party/gcc-6.4/include/c++/6/bits/std_mutex.h（373 行）
//
// 改造口径（docs/cxx14差分-02-STL.md §0）：
//   * 保留 `__mutex_base`/`__recursive_mutex_base`/`__timed_mutex_impl`/
//     `mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/
//     `lock_guard`/`unique_lock`/`once_flag`/`call_once`/`lock`/`try_lock`
//     的类名、成员名、注释、语句顺序与异常结构；
//   * C++11 词汇 C++98 化：`noexcept`→`throw()`、`constexpr` 删除、
//     `= delete`→私有声明、`explicit operator bool`→安全 bool、`auto`→显式类型、
//     `using`→`typedef`、`nullptr`→0；
//   * 右值/移动 → 本库 move 模块：`unique_lock(unique_lock&&)`→
//     `unique_lock(const cxx14::tag<unique_lock>&)`（O(1) 接管），移动赋值同；
//   * 变参 `lock(...)`/`try_lock(...)`/`call_once` → 0~8 元定长重载
//     （`call_once` 用 0~8 元 callable+args）；
//   * 错误路径 → `cxx14::__throw_system_error(int)`（error 模块）；
//   * 超时 → `cxx14::chrono`（steady_clock + duration_cast，对齐 GCC C++14
//     的 `__timed_mutex_impl`），底层 `__gthread_*` 来自
//     detail/concurrency/gthread.hpp（T1，只读使用）；
//   * 后端：pthread（el6 / MinGW winpthreads）。
//
// B 边界（平台层与时钟前提，docs/cxx14兼容说明.md §10、模拟-04 §2）：
//   * 平台层：mutex 族经 detail/concurrency/gthread.hpp（pthread 后端；本头
//     不直接写平台 API）。无 pthread 平台自动/强制走单线程退化后端
//     （CXX14_GTHREAD_SINGLE），全库可编译；该档 mutex/recursive_mutex/
//     lock_guard/unique_lock/lock()/try_lock()/call_once 均可用（加锁恒成功，
//     无并发能力，语义诚实）。
//   * 单线程后端（或 pthread 无 pthread_mutex_timedlock 的平台，
//     CXX14_GTHREAD_NO_TIMEDLOCK）**不提供** timed_mutex/recursive_timed_mutex：
//     无阻塞语义可兑现（无并发即无超时），提供即为语义谎言；使用即编译错误。
//   * 时钟前提：try_lock_for/try_lock_until 用 cxx14::chrono；有单调时钟用
//     steady_clock 计算相对超时，无单调时钟平台（CXX14_CHRONO_HAS_STEADY_
//     CLOCK==0）改用 system_clock 墙钟（B 边界：系统时间调整会影响超时长度）；
//     底层送给 pthread_mutex_timedlock 的是绝对 CLOCK_REALTIME 时间。
//
// 说明：T1 的 gthread 把 `__gthread_*` 放在 `cxx14::detail::concurrency` 命名
// 空间（避免与 libstdc++ 自带 bits/gthr 全局重名），故本文件所有调用都写
// 全限定名 `detail::concurrency::__gthread_xxx`；语义/控制流与 GCC 原文一致。

#ifndef _CXX14_CONCURRENCY_MUTEX_HPP
#define _CXX14_CONCURRENCY_MUTEX_HPP 1

#include <cstddef>
#include <ctime>
#include <exception>

/* 深度扫描 T3：平台探测先于系统头（无 pthread 平台走单线程退化，不包含
 * <pthread.h>；本头只在 pthread 后端直接使用 pthread_mutexattr_t 等）。 */
#include <cxx14/detail/platform.hpp>

#if CXX14_PLATFORM_HAS_PTHREAD
# include <pthread.h>
#endif

#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>

namespace cxx14
{

namespace __mutex_detail
{
// 递归 mutex 初始化：GCC bits/std_mutex.h 在 CXX14_GTHREAD_RECURSIVE_MUTEX_INIT
// 可用时用静态初始化，否则用 CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION。本库
// pthread 后端在 Linux 下只定义 CXX14_GTHREAD_RECURSIVE_MUTEX_INIT（无 init
// 函数），这里用 POSIX pthread_mutexattr_settype(PTHREAD_MUTEX_RECURSIVE)
// 完成等价初始化（GCC gthr-posix 的 init function 同一实现）。
inline int
__recursive_mutex_init(
    detail::concurrency::__gthread_recursive_mutex_t *__m)
{
#if !defined(CXX14_GTHREAD_PTHREAD) && !defined(CXX14_GTHREAD_WIN32)
  /* 单线程/无 pthread 后端：__gthread_recursive_mutex_t 是 int，无需初始化
   * （GCC gthr-single.h 语义；此处不能走上面的宏——单线程后端把
   * CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION 定义为 do{}while(0)，不能当表达式）。 */
  (void)__m;
  return 0;
#elif defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION)
  return CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION(__m);
#else
  pthread_mutexattr_t __attr;
  int __r = pthread_mutexattr_init(&__attr);
  if (!__r)
    __r = pthread_mutexattr_settype(&__attr, PTHREAD_MUTEX_RECURSIVE);
  if (!__r)
    __r = pthread_mutex_init(__m, &__attr);
  if (!__r)
    __r = pthread_mutexattr_destroy(&__attr);
  return __r;
#endif
}

inline void
__mutex_init(detail::concurrency::__gthread_mutex_t *__m)
{
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  // GCC: CXX14_GTHREAD_MUTEX_INIT_FUNCTION(&_M_mutex)（宏展开为未限定名，
  // 本库 gthread 在 detail::concurrency 命名空间，故显式全限定）。
  // 真实线程后端（pthread / Win32）都需要运行期初始化原生互斥量。
  detail::concurrency::__gthread_mutex_init_function(__m);
#else
  // 单线程/无 pthread 后端：__gthread_mutex_t 是 int，无需初始化
  // （GCC gthr-single.h 语义；该后端没有 __gthread_mutex_init_function）。
  (void)__m;
#endif
}

} // namespace __mutex_detail

// ---------------------------------------------------------------------------
// __mutex_base（GCC bits/std_mutex.h C++14 分支）
// ---------------------------------------------------------------------------
class __mutex_base
{
 protected:
  typedef detail::concurrency::__gthread_mutex_t __native_type;

  __native_type _M_mutex;

  __mutex_base() throw()
  {
    // XXX EAGAIN, ENOMEM, EPERM, EBUSY(may), EINVAL(may)
    __mutex_detail::__mutex_init(&_M_mutex);
  }

  ~__mutex_base() throw()
  { detail::concurrency::__gthread_mutex_destroy(&_M_mutex); }

 private:
  // GCC: __mutex_base(const __mutex_base&) = delete;
  __mutex_base(const __mutex_base &);
  __mutex_base &operator=(const __mutex_base &);
};

/// The standard mutex type.
class mutex : private __mutex_base
{
 public:
  typedef __native_type *native_handle_type;

  mutex() throw() { }
  ~mutex() throw() { }

  void
  lock()
  {
    int __e = detail::concurrency::__gthread_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() throw()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::__gthread_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EPERM
    detail::concurrency::__gthread_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  // GCC: mutex(const mutex&) = delete;
  mutex(const mutex &);
  mutex &operator=(const mutex &);
};

// ---------------------------------------------------------------------------
// __recursive_mutex_base（GCC <mutex> C++14 分支）
// ---------------------------------------------------------------------------
class __recursive_mutex_base
{
 protected:
  typedef detail::concurrency::__gthread_recursive_mutex_t __native_type;

  __native_type _M_mutex;

  __recursive_mutex_base()
  {
    // XXX EAGAIN, ENOMEM, EPERM, EBUSY(may), EINVAL(may)
    __mutex_detail::__recursive_mutex_init(&_M_mutex);
  }

  ~__recursive_mutex_base()
  { detail::concurrency::__gthread_recursive_mutex_destroy(&_M_mutex); }

 private:
  __recursive_mutex_base(const __recursive_mutex_base &);
  __recursive_mutex_base &operator=(const __recursive_mutex_base &);
};

/// The standard recursive mutex type.
class recursive_mutex : private __recursive_mutex_base
{
 public:
  typedef __native_type *native_handle_type;

  recursive_mutex() throw() { }
  ~recursive_mutex() throw() { }

  void
  lock()
  {
    int __e = detail::concurrency::__gthread_recursive_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() throw()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::__gthread_recursive_mutex_trylock(&_M_mutex);
  }

  void
  unlock()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    detail::concurrency::__gthread_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  recursive_mutex(const recursive_mutex &);
  recursive_mutex &operator=(const recursive_mutex &);
};

/* 深度扫描 T3：timed 类只在**本库真实线程后端**（pthread / Win32）可用——不能只看
 * CXX14_GTHREADS，因为 libstdc++ 自带的 bits/gthr.h 会在同 TU 里定义全局
 * CXX14_GTHREADS（即使本库选择了单线程后端）。 */
#if (defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)) \
    && !defined(CXX14_GTHREAD_NO_TIMEDLOCK)

// ---------------------------------------------------------------------------
// __timed_mutex_impl（GCC <mutex> C++14 分支的 timed 实现）
// ---------------------------------------------------------------------------
template <typename _Derived>
class __timed_mutex_impl
{
 protected:
  typedef chrono::high_resolution_clock __clock_t;

  template <typename _Rep, typename _Period>
  bool
  _M_try_lock_for(const chrono::duration<_Rep, _Period> &__rtime)
  {
    // B 边界（跨域 gate，chrono 诚实降级链）：无单调时钟平台不提供
    // steady_clock，相对超时退化为 system_clock 墙钟（系统时间调整会影响
    // 超时长度）；有单调时钟时与 GCC 6.4 原文一致。
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
    typedef chrono::steady_clock __steady_clock;
#else
    typedef chrono::system_clock __steady_clock;
#endif
    typedef typename __steady_clock::duration __steady_duration;
    __steady_duration __rt
      = chrono::duration_cast<__steady_duration>(__rtime);
    if (cxx14::ratio_greater<typename __steady_clock::period, _Period>::value)
      ++__rt;
    return _M_try_lock_until(__steady_clock::now() + __rt);
  }

  template <typename _Duration>
  bool
  _M_try_lock_until(const chrono::time_point<__clock_t, _Duration> &__atime)
  {
    typedef chrono::seconds __seconds;
    typedef chrono::nanoseconds __nanoseconds;
    typedef chrono::time_point<__clock_t, __seconds> __seconds_point;
    __seconds_point __s = chrono::time_point_cast<__seconds>(__atime);
    __nanoseconds __ns = chrono::duration_cast<__nanoseconds>(__atime - __s);

    detail::concurrency::__gthread_time_t __ts;
    __ts.tv_sec = static_cast< ::std::time_t>(__s.time_since_epoch().count());
    __ts.tv_nsec = static_cast<long>(__ns.count());

    return static_cast<_Derived *>(this)->_M_timedlock(__ts);
  }

  template <typename _Clock, typename _Duration>
  bool
  _M_try_lock_until(const chrono::time_point<_Clock, _Duration> &__atime)
  {
    typename _Clock::duration __rtime = __atime - _Clock::now();
    return _M_try_lock_until(__clock_t::now() + __rtime);
  }
};

/// The standard timed mutex type.
class timed_mutex
  : private __mutex_base, public __timed_mutex_impl<timed_mutex>
{
 public:
  typedef __native_type *native_handle_type;

  timed_mutex() throw() { }
  ~timed_mutex() throw() { }

  void
  lock()
  {
    int __e = detail::concurrency::__gthread_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() throw()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::__gthread_mutex_trylock(&_M_mutex);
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
    detail::concurrency::__gthread_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<timed_mutex>;

  bool
  _M_timedlock(const detail::concurrency::__gthread_time_t &__ts)
  {
    return !detail::concurrency::__gthread_mutex_timedlock(&_M_mutex, &__ts);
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

  recursive_timed_mutex() throw() { }
  ~recursive_timed_mutex() throw() { }

  void
  lock()
  {
    int __e = detail::concurrency::__gthread_recursive_mutex_lock(&_M_mutex);

    // EINVAL, EAGAIN, EBUSY, EINVAL, EDEADLK(may)
    if (__e)
      __throw_system_error(__e);
  }

  bool
  try_lock() throw()
  {
    // XXX EINVAL, EAGAIN, EBUSY
    return !detail::concurrency::__gthread_recursive_mutex_trylock(&_M_mutex);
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
    detail::concurrency::__gthread_recursive_mutex_unlock(&_M_mutex);
  }

  native_handle_type
  native_handle()
  { return &_M_mutex; }

 private:
  friend class __timed_mutex_impl<recursive_timed_mutex>;

  bool
  _M_timedlock(const detail::concurrency::__gthread_time_t &__ts)
  {
    return !detail::concurrency::__gthread_recursive_mutex_timedlock(&_M_mutex,
								      &__ts);
  }

  recursive_timed_mutex(const recursive_timed_mutex &);
  recursive_timed_mutex &operator=(const recursive_timed_mutex &);
};

#else // 单线程后端或 CXX14_GTHREAD_NO_TIMEDLOCK

// 单线程/无 timedlock 后端：不提供 timed_mutex（文档化边界）。
// 仍然给类型声明以便上层代码不因未定义类型而报错；接口只在 pthread 后端可用。

#endif

// ---------------------------------------------------------------------------
// lock tag 类型（GCC bits/std_mutex.h C++14 分支）
// ---------------------------------------------------------------------------
/// Do not acquire ownership of the mutex.
struct defer_lock_t
{
  explicit defer_lock_t() { }
};

/// Try to acquire ownership of the mutex without blocking.
struct try_to_lock_t
{
  explicit try_to_lock_t() { }
};

/// Assume the calling thread has already obtained mutex ownership
/// and manage it.
struct adopt_lock_t
{
  explicit adopt_lock_t() { }
};

/// Tag used to prevent a scoped lock from acquiring ownership of a mutex.
static const defer_lock_t defer_lock = defer_lock_t();

/// Tag used to prevent a scoped lock from blocking if a mutex is locked.
static const try_to_lock_t try_to_lock = try_to_lock_t();

/// Tag used to make a scoped lock take ownership of a locked mutex.
static const adopt_lock_t adopt_lock = adopt_lock_t();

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

  unique_lock() throw()
    : _M_device(0), _M_owns(false)
  { }

  explicit unique_lock(mutex_type &__m)
    : _M_device(&__m), _M_owns(false)
  {
    lock();
    _M_owns = true;
  }

  unique_lock(mutex_type &__m, defer_lock_t) throw()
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
  unique_lock(const cxx14::tag<unique_lock> &__u) throw()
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
  operator=(const cxx14::tag<unique_lock> &__u) throw()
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
  operator=(cxx14::rvalue<unique_lock> __u) throw()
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
  swap(unique_lock &__u) throw()
  {
    mutex_type *__tmp_device = _M_device;
    _M_device = __u._M_device;
    __u._M_device = __tmp_device;
    bool __tmp_owns = _M_owns;
    _M_owns = __u._M_owns;
    __u._M_owns = __tmp_owns;
  }

  mutex_type *
  release() throw()
  {
    mutex_type *__ret = _M_device;
    _M_device = 0;
    _M_owns = false;
    return __ret;
  }

  bool
  owns_lock() const throw()
  { return _M_owns; }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (unique_lock::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_owns ? &unique_lock::_Bool_dummy : 0; }

  mutex_type *
  mutex() const throw()
  { return _M_device; }

 private:
  mutex_type *_M_device;
  bool _M_owns; // XXX use atomic_bool

  // GCC: unique_lock(const unique_lock&) = delete;（C++98 私有声明）
  unique_lock(const unique_lock &);
};

/// Swap overload for unique_lock objects.
template <typename _Mutex>
inline void
swap(unique_lock<_Mutex> &__x, unique_lock<_Mutex> &__y) throw()
{ __x.swap(__y); }

// ---------------------------------------------------------------------------
// lock(...) / try_lock(...)：GCC <mutex> C++14 的分派算法（0~8 元定长重载）
// ---------------------------------------------------------------------------
// GCC 原文用 tuple<_Lock&...> + __try_lock_impl<_Idx> 递归；C++98 无变参，
// 这里按 2~8 元展开同一算法：依次 try_lock，失败/异常时回滚已持有锁。
// 返回 -1 表示全部成功，否则返回首个失败的下标（0-based）。
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// once_flag / call_once（GCC <mutex> C++14 分支）
// ---------------------------------------------------------------------------
#ifdef CXX14_GTHREADS
/// once_flag
struct once_flag
{
 public:
  typedef detail::concurrency::__gthread_mutex_t __native_type;
  // 实现细节：不使用 pthread_once——glibc 2.12 i386 上 callable 抛异常穿过
  // pthread_once 会把 once 控制字留在“进行中”，第二次调用永久死锁；而 C++14
  // 明确要求异常后重试。这里改为 mutex+cond 的三态机（0=未执行，1=执行中，
  // 2=已完成），异常时回滚到 0 并唤醒等待者，语义与标准一致且跨运行库可靠。
  __native_type _M_mutex;
  detail::concurrency::__gthread_cond_t _M_cond;
  int _M_state;

  once_flag() throw()
    : _M_state(0)
  {
    detail::concurrency::__gthread_mutex_init_function(&_M_mutex);
    detail::concurrency::__gthread_cond_init_function(&_M_cond);
  }

  ~once_flag()
  {
    detail::concurrency::__gthread_cond_destroy(&_M_cond);
    detail::concurrency::__gthread_mutex_destroy(&_M_mutex);
  }

  once_flag(const once_flag &);
  once_flag &operator=(const once_flag &);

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

struct _Callable_base
{
  virtual ~_Callable_base() { }
  virtual void _M_run() = 0;
};

inline void
_M_run(once_flag &__once, _Callable_base &__callable)
{
  detail::concurrency::__gthread_mutex_t *__m = &__once._M_mutex;
  detail::concurrency::__gthread_cond_t *__c = &__once._M_cond;

  detail::concurrency::__gthread_mutex_lock(__m);
  while (__once._M_state == 1)
    detail::concurrency::__gthread_cond_wait(__c, __m);
  if (__once._M_state == 2)
    {
      detail::concurrency::__gthread_mutex_unlock(__m);
      return;
    }
  __once._M_state = 1;
  detail::concurrency::__gthread_mutex_unlock(__m);

  try
    {
      __callable._M_run();
    }
  catch (...)
    {
      detail::concurrency::__gthread_mutex_lock(__m);
      __once._M_state = 0;      // 回滚，允许后续调用重试
      detail::concurrency::__gthread_cond_broadcast(__c);
      detail::concurrency::__gthread_mutex_unlock(__m);
      throw;
    }

  detail::concurrency::__gthread_mutex_lock(__m);
  __once._M_state = 2;
  detail::concurrency::__gthread_cond_broadcast(__c);
  detail::concurrency::__gthread_mutex_unlock(__m);
}

template <typename _Callable>
struct _Call0 : _Callable_base
{
  _Callable _M_f;
  explicit _Call0(const _Callable &__f) : _M_f(__f) { }
  virtual void _M_run() { _M_f(); }
};

template <typename _Callable, typename _A1>
struct _Call1 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _Call1(const _Callable &__f, _A1 &__a1) : _M_f(__f), _M_a1(__a1) { }
  virtual void _M_run() { _M_f(_M_a1); }
};

template <typename _Callable, typename _A1, typename _A2>
struct _Call2 : _Callable_base
{
  _Callable _M_f;
  _A1 &_M_a1;
  _A2 &_M_a2;
  _Call2(const _Callable &__f, _A1 &__a1, _A2 &__a2)
    : _M_f(__f), _M_a1(__a1), _M_a2(__a2) { }
  virtual void _M_run() { _M_f(_M_a1, _M_a2); }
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
  virtual void _M_run() { _M_f(_M_a1, _M_a2, _M_a3); }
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
  virtual void _M_run() { _M_f(_M_a1, _M_a2, _M_a3, _M_a4); }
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
  virtual void _M_run() { _M_f(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5); }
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
  virtual void _M_run()
  { _M_f(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6); }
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
  virtual void _M_run()
  { _M_f(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7); }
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
  virtual void _M_run()
  { _M_f(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7, _M_a8); }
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

#endif // CXX14_GTHREADS

} // namespace cxx14

#endif // _CXX14_CONCURRENCY_MUTEX_HPP
