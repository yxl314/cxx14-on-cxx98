// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
#define CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <exception>

#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cxx14/concurrency/mutex.hpp>

namespace cxx14
{

namespace __cv_detail
{

struct cv_status
{
  enum _enum { no_timeout, timeout };

  CXX14_DETAIL_CONSTEXPR cv_status() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR cv_status(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

inline void
__cond_init(detail::concurrency::native_cond_t *__cond)
{
  detail::concurrency::native_backend::cond_init(__cond);
}

inline void
__cond_destroy(detail::concurrency::native_cond_t *__cond)
{
  detail::concurrency::native_backend::cond_destroy(__cond);
}

}

typedef __cv_detail::cv_status cv_status;

class condition_variable
{
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
  typedef detail::concurrency::native_cond_t	__native_type;

  __native_type				_M_cond;

public:
  typedef __native_type* 		native_handle_type;

  condition_variable() CXX14_DETAIL_NOEXCEPT;
  ~condition_variable() CXX14_DETAIL_NOEXCEPT;

  void
  notify_one() CXX14_DETAIL_NOEXCEPT;

  void
  notify_all() CXX14_DETAIL_NOEXCEPT;

  void
  wait(unique_lock<mutex>& __lock) CXX14_DETAIL_NOEXCEPT;

  template<typename _Predicate>
    void
    wait(unique_lock<mutex>& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

  template<typename _Clock, typename _Duration>
    cv_status
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    { return __wait_until_impl(__lock, __atime); }

  template<typename _Clock, typename _Duration, typename _Predicate>
    bool
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime,
	       _Predicate __p)
    {
      while (!__p())
	if (wait_until(__lock, __atime) == cv_status::timeout)
	  return __p();
      return true;
    }

  template<typename _Rep, typename _Period>
    cv_status
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime));
    }

  template<typename _Rep, typename _Period, typename _Predicate>
    bool
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime,
	     _Predicate __p)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime), __p);
    }

  native_handle_type
  native_handle()
  { return &_M_cond; }

private:
  condition_variable(const condition_variable&);
  condition_variable& operator=(const condition_variable&);

  template<typename _Clock, typename _Duration>
    cv_status
    __wait_until_impl(unique_lock<mutex>& __lock,
		      const chrono::time_point<_Clock, _Duration>& __atime)
    {
      const bool __timed_out =
	detail::concurrency::native_backend::cond_timedwait_until(
	    &_M_cond, __lock.mutex()->native_handle(), __atime);

      if (__timed_out || !(_Clock::now() < __atime))
	return cv_status::timeout;
      return cv_status::no_timeout;
    }
};

inline
condition_variable::condition_variable() CXX14_DETAIL_NOEXCEPT
{
  __cv_detail::__cond_init(&_M_cond);
}

inline
condition_variable::~condition_variable() CXX14_DETAIL_NOEXCEPT
{
  __cv_detail::__cond_destroy(&_M_cond);
}

inline void
condition_variable::notify_one() CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_signal(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::notify_all() CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_broadcast(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::wait(unique_lock<mutex>& __lock) CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_wait(
    &_M_cond, __lock.mutex()->native_handle());
  if (__e)
    __throw_system_error(__e);
}

struct __at_thread_exit_elt
{
  __at_thread_exit_elt* _M_next;
  void (*_M_cb)(void*);
};

namespace __cv_detail
{

struct __cv_at_exit_arg : __at_thread_exit_elt
{
  condition_variable* _M_cond;
  unique_lock<mutex>* _M_lock;
};

inline void
__cv_at_exit_cb(void* __p)
{
  __cv_at_exit_arg* __a = static_cast<__cv_at_exit_arg*>(
    static_cast<__at_thread_exit_elt*>(__p));
  __a->_M_lock->unlock();
  __a->_M_cond->notify_all();
  delete __a->_M_lock;
}

inline void
__cv_at_exit_run(void* __p)
{
  __at_thread_exit_elt* __head = static_cast<__at_thread_exit_elt*>(__p);
  while (__head)
    {
      __at_thread_exit_elt* __next = __head->_M_next;
      __head->_M_cb(__head);
      delete static_cast<__cv_at_exit_arg*>(__head);
      __head = __next;
    }
}

inline detail::concurrency::native_once_t&
__cv_at_exit_once()
{
  static detail::concurrency::native_once_t __once
    = CXX14_GTHREAD_ONCE_INIT;
  return __once;
}

inline detail::concurrency::native_key_t&
__cv_at_exit_key_slot()
{
  static detail::concurrency::native_key_t __key;
  return __key;
}

inline void
__cv_at_exit_key_init()
{
  detail::concurrency::native_key_create(&__cv_at_exit_key_slot(),
					    &__cv_at_exit_run);
}

inline detail::concurrency::native_key_t
__cv_at_exit_key()
{
  detail::concurrency::native_once(&__cv_at_exit_once(),
				      &__cv_at_exit_key_init);
  return __cv_at_exit_key_slot();
}

inline void
__cv_at_exit_push(__cv_at_exit_arg* __a)
{
  detail::concurrency::native_key_t __key = __cv_at_exit_key();
  __a->_M_next = static_cast<__at_thread_exit_elt*>(
    detail::concurrency::native_getspecific(__key));
  __a->_M_cb = &__cv_at_exit_cb;
  detail::concurrency::native_setspecific(__key, static_cast<void*>(__a));
}

}

void
notify_all_at_thread_exit(condition_variable&, unique_lock<mutex>);

void
notify_all_at_thread_exit(condition_variable&,
			  const cxx14::tag<unique_lock<mutex> >&);

class condition_variable_any
{
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
  condition_variable			_M_cond;
  shared_ptr<mutex>			_M_mutex;

public:
  condition_variable_any() : _M_mutex(make_shared<mutex>()) { }
  ~condition_variable_any() { }

  void
  notify_one() CXX14_DETAIL_NOEXCEPT
  {
    lock_guard<mutex> __lock(*_M_mutex);
    _M_cond.notify_one();
  }

  void
  notify_all() CXX14_DETAIL_NOEXCEPT
  {
    lock_guard<mutex> __lock(*_M_mutex);
    _M_cond.notify_all();
  }

  template<typename _Lock>
    void
    wait(_Lock& __lock)
    {
      shared_ptr<mutex> __mutex = _M_mutex;
      unique_lock<mutex> __my_lock(*__mutex);
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      __lock.unlock();
      try
	{
	  _M_cond.wait(__my_lock2);
	}
      catch (...)
	{
	  __my_lock2.unlock();
	  try
	  { __lock.lock(); }
	  catch (...)
	  { }
	  throw;
	}
      __my_lock2.unlock();
      __lock.lock();
    }

  template<typename _Lock, typename _Predicate>
    void
    wait(_Lock& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

  template<typename _Lock, typename _Clock, typename _Duration>
    cv_status
    wait_until(_Lock& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    {
      shared_ptr<mutex> __mutex = _M_mutex;
      unique_lock<mutex> __my_lock(*__mutex);
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      __lock.unlock();
      cv_status __status;
      try
	{
	  __status = _M_cond.wait_until(__my_lock2, __atime);
	}
      catch (...)
	{
	  __my_lock2.unlock();
	  try
	  { __lock.lock(); }
	  catch (...)
	  { }
	  throw;
	}
      __my_lock2.unlock();
      __lock.lock();
      return __status;
    }

  template<typename _Lock, typename _Clock,
	   typename _Duration, typename _Predicate>
    bool
    wait_until(_Lock& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime,
	       _Predicate __p)
    {
      while (!__p())
	if (wait_until(__lock, __atime) == cv_status::timeout)
	  return __p();
      return true;
    }

  template<typename _Lock, typename _Rep, typename _Period>
    cv_status
    wait_for(_Lock& __lock, const chrono::duration<_Rep, _Period>& __rtime)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime));
    }

  template<typename _Lock, typename _Rep,
	   typename _Period, typename _Predicate>
    bool
    wait_for(_Lock& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime, _Predicate __p)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime), __p);
    }

private:
  condition_variable_any(const condition_variable_any&);
  condition_variable_any& operator=(const condition_variable_any&);
};

inline void
notify_all_at_thread_exit(condition_variable& __cond, unique_lock<mutex> __lk)
{
  if (detail::platform::current_concurrency_capabilities::
	has_native_at_thread_exit)
    {
      namespace __d = __cv_detail;
      __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
      __arg->_M_cond = &__cond;
      __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lk));
      __d::__cv_at_exit_push(__arg);
    }
  else
    {
      __lk.unlock();
      __cond.notify_all();
    }
}

inline void
notify_all_at_thread_exit(condition_variable& __cond,
			  const cxx14::tag<unique_lock<mutex> >& __lk)
{
  unique_lock<mutex> __lock(__lk);
  if (detail::platform::current_concurrency_capabilities::
	has_native_at_thread_exit)
    {
      namespace __d = __cv_detail;
      __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
      __arg->_M_cond = &__cond;
      __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lock));
      __d::__cv_at_exit_push(__arg);
    }
  else
    {
      __lock.unlock();
      __cond.notify_all();
    }
}

}

#endif
