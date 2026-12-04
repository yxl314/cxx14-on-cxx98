#ifndef _CXX14_CONCURRENCY_THREAD_HPP
#define _CXX14_CONCURRENCY_THREAD_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在库内部
// 实现细节（模板 enable_if 条件、__extension__ 等）上的诊断噪音。
/* P3：编译器族判断走 detect.hpp 的归一化宏（业务头不再出现原始编译器宏）。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG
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
//   std::__bind_simple(f, args...)            ->  detail/callable_invoke.hpp 的
//                                                  callable::_Make_bound + _Bound_call
//                                                  （D1 统一框架；_State_impl 只做适配）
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
//                                                  hash 特化基于 ::cxx14::container::_Hash_impl
//
// 保留：`thread`/`id`/`this_thread` 的类名、成员名（`_M_id`、`_State`、
// `_State_impl`、`_M_start_thread`、`_M_run`、`_S_make_state_from`、`_M_thread`）、
// 注释、函数签名形状与判断逻辑；`detail::concurrency::native_create/join/detach/self/equal/
// active_p/yield` 经 T1 垫片逐字调用。
//
// 已知边界（详见 docs/cxx14差分-04-并发套件.md）：
//   * 变参上限与原实现一致：callable + 最多 7 个实参（thread 构造重载集），
//     调用框架本身支持到 8 个实参（async 路径）；
//   * 实参存储/解包/调用原语与 async/packaged_task 共用 detail/callable_*.hpp；
//   * 线程实参按 `cxx14::decay` 拷贝进线程状态（C++11 的右值移动实参不模拟；
//     thread 对象自身上/下移仍用 `cxx14::tag<thread>` 载体）；
//   * 线程函数抛出的未捕获异常 → `std::terminate`（与 GCC 一致；不重抛
//     `__forced_unwind`，pthread_cancel 场景差异见文档）；
//   * thread 丢弃可调用体返回值，因此**不要求**类函数对象提供 `result_type`
//     （A-R4-CONCURRENCY-001：非 void 返回的普通函数对象 0~7 元直接调用并丢弃
//     结果；PMF/PMD 仍走 INVOKE 分派）；
//   * `operator<<(basic_ostream&, thread::id)` 不提供（需 <ostream>；文档记录）；
//   * `thread_local`/C++17 接口不做。
//
// B 边界（平台层与时钟前提，docs/cxx14兼容说明.md §10、模拟-04 §2）：
//   * 平台层（P3 起）：线程原语经 detail/concurrency/gthread.hpp；无法用通用
//     原语表达的平台操作（hardware_concurrency / sleep / id 哈希 / this_thread
//     id / 线程启动代理）收进 detail/platform/os/thread_ops.hpp（os 后端轴），
//     本头不包含系统头、不写平台宏/能力 #if。真实线程后端：pthread（POSIX /
//     MinGW winpthreads）、Win32（MSVC）、单线程退化（SINGLE）。
//   * 单线程退化后端必须可编译：thread 构造调用 __gthread_create（桩返回 -1）
//     → 抛 system_error（不伪造"假线程"）；join/detach 对无效 id 抛/EINVAL；
//     this_thread::sleep_for/until 用让出时间片忙等近似（无其它线程可调度）。
//   * 时钟前提：sleep_for/sleep_until 依赖 cxx14::chrono；POSIX/Win32 用真实
//     睡眠原语（nanosleep/Sleep）；SINGLE 用让出时间片忙等（有单调时钟用
//     steady_clock，无则 system_clock 墙钟；系统时间调整会偏离请求长度，B 边界）。
//   * hardware_concurrency：POSIX sysconf(_SC_NPROCESSORS_ONLN)；Win32
//     GetSystemInfo；SINGLE 返回 0（标准允许，不猜测）。
// ===========================================================================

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

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/concurrency/detail/cxx98_vocab_include.hpp>

// GCC 6.4 原文的 noexcept 在 C++98 不存在；与 detail/ext_shim.hpp 的
// nullptr→0 / final→空 同一手法，用 throw() 宏逐字保留原文关键字
// （C++11+ 模式不定义，保留原生语义）。
//
// BUG-CXX14-002 修复：用户可能已自带 `#define noexcept`（C++98 复用 C++11
// 源码的常见手法）。旧实现直接覆盖 + 文件末 #undef 会永久删除用户宏；现用
// #pragma push_macro/pop_macro 配对恢复。仅 GNU/Clang 有该 pragma；平台判定
// 走 CXX14_COMPILER_* 归一化宏（platform_guard R1）。
#if defined(__cplusplus) && __cplusplus < 201103L
# if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG
#  pragma push_macro("noexcept")
#  define CXX14_THREAD_NOEXCEPT_MACRO_PUSHED 1
/* 先 #undef 再 #define：消除用户已定义 noexcept 时的 redefinition 告警。 */
#  undef noexcept
# endif
# define noexcept throw()
#endif

namespace cxx14
{

// T1 垫片把整族 __gthread_* 放进 detail::concurrency（避免与 libstdc++ 自带
// bits/gthr.h 的全局同名符号冲突）；GCC <thread> 里是全局名字，这里用
// using 声明把同一族名字带进 cxx14，逐行对照时拼写一致。
// 注意：ext_shim.hpp 在 cxx14 作用域另有一个 detail::concurrency::native_active_p 兼容声明
// （原子模块自旋锁用），若整族 using 会把两者变成重载集而出歧义，故
// CXX14_PLATFORM_THREAD_ACTIVE_P 单独用全限定名调用，其余类型/函数名逐个 using。
// 深度扫描 T3：__gthread_t 也必须 using——单线程后端下它是 int，若落到全局
// libstdc++ gthr 的 pthread_t 会与 __gthread_create 实参类型不匹配。
using detail::concurrency::native_t;
using detail::concurrency::native_create;
using detail::concurrency::native_join;
using detail::concurrency::native_detach;
using detail::concurrency::native_self;
using detail::concurrency::native_yield;
using detail::concurrency::native_time_t;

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

    typedef detail::concurrency::native_t			native_handle_type;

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
	// can't safely use detail::concurrency::native_equal on default-constructed values (nor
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

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）0 元
    template<typename _Callable>
      explicit
      thread(const cxx14::tag<_Callable>& __t)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, null_type > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）1 元
    template<typename _Callable, typename _A0>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, null_type > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）2 元
    template<typename _Callable, typename _A0, typename _A1>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, null_type > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）3 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, null_type > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）4 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, null_type > > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）5 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, null_type > > > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）6 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, null_type > > > > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）7 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, null_type > > > > > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6));
      }

    // A-012（task-227）：move-only 可调用体（cxx14::move 的 tag 载体）8 元
    template<typename _Callable, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      explicit
      thread(const cxx14::tag<_Callable>& __t, const _A0& __a0, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
	typedef cxx14::detail::callable::_Bound_call<_Callable, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, typelist<typename decay<const _A7 &>::type, null_type > > > > > > > > > _Bound;
	_M_start_thread(new _State_impl<_Bound>(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }

    thread(const cxx14::tag<thread>& __t) noexcept
    { swap(__t.get()); }

    // GCC: template<typename _Callable, typename... _Args>
    //        explicit thread(_Callable&& __f, _Args&&... __args)
    // C++98：0~8 元定长重载（variadic 上限）；实参由 callable::_Make_bound
    // 按 cxx14::decay 拷贝进线程状态（reference_wrapper 保留引用语义）。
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
    // C++98：callable + 实参的存储、reference_wrapper 解包、0~8 元调用展开都复用
    // detail/callable_invoke.hpp 的 _Bound_call（D1 统一框架）；本类只做 _State
    // 适配（线程例程的入口），不再按元数复制 8 份存储/调用代码。
    template<typename _Bound>
      struct _State_impl : public _State
      {
	_Bound		_M_bound;

	explicit _State_impl(const _Bound& __bound_obj) : _M_bound(__bound_obj)
	{ }
	// A-012：move-only 可调用体的 tag 载体——就地移动构造 _M_bound，
	// 不经过 _Bound 的拷贝构造（MoveOnly 私有拷贝）。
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

	// A-012 残缺陷（A-013）：3..8 元 tag 构造此前只声明了 thread 侧重载，
	// _State_impl 缺对应构造 → 带 3..8 个实参的 move-only 调用体实例化期硬错。
	// 补齐 3..8 元 tag 构造（与 0..2 元同口径：就地移动进 _M_bound）。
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
	_M_run() { _M_bound._M_invoke(); }
      };

    // GCC: template<typename _Callable> static _State_ptr _S_make_state(_Callable&& __f)
    // C++98：具体绑定由 callable::_Make_bound(f, args...) 完成（decay 拷贝实参、
    // 保留 reference_wrapper），这里只做类型擦除后的堆对象构造。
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

  // DR 889.
  /// hash specialization for thread::id（GCC: std::hash<thread::id>）。
  template<>
    struct hash<thread::id>
    : public ::cxx14::container::__hash_base< ::std::size_t, thread::id>
    {
      ::std::size_t
      operator()(const thread::id& __id) const noexcept
      {
	// pthread 后端 __gthread_t 是 pthread_t（标量），直接按值哈希；
	// Win32 后端 __gthread_t 是 { 句柄, 线程 id } 值类型（见
	// win32_thread.hpp），按值哈希会掺入结构体 padding（复制后可能不定），
	// 而 id 的相等语义只由线程 id 决定 —— 故哈希稳定的 _M_id 字段。
	// P3：Win32 的 __gthread_t 是含 padding 的值类型（只哈希稳定字段），
	// POSIX/SINGLE 哈希值本身——差异在 os/thread_ops.hpp 按后端收口。
	return detail::concurrency::thread_ops::hash_id(__id._M_thread);
      }
    };

  namespace this_thread
  {

    /// get_id
    inline thread::id
    get_id() noexcept
    {
      // P3：glibc 的 inactive 哨兵（pthread_self() 返回 0 的兼容处理）与 SINGLE
      // 的 id(1) 已收进 os/thread_ops.hpp 的 this_id()。
      return thread::id(detail::concurrency::thread_ops::this_id());
    }

    /// yield
    inline void
    yield() noexcept
    {
      // 本库 gthread 的 pthread 后端提供 __gthread_yield；单线程后端为空操作。
      detail::concurrency::native_yield();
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
	// P3：真实睡眠（POSIX nanosleep / Win32 Sleep）与 SINGLE 的忙等降级统一在
	// this_thread::__sleep_for 内按 os/thread_ops.hpp 的后端能力选择。
	__sleep_for(__s, __ns);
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
    // Create a reference to pthread_create, not just the gthr weak symbol
    // (GTHR_ACTIVE_PROXY 场景；其它后端返回 0)。P3：收进 os/thread_ops.hpp。
    void (*__depend)() = detail::concurrency::thread_ops::start_thread_proxy();
    (void) __depend;
    const int __err = detail::concurrency::native_create(&_M_id._M_thread,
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
    // P3：POSIX sysconf / Win32 GetSystemInfo / SINGLE 返回 0 的差异在
    // os/thread_ops.hpp。
    return detail::concurrency::thread_ops::hardware_concurrency();
  }

  inline void
  this_thread::__sleep_for(chrono::seconds __sec, chrono::nanoseconds __nsec)
  {
    // GCC 6.4 thread.cc: 无 nanosleep 平台用“让出时间片忙等”近似 sleep。
    // P3：真实睡眠原语由 os/thread_ops.hpp 按 OS 后端提供（POSIX/MinGW nanosleep、
    // Win32 Sleep）；SINGLE 后端 has_native_sleep==0 → 保持 GCC “让出时间片忙等”
    // 近似（编译期常量分支，优化后无运行期开销；不伪造阻塞）。
    if (detail::concurrency::thread_ops::has_native_sleep)
      {
	detail::concurrency::thread_ops::sleep_ns(
	  chrono::duration_cast<chrono::nanoseconds>(__sec + __nsec));
      }
    else
      {
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
	const chrono::steady_clock::time_point __end
	  = chrono::steady_clock::now() + __sec + __nsec;
	while (chrono::steady_clock::now() < __end)
	  detail::concurrency::native_yield();
#else
	// B 边界（chrono 诚实降级链）：无单调时钟平台 → system_clock 墙钟忙等；
	// 系统时间被调整时实际睡眠长度可能偏离请求值。
	const chrono::system_clock::time_point __end
	  = chrono::system_clock::now() + __sec + __nsec;
	while (chrono::system_clock::now() < __end)
	  detail::concurrency::native_yield();
#endif
      }
  }

} // namespace cxx14

#if defined(__cplusplus) && __cplusplus < 201103L
# undef noexcept
/* BUG-CXX14-002 修复：恢复包含本头之前的用户 noexcept 宏定义（见文件上方
 * push_macro）；未定义则保持未定义。 */
# ifdef CXX14_THREAD_NOEXCEPT_MACRO_PUSHED
#  pragma pop_macro("noexcept")
#  undef CXX14_THREAD_NOEXCEPT_MACRO_PUSHED
# endif
#endif

#endif // _CXX14_CONCURRENCY_THREAD_HPP
