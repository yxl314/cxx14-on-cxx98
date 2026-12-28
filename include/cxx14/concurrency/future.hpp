// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <future>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2009-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_CONCURRENCY_FUTURE_HPP
#define CXX14_CONCURRENCY_FUTURE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/concurrency/abi_select_include.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/concurrency/detail/callable_store_include.hpp>
#include <cxx14/concurrency/detail/callable_invoke_include.hpp>
#include <cxx14/concurrency/detail/allocator_include.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

#if !CXX14_HAS_ITANIUM_EH && !CXX14_HAS_MSVC_EH
# error "cxx14/concurrency/future 依赖异常 ABI（exception_ptr）；当前平台无可用的 Itanium/MSVC EH ABI，future 不可用（error 模块仍可用，见 docs/cxx14差分-02-STL.md）"
#endif

namespace cxx14
{

struct future_errc
{
  enum _enum
  {
    future_already_retrieved = 1,
    promise_already_satisfied,
    no_state,
    broken_promise
  };

  CXX14_DETAIL_CONSTEXPR future_errc() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR future_errc(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

template <>
struct is_error_code_enum<future_errc> : public true_type
{
};

template <>
struct is_error_code_enum<future_errc::_enum> : public true_type
{
};

const error_category &future_category() CXX14_DETAIL_NOEXCEPT;

namespace __future_category_detail
{
class __future_category : public cxx14::error_category
{
public:
  __future_category() CXX14_DETAIL_NOEXCEPT { }

  virtual const char *name() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { return "future"; }

  virtual ::std::string message(int __i) const CXX14_DETAIL_OVERRIDE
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
}

inline const error_category &future_category() CXX14_DETAIL_NOEXCEPT
{
  static __future_category_detail::__future_category __cat;
  return __cat;
}

inline error_code make_error_code(future_errc __errc) CXX14_DETAIL_NOEXCEPT
{
  return error_code(static_cast<int>(__errc._M_e), future_category());
}

inline error_condition make_error_condition(future_errc __errc) CXX14_DETAIL_NOEXCEPT
{
  return error_condition(static_cast<int>(__errc._M_e), future_category());
}

class future_error : public ::std::logic_error
{
  error_code _M_code;

public:
  explicit future_error(error_code __ec)
      : ::std::logic_error("std::future_error: " + __ec.message()), _M_code(__ec)
  {
  }

  virtual ~future_error() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { }

  virtual const char *what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  {
    return ::std::logic_error::what();
  }

  const error_code &code() const CXX14_DETAIL_NOEXCEPT { return _M_code; }
};

struct launch
{
  enum _enum
  {
    async = 1,
    deferred = 2,
    any = 3,
    _all_bits = -1
  };

  CXX14_DETAIL_CONSTEXPR launch() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR launch(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) &
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) |
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) ^
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator~(launch __x) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(~static_cast<int>(__x._M_e)));
}

inline launch &operator&=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x & __y;
}

inline launch &operator|=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x | __y;
}

inline launch &operator^=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x ^ __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           & static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           | static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           & static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           | static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) & __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) | __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return __x ^ launch(__y);
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) ^ __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) ^ launch(__y);
}

inline CXX14_DETAIL_CONSTEXPR launch operator~(launch::_enum __x) CXX14_DETAIL_NOEXCEPT
{
  return ~launch(__x);
}

struct future_status
{
  enum _enum
  {
    ready,
    timeout,
    deferred
  };

  CXX14_DETAIL_CONSTEXPR future_status() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR future_status(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

namespace detail
{

#if CXX14_COMPILER_GNU_BEFORE_5000
template <bool _Has, typename _Fn, typename _Signature>
struct __async_result_base_impl
{
};

template <typename _Fn, typename _Signature>
struct __async_result_base_impl<true, _Fn, _Signature>
{
  typedef typename ::cxx14::functional_contract::result_of<_Signature>::type type;
};

template <typename _Fn, typename _Signature>
struct __async_result_base
    : __async_result_base_impl<
          ::cxx14::functional_contract::_Weak_has<typename decay<_Fn>::type>::value,
          _Fn, _Signature>
{
};
#else
template <typename _Fn, typename _Signature,
          bool = ::cxx14::functional_contract::_Weak_has<
              typename decay<_Fn>::type>::value>
struct __async_result_base
{
};

template <typename _Fn, typename _Signature>
struct __async_result_base<_Fn, _Signature, true>
{
  typedef typename ::cxx14::functional_contract::result_of<_Signature>::type type;
};
#endif

template <typename _Fn, typename _TL>
struct __async_result_of_impl;

template <typename _Fn>
struct __async_result_of_impl<_Fn, null_type>
  : __async_result_base<_Fn, typename decay<_Fn>::type()>
{
};

template <typename _Fn, typename _A0>
struct __async_result_of_impl<_Fn, typelist<_A0, null_type > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, null_type > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>
{
};

}

template <typename _Fn, typename _TL>
struct __async_result_of : detail::__async_result_of_impl<_Fn, _TL>
{
};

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

template <typename _Fn>
struct __async_enable_policy_less
  : enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value>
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

template <typename _Fn, typename _A0,
          bool = ::cxx14::functional_contract::_Weak_has<
              typename decay<_Fn>::type>::value>
struct __async_res_2_impl
{
};

template <typename _Fn, typename _A0>
struct __async_res_2_impl<_Fn, _A0, true>
{
  typedef typename __async_result_or_void<
      _Fn, typelist<_A0, null_type > >::type type;
};

template <typename _Fn, typename _A0>
struct __async_res_2 : __async_res_2_impl<_Fn, _A0>
{
};

template <typename _Res>
class future;

template <typename _Res>
class shared_future;

template <typename _Signature>
class packaged_task;

template <typename _Res>
class promise;

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn);

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const _Fn &__fn, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0);

#if CXX14_COMPILER_GNU_BEFORE_5000
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0);
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const _Fn &__fn, const _A0 &__a0, typename __async_enable_policy_less<_Fn>::type * = 0);
#endif

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1);

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7, typename __async_enable_policy_less<_Fn>::type * = 0);

CXX14_NORETURN inline void __throw_future_error(int __err);

struct __future_base
{
  struct _Result_base
  {
    exception_ptr _M_error;

    _Result_base() { }

    virtual void _M_destroy() = 0;

    virtual ~_Result_base() { }
  };

  template <typename _Res>
  struct _Result : _Result_base
  {
  private:
    ::cxx14::detail::aligned_buffer<_Res> _M_storage;
    bool _M_initialized;

  public:
    typedef _Res result_type;

    _Result() : _M_initialized(false) { }

    ~_Result() CXX14_DETAIL_OVERRIDE
    {
      if (_M_initialized)
	_M_value().~_Res();
    }

    _Res &_M_value() CXX14_DETAIL_NOEXCEPT
    {
      return *_M_storage._M_ptr();
    }

    const _Res &_M_value() const CXX14_DETAIL_NOEXCEPT
    {
      return *_M_storage._M_ptr();
    }

    void _M_set(const _Res &__res)
    {
      ::new (_M_storage._M_addr()) _Res(__res);
      _M_initialized = true;
    }

    void _M_set(const tag<_Res> &__res)
    {
      ::new (_M_storage._M_addr())
	  _Res(cxx14::move_if_noexcept(__res.get()));
      _M_initialized = true;
    }

  private:
    void _M_destroy() CXX14_DETAIL_OVERRIDE { }
  };

  typedef shared_ptr<_Result_base> _Ptr_type;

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
    ::cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<> _M_status;
    atomic_flag _M_retrieved;
    once_flag _M_once;

  public:
    _State_baseV2() CXX14_DETAIL_NOEXCEPT
	: _M_result(), _M_status(__not_ready), _M_retrieved(), _M_once()
    {
      _M_retrieved.clear();
    }

    virtual ~_State_baseV2() { }

    _Result_base &wait()
    {
      _M_complete_async();
      _M_status._M_load_when_equal(__ready);
      return *_M_result;
    }

    template <typename _Rep, typename _Period>
    future_status wait_for(const chrono::duration<_Rep, _Period> &__rel)
    {
      if (_M_status._M_load() == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      const __cxx14_futex_ll __rel_ns = static_cast<__cxx14_futex_ll>(
	  detail::concurrency::native_backend::to_backend_rel_ns(__rel).count());
      if (_M_status._M_load_when_equal_for(__ready,
					   __rel_ns))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    template <typename _Clock, typename _Duration>
    future_status wait_until(const chrono::time_point<_Clock, _Duration> &__abs)
    {
      if (_M_status._M_load() == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      const __cxx14_futex_ll __left_ns = static_cast<__cxx14_futex_ll>(
	  detail::concurrency::native_backend::
	    to_backend_rel_ns_until(__abs).count());
      if (_M_status._M_load_when_equal_for(__ready, __left_ns))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    template <typename _Setter>
    void _M_set_result(_Setter __res, bool __ignore_failure = false)
    {
      bool __did_set = false;
      _Set_result_op<_Setter> __op(this, &__res, &__did_set);
      call_once(_M_once, __op);
      if (__did_set)
	_M_status._M_store_notify_all(__ready);
      else if (!__ignore_failure)
	__throw_future_error(static_cast<int>(future_errc::promise_already_satisfied));
    }

    void _M_break_promise(_Ptr_type __res)
    {
      if (static_cast<bool>(__res))
	{
	  error_code __ec(make_error_code(future_errc::broken_promise));
	  __res->_M_error = ::cxx14::make_exception_ptr(future_error(__ec));
	  _M_result.swap(__res);
	  _M_status._M_store_notify_all(__ready);
	}
    }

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

    virtual void _M_complete_async() { }

    virtual bool _M_is_deferred_future() const { return false; }
  };

  typedef _State_baseV2 _State_base;

public:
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
      return cxx14::move(*_M_result);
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

  template <typename _Signature>
  class _Task_state_base;

  template <typename _Fn, typename _Alloc, typename _Signature>
  class _Task_state;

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

namespace detail
{
template <typename _Fn, typename _Alloc>
struct _Task_state_reset
{
  _Alloc _M_alloc;

  explicit _Task_state_reset(const _Alloc &__a) : _M_alloc(__a) { }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const cxx14::tag<_Fn> &__t) const
  {
    return cxx14::allocate_shared<_State>(_M_alloc, allocator_arg, _M_alloc, __t);
  }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const _Fn &__fn) const
  {
    return cxx14::allocate_shared<_State>(_M_alloc, allocator_arg, _M_alloc, __fn);
  }
};

template <typename _Fn>
struct _Task_state_reset<_Fn, void>
{
  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const cxx14::tag<_Fn> &__t) const
  {
    return shared_ptr<_Base>(new _State(__t));
  }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const _Fn &__fn) const
  {
    return shared_ptr<_Base>(new _State(__fn));
  }
};
}

template <typename _Res>
struct __future_base::_Result<_Res &> : __future_base::_Result_base
{
  typedef _Res &result_type;

  _Result() CXX14_DETAIL_NOEXCEPT : _M_value_ptr() { }

  void _M_set(_Res &__res) CXX14_DETAIL_NOEXCEPT { _M_value_ptr = &__res; }

  _Res &_M_get() CXX14_DETAIL_NOEXCEPT { return *_M_value_ptr; }

private:
  _Res *_M_value_ptr;

  void _M_destroy() CXX14_DETAIL_OVERRIDE { }
};

template <>
struct __future_base::_Result<void> : __future_base::_Result_base
{
  typedef void result_type;

private:
  void _M_destroy() CXX14_DETAIL_OVERRIDE { }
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
    return cxx14::move(*_M_result);
  }
  _PtrTp *_M_result;
  _Fn *_M_fn;
};

namespace detail
{

template <typename _Fn, typename _TL = null_type>
struct _Bind_simple;

template <typename _Fn>
struct _Bind_simple<_Fn, null_type>
    : public cxx14::detail::callable::_Bound_call<_Fn, null_type>,
      public cxx14::detail::callable::_Bound_result<_Fn, null_type>
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, null_type> _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, null_type>::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t)
      : _Base(__t) { }

  explicit _Bind_simple(const _Fn &__fn) : _Base(__fn) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0>
struct _Bind_simple<_Fn, typelist<_A0, null_type> >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__t, __a0) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__fn, __a0) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type> > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__t, __a0, __a1) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__fn, __a0, __a1) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__t, __a0, __a1, __a2) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__fn, __a0, __a1, __a2) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__t, __a0, __a1, __a2, __a3) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__fn, __a0, __a1, __a2, __a3) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, bool = is_member_pointer<_Fn>::value>
struct _Task_call_holder
{
  typedef _Fn type;

  explicit _Task_call_holder(_Fn &__f) : _M_ref(__f) { }

  type &_M_get() { return _M_ref; }

private:
  _Fn &_M_ref;
};

template <typename _Fn>
struct _Task_call_holder<_Fn, true>
{
  typedef _Mem_fn<_Fn> type;

  explicit _Task_call_holder(_Fn &__f) : _M_fn(cxx14::mem_fn(__f)) { }

  type &_M_get() { return _M_fn; }

private:
  type _M_fn;
};

template <typename _Res, typename _Fn, typename _TL = null_type>
struct _Task_functor;

template <typename _Res, typename _Fn>
struct _Task_functor<_Res, _Fn, null_type>
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  _Res operator()() const
  { return _M_call(typename is_void<_Res>::type()); }

private:
  _Res _M_call(cxx14::false_type) const { return (*_M_fn)(); }
  void _M_call(cxx14::true_type) const { (*_M_fn)(); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1>
struct _Task_functor<_Res, _Fn, typelist<_A1, null_type > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1>
  _Res operator()(_T1 &__a1) const
  { return _M_call(typename is_void<_Res>::type(), __a1); }

private:
  template <typename _T1>
  _Res _M_call(cxx14::false_type, _T1 &__a1) const
  { return (*_M_fn)(__a1); }

  template <typename _T1>
  void _M_call(cxx14::true_type, _T1 &__a1) const
  { (*_M_fn)(__a1); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, null_type > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2>
  _Res operator()(_T1 &__a1, _T2 &__a2) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2); }

private:
  template <typename _T1, typename _T2>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2) const
  { return (*_M_fn)(__a1, __a2); }

  template <typename _T1, typename _T2>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2) const
  { (*_M_fn)(__a1, __a2); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3); }

private:
  template <typename _T1, typename _T2, typename _T3>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { return (*_M_fn)(__a1, __a2, __a3); }

  template <typename _T1, typename _T2, typename _T3>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { (*_M_fn)(__a1, __a2, __a3); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4); }

  template <typename _T1, typename _T2, typename _T3, typename _T4>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { (*_M_fn)(__a1, __a2, __a3, __a4); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

  _Fn *_M_fn;
};

}

template <typename _Res>
class __future_base::_Task_state_base<_Res()>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run() = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res>
class __future_base::_Task_state<_Fn, _Alloc, _Res()> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res()>
{
  typedef __future_base::_Task_state_base<_Res()> _Base;

public:

  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, null_type > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, null_type> __boundfn((_Direct_fn(__call._M_get())));
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, null_type>, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res()> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0>
class __future_base::_Task_state_base<_Res(_A0)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0)>
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, null_type > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, null_type > > __boundfn((_Direct_fn(__call._M_get())), __a0);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, null_type > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state_base<_Res(_A0, _A1)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, null_type > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, null_type > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, null_type > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5, __a6);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) CXX14_DETAIL_OVERRIDE
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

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
}

template <typename _BoundFn, typename _Res>
class __future_base::_Deferred_state CXX14_DETAIL_FINAL : public __future_base::_State_base
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

public:
  explicit _Deferred_state(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
  }

  template <typename _Fn>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
  }

  template <typename _Fn, typename _A0>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
  }

  template <typename _Fn, typename _A0, typename _A1>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
  {
  }

private:
  _Ptr_type _M_result;
  _BoundFn _M_fn;

  virtual void _M_complete_async() CXX14_DETAIL_OVERRIDE
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set, true);
  }

  virtual bool _M_is_deferred_future() const CXX14_DETAIL_OVERRIDE { return true; }
};

class __future_base::_Async_state_commonV2 : public __future_base::_State_base
{
protected:
  virtual ~_Async_state_commonV2() CXX14_DETAIL_OVERRIDE { }

  virtual void _M_complete_async() CXX14_DETAIL_OVERRIDE { _M_join(); }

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
class __future_base::_Async_state_impl CXX14_DETAIL_FINAL : public __future_base::_Async_state_commonV2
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

  template <typename _Fn>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  ~_Async_state_impl() CXX14_DETAIL_OVERRIDE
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

template <typename _Res>
class __basic_future : public __future_base
{
protected:
  typedef shared_ptr<_State_base> __state_type;
  typedef __future_base::_Result<_Res> &__result_type;

private:
  mutable __state_type _M_state;

public:
  bool valid() const CXX14_DETAIL_NOEXCEPT { return static_cast<bool>(_M_state); }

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
  __result_type _M_get_result() const
  {
    _State_base::_S_check(_M_state);
    _Result_base &__res = _M_state->wait();
    if (__res._M_error != exception_ptr())
      rethrow_exception(__res._M_error);
    return static_cast<__result_type>(__res);
  }

  void _M_swap(__basic_future &__that) CXX14_DETAIL_NOEXCEPT
  {
    _M_state.swap(__that._M_state);
  }

  explicit __basic_future(const __state_type &__state) : _M_state(__state)
  {
    _State_base::_S_check(_M_state);
    _M_state->_M_set_retrieved_flag();
  }

  __basic_future(const __basic_future &__that) CXX14_DETAIL_NOEXCEPT : _M_state(__that._M_state) { }

  void _M_clear_state() const CXX14_DETAIL_NOEXCEPT { _M_state.reset(); }

  explicit __basic_future(const shared_future<_Res> &) CXX14_DETAIL_NOEXCEPT;

  explicit __basic_future(const tag<shared_future<_Res> > &) CXX14_DETAIL_NOEXCEPT;

  explicit __basic_future(const tag<future<_Res> > &) CXX14_DETAIL_NOEXCEPT;

  __basic_future() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  struct _Reset
  {
    explicit _Reset(__basic_future &__fut) CXX14_DETAIL_NOEXCEPT : _M_fut(__fut) { }
    ~_Reset() { _M_fut._M_state.reset(); }
    __basic_future &_M_fut;
  };
};

namespace detail
{
template <typename _Res>
struct _Future_get_result
{
  typedef _Res type;
  static type _M_get(__future_base::_Result<_Res> &__r) { return __r._M_value(); }
};

template <typename _Res>
struct _Future_get_result<_Res &>
{
  typedef _Res &type;
  static type _M_get(__future_base::_Result<_Res &> &__r) { return __r._M_get(); }
};

template <>
struct _Future_get_result<void>
{
  typedef void type;
  static void _M_get(__future_base::_Result<void> &__r) { (void) __r; }
};

template <typename _Res>
struct _Shared_future_get_result
{
  typedef const _Res &type;
  static type _M_get(__future_base::_Result<_Res> &__r) { return __r._M_value(); }
};

template <typename _Res>
struct _Shared_future_get_result<_Res &>
{
  typedef _Res &type;
  static type _M_get(__future_base::_Result<_Res &> &__r) { return __r._M_get(); }
};

template <>
struct _Shared_future_get_result<void>
{
  typedef void type;
  static void _M_get(__future_base::_Result<void> &__r) { (void) __r; }
};
}

template <typename _Res>
future<_Res>
__make_future_from_state(const shared_ptr<__future_base::_State_base> &__state);

template <typename _Res>
class future : public __basic_future<_Res>
{
  friend class promise<_Res>;
  template <typename _Signature>
  friend class packaged_task;

  template <typename _R>
  friend future<_R>
  __make_future_from_state(const shared_ptr<__future_base::_State_base> &__state);

  typedef __basic_future<_Res> _Base_type;
  typedef typename _Base_type::__state_type __state_type;

private:
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:

  class _Future_ref
  {
    friend class future;
    explicit _Future_ref(future *__p) CXX14_DETAIL_NOEXCEPT : _M_p(__p) { }
    future *_M_p;
  };

  operator _Future_ref() CXX14_DETAIL_NOEXCEPT { return _Future_ref(this); }

  future(_Future_ref __ref) CXX14_DETAIL_NOEXCEPT : _Base_type(*__ref._M_p)
  { __ref._M_p->_M_clear_state(); }

  future() CXX14_DETAIL_NOEXCEPT : _Base_type() { }

  future(const tag<future> &__uf) CXX14_DETAIL_NOEXCEPT : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) CXX14_DETAIL_NOEXCEPT
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

private:
  future(future &__uf);

  future &operator=(const future &);

public:
  typename detail::_Future_get_result<_Res>::type get()
  {
    typename _Base_type::_Reset __reset(*this);
    return detail::_Future_get_result<_Res>::_M_get(this->_M_get_result());
  }

  shared_future<_Res> share();

  void swap(future &__other) CXX14_DETAIL_NOEXCEPT { this->_M_swap(__other); }
};

template <typename _Res>
future<_Res>
__make_future_from_state(const shared_ptr<__future_base::_State_base> &__state)
{
  return future<_Res>(__state);
}

template <typename _Res>
class shared_future : public __basic_future<_Res>
{
  typedef __basic_future<_Res> _Base_type;

public:
  shared_future() CXX14_DETAIL_NOEXCEPT : _Base_type() { }

  shared_future(const tag<future<_Res> > &__uf) CXX14_DETAIL_NOEXCEPT : _Base_type(__uf) { }

  shared_future(const shared_future &__sf) CXX14_DETAIL_NOEXCEPT : _Base_type(__sf) { }

  shared_future(const tag<shared_future> &__sf) CXX14_DETAIL_NOEXCEPT : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) CXX14_DETAIL_NOEXCEPT
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  typename detail::_Shared_future_get_result<_Res>::type get() const
  {
    return detail::_Shared_future_get_result<_Res>::_M_get(
        this->_M_get_result());
  }

  void swap(shared_future &__other) CXX14_DETAIL_NOEXCEPT { this->_M_swap(__other); }
};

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
    return cxx14::move(*_M_storage);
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
    return cxx14::move(*_M_storage);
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
    return cxx14::move(*_M_storage);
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
    return cxx14::move(*_M_storage);
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_void_setter
{
  _Ptr *_M_storage;
  _Ptr operator()() const { return cxx14::move(*_M_storage); }
};
}

namespace detail
{
template <typename _Derived, typename _State_ptr, typename _Storage_ptr>
class _Promise_ops
{
protected:
  _Derived &_M_self() CXX14_DETAIL_NOEXCEPT { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const CXX14_DETAIL_NOEXCEPT
  { return static_cast<const _Derived &>(*this); }

  void _M_check_state() const
  { __future_base::_State_base::_S_check(_M_self()._M_future); }

  void _M_break_promise() CXX14_DETAIL_NOEXCEPT
  {
    if (static_cast<bool>(_M_self()._M_future)
        && _M_self()._M_future.use_count() != 1)
      _M_self()._M_future->_M_break_promise(_M_self()._M_storage);
  }

public:
  _Derived &operator=(const tag<_Derived> &__rhs) CXX14_DETAIL_NOEXCEPT
  {
    _Derived __tmp(cxx14::move(__rhs.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__rhs) CXX14_DETAIL_NOEXCEPT
  {
    _M_self()._M_future.swap(__rhs._M_future);
    _M_self()._M_storage.swap(__rhs._M_storage);
  }
};
}

template <typename _Res>
class promise
    : public detail::_Promise_ops<promise<_Res>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<_Res> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  promise &operator=(const promise &);

public:
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<_Res> get_future() { return future<_Res>(_M_future); }

  void set_value(const _Res &__r)
  {
    this->_M_check_state();
    detail::_Promise_value_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_value(const tag<_Res> &__r)
  {
    this->_M_check_state();
    detail::_Promise_tag_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

template <typename _Res>
inline void swap(promise<_Res> &__x, promise<_Res> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res>
class promise<_Res &>
    : public detail::_Promise_ops<promise<_Res &>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<_Res &> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res &> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  promise &operator=(const promise &);

public:
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<_Res &> get_future() { return future<_Res &>(_M_future); }

  void set_value(_Res &__r)
  {
    this->_M_check_state();
    detail::_Promise_ref_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

template <typename _Res>
inline void swap(promise<_Res &> &__x, promise<_Res &> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <>
class promise<void>
    : public detail::_Promise_ops<promise<void>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<void> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<void> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  promise &operator=(const promise &);

public:
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<void> get_future() { return future<void>(_M_future); }

  void set_value()
  {
    this->_M_check_state();
    detail::_Promise_void_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

inline void swap(promise<void> &__x, promise<void> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

namespace detail
{
template <typename _Derived, typename _Res, typename _Task_state_base>
class _Packaged_task_ops
{
protected:
  _Derived &_M_self() CXX14_DETAIL_NOEXCEPT { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const CXX14_DETAIL_NOEXCEPT
  { return static_cast<const _Derived &>(*this); }

  void _M_check() const
  { __future_base::_State_base::_S_check(_M_self()._M_state); }

  void _M_break_promise() CXX14_DETAIL_NOEXCEPT
  {
    if (static_cast<bool>(_M_self()._M_state)
        && _M_self()._M_state.use_count() != 1)
      _M_self()._M_state->_M_break_promise(_M_self()._M_state->_M_result);
  }

public:
  _Derived &operator=(const tag<_Derived> &__t) CXX14_DETAIL_NOEXCEPT
  {
    _Derived __tmp(cxx14::move(__t.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__t) CXX14_DETAIL_NOEXCEPT
  { _M_self()._M_state.swap(__t._M_state); }

  bool valid() const CXX14_DETAIL_NOEXCEPT { return static_cast<bool>(_M_self()._M_state); }

  future<_Res> get_future()
  {
    _M_check();
    return __make_future_from_state<_Res>(
        shared_ptr<__future_base::_State_base>(_M_self()._M_state));
  }

  void reset()
  {
    _M_check();
    _Derived __tmp;
    __tmp._M_state = _M_self()._M_state;
    _M_self()._M_state = _M_self()._M_state->_M_reset();
  }
};

template <typename _Signature, typename _Fn, typename _Alloc>
inline shared_ptr<__future_base::_Task_state_base<_Signature> >
__create_task_state(const _Fn &__fn, const _Alloc &__a)
{
  typedef typename decay<_Fn>::type _Fn2;
  typedef __future_base::_Task_state<_Fn2, _Alloc, _Signature> _State;
  return cxx14::allocate_shared<_State>(__a, allocator_arg, __a, __fn);
}

template <typename _Signature, typename _Fn, typename _Alloc>
inline shared_ptr<__future_base::_Task_state_base<_Signature> >
__create_task_state(const cxx14::tag<_Fn> &__t, const _Alloc &__a)
{
  typedef __future_base::_Task_state<_Fn, _Alloc, _Signature> _State;
  return cxx14::allocate_shared<_State>(__a, allocator_arg, __a, __t);
}
}

template <typename _Res>
class packaged_task<_Res()>
    : public detail::_Packaged_task_ops<packaged_task<_Res()>, _Res,
          __future_base::_Task_state_base<_Res()> >
{
  typedef __future_base::_Task_state_base<_Res()> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res()>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res()>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()()
  {
    this->_M_check();
    _M_state->_M_run();
  }
};

template <typename _Res>
inline void swap(packaged_task<_Res()> &__x,
               packaged_task<_Res()> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0>
class packaged_task<_Res(_A0)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0)>, _Res,
          __future_base::_Task_state_base<_Res(_A0)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0)
  {
    this->_M_check();
    _M_state->_M_run(__a0);
  }
};

template <typename _Res, typename _A0>
inline void swap(packaged_task<_Res(_A0)> &__x,
               packaged_task<_Res(_A0)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1>
class packaged_task<_Res(_A0, _A1)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1);
  }
};

template <typename _Res, typename _A0, typename _A1>
inline void swap(packaged_task<_Res(_A0, _A1)> &__x,
               packaged_task<_Res(_A0, _A1)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2>
class packaged_task<_Res(_A0, _A1, _A2)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
inline void swap(packaged_task<_Res(_A0, _A1, _A2)> &__x,
               packaged_task<_Res(_A0, _A1, _A2)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class packaged_task<_Res(_A0, _A1, _A2, _A3)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn, __a))
  {
  }

  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn, __a))
  {
  }

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  packaged_task &operator=(const packaged_task &);

  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const shared_future<_Res> &__sf) CXX14_DETAIL_NOEXCEPT
    : _M_state(__sf._M_state)
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<shared_future<_Res> > &__sf) CXX14_DETAIL_NOEXCEPT
    : _M_state(cxx14::move(__sf.get()._M_state))
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<future<_Res> > &__uf) CXX14_DETAIL_NOEXCEPT
    : _M_state(cxx14::move(__uf.get()._M_state))
{
}

template <typename _Res>
shared_future<_Res> future<_Res>::share()
{
  return shared_future<_Res>(cxx14::move(*this));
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
	  __bound_type __bound_fn(__fn);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const _Fn &__fn, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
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
	  __bound_type __bound_fn(__fn, __a0);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

#if CXX14_COMPILER_GNU_BEFORE_5000
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const _Fn &__fn, const _A0 &__a0, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}
#endif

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
	  __bound_type __bound_fn(__fn, __a0, __a1);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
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
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  __state = __future_base::_S_make_async_state(__bound_fn);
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
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

namespace detail
{

template <typename _Res, typename _Maker>
future<_Res>
__async_run(launch __policy, const _Maker &__maker)
{
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __state = __maker._M_make_async();
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    __state = __maker._M_make_deferred();
  return __make_future_from_state<_Res>(__state);
}

template <typename _Fn, typename _Term = null_type>
struct _Async_tag_maker;

template <typename _Fn>
struct _Async_tag_maker<_Fn, null_type >
{
  const cxx14::tag<_Fn> &_M_fn;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn)
      : _M_fn(__fn) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, null_type> __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, null_type> __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn));
  }
};

template <typename _Fn, typename _A0>
struct _Async_tag_maker<_Fn, typelist<_A0, null_type > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
      : _M_fn(__fn), _M_a0(__a0) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0));
  }
};

template <typename _Fn, typename _A0, typename _A1>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, null_type > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;
  const _A6 &_M_a6;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6));
  }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;
  const _A6 &_M_a6;
  const _A7 &_M_a7;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7));
  }
};

}
template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn)
{
  return detail::__async_run<typename __async_result_of<_Fn, null_type >::type>(
      __policy, detail::_Async_tag_maker<_Fn, null_type >(__fn));
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, null_type > >(__fn, __a0));
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, null_type > > >(__fn, __a0, __a1));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >(__fn, __a0, __a1, __a2));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >(__fn, __a0, __a1, __a2, __a3));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
}

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const cxx14::tag<_Fn> &__fn,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
}

#if CXX14_COMPILER_GNU_BEFORE_5000
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0,
      typename __async_enable_policy_less<_Fn>::type * = 0)
#endif
{
  return async<_Fn, _A0>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

namespace detail
{
namespace memory
{

template <typename _Res, typename _Alloc>
struct uses_allocator< ::cxx14::promise<_Res>, _Alloc>
  : ::cxx14::true_type
{
};

template <typename _Res, typename _Alloc>
struct uses_allocator< ::cxx14::packaged_task<_Res>, _Alloc>
  : ::cxx14::true_type
{
};

}
}

CXX14_NORETURN inline void __throw_future_error(int __err)
{
  throw future_error(error_code(__err, future_category()));
}

}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
