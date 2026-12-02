#ifndef _CXX14_CONCURRENCY_THREAD_HPP
#define _CXX14_CONCURRENCY_THREAD_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在库内部
// 实现细节（模板 enable_if 条件、__extension__ 等）上的诊断噪音。
#if defined(__GNUC__)
# pragma GCC system_header
#endif

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <thread>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2008-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/concurrency/thread.hpp —— thread / thread::id / this_thread
// （GCC 6.4 C++14 源码改造，纯 C++98 实现）
//
// 本文件按 docs/cxx14差分-02-STL.md §0 的硬性口径，**逐段拷贝** GCC 6.4
// libstdc++ `<thread>`（360 行）的 C++14 分支，只做 C++98 词汇替换：
//
//   GCC 6.4 原文（C++14）                       本文件（C++98）
//   ---------------------------------------     ---------------------------------
//   noexcept                                 ->  throw()（noexcept 宏，源码逐字保留）
//   thread(thread&&) / std::move             ->  thread(const cxx14::tag<thread>&)
//   template<typename _Callable, typename... _Args>
//     thread(_Callable&&, _Args&&...)         ->  thread(const _Callable&,
//                                                   const _A1& ... _A7&) 定长重载
//   std::__bind_simple(f, args...)            ->  _State_impl<_Callable, typelist<...>>
//                                                  + variadic::construct（0~8 元）
//   unique_ptr<_State>                        ->  _State*（所有权手工转移给线程例程）
//   std::forward<_Tp>/_Tp&&/decay             ->  const _Tp& + cxx14::decay 拷贝语义
//   std::terminate/std::swap/std::size_t      ->  ::std:: 全局限定（兼容 ext_shim 的
//                                                  cxx14::std 兼容层；token 相同）
//   __gthread_*（全局）                       ->  cxx14::detail::concurrency::__gthread_*
//                                                  （T1 垫片，函数名/参数名逐字保留）
//   chrono::seconds/nanoseconds               ->  cxx14::chrono（T2 模块）
//   std::system_error / __throw_system_error  ->  cxx14::system_error / __throw_system_error
//   _GLIBCXX_USE_NANOSLEEP / SCHED_YIELD      ->  平台探测宏（POSIX 恒有 nanosleep）
//   thread_local / std::hash<thread::id>      ->  C++98 无 thread_local，不提供；
//                                                  hash 特化基于 detail::container::_Hash_impl
//
// 保留：`thread`/`id`/`this_thread` 的类名、成员名（`_M_id`、`_State`、
// `_State_impl`、`_M_start_thread`、`_M_run`、`_S_make_state`、`_M_thread`）、
// 注释、函数签名形状与判断逻辑；`detail::concurrency::__gthread_create/join/detach/self/equal/
// active_p/yield` 经 T1 垫片逐字调用。
//
// 已知边界（详见 docs/cxx14差分-04-并发套件.md）：
//   * 变参上限由 `variadic::construct` 的 8 元决定：callable + 最多 7 个实参；
//   * 线程实参按 `cxx14::decay` 拷贝进线程状态（C++11 的右值移动实参不模拟；
//     thread 对象自身上/下移仍用 `cxx14::tag<thread>` 载体）；
//   * 线程函数抛出的未捕获异常 → `std::terminate`（与 GCC 一致；不重抛
//     `__forced_unwind`，pthread_cancel 场景差异见文档）；
//   * `operator<<(basic_ostream&, thread::id)` 不提供（需 <ostream>；文档记录）；
//   * `thread_local`/C++17 接口不做。
//
// B 边界（平台层与时钟前提，docs/cxx14兼容说明.md §10、模拟-04 §2）：
//   * 平台层：线程原语经 detail/concurrency/gthread.hpp，本头不直接写平台 API。
//     真实线程后端有两个：pthread（POSIX / MinGW winpthreads）与 Win32
//     （MSVC，见 detail/concurrency/win32_thread.hpp，CXX14_GTHREAD_WIN32）；
//     无 pthread 且非 MSVC 的平台才自动/强制走单线程退化后端
//     （CXX14_GTHREAD_SINGLE）。Win32 后端的语义边界（递归 CRITICAL_SECTION、
//     32 位线程返回值、绝对时间换算）见该头文件头。
//   * 单线程退化后端必须可编译：thread 构造调用 __gthread_create（桩返回 -1）
//     → 抛 system_error（不伪造"假线程"）；join/detach 对无效 id 抛/EINVAL；
//     this_thread::sleep_for/until 用让出时间片忙等近似（无其它线程可调度）。
//   * 时钟前提：sleep_for/sleep_until 依赖 cxx14::chrono；有单调时钟用
//     steady_clock，无单调时钟平台（CXX14_CHRONO_HAS_STEADY_CLOCK==0）改用
//     system_clock 墙钟（B 边界：系统时间被调整时实际睡眠长度可能偏离请求值）。
//   * hardware_concurrency：POSIX sysconf(_SC_NPROCESSORS_ONLN)；其余平台返回 0
//     （标准允许，不猜测）。
// ===========================================================================

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <time.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/platform.hpp>
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/detail/cxx98_vocab.hpp>

#if CXX14_PLATFORM_POSIX
# include <unistd.h>
#endif

// GCC 6.4 原文的 noexcept 在 C++98 不存在；与 detail/ext_shim.hpp 的
// nullptr→0 / final→空 同一手法，用 throw() 宏逐字保留原文关键字
// （C++11+ 模式不定义，保留原生语义）。本头末尾 #undef。
#if defined(__cplusplus) && __cplusplus < 201103L
# define noexcept throw()
#endif

namespace cxx14
{

// T1 垫片把整族 __gthread_* 放进 detail::concurrency（避免与 libstdc++ 自带
// bits/gthr.h 的全局同名符号冲突）；GCC <thread> 里是全局名字，这里用
// using 声明把同一族名字带进 cxx14，逐行对照时拼写一致。
// 注意：ext_shim.hpp 在 cxx14 作用域另有一个 detail::concurrency::__gthread_active_p 兼容声明
// （原子模块自旋锁用），若整族 using 会把两者变成重载集而出歧义，故
// __gthread_active_p 单独用全限定名调用，其余类型/函数名逐个 using。
// 深度扫描 T3：__gthread_t 也必须 using——单线程后端下它是 int，若落到全局
// libstdc++ gthr 的 pthread_t 会与 __gthread_create 实参类型不匹配。
using detail::concurrency::__gthread_t;
using detail::concurrency::__gthread_create;
using detail::concurrency::__gthread_join;
using detail::concurrency::__gthread_detach;
using detail::concurrency::__gthread_self;
using detail::concurrency::__gthread_yield;
using detail::concurrency::__gthread_time_t;

  /**
   * @defgroup threads Threads
   * @ingroup concurrency
   *
   * Classes for thread support.
   * @{
   */

  /// thread
  class thread
  {
  public:
    // Abstract base class for types that wrap arbitrary functors to be
    // invoked in the new thread of execution.
    struct _State
    {
      virtual ~_State();
      virtual void _M_run() = 0;
    };

    typedef detail::concurrency::__gthread_t			native_handle_type;

    /// thread::id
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
	// pthread_equal is undefined if either thread ID is not valid, so we
	// can't safely use detail::concurrency::__gthread_equal on default-constructed values (nor
	// the non-zero value returned by this_thread::get_id() for
	// single-threaded programs using GNU libc). Assume EqualityComparable.
	return __x._M_thread == __y._M_thread;
      }

      friend bool
      operator<(thread::id __x, thread::id __y) noexcept
      {
	// Pthreads doesn't define any way to do this, so we just have to
	// assume native_handle_type is LessThanComparable.
	return __x._M_thread < __y._M_thread;
      }
    };

  private:
    id				_M_id;

    // _GLIBCXX_RESOLVE_LIB_DEFECTS
    // 2097.  packaged_task constructors should be constrained
    // C++14: thread(thread&) = delete; thread(const thread&) = delete;
    // C++98: 私有未定义声明 —— 拷贝构造/拷贝赋值在编译期被拒绝。
    thread(thread&);
    thread(const thread&);
    thread& operator=(const thread&);

  public:
    thread() noexcept : _M_id() { }

    thread(const cxx14::tag<thread>& __t) noexcept
    { swap(__t.get()); }

    // GCC: template<typename _Callable, typename... _Args>
    //        explicit thread(_Callable&& __f, _Args&&... __args)
    // C++98：variadic::construct 上限 8 元，故给出 callable + 0~7 个实参的
    // 定长重载（0~8 元构造）；实参按 cxx14::decay 拷贝进线程状态。
    template<typename _Callable>
      explicit
      thread(const _Callable& __f)
      { _M_start_thread(_S_make_state(__f)); }

    template<typename _Callable, typename _A1>
      explicit
      thread(const _Callable& __f, const _A1& __a1)
      { _M_start_thread(_S_make_state(__f, __a1)); }

    template<typename _Callable, typename _A1, typename _A2>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2)
      { _M_start_thread(_S_make_state(__f, __a1, __a2)); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3)
      { _M_start_thread(_S_make_state(__f, __a1, __a2, __a3)); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4)
      { _M_start_thread(_S_make_state(__f, __a1, __a2, __a3, __a4)); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5)
      { _M_start_thread(_S_make_state(__f, __a1, __a2, __a3, __a4, __a5)); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5,
	     const _A6& __a6)
      { _M_start_thread(_S_make_state(__f, __a1, __a2, __a3, __a4, __a5,
				      __a6)); }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      explicit
      thread(const _Callable& __f, const _A1& __a1, const _A2& __a2,
	     const _A3& __a3, const _A4& __a4, const _A5& __a5,
	     const _A6& __a6, const _A7& __a7)
      { _M_start_thread(_S_make_state(__f, __a1, __a2, __a3, __a4, __a5,
				      __a6, __a7)); }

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

    /** @pre thread is joinable
     */
    native_handle_type
    native_handle()
    { return _M_id._M_thread; }

    // Returns a value that hints at the number of hardware thread contexts.
    static unsigned int
    hardware_concurrency() noexcept;

  private:
    // GCC: template<typename _Callable> struct _State_impl : public _State
    // C++98：按“实参类型表”（typelist 0~n 元）偏特化，一个模板名覆盖 0~8 元。
    template<typename _Callable, typename _TL = cxx14::null_type>
      struct _State_impl;

    template<typename _Callable>
      struct _State_impl<_Callable, cxx14::null_type> : public _State
      {
	_Callable		_M_func;

	_State_impl(const _Callable& __f) : _M_func(__f)
	{ }

	void
	_M_run() { _M_func(); }
      };

    template<typename _Callable, typename _A1>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::null_type> > : public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;

	_State_impl(const _Callable& __f, const _A1& __a1)
	  : _M_func(__f), _M_a1(__a1)
	{ }

	void
	_M_run() { _M_func(_M_a1); }
      };

    template<typename _Callable, typename _A1, typename _A2>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
							     cxx14::null_type> > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2); }
      };

    template<typename _Callable, typename _A1, typename _A2, typename _A3>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
			   cxx14::typelist<_A3, cxx14::null_type> > > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;
	_A3			_M_a3;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2, _M_a3); }
      };

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
			   cxx14::typelist<_A3, cxx14::typelist<_A4,
			     cxx14::null_type> > > > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;
	_A3			_M_a3;
	_A4			_M_a4;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2, _M_a3, _M_a4); }
      };

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
			   cxx14::typelist<_A3, cxx14::typelist<_A4,
			     cxx14::typelist<_A5, cxx14::null_type> > > > > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;
	_A3			_M_a3;
	_A4			_M_a4;
	_A5			_M_a5;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	    _M_a5(__a5)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5); }
      };

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
			   cxx14::typelist<_A3, cxx14::typelist<_A4,
			     cxx14::typelist<_A5, cxx14::typelist<_A6,
			       cxx14::null_type> > > > > > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;
	_A3			_M_a3;
	_A4			_M_a4;
	_A5			_M_a5;
	_A6			_M_a6;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5,
		    const _A6& __a6)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	    _M_a5(__a5), _M_a6(__a6)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6); }
      };

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      struct _State_impl<_Callable,
			 cxx14::typelist<_A1, cxx14::typelist<_A2,
			   cxx14::typelist<_A3, cxx14::typelist<_A4,
			     cxx14::typelist<_A5, cxx14::typelist<_A6,
			       cxx14::typelist<_A7, cxx14::null_type> > > > > > > >
	: public _State
      {
	_Callable		_M_func;
	_A1			_M_a1;
	_A2			_M_a2;
	_A3			_M_a3;
	_A4			_M_a4;
	_A5			_M_a5;
	_A6			_M_a6;
	_A7			_M_a7;

	_State_impl(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5,
		    const _A6& __a6, const _A7& __a7)
	  : _M_func(__f), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	    _M_a5(__a5), _M_a6(__a6), _M_a7(__a7)
	{ }

	void
	_M_run() { _M_func(_M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7); }
      };

    // GCC: template<typename _Callable>
    //        static _State_ptr _S_make_state(_Callable&& __f)
    //      { using _Impl = _State_impl<_Callable>;
    //        return _State_ptr{new _Impl{std::forward<_Callable>(__f)}}; }
    // C++98：按元数重载；堆对象由 variadic::construct 以 placement 语义的
    // new T(args...) 构造，返回 _State*（所有权交给 _M_start_thread / 线程例程）。
    template<typename _Callable>
      static _State*
      _S_make_state(const _Callable& __f)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef _State_impl<_F, cxx14::null_type> _Impl;
	typedef cxx14::typelist<_F, cxx14::null_type> _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f);
      }

    template<typename _Callable, typename _A1>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::null_type> > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::null_type> > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1);
      }

    template<typename _Callable, typename _A1, typename _A2>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::null_type> > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::null_type> > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2);
      }

    template<typename _Callable, typename _A1, typename _A2, typename _A3>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef typename cxx14::decay<_A3>::type _D3;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::typelist<_D3, cxx14::null_type> > > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::typelist<_D3, cxx14::null_type> > > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2,
							       __a3);
      }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef typename cxx14::decay<_A3>::type _D3;
	typedef typename cxx14::decay<_A4>::type _D4;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::typelist<_D3, cxx14::typelist<_D4,
			     cxx14::null_type> > > > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::typelist<_D3, cxx14::typelist<_D4,
				 cxx14::null_type> > > > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2,
							       __a3, __a4);
      }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef typename cxx14::decay<_A3>::type _D3;
	typedef typename cxx14::decay<_A4>::type _D4;
	typedef typename cxx14::decay<_A5>::type _D5;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::typelist<_D3, cxx14::typelist<_D4,
			     cxx14::typelist<_D5, cxx14::null_type> > > > > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::typelist<_D3, cxx14::typelist<_D4,
				 cxx14::typelist<_D5, cxx14::null_type> > > > > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2,
							       __a3, __a4, __a5);
      }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5,
		    const _A6& __a6)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef typename cxx14::decay<_A3>::type _D3;
	typedef typename cxx14::decay<_A4>::type _D4;
	typedef typename cxx14::decay<_A5>::type _D5;
	typedef typename cxx14::decay<_A6>::type _D6;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::typelist<_D3, cxx14::typelist<_D4,
			     cxx14::typelist<_D5, cxx14::typelist<_D6,
			       cxx14::null_type> > > > > > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::typelist<_D3, cxx14::typelist<_D4,
				 cxx14::typelist<_D5, cxx14::typelist<_D6,
				   cxx14::null_type> > > > > > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2,
							       __a3, __a4, __a5,
							       __a6);
      }

    template<typename _Callable, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      static _State*
      _S_make_state(const _Callable& __f, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, const _A5& __a5,
		    const _A6& __a6, const _A7& __a7)
      {
	typedef typename cxx14::decay<_Callable>::type _F;
	typedef typename cxx14::decay<_A1>::type _D1;
	typedef typename cxx14::decay<_A2>::type _D2;
	typedef typename cxx14::decay<_A3>::type _D3;
	typedef typename cxx14::decay<_A4>::type _D4;
	typedef typename cxx14::decay<_A5>::type _D5;
	typedef typename cxx14::decay<_A6>::type _D6;
	typedef typename cxx14::decay<_A7>::type _D7;
	typedef _State_impl<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			   cxx14::typelist<_D3, cxx14::typelist<_D4,
			     cxx14::typelist<_D5, cxx14::typelist<_D6,
			       cxx14::typelist<_D7, cxx14::null_type> > > > > > > > _Impl;
	typedef cxx14::typelist<_F, cxx14::typelist<_D1, cxx14::typelist<_D2,
			       cxx14::typelist<_D3, cxx14::typelist<_D4,
				 cxx14::typelist<_D5, cxx14::typelist<_D6,
				   cxx14::typelist<_D7, cxx14::null_type> > > > > > > > _Args;
	return cxx14::variadic::construct<_Impl, _Args>::apply(__f, __a1, __a2,
							       __a3, __a4, __a5,
							       __a6, __a7);
      }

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

  // DR 889.
  /// hash specialization for thread::id（GCC: std::hash<thread::id>）。
  template<>
    struct hash<thread::id>
    : public detail::container::__hash_base< ::std::size_t, thread::id>
    {
      ::std::size_t
      operator()(const thread::id& __id) const noexcept
      {
	// pthread 后端 __gthread_t 是 pthread_t（标量），直接按值哈希；
	// Win32 后端 __gthread_t 是 { 句柄, 线程 id } 值类型（见
	// win32_thread.hpp），按值哈希会掺入结构体 padding（复制后可能不定），
	// 而 id 的相等语义只由线程 id 决定 —— 故哈希稳定的 _M_id 字段。
#if defined(CXX14_GTHREAD_WIN32)
	return detail::container::_Hash_impl::hash(__id._M_thread._M_id);
#else
	return detail::container::_Hash_impl::hash(__id._M_thread);
#endif
      }
    };

  namespace this_thread
  {

    /// get_id
    inline thread::id
    get_id() noexcept
    {
#if defined(__GLIBC__) || defined(CXX14_GTHREAD_SINGLE)
      // For the GNU C library pthread_self() is usable without linking to
      // libpthread.so but returns 0, so we cannot use it in single-threaded
      // programs, because this_thread::get_id() != thread::id{} must be true.
      // We know that pthread_t is an integral type in the GNU C library.
      if (!detail::concurrency::__gthread_active_p())
	return thread::id(1);
#endif
      return thread::id(detail::concurrency::__gthread_self());
    }

    /// yield
    inline void
    yield() noexcept
    {
      // 本库 gthread 的 pthread 后端提供 __gthread_yield；单线程后端为空操作。
      detail::concurrency::__gthread_yield();
    }

    void
    __sleep_for(chrono::seconds, chrono::nanoseconds);

    /// sleep_for
    template<typename _Rep, typename _Period>
      inline void
      sleep_for(const chrono::duration<_Rep, _Period>& __rtime)
      {
	if (__rtime <= __rtime.zero())
	  return;
	chrono::seconds __s = chrono::duration_cast<chrono::seconds>(__rtime);
	chrono::nanoseconds __ns
	  = chrono::duration_cast<chrono::nanoseconds>(__rtime - __s);
#if defined(CXX14_GTHREAD_PTHREAD) \
    && (CXX14_PLATFORM_POSIX || defined(__MINGW32__))
	__gthread_time_t __ts =
	  {
	    static_cast< ::std::time_t>(__s.count()),
	    static_cast<long>(__ns.count())
	  };
	while (::nanosleep(&__ts, &__ts) == -1 && errno == EINTR)
	  { }
#else
	__sleep_for(__s, __ns);
#endif
      }

    /// sleep_until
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

  } // namespace this_thread

  // @} group threads

// ---------------------------------------------------------------------------
// 类外定义（GCC 6.4 在 src/c++11/thread.cc 中；C++98 库为 header-only，
// 一律 inline，语义逐行对照）
// ---------------------------------------------------------------------------

  inline
  thread::_State::~_State() { }

  static void*
  execute_native_thread_routine(void* __p)
  {
    thread::_State* __t = static_cast<thread::_State*>(__p);
    try
      {
	__t->_M_run();
      }
    catch (...)
      {
	// GCC: __catch(...) { std::terminate(); }（__forced_unwind 重抛分支
	// 属 pthread_cancel 语义，C++98 实现不模拟，见 docs 已知边界）
	delete __t;
	::std::terminate();
      }
    delete __t;
    return 0;
  }

  inline void
  thread::_M_start_thread(_State* __state)
  {
#ifdef GTHR_ACTIVE_PROXY
    // Create a reference to pthread_create, not just the gthr weak symbol.
    void (*__depend)() = reinterpret_cast<void(*)()>(&pthread_create);
#else
    void (*__depend)() = 0;
#endif
    (void) __depend;
    const int __err = detail::concurrency::__gthread_create(&_M_id._M_thread,
				       &execute_native_thread_routine, __state);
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
      __e = detail::concurrency::__gthread_join(_M_id._M_thread, 0);
    if (__e)
      __throw_system_error(__e);
    _M_id = id();
  }

  inline void
  thread::detach()
  {
    int __e = EINVAL;
    if (_M_id != id())
      __e = detail::concurrency::__gthread_detach(_M_id._M_thread);
    if (__e)
      __throw_system_error(__e);
    _M_id = id();
  }

  inline unsigned int
  thread::hardware_concurrency() noexcept
  {
#if CXX14_PLATFORM_POSIX && defined(_SC_NPROCESSORS_ONLN)
    long __n = ::sysconf(_SC_NPROCESSORS_ONLN);
    return __n > 0 ? static_cast<unsigned int>(__n) : 0u;
#else
    return 0u;
#endif
  }

  inline void
  this_thread::__sleep_for(chrono::seconds __sec, chrono::nanoseconds __nsec)
  {
    // GCC 6.4 thread.cc: 无 nanosleep 平台用“让出时间片忙等”近似 sleep。
#if defined(CXX14_GTHREAD_WIN32)
    // Win32 后端：Sleep 是真正的阻塞原语（毫秒粒度，向上取整；语义见
    // detail/concurrency/win32_thread.hpp 的 __gthread_sleep_for）。
    detail::concurrency::__gthread_sleep_for(
      static_cast<long long>(__sec.count()) * 1000000000LL
      + static_cast<long long>(__nsec.count()));
#elif defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
    const chrono::steady_clock::time_point __end
      = chrono::steady_clock::now() + __sec + __nsec;
    while (chrono::steady_clock::now() < __end)
      detail::concurrency::__gthread_yield();
#else
    // B 边界（跨域 gate，chrono 诚实降级链）：无单调时钟平台不提供
    // steady_clock（CXX14_CHRONO_HAS_STEADY_CLOCK==0），此处改用 system_clock
    // 墙钟忙等；系统时间被调整时实际睡眠长度可能偏离请求值。
    const chrono::system_clock::time_point __end
      = chrono::system_clock::now() + __sec + __nsec;
    while (chrono::system_clock::now() < __end)
      detail::concurrency::__gthread_yield();
#endif
  }

} // namespace cxx14

#if defined(__cplusplus) && __cplusplus < 201103L
# undef noexcept
#endif

#endif // _CXX14_CONCURRENCY_THREAD_HPP
