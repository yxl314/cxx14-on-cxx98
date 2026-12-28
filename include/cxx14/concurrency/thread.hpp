// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <thread>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_CONCURRENCY_THREAD_HPP
#define CXX14_CONCURRENCY_THREAD_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cxx14/detail/platform/platform.hpp>

#if CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA
# pragma GCC system_header
#endif

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <time.h>

#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/concurrency/detail/callable_store_include.hpp>
#include <cxx14/concurrency/detail/callable_invoke_include.hpp>

# if CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA
#  pragma push_macro("noexcept")
#  define CXX14_THREAD_NOEXCEPT_MACRO_PUSHED 1
#  undef noexcept
# endif
# define noexcept CXX14_DETAIL_NOEXCEPT

namespace cxx14
{

  class thread
  {
  public:
    struct _State
    {
      virtual ~_State();
      virtual void _M_run() = 0;
    };

    typedef detail::concurrency::native_t			native_handle_type;

    class id
    {
      native_handle_type	_M_thread;

    public:
      id() noexcept : _M_thread() { }

      explicit
      id(native_handle_type __id) : _M_thread(__id) { }

    private:
      friend class thread;
      friend struct hash<thread::id>;

      friend bool
      operator==(thread::id __x, thread::id __y) noexcept
      {
	return __x._M_thread == __y._M_thread;
      }

      friend bool
      operator<(thread::id __x, thread::id __y) noexcept
      {
	return __x._M_thread < __y._M_thread;
      }
    };

  private:
    id				_M_id;

    thread(thread&);
    thread(const thread&);
    thread& operator=(const thread&);

  public:
    thread() noexcept : _M_id() { }

    template<typename _Callable>
      explicit
      thread(const cxx14::tag<_Callable>& __t)
      {
	typedef typename cxx14::detail::callable::_Bound_type0<_Callable>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t));
      }

    template<typename _Callable, typename _A0>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0)
      {
	typedef typename cxx14::detail::callable::_Bound_type1<_Callable, _A0>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0));
      }

    template<typename _Callable, typename _A0, typename _A1>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1)
      {
	typedef typename cxx14::detail::callable::_Bound_type2<_Callable, _A0, _A1>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2)
      {
	typedef typename cxx14::detail::callable::_Bound_type3<_Callable, _A0, _A1, _A2>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	typedef typename cxx14::detail::callable::_Bound_type4<_Callable, _A0, _A1, _A2, _A3>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
	typedef typename cxx14::detail::callable::_Bound_type5<_Callable, _A0, _A1, _A2, _A3, _A4>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	typedef typename cxx14::detail::callable::_Bound_type6<_Callable, _A0, _A1, _A2, _A3, _A4, _A5>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	typedef typename cxx14::detail::callable::_Bound_type7<_Callable, _A0, _A1, _A2, _A3, _A4, _A5, _A6>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6));
      }

    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
	typedef typename cxx14::detail::callable::_Bound_type8<_Callable, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::type _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }

    thread(const cxx14::tag<thread>& __t) noexcept
    { swap(__t.get()); }

    template<typename _Callable>
      explicit
      thread(const _Callable& __f)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f))); }

    template<typename _Callable, typename _A1>
      explicit
      thread(const _Callable& __f, const _A1& __a1)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1))); }

    template<typename _Callable, typename _A1, typename _A2>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2))); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2, __a3))); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2, __a3, __a4))); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2, __a3, __a4, __a5))); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5,
	     const _A6& __a6)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2, __a3, __a4, __a5,
				      __a6))); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5,
	     const _A6& __a6, const _A7& __a7)
      { _M_start_thread(_S_make_state_from(cxx14::detail::callable::_Make_bound(__f, __a1, __a2, __a3, __a4, __a5,
				      __a6, __a7))); }

    ~thread()
    {
      if (joinable())
	::std::terminate();
    }

    thread& operator=(const cxx14::tag<thread>& __t) noexcept
    {
      if (joinable())
	::std::terminate();
      swap(__t.get());
      return *this;
    }

    void
    swap(thread& __t) noexcept
    { ::std::swap(_M_id, __t._M_id); }

    bool
    joinable() const noexcept
    { return !(_M_id == id()); }

    void
    join();

    void
    detach();

    thread::id
    get_id() const noexcept
    { return _M_id; }

    native_handle_type
    native_handle()
    { return _M_id._M_thread; }

    static unsigned int
    hardware_concurrency() noexcept;

  private:
    template<typename _Bound>
      struct _State_impl : public _State
      {
	_Bound		_M_bound;

	explicit _State_impl(const _Bound& __bound_obj) : _M_bound(__bound_obj)
	{ }
	template<typename _Callable>
	explicit _State_impl(const cxx14::tag<_Callable>& __t) : _M_bound(__t)
	{ }

	template<typename _Callable, typename _A0>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0)
	    : _M_bound(__t, __a0)
	{ }

	template<typename _Callable, typename _A0, typename _A1>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1)
	    : _M_bound(__t, __a0, __a1)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2)
	    : _M_bound(__t, __a0, __a1, __a2)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2,
		 typename _A3>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2, const _A3& __a3)
	    : _M_bound(__t, __a0, __a1, __a2, __a3)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2,
		 typename _A3, typename _A4>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2, const _A3& __a3,
			     const _A4& __a4)
	    : _M_bound(__t, __a0, __a1, __a2, __a3, __a4)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2,
		 typename _A3, typename _A4, typename _A5>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2, const _A3& __a3,
			     const _A4& __a4, const _A5& __a5)
	    : _M_bound(__t, __a0, __a1, __a2, __a3, __a4, __a5)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2,
		 typename _A3, typename _A4, typename _A5, typename _A6>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2, const _A3& __a3,
			     const _A4& __a4, const _A5& __a5, const _A6& __a6)
	    : _M_bound(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
	{ }

	template<typename _Callable, typename _A0, typename _A1, typename _A2,
		 typename _A3, typename _A4, typename _A5, typename _A6,
		 typename _A7>
	explicit _State_impl(const cxx14::tag<_Callable>& __t, const _A0& __a0,
			     const _A1& __a1, const _A2& __a2, const _A3& __a3,
			     const _A4& __a4, const _A5& __a5, const _A6& __a6,
			     const _A7& __a7)
	    : _M_bound(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
	{ }

	void
	_M_run() CXX14_DETAIL_OVERRIDE { _M_bound._M_invoke(); }
      };

    template<typename _Bound>
      static _State*
      _S_make_state_from(const _Bound& __bound_obj)
      { return new _State_impl<_Bound>(__bound_obj); }

    void
    _M_start_thread(_State* __state);
  };

  inline void
  swap(thread& __x, thread& __y) noexcept
  { __x.swap(__y); }

  inline bool
  operator!=(thread::id __x, thread::id __y) noexcept
  { return !(__x == __y); }

  inline bool
  operator<=(thread::id __x, thread::id __y) noexcept
  { return !(__y < __x); }

  inline bool
  operator>(thread::id __x, thread::id __y) noexcept
  { return __y < __x; }

  inline bool
  operator>=(thread::id __x, thread::id __y) noexcept
  { return !(__x < __y); }

  template<>
    struct hash<thread::id>
    : public ::cxx14::container::__hash_base< ::std::size_t, thread::id>
    {
      ::std::size_t
      operator()(const thread::id& __id) const noexcept
      {
	return detail::concurrency::thread_ops::hash_id(__id._M_thread);
      }
    };

  namespace this_thread
  {

    inline thread::id
    get_id() noexcept
    {
      return thread::id(detail::concurrency::thread_ops::this_id());
    }

    inline void
    yield() noexcept
    {
      detail::concurrency::native_yield();
    }

    void
    __sleep_for(chrono::seconds, chrono::nanoseconds);

    template<typename _Rep, typename _Period>
      inline void
      sleep_for(const chrono::duration<_Rep, _Period>& __rtime)
      {
	if (__rtime <= __rtime.zero())
	  return;
	chrono::seconds __s = chrono::duration_cast<chrono::seconds>(__rtime);
	chrono::nanoseconds __ns
	  = chrono::duration_cast<chrono::nanoseconds>(__rtime - __s);
	__sleep_for(__s, __ns);
      }

    template<typename _Clock, typename _Duration>
      inline void
      sleep_until(const chrono::time_point<_Clock, _Duration>& __atime)
      {
	typename _Clock::time_point __now = _Clock::now();
	if (_Clock::is_steady)
	  {
	    if (__now < __atime)
	      sleep_for(__atime - __now);
	    return;
	  }
	while (__now < __atime)
	  {
	    sleep_for(__atime - __now);
	    __now = _Clock::now();
	  }
      }

  }

  inline
  thread::_State::~_State() { }

  namespace detail
  {
  namespace concurrency
  {
  inline void*
  execute_native_thread_routine(void* __p)
  {
    thread::_State* __t = static_cast<thread::_State*>(__p);
    try
      {
	__t->_M_run();
      }
    catch (...)
      {
	delete __t;
	::std::terminate();
      }
    delete __t;
    return 0;
  }
  }
  }

  inline void
  thread::_M_start_thread(_State* __state)
  {
    void (*__depend)() = detail::concurrency::thread_ops::start_thread_proxy();
    (void) __depend;
    const int __err = detail::concurrency::native_create(&_M_id._M_thread,
				       &detail::concurrency::execute_native_thread_routine, __state);
    if (__err)
      {
	delete __state;
	__throw_system_error(__err);
      }
  }

  inline void
  thread::join()
  {
    int __e = EINVAL;
    if (_M_id != id())
      __e = detail::concurrency::native_join(_M_id._M_thread, 0);
    if (__e)
      __throw_system_error(__e);
    _M_id = id();
  }

  inline void
  thread::detach()
  {
    int __e = EINVAL;
    if (_M_id != id())
      __e = detail::concurrency::native_detach(_M_id._M_thread);
    if (__e)
      __throw_system_error(__e);
    _M_id = id();
  }

  inline unsigned int
  thread::hardware_concurrency() noexcept
  {
    return detail::concurrency::thread_ops::hardware_concurrency();
  }

  inline void
  this_thread::__sleep_for(chrono::seconds __sec, chrono::nanoseconds __nsec)
  {
    if (detail::concurrency::thread_ops::has_native_sleep)
      {
	detail::concurrency::thread_ops::sleep_ns(
	  chrono::duration_cast<chrono::nanoseconds>(__sec + __nsec));
      }
    else
      {
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	const chrono::steady_clock::time_point __end
	  = chrono::steady_clock::now() + __sec + __nsec;
	while (chrono::steady_clock::now() < __end)
	  detail::concurrency::native_yield();
#else
	const chrono::system_clock::time_point __end
	  = chrono::system_clock::now() + __sec + __nsec;
	while (chrono::system_clock::now() < __end)
	  detail::concurrency::native_yield();
#endif
      }
  }

}

# undef noexcept
# ifdef CXX14_THREAD_NOEXCEPT_MACRO_PUSHED
#  pragma pop_macro("noexcept")
#  undef CXX14_THREAD_NOEXCEPT_MACRO_PUSHED
# endif

#endif
