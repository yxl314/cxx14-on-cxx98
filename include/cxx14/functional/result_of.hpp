// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（_Maybe_get_result_type / _Weak_result_type_impl / result_of）（third_party 只读参考），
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
// cxx14/functional/result_of.hpp —— C++98 版 result_of / weak result type
//
// 来源：third_party/gcc-6.4/include/c++/6/functional（C++14 分支）
//       第 64-186 行 _Maybe_get_result_type / _Weak_result_type_impl /
//       _Weak_result_type 的逐段改造。
// C++98 词汇替换：
//   * C++11 的 __void_t SFINAE 检测 -> C++98 的 _Has_result_type SFINAE 助手；
//   * 变参 _ArgTypes... -> 0~8 元定长特化（CXX14_FUNCTIONAL_MAX_ARGS = 8）；
//   * std::result_of 的 C++11 实现（decltype）-> TR1 口径的 weak result type
//     （函数对象需提供 result_type 成员；函数/成员函数指针由类型本身推导）。
#ifndef CXX14_FUNCTIONAL_RESULT_OF_HPP
#define CXX14_FUNCTIONAL_RESULT_OF_HPP 1

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{

// 前向声明：result_of 的 reference_wrapper 弱结果类型特化需要（定义见
// functional/reference_wrapper.hpp；仅以依赖类型出现，避免循环包含）。
template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace functional
{

// _Has_result_type：C++98 版 __void_t 检测。
template <typename _Tp>
class _Has_result_type_helper
{
  template <typename _Up>
  struct _Wrap_type
  {
  };

  template <typename _Up>
  static char
  __test(_Wrap_type<typename _Up::result_type> *);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
struct _Has_result_type
    : public integral_constant<bool,
                               _Has_result_type_helper<
                                   typename remove_cv<_Tp>::type>::value>
{
};

template <bool _Has, typename _Functor>
struct _Maybe_get_result_type
{
};

template <typename _Functor>
struct _Maybe_get_result_type<true, _Functor>
{
  typedef typename _Functor::result_type result_type;
};

template <typename _Functor>
struct _Weak_result_type_impl
    : public _Maybe_get_result_type<_Has_result_type<_Functor>::value, _Functor>
{
};

template <typename _Res>
struct _Weak_result_type_impl<_Res()>
{
  typedef _Res result_type;
};
template <typename _Res>
struct _Weak_result_type_impl<_Res(...)>
{
  typedef _Res result_type;
};

template <typename _Res>
struct _Weak_result_type_impl<_Res(&)()>
{
  typedef _Res result_type;
};

template <typename _Res>
struct _Weak_result_type_impl<_Res(*)()>
{
  typedef _Res result_type;
};

// 成员数据指针（PMD）与 reference_wrapper 的弱结果类型：
// C++14 [func.require]/1 的 INVOKE 语义——INVOKE(PMD, obj) 结果为 _Res&；
// reference_wrapper<T> 的弱结果类型委托到底层 T。缺失时
// result_of<reference_wrapper<PMD>(C*)> 无 type、reference_wrapper<PMD> 的
// operator() 返回 void 而函数体 return int& → packaged_task/async/refwrap 硬错。
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res _Class::*>
{
  typedef _Res &result_type;
};

template <typename _Tp>
struct _Weak_result_type_impl<reference_wrapper<_Tp> >
    : public _Weak_result_type_impl<_Tp>
{
};

// 变参成员函数指针的弱结果类型：供 __invoke 通用分派重载的返回类型。
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)()>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(_A1)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(_A1, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(&)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(*)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(_A1, _A2)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(_A1, _A2, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
{
  typedef _Res result_type;
};

template <typename _Functor>
struct _Weak_result_type
    : public _Weak_result_type_impl<typename remove_cv<_Functor>::type>
{
};

// _Weak_result_type_or_void：C++98 无表达式 SFINAE/decltype 时，对没有
// result_type 的函数对象返回 void（供 reference_wrapper/invoke 声明使用；
// 文档化为 C++98 边界：非 void 返回的函数对象必须提供 result_type）。
template <typename _Tp>
class _Weak_has_helper
{
  // 弱结果类型可能是引用（如成员数据指针的 R&），C++ 不允许“指针指向引用”，
  // 先去引用再测。
  template <typename _Up>
  static char
  __test(typename remove_reference<
             typename _Weak_result_type<_Up>::result_type>::type *);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
struct _Weak_has
    : public integral_constant<
          bool, _Weak_has_helper<typename remove_cv<_Tp>::type>::value>
{
};

template <typename _Tp, bool = _Weak_has<_Tp>::value>
struct _Weak_result_type_or_void
{
  typedef void type;
};

template <typename _Tp>
struct _Weak_result_type_or_void<_Tp, true>
{
  typedef typename _Weak_result_type<typename remove_cv<_Tp>::type>::result_type
      type;
};

// result_of：C++98（TR1 口径）定长分派。签名形式 _F(_A1..)，0~8 元。
// 与 C++11 的差异：函数对象必须提供 result_type（C++98 无 decltype）；
// 函数指针/函数引用/成员函数指针由类型本身得到结果类型。
template <typename _Signature>
struct result_of;

/* 无 result_type 时让 result_of<...> 干净地“没有 type”，而不是在类体里
   硬错误：旧 clang（3.8）会把 async(AddOne(), 9) 误当成 policy 重载的候选，
   并实例化其返回类型；这里保持可被 SFINAE 丢弃。 */
template <bool, typename _F>
struct result_of_weak_base
{
};

template <typename _F>
struct result_of_weak_base<true, _F>
{
  typedef typename _Weak_result_type<_F>::result_type type;
};

template <typename _F>
struct result_of<_F()>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1>
struct result_of<_F(_A1)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2>
struct result_of<_F(_A1, _A2)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3>
struct result_of<_F(_A1, _A2, _A3)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4>
struct result_of<_F(_A1, _A2, _A3, _A4)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

} // namespace functional
} // namespace detail

// 1.1.9 P0-4：`result_of` 所在的公开头 `<cxx14/functional/result_of.hpp>`
// 单独包含时也必须导出 `cxx14::result_of`（此前仅聚合头 functional.hpp 做
// using 提升，独立包含本头时 `cxx14::result_of` 不存在）。与 invoke.hpp 一致
// 在本头末尾提升；functional.hpp 的同一 using 声明指向同一实体。
using detail::functional::result_of;

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_RESULT_OF_HPP
