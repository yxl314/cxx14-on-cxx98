#ifndef _CXX14_CONCURRENCY_FUTURE_HPP
#define _CXX14_CONCURRENCY_FUTURE_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <future>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2009-2016 Free Software Foundation, Inc.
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
// cxx14/concurrency/future.hpp —— future / shared_future / promise /
//                                 packaged_task / async（GCC 6.4 <future> 改造）
//
// 来源（third_party/gcc-6.4/include/c++/6/future，按 __cplusplus == 201402L
// 取 C++14 分支；共享状态底层另用 bits/atomic_futex.h 的 __atomic_futex_unsigned）：
//   _Result_base / _Result<T>/<T&>/<void> / _State_baseV2 / __basic_future /
//   future / shared_future / promise / _Task_setter / _Task_state_base /
//   _Task_state / packaged_task / _Deferred_state / _Async_state_commonV2 /
//   _Async_state_impl / async / future_error / future_errc / future_category /
//   launch / future_status。
//
// C++98 词汇替换（其余逐段保留）：
//   - 变参模板/完美转发 -> 0~8 元定长重载 + cxx14::tag/rvalue/move/fwd；
//     `_Args&&...` 形参统一为 `_A0..` 值形参（引用形参按 `_A&` 绑定）；
//   - `noexcept/constexpr/=delete/=default/using/auto/decltype` -> C++98 写法；
//   - `std::thread` 变参构造 -> cxx14::thread 定长重载；`std::bind_simple`
//     -> 本文件 detail::_Bind_simple（0~8 元）；
//   - `std::call_once` 成员指针调用 -> 本地小函数对象（见 _State_baseV2）；
//   - `std::__at_thread_exit` 延迟就绪（set_value_at_thread_exit 等）：
//     C++98 无 TLS 析构注册设施，退化为「立即就绪」（矩阵记录；可观察语义
//     差异见 docs/concurrency_future_对齐.md §已知边界）；
//   - `std::__forced_unwind`/`__cxxabiv1` -> 省略；`std::allocator` 扩展构造
//     （allocator_arg_t/promise 分配器重载/uses_allocator）跳过；
//   - `initializer_list`/C++17 扩展不实现。
//
// 共享状态：shared_ptr<_State_baseV2> + __atomic_futex_unsigned + atomic_flag
// + once_flag（GCC 源结构）；condition_variable 仅作为 __atomic_futex_unsigned
// 无 futex 平台的内部回退使用，本文件不直接依赖 <condition_variable>。
// ===========================================================================

#include <cstddef>
#include <stdexcept>
#include <string>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/atomic/atomic_futex.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>

// future/promise/async 的异常传播以 exception_ptr 为载体（set_exception /
// current_exception / make_exception_ptr / rethrow_exception）。exception_ptr
// 建立在 Itanium C++ ABI 的 __cxa_* 运行库上（见
// docs/异常传播_ItaniumABI自包含.md）；非 Itanium ABI 平台
// （CXX14_HAS_ITANIUM_EH == 0）不提供该设施，故 future 模块不可用。
#if !CXX14_HAS_ITANIUM_EH
# error "cxx14/concurrency/future 依赖 Itanium C++ ABI 异常传播（exception_ptr）；当前平台 CXX14_HAS_ITANIUM_EH=0，future 不可用（error 模块仍可用，见 docs/异常传播_ItaniumABI自包含.md）"
#endif

namespace cxx14
{

// ===========================================================================
// GCC 6.4 <future> L74-190：future_errc / future_category / future_error /
//                             launch / future_status / __async_result_of
// ===========================================================================
/// Error code for futures
struct future_errc
{
  enum _enum
  {
    future_already_retrieved = 1,
    promise_already_satisfied,
    no_state,
    broken_promise
  };

  future_errc(_enum __e = future_already_retrieved) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

/// Specialization.
template <>
struct is_error_code_enum<future_errc> : public true_type
{
};

/// Points to a statically-allocated object derived from error_category.
const error_category &future_category() throw();

namespace __future_category_detail
{
class __future_category : public cxx14::error_category
{
public:
  __future_category() throw() { }

  virtual const char *name() const throw() { return "future"; }

  virtual cxx14::string message(int __i) const
  {
    switch (__i)
      {
      case 1:
	return "future already retrieved";
      case 2:
	return "promise already satisfied";
      case 3:
	return "no state";
      case 4:
	return "broken promise";
      default:
	return "unknown future error";
      }
  }
};
} // namespace __future_category_detail

inline const error_category &future_category() throw()
{
  static __future_category_detail::__future_category __cat;
  return __cat;
}

/// Overload for make_error_code.
inline error_code make_error_code(future_errc __errc) throw()
{
  return error_code(static_cast<int>(__errc._M_e), future_category());
}

/// Overload for make_error_condition.
inline error_condition make_error_condition(future_errc __errc) throw()
{
  return error_condition(static_cast<int>(__errc._M_e), future_category());
}

/// 异常类型（GCC: class future_error : public logic_error）
class future_error : public ::std::logic_error
{
  error_code _M_code;

public:
  explicit future_error(error_code __ec)
      : ::std::logic_error("std::future_error: " + __ec.message()), _M_code(__ec)
  {
  }

  virtual ~future_error() throw() { }

  virtual const char *what() const throw()
  {
    return ::std::logic_error::what();
  }

  const error_code &code() const throw() { return _M_code; }
};

// GCC: enum class launch : int
struct launch
{
  enum _enum
  {
    async = 1,
    deferred = 2,
    any = 3
  };

  launch(_enum __e = async) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

inline launch operator&(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) &
                                           static_cast<int>(__y._M_e)));
}

inline launch operator|(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) |
                                           static_cast<int>(__y._M_e)));
}

inline launch operator^(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) ^
                                           static_cast<int>(__y._M_e)));
}

inline launch operator~(launch __x)
{
  return launch(static_cast<launch::_enum>(~static_cast<int>(__x._M_e)));
}

inline launch &operator&=(launch &__x, launch __y)
{
  return __x = __x & __y;
}

inline launch &operator|=(launch &__x, launch __y)
{
  return __x = __x | __y;
}

inline launch &operator^=(launch &__x, launch __y)
{
  return __x = __x ^ __y;
}

// C++98：launch::async 等是 struct 内未命名 enum 值，与内建 int 运算会二义；
// 追加 _enum 参与的定长重载，保住 `launch::async | launch::deferred` 拼写。
inline launch operator&(launch __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           & static_cast<int>(__y)));
}

inline launch operator|(launch __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           | static_cast<int>(__y)));
}

inline launch operator&(launch::_enum __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           & static_cast<int>(__y)));
}

inline launch operator|(launch::_enum __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           | static_cast<int>(__y)));
}

/// Status code for futures（GCC: enum class future_status）
struct future_status
{
  enum _enum
  {
    ready,
    timeout,
    deferred
  };

  future_status(_enum __e = ready) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

namespace detail
{

// C++98 tag 载体的结果类型归一：tag<X> 视为 X（GCC 的 decay<X&&> == X）。
template <typename _Tp>
struct __decay_arg
{
  typedef typename decay<_Tp>::type type;
};

template <typename _Tp>
struct __decay_arg<tag<_Tp> >
{
  typedef _Tp type;
};

// GCC: template<typename _Fn, typename... _Args>
//       using __async_result_of = ::cxx14::detail::functional::result_of<decay<_Fn>(decay<_Args>...)>::type;
// C++98：以 typelist 编码参数包，0~8 元特化。
template <typename _Fn, typename _TL>
struct __async_result_of_impl;

template <typename _Fn>
struct __async_result_of_impl<_Fn, null_type>
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type()>::type type;
};


template <typename _Fn, typename _A0>
struct __async_result_of_impl<_Fn, typelist<_A0, null_type > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, null_type > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>::type type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>::type type;
};

} // namespace detail

/// GCC 源码里的 __async_result_of 别名（C++98 用 detail 模板）。
template <typename _Fn, typename _TL>
struct __async_result_of : detail::__async_result_of_impl<_Fn, _TL>
{
};

// GCC 里 async 的 launch 参数是 enum class，不会与无 policy 重载（首参为
// callable）混淆；C++98 用 struct 模拟 enum class 后，launch/launch::_enum
// 会精确匹配无 policy 重载。故用该 trait 把无 policy 重载对 launch 形参
// 关掉（SFINAE），保证 `async(launch::async, fn, ...)` 选中 policy 重载。
template <typename _Tp>
struct __is_launch_policy : public false_type
{
};

template <>
struct __is_launch_policy<launch> : public true_type
{
};

template <>
struct __is_launch_policy<launch::_enum> : public true_type
{
};

template <typename _Fn, typename _TL,
          bool = __is_launch_policy<typename decay<_Fn>::type>::value>
struct __async_result_or_void : public __async_result_of<_Fn, _TL>
{
};

template <typename _Fn, typename _TL>
struct __async_result_or_void<_Fn, _TL, true>
{
  typedef void type;
};

// Forward declarations.
template <typename _Res>
class future;

template <typename _Res>
class shared_future;

template <typename _Signature>
class packaged_task;

template <typename _Res>
class promise;

// GCC: template<typename _Fn, typename... _Args> future<...> async(launch,...)

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn);

template <typename _Fn>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, null_type >::type> >::type
async(const _Fn &__fn);

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0);

template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0);

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1);

template <typename _Fn, typename _A0, typename _A1>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7);

inline void __throw_future_error(int __err);

// ===========================================================================
// GCC 6.4 <future> L189-615：__future_base（_Result / _State_baseV2 /
//   _Task_state_base / _Deferred_state / _Async_state_* / _S_make_*）
// ===========================================================================
struct __future_base
{
  /// Base class for results.
  struct _Result_base
  {
    exception_ptr _M_error;

    // GCC: _Result_base(const _Result_base&) = delete;
    _Result_base() { }

    // _M_destroy() allows derived classes to control deallocation.
    // C++98 用 shared_ptr 管理结果对象，故 _M_destroy 保留为虚函数占位。
    virtual void _M_destroy() = 0;

    virtual ~_Result_base() { }
  };

  /// A result object that has storage for an object of type _Res.
  template <typename _Res>
  struct _Result : _Result_base
  {
  private:
    union _Bulk
    {
      char _M_bytes[sizeof(_Res)];
      long double _M_align_ld;
      void *_M_align_p;
    } _M_storage;
    bool _M_initialized;

  public:
    typedef _Res result_type;

    _Result() : _M_initialized(false) { }

    ~_Result()
    {
      if (_M_initialized)
	_M_value().~_Res();
    }

    // Return lvalue, future will add const or rvalue-reference.
    _Res &_M_value() throw()
    {
      return *reinterpret_cast<_Res *>(&_M_storage);
    }

    const _Res &_M_value() const throw()
    {
      return *reinterpret_cast<const _Res *>(&_M_storage);
    }

    void _M_set(const _Res &__res)
    {
      ::new (static_cast<void *>(&_M_storage)) _Res(__res);
      _M_initialized = true;
    }

    void _M_set(const tag<_Res> &__res)
    {
      ::new (static_cast<void *>(&_M_storage))
	  _Res(cxx14::move_if_noexcept(__res.get()));
      _M_initialized = true;
    }

  private:
    void _M_destroy() { }
  };

  typedef shared_ptr<_Result_base> _Ptr_type;

  /// 共享状态：GCC _State_baseV2（C++14 分支）逐段保留。
  class _State_baseV2
  {
  public:
    enum _Status
    {
      __not_ready,
      __ready
    };

  private:
    _Ptr_type _M_result;
    detail::atomic_futex::__atomic_futex_unsigned<> _M_status;
    atomic_flag _M_retrieved;
    once_flag _M_once;

  public:
    _State_baseV2() throw()
	: _M_result(), _M_status(__not_ready), _M_retrieved(), _M_once()
    {
      _M_retrieved.clear(memory_order_relaxed);
    }

    virtual ~_State_baseV2() { }

    _Result_base &wait()
    {
      // Run any deferred function or join any asynchronous thread.
      _M_complete_async();
      _M_status._M_load_when_equal(__ready, memory_order_acquire);
      return *_M_result;
    }

    template <typename _Rep, typename _Period>
    future_status wait_for(const chrono::duration<_Rep, _Period> &__rel)
    {
      if (_M_status._M_load(memory_order_acquire) == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      __cxx14_futex_ll __rel_ns =
	  static_cast<__cxx14_futex_ll>(
	      chrono::duration_cast<chrono::nanoseconds>(__rel).count());
      if (_M_status._M_load_when_equal_for(__ready,
					   memory_order_acquire, __rel_ns))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    template <typename _Clock, typename _Duration>
    future_status wait_until(const chrono::time_point<_Clock, _Duration> &__abs)
    {
      if (_M_status._M_load(memory_order_acquire) == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      // C++98 适配：把任意时钟的绝对时间转成相对纳秒（atomic_futex 的
      // 绝对接口是 CLOCK_REALTIME 纳秒；跨时钟用相对量最稳）。
      chrono::nanoseconds __left =
	  chrono::duration_cast<chrono::nanoseconds>(__abs - _Clock::now());
      if (_M_status._M_load_when_equal_for(
	      __ready, memory_order_acquire,
	      static_cast<__cxx14_futex_ll>(__left.count())))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    // Provide a result to the shared state and make it ready.
    template <typename _Setter>
    void _M_set_result(_Setter __res, bool __ignore_failure = false)
    {
      bool __did_set = false;
      _Set_result_op<_Setter> __op(this, &__res, &__did_set);
      call_once(_M_once, __op);
      if (__did_set)
	_M_status._M_store_notify_all(__ready, memory_order_release);
      else if (!__ignore_failure)
	__throw_future_error(static_cast<int>(future_errc::promise_already_satisfied));
    }

    // Provide a result but delay making it ready until thread exit.
    // C++98 无 __at_thread_exit 设施：退化为立即就绪（文档化差异）。
    template <typename _Setter>
    void _M_set_delayed_result(_Setter __res, weak_ptr<_State_baseV2>)
    {
      _M_set_result(__res, false);
    }

    // Abandon this shared state.
    void _M_break_promise(_Ptr_type __res)
    {
      if (static_cast<bool>(__res))
	{
	  error_code __ec(make_error_code(future_errc::broken_promise));
	  __res->_M_error = ::cxx14::make_exception_ptr(future_error(__ec));
	  // This function is only called when the last asynchronous result
	  // provider is abandoning this shared state.
	  _M_result.swap(__res);
	  _M_status._M_store_notify_all(__ready,
					memory_order_release);
	}
    }

    // Called when this object is first passed to a future.
    void _M_set_retrieved_flag()
    {
      if (_M_retrieved.test_and_set())
	__throw_future_error(static_cast<int>(future_errc::future_already_retrieved));
    }

    template <typename _Tp>
    static void _S_check(const shared_ptr<_Tp> &__p)
    {
      if (!static_cast<bool>(__p))
	__throw_future_error(static_cast<int>(future_errc::no_state));
    }

  private:
    template <typename _Setter>
    struct _Set_result_op
    {
      _State_baseV2 *_M_this;
      _Setter *_M_setter;
      bool *_M_did_set;

      _Set_result_op(_State_baseV2 *__t, _Setter *__s, bool *__d)
	  : _M_this(__t), _M_setter(__s), _M_did_set(__d)
      {
      }

      void operator()()
      {
	_Ptr_type __res = (*_M_setter)();
	*_M_did_set = true;
	_M_this->_M_result.swap(__res);
      }
    };

    // Wait for completion of async function.
    virtual void _M_complete_async() { }

    // Return true if state corresponds to a deferred function.
    virtual bool _M_is_deferred_future() const { return false; }
  };

  typedef _State_baseV2 _State_base;

public:
  // ---------------------------------------------------------------------
  // _Task_setter：运行 callable 并把结果/异常写入 _M_result。
  // ---------------------------------------------------------------------
  template <typename _PtrTp, typename _Fn, typename _Res>
  struct _Task_setter
  {
    _PtrTp operator()() const
    {
      try
	{
	  (*_M_result)->_M_set((*_M_fn)());
	}
      catch (...)
	{
	  (*_M_result)->_M_error = current_exception();
	}
      return *_M_result;
    }
    _PtrTp *_M_result;
    _Fn *_M_fn;
  };

  template <typename _Res_ptr, typename _Fn>
  static _Task_setter<_Res_ptr, _Fn, typename _Res_ptr::element_type::result_type>
  _S_task_setter(_Res_ptr &__ptr, _Fn &__call)
  {
    _Task_setter<_Res_ptr, _Fn, typename _Res_ptr::element_type::result_type> __s;
    __s._M_result = &__ptr;
    __s._M_fn = &__call;
    return __s;
  }

  // ---------------------------------------------------------------------
  // _Task_state_base / _Task_state（packaged_task 的共享状态）
  // ---------------------------------------------------------------------
  template <typename _Signature>
  class _Task_state_base;

  template <typename _Fn, typename _Alloc, typename _Signature>
  class _Task_state;

  // ---------------------------------------------------------------------
  // _Deferred_state / _Async_state_commonV2 / _Async_state_impl
  // ---------------------------------------------------------------------
  template <typename _BoundFn, typename _Res>
  class _Deferred_state;

  class _Async_state_commonV2;

  template <typename _BoundFn, typename _Res>
  class _Async_state_impl;

  template <typename _BoundFn>
  static shared_ptr<_State_base>
  _S_make_deferred_state(const _BoundFn &__fn);

  template <typename _BoundFn>
  static shared_ptr<_State_base>
  _S_make_async_state(const _BoundFn &__fn);
};
// GCC: __future_base::_Result 的引用/void 特化（C++98 不能在类内显式特化，
// 故与 GCC 一样放命名空间作用域定义）。
template <typename _Res>
struct __future_base::_Result<_Res &> : __future_base::_Result_base
{
  typedef _Res &result_type;

  _Result() throw() : _M_value_ptr() { }

  void _M_set(_Res &__res) throw() { _M_value_ptr = &__res; }

  _Res &_M_get() throw() { return *_M_value_ptr; }

private:
  _Res *_M_value_ptr;

  void _M_destroy() { }
};

template <>
struct __future_base::_Result<void> : __future_base::_Result_base
{
  typedef void result_type;

private:
  void _M_destroy() { }
};

template <typename _PtrTp, typename _Fn>
struct __future_base::_Task_setter<_PtrTp, _Fn, void>
{
  _PtrTp operator()() const
  {
    try
      {
	(*_M_fn)();
      }
    catch (...)
      {
	(*_M_result)->_M_error = current_exception();
      }
    return *_M_result;
  }
  _PtrTp *_M_result;
  _Fn *_M_fn;
};


// ===========================================================================
// detail::_Bind_simple —— GCC std::__bind_simple 的 C++98 定长等价
// ===========================================================================
namespace detail
{

template <typename _Tp>
struct _Unwrap_arg
{
  static _Tp &_M_get(_Tp &__t) { return __t; }
};

template <typename _Tp>
struct _Unwrap_arg<reference_wrapper<_Tp> >
{
  static _Tp &_M_get(reference_wrapper<_Tp> &__t) { return __t.get(); }
};

template <typename _Tp>
struct _Bind_stored
{
  typedef typename decay<_Tp>::type type;
};

// 绑定实参存储：左值引用保持引用语义（reference_wrapper 载体），其余按值
// decay 存储。C++98 无转发引用，故构造形参也按 param 区分（避免 const T& &）。
template <typename _Tp>
struct _Bind_store
{
  typedef typename decay<_Tp>::type type;
  typedef const _Tp &param;
  static type _M_make(const _Tp &__t) { return type(__t); }
};

template <typename _Tp>
struct _Bind_store<_Tp &>
{
  typedef reference_wrapper<_Tp> type;
  typedef _Tp &param;
  static type _M_make(_Tp &__t) { return type(__t); }
};

template <typename _Fn, typename _TL>
struct _Bind_simple;


template <typename _Fn>
struct _Bind_simple<_Fn, null_type >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type()>::type result_type;

  _Fn _M_fn;

  explicit _Bind_simple(const _Fn &__fn) : _M_fn(__fn) { }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn);
  }
};

template <typename _Fn, typename _A0>
struct _Bind_simple<_Fn, typelist<_A0, null_type > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0));
  }
};

template <typename _Fn, typename _A0, typename _A1>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2)), _M_a3(_Bind_store<_A3>::_M_make(__a3))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get(_M_a3));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2)), _M_a3(_Bind_store<_A3>::_M_make(__a3)), _M_a4(_Bind_store<_A4>::_M_make(__a4))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get(_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get(_M_a4));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2)), _M_a3(_Bind_store<_A3>::_M_make(__a3)), _M_a4(_Bind_store<_A4>::_M_make(__a4)), _M_a5(_Bind_store<_A5>::_M_make(__a5))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get(_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get(_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get(_M_a5));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2)), _M_a3(_Bind_store<_A3>::_M_make(__a3)), _M_a4(_Bind_store<_A4>::_M_make(__a4)), _M_a5(_Bind_store<_A5>::_M_make(__a5)), _M_a6(_Bind_store<_A6>::_M_make(__a6))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get(_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get(_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get(_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get(_M_a6));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<
      typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>::type result_type;

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;
  typename _Bind_store<_A7>::type _M_a7;

  _Bind_simple(const _Fn &__fn, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6, typename _Bind_store<_A7>::param __a7)
      : _M_fn(__fn), _M_a0(_Bind_store<_A0>::_M_make(__a0)), _M_a1(_Bind_store<_A1>::_M_make(__a1)), _M_a2(_Bind_store<_A2>::_M_make(__a2)), _M_a3(_Bind_store<_A3>::_M_make(__a3)), _M_a4(_Bind_store<_A4>::_M_make(__a4)), _M_a5(_Bind_store<_A5>::_M_make(__a5)), _M_a6(_Bind_store<_A6>::_M_make(__a6)), _M_a7(_Bind_store<_A7>::_M_make(__a7))
  {
  }

  result_type operator()()
  {
    return cxx14::invoke(_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get(_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get(_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get(_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get(_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get(_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get(_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get(_M_a6), _Unwrap_arg<typename _Bind_store<_A7>::type>::_M_get(_M_a7));
  }
};

} // namespace detail

// ===========================================================================
// GCC 6.4 <future> L1366-1588：_Task_state_base / _Task_state（0~8 元定长）
// ===========================================================================

template <typename _Res>
class __future_base::_Task_state_base<_Res()>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run() = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed( weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res>
class __future_base::_Task_state<_Fn, _Alloc, _Res()>
    : public __future_base::_Task_state_base<_Res()>
{
  typedef __future_base::_Task_state_base<_Res()> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run()
  {
    detail::_Bind_simple<_Fn, null_type > __boundfn(_M_fn);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, null_type >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed( weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, null_type > __boundfn(_M_fn);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, null_type >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res()> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res()>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0>
class __future_base::_Task_state_base<_Res(_A0)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0)>
    : public __future_base::_Task_state_base<_Res(_A0)>
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, null_type > > __boundfn(_M_fn, __a0);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, null_type > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, null_type > > __boundfn(_M_fn, __a0);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, null_type > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state_base<_Res(_A0, _A1)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type > > > __boundfn(_M_fn, __a0, __a1);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type > > > __boundfn(_M_fn, __a0, __a1);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __boundfn(_M_fn, __a0, __a1, __a2);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __boundfn(_M_fn, __a0, __a1, __a2);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(_M_fn));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) = 0;

  // Invoke the stored task and make the state ready at thread exit.
  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7,  weak_ptr<_State_baseV2> __self) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual void _M_run_delayed(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7,  weak_ptr<_State_baseV2> __self)
  {
    detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __boundfn(_M_fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_delayed_result(__set, __self);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(_M_fn));
  }

  _Fn _M_fn;
};


// ===========================================================================
// GCC 6.4 <future> L1588-1760：_Deferred_state / _Async_state_commonV2 /
//                               _Async_state_impl / _S_make_*_state
// ===========================================================================
namespace detail
{
struct _Join_thread
{
  thread *_M_thread;
  void operator()()
  {
    if (_M_thread->joinable())
      _M_thread->join();
  }
};
} // namespace detail

template <typename _BoundFn, typename _Res>
class __future_base::_Deferred_state : public __future_base::_State_base
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

public:
  explicit _Deferred_state(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
  }

private:
  _Ptr_type _M_result;
  _BoundFn _M_fn;

  // Run the deferred function.
  virtual void _M_complete_async()
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set, true);
  }

  virtual bool _M_is_deferred_future() const { return true; }
};

// Common functionality hoisted out of the _Async_state_impl template.
class __future_base::_Async_state_commonV2 : public __future_base::_State_base
{
protected:
  virtual ~_Async_state_commonV2() { }

  virtual void _M_complete_async() { _M_join(); }

  void _M_join()
  {
    detail::_Join_thread __op;
    __op._M_thread = &_M_thread;
    call_once(_M_once, __op);
  }

  thread _M_thread;
  once_flag _M_once;
};

template <typename _BoundFn, typename _Res>
class __future_base::_Async_state_impl : public __future_base::_Async_state_commonV2
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  struct _Runner
  {
    _Async_state_impl *_M_p;
    void operator()() { _M_p->_M_run_async(); }
  };

  _Ptr_type _M_result;
  _BoundFn _M_fn;

  void _M_run_async()
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set);
  }

public:
  explicit _Async_state_impl(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
    _Runner __r;
    __r._M_p = this;
    thread __t(__r);
    _M_thread = cxx14::move(__t);
  }

  // Must not destroy _M_result and _M_fn until the thread finishes.
  ~_Async_state_impl()
  {
    if (_M_thread.joinable())
      _M_thread.join();
  }
};

template <typename _BoundFn>
shared_ptr<__future_base::_State_base>
__future_base::_S_make_deferred_state(const _BoundFn &__fn)
{
  typedef typename _BoundFn::result_type __res_type;
  typedef _Deferred_state<_BoundFn, __res_type> __state_type;
  return shared_ptr<_State_base>(new __state_type(__fn));
}

template <typename _BoundFn>
shared_ptr<__future_base::_State_base>
__future_base::_S_make_async_state(const _BoundFn &__fn)
{
  typedef typename _BoundFn::result_type __res_type;
  typedef _Async_state_impl<_BoundFn, __res_type> __state_type;
  return shared_ptr<_State_base>(new __state_type(__fn));
}

// ===========================================================================
// GCC 6.4 <future> L659-1030：__basic_future / future / shared_future
// ===========================================================================
template <typename _Res>
class __basic_future : public __future_base
{
protected:
  typedef shared_ptr<_State_base> __state_type;
  typedef __future_base::_Result<_Res> &__result_type;

private:
  __state_type _M_state;

public:
  bool valid() const throw() { return static_cast<bool>(_M_state); }

  void wait() const
  {
    _State_base::_S_check(_M_state);
    _M_state->wait();
  }

  template <typename _Rep, typename _Period>
  future_status wait_for(const chrono::duration<_Rep, _Period> &__rel) const
  {
    _State_base::_S_check(_M_state);
    return _M_state->wait_for(__rel);
  }

  template <typename _Clock, typename _Duration>
  future_status wait_until(const chrono::time_point<_Clock, _Duration> &__abs) const
  {
    _State_base::_S_check(_M_state);
    return _M_state->wait_until(__abs);
  }

protected:
  // Wait for the state to be ready and rethrow any stored exception.
  __result_type _M_get_result() const
  {
    _State_base::_S_check(_M_state);
    _Result_base &__res = _M_state->wait();
    if (__res._M_error != exception_ptr())
      rethrow_exception(__res._M_error);
    return static_cast<__result_type>(__res);
  }

  void _M_swap(__basic_future &__that) throw()
  {
    _M_state.swap(__that._M_state);
  }

  // Construction of a future by promise::get_future().
  explicit __basic_future(const __state_type &__state) : _M_state(__state)
  {
    _State_base::_S_check(_M_state);
    _M_state->_M_set_retrieved_flag();
  }

  // C++98：future 拷贝构造/赋值用“共享状态 + 源清空”模拟移动（见 future）。
  __basic_future(const __basic_future &__that) throw() : _M_state(__that._M_state) { }

  void _M_clear_state() throw() { _M_state.reset(); }

  // Copy construction from a shared_future.
  explicit __basic_future(const shared_future<_Res> &) throw();

  // Move construction from a shared_future.
  explicit __basic_future(const tag<shared_future<_Res> > &) throw();

  // Move construction from a future.
  explicit __basic_future(const tag<future<_Res> > &) throw();

  __basic_future() throw() : _M_state() { }

  struct _Reset
  {
    explicit _Reset(__basic_future &__fut) throw() : _M_fut(__fut) { }
    ~_Reset() { _M_fut._M_state.reset(); }
    __basic_future &_M_fut;
  };
};

// ===========================================================================
// future / shared_future（0 元/引用/void 三形态）
// ===========================================================================
template <typename _Res>
class future : public __basic_future<_Res>
{
  friend class promise<_Res>;
  template <typename _Signature>
  friend class packaged_task;
  template <typename _Fn, typename _TL>
  friend future<typename __async_result_of<_Fn, _TL>::type> async(
      launch, const _Fn &);

  typedef __basic_future<_Res> _Base_type;
  typedef typename _Base_type::__state_type __state_type;

public:
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:
  future() throw() : _Base_type() { }

  // GCC: future(future&&) noexcept
  future(const tag<future> &__uf) throw() : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) throw()
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

  // GCC: future(const future&) = delete;
  // C++98：return-by-value 需要可访问拷贝构造；按 auto_ptr 风格“转移共享
  // 状态”（源自 C++11 future 的移动语义），文档化差异。
  future(const future &__uf) throw() : _Base_type(__uf)
  {
    const_cast<future &>(__uf)._M_clear_state();
  }

  future &operator=(const future &__uf) throw()
  {
    future __tmp(__uf);
    this->swap(__tmp);
    return *this;
  }

  _Res get()
  {
    typename _Base_type::_Reset __reset(*this);
    return _Base_type::_M_get_result()._M_value();
  }

  shared_future<_Res> share();

  void swap(future &__other) throw() { this->_M_swap(__other); }
};

template <typename _Res>
class future<_Res &> : public __basic_future<_Res &>
{
  friend class promise<_Res &>;
  template <typename _Signature>
  friend class packaged_task;

  typedef __basic_future<_Res &> _Base_type;
  typedef typename _Base_type::__state_type __state_type;

public:
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:
  future() throw() : _Base_type() { }

  future(const tag<future> &__uf) throw() : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) throw()
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

  future(const future &__uf) throw() : _Base_type(__uf)
  {
    const_cast<future &>(__uf)._M_clear_state();
  }

  future &operator=(const future &__uf) throw()
  {
    future __tmp(__uf);
    this->swap(__tmp);
    return *this;
  }

  _Res &get()
  {
    typename _Base_type::_Reset __reset(*this);
    return _Base_type::_M_get_result()._M_get();
  }

  shared_future<_Res &> share();

  void swap(future &__other) throw() { this->_M_swap(__other); }
};

template <>
class future<void> : public __basic_future<void>
{
  friend class promise<void>;
  template <typename _Signature>
  friend class packaged_task;

  typedef __basic_future<void> _Base_type;
  typedef _Base_type::__state_type __state_type;

public:
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:
  future() throw() : _Base_type() { }

  future(const tag<future> &__uf) throw() : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) throw()
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

  future(const future &__uf) throw() : _Base_type(__uf)
  {
    const_cast<future &>(__uf)._M_clear_state();
  }

  future &operator=(const future &__uf) throw()
  {
    future __tmp(__uf);
    this->swap(__tmp);
    return *this;
  }

  void get()
  {
    _Base_type::_Reset __reset(*this);
    _Base_type::_M_get_result();
  }

  shared_future<void> share();

  void swap(future &__other) throw() { this->_M_swap(__other); }
};

template <typename _Res>
class shared_future : public __basic_future<_Res>
{
  typedef __basic_future<_Res> _Base_type;

public:
  shared_future() throw() : _Base_type() { }

  shared_future(const tag<future<_Res> > &__uf) throw() : _Base_type(__uf) { }

  // GCC: shared_future(const shared_future&) = default;
  shared_future(const shared_future &__sf) throw() : _Base_type(__sf) { }

  // GCC: shared_future(shared_future&&) noexcept
  shared_future(const tag<shared_future> &__sf) throw() : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) throw()
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  // GCC: explicit shared_future(future<_Res>&&) noexcept
  const _Res &get() const { return _Base_type::_M_get_result()._M_value(); }

  void swap(shared_future &__other) throw() { this->_M_swap(__other); }
};

template <typename _Res>
class shared_future<_Res &> : public __basic_future<_Res &>
{
  typedef __basic_future<_Res &> _Base_type;

public:
  shared_future() throw() : _Base_type() { }

  shared_future(const tag<future<_Res &> > &__uf) throw() : _Base_type(__uf) { }

  shared_future(const shared_future &__sf) throw() : _Base_type(__sf) { }

  shared_future(const tag<shared_future> &__sf) throw() : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) throw()
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  _Res &get() const { return _Base_type::_M_get_result()._M_get(); }

  void swap(shared_future &__other) throw() { this->_M_swap(__other); }
};

template <>
class shared_future<void> : public __basic_future<void>
{
  typedef __basic_future<void> _Base_type;

public:
  shared_future() throw() : _Base_type() { }

  shared_future(const tag<future<void> > &__uf) throw() : _Base_type(__uf) { }

  shared_future(const shared_future &__sf) throw() : _Base_type(__sf) { }

  shared_future(const tag<shared_future> &__sf) throw() : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) throw()
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  void get() const { _Base_type::_M_get_result(); }

  void swap(shared_future &__other) throw() { this->_M_swap(__other); }
};

// ===========================================================================
// promise（值/引用/void 三形态）
// ===========================================================================
namespace detail
{
template <typename _Res, typename _Ptr>
struct _Promise_value_setter
{
  _Ptr *_M_storage;
  const _Res *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return *_M_storage;
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_ref_setter
{
  _Ptr *_M_storage;
  _Res *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return *_M_storage;
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_tag_setter
{
  _Ptr *_M_storage;
  const tag<_Res> *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return *_M_storage;
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_exception_setter
{
  _Ptr *_M_storage;
  const exception_ptr *_M_error;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_error = *_M_error;
    return *_M_storage;
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_void_setter
{
  _Ptr *_M_storage;
  _Ptr operator()() const { return *_M_storage; }
};
} // namespace detail

template <typename _Res>
class promise
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

  void _M_check_state() const
  {
    _State::_S_check(_M_future);
  }

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:

  ~promise()
  {
    if (static_cast<bool>(_M_future) && !_M_future.unique())
      _M_future->_M_break_promise(_M_storage);
  }

  promise &operator=(const tag<promise> &__rhs) throw()
  {
    promise(cxx14::move(__rhs.get())).swap(*this);
    return *this;
  }

  void swap(promise &__rhs) throw()
  {
    _M_future.swap(__rhs._M_future);
    _M_storage.swap(__rhs._M_storage);
  }

  future<_Res> get_future() { return future<_Res>(_M_future); }

  void set_value(const _Res &__r)
  {
    _M_check_state();
    detail::_Promise_value_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_value(const tag<_Res> &__r)
  {
    _M_check_state();
    detail::_Promise_tag_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    _M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

  void set_value_at_thread_exit(const _Res &__r) { set_value(__r); }
  void set_value_at_thread_exit(const tag<_Res> &__r) { set_value(__r); }

  void set_exception_at_thread_exit(exception_ptr __p)
  {
    set_exception(__p);
  }
};

template <typename _Res>
inline void swap(promise<_Res> &__x, promise<_Res> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res>
class promise<_Res &>
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res &> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

  void _M_check_state() const { _State::_S_check(_M_future); }

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:

  ~promise()
  {
    if (static_cast<bool>(_M_future) && !_M_future.unique())
      _M_future->_M_break_promise(_M_storage);
  }

  promise &operator=(const tag<promise> &__rhs) throw()
  {
    promise(cxx14::move(__rhs.get())).swap(*this);
    return *this;
  }

  void swap(promise &__rhs) throw()
  {
    _M_future.swap(__rhs._M_future);
    _M_storage.swap(__rhs._M_storage);
  }

  future<_Res &> get_future() { return future<_Res &>(_M_future); }

  void set_value(_Res &__r)
  {
    _M_check_state();
    detail::_Promise_ref_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    _M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

  void set_value_at_thread_exit(_Res &__r) { set_value(__r); }
  void set_exception_at_thread_exit(exception_ptr __p) { set_exception(__p); }
};

template <typename _Res>
inline void swap(promise<_Res &> &__x, promise<_Res &> &__y) throw()
{
  __x.swap(__y);
}

template <>
class promise<void>
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<void> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

  void _M_check_state() const { _State::_S_check(_M_future); }

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:

  ~promise()
  {
    if (static_cast<bool>(_M_future) && !_M_future.unique())
      _M_future->_M_break_promise(_M_storage);
  }

  promise &operator=(const tag<promise> &__rhs) throw()
  {
    promise(cxx14::move(__rhs.get())).swap(*this);
    return *this;
  }

  void swap(promise &__rhs) throw()
  {
    _M_future.swap(__rhs._M_future);
    _M_storage.swap(__rhs._M_storage);
  }

  future<void> get_future() { return future<void>(_M_future); }

  void set_value()
  {
    _M_check_state();
    detail::_Promise_void_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    _M_check_state();
    detail::_Promise_exception_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

  void set_value_at_thread_exit() { set_value(); }
  void set_exception_at_thread_exit(exception_ptr __p) { set_exception(__p); }
};

inline void swap(promise<void> &__x, promise<void> &__y) throw()
{
  __x.swap(__y);
}

// ===========================================================================
// GCC 6.4 <future> L1473-1588：packaged_task（0~8 元定长）
// ===========================================================================

template <typename _Res>
class packaged_task<_Res()>
{
  typedef __future_base::_Task_state_base<_Res()> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()()
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run();
  }

  void make_ready_at_thread_exit()
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res>
inline void swap(packaged_task<_Res()> &__x,
               packaged_task<_Res()> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0>
class packaged_task<_Res(_A0)>
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0);
  }

  void make_ready_at_thread_exit(_A0 __a0)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0>
inline void swap(packaged_task<_Res(_A0)> &__x,
               packaged_task<_Res(_A0)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1>
class packaged_task<_Res(_A0, _A1)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1>
inline void swap(packaged_task<_Res(_A0, _A1)> &__x,
               packaged_task<_Res(_A0, _A1)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2>
class packaged_task<_Res(_A0, _A1, _A2)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
inline void swap(packaged_task<_Res(_A0, _A1, _A2)> &__x,
               packaged_task<_Res(_A0, _A1, _A2)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class packaged_task<_Res(_A0, _A1, _A2, _A3)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2, __a3);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __a3, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __a3, __a4, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __a3, __a4, __a5, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Task_state_base;
  template <typename> friend class future;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:

  ~packaged_task()
  {
    if (static_cast<bool>(_M_state) && !_M_state.unique())
      _M_state->_M_break_promise(_M_state->_M_result);
  }

  packaged_task &operator=(const tag<packaged_task> &__t) throw()
  {
    packaged_task(cxx14::move(__t.get())).swap(*this);
    return *this;
  }

  // GCC: packaged_task& operator=(const packaged_task&) = delete;

  void swap(packaged_task &__t) throw() { _M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_state); }

  future<_Res> get_future()
  {
    __future_base::_State_base::_S_check(_M_state);
    return future<_Res>(_M_state);
  }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    __future_base::_State_base::_S_check(_M_state);
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  void make_ready_at_thread_exit(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    __future_base::_State_base::_S_check(_M_state);
    weak_ptr<__future_base::_State_base> __self(_M_state);
    _M_state->_M_run_delayed(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __self);
  }

  void reset()
  {
    __future_base::_State_base::_S_check(_M_state);
    packaged_task __tmp;
    __tmp._M_state = _M_state;
    _M_state = _M_state->_M_reset();
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__y) throw()
{
  __x.swap(__y);
}


// ===========================================================================
// __basic_future 的跨类型构造（GCC L990-1030）
// ===========================================================================
template <typename _Res>
__basic_future<_Res>::__basic_future(const shared_future<_Res> &__sf) throw()
    : _M_state(__sf._M_state)
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<shared_future<_Res> > &__sf) throw()
    : _M_state(cxx14::move(__sf.get()._M_state))
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<future<_Res> > &__uf) throw()
    : _M_state(cxx14::move(__uf.get()._M_state))
{
}

template <typename _Res>
shared_future<_Res> future<_Res>::share()
{
  return shared_future<_Res>(cxx14::move(*this));
}

template <typename _Res>
shared_future<_Res &> future<_Res &>::share()
{
  return shared_future<_Res &>(cxx14::move(*this));
}

inline shared_future<void> future<void>::share()
{
  return shared_future<void>(cxx14::move(*this));
}

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch::_enum __policy, const _Fn &__fn)
{
  return async(launch(__policy), __fn);
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0)
{
  return async(launch(__policy), __fn, __a0);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1)
{
  return async(launch(__policy), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// ===========================================================================
// GCC 6.4 <future> L1706-1760：async（0~8 元定长）
// ===========================================================================

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn)
{
  typedef typename __async_result_of<_Fn, null_type >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, null_type > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, null_type >::type> >::type
async(const _Fn &__fn)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, null_type > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2, __a3);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2, __a3);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  __state = __future_base::_S_make_async_state(__bound);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
      __state = __future_base::_S_make_deferred_state(__bound);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}


// ===========================================================================
// 辅助：future_error 抛出（GCC bits/functexcept.h __throw_future_error）
// ===========================================================================
inline void __throw_future_error(int __err)
{
  throw future_error(error_code(__err, future_category()));
}

} // namespace cxx14

#endif // _CXX14_CONCURRENCY_FUTURE_HPP
