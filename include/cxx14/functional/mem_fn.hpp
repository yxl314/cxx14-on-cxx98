// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（_Mem_fn_traits / _Mem_fn_base / _Mem_fn / mem_fn）（third_party 只读参考），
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

#ifndef CXX14_FUNCTIONAL_MEM_FN_HPP
#define CXX14_FUNCTIONAL_MEM_FN_HPP 1



#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{
namespace detail
{
namespace functional
{

template <typename _MemberPointer>
class _Mem_fn;

template <typename _Tp, typename _Class>
_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*);

struct _Memfn_no_check
{
};

template <typename _A1 = _Memfn_no_check, typename _A2 = _Memfn_no_check,
          typename _A3 = _Memfn_no_check, typename _A4 = _Memfn_no_check,
          typename _A5 = _Memfn_no_check, typename _A6 = _Memfn_no_check,
          typename _A7 = _Memfn_no_check, typename _A8 = _Memfn_no_check>
struct _Memfn_arg_list
{
  typedef _A1 _1;
  typedef _A2 _2;
  typedef _A3 _3;
  typedef _A4 _4;
  typedef _A5 _5;
  typedef _A6 _6;
  typedef _A7 _7;
  typedef _A8 _8;
};

template <typename _Res, typename _Class, typename _Arity, typename _Vararg,
          int _Cv, typename _Args>
struct _Mem_fn_traits_base
{
  typedef _Res __result_type;
  typedef _Class __class;
  typedef _Arity __arity;
  typedef _Vararg __vararg;
  typedef integral_constant<int, _Cv> __cv;
  typedef _Args __args;
};

template <typename _Signature>
struct _Mem_fn_traits;

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)()>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 0,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 0,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 0,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 0,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 0,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 0,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 1,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 1,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 1,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 1,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 1,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 1,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 2,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 2,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 2,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 2,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 2,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 2,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 3,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 3,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 3,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 3,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 3,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 3,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};

template <typename _Class, typename _CvConst>
struct _Memfn_class_pointer;

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 0> >
{
  typedef _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 1> >
{
  typedef const _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 2> >
{
  typedef volatile _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 3> >
{
  typedef const volatile _Class *type;
};

template <typename _Class, typename _Arity, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs
{
};

template <typename _Class, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs<_Class, integral_constant<size_t, 0>, _CvConst,
                             _Args>
{
  typedef typename _Memfn_class_pointer<_Class, _CvConst>::type argument_type;
};

template <typename _Class, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs<_Class, integral_constant<size_t, 1>, _CvConst,
                             _Args>
{
  typedef typename _Memfn_class_pointer<_Class, _CvConst>::type
      first_argument_type;
  typedef typename _Args::_1 second_argument_type;
};

template <typename _MemFunPtr>
struct _Memfn_typedefs_holder
    : public _Memfn_public_typedefs<
          typename _Mem_fn_traits<_MemFunPtr>::__class,
          typename _Mem_fn_traits<_MemFunPtr>::__arity,
          typename _Mem_fn_traits<_MemFunPtr>::__cv,
          typename _Mem_fn_traits<_MemFunPtr>::__args>
{
};

template <typename _Tp>
struct _Memfn_temp_obj_ok
    : public integral_constant<
          bool,
          !is_pointer<typename remove_cv<_Tp>::type>::value &&
              !_Invoke_is_refwrap<typename remove_cv<_Tp>::type>::value>
{
};

template <typename _Tp>
struct _Memfn_has_element_type
{
  template <typename _U>
  static char _S_test(char (*)[sizeof(typename _U::element_type *)]);

  template <typename _U>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_Tp>(0)) == 1;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_cat
{
  typedef typename remove_cv<_Obj>::type _U;

  static const bool _direct =
      is_same<_U, _Class>::value || is_base_of<_Class, _U>::value;
  static const bool _pointer = is_pointer<_U>::value;
  static const bool _refwrap = _Invoke_is_refwrap<_U>::value;
  static const bool _element = _Memfn_has_element_type<_U>::value;

  enum
  {
    value = _direct ? 0 : _pointer ? 1 : _refwrap ? 3 : _element ? 2 : -1
  };
};

template <typename _Class, typename _Obj, int _Cat>
struct _Memfn_obj_access
{
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 0>
{
  typedef _Obj type;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 1>
{
  typedef typename remove_pointer<typename remove_cv<_Obj>::type>::type type;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 2>
{
  typedef typename remove_cv<_Obj>::type _U;
  typedef typename _U::element_type type;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 3>
{
  typedef typename remove_cv<_Obj>::type _U;
  typedef typename _U::type type;
};

template <typename _Class, typename _Obj, int _Cat>
struct _Memfn_obj_access_const
{
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access_const<_Class, _Obj, 0>
{
  typedef const _Obj type;
};

template <int _Cat, typename _Obj>
struct _Memfn_obj_usable
{
  static const bool value = true;
};

template <typename _Obj>
struct _Memfn_obj_usable<1, _Obj>
{
  static const bool value = !is_void<typename remove_pointer<
      typename remove_cv<_Obj>::type>::type>::value;
};

template <typename _Obj>
struct _Memfn_obj_usable<2, _Obj>
{
  typedef typename remove_cv<_Obj>::type _U;
  static const bool value = !is_void<typename _U::element_type>::value;
};

template <typename _Obj>
struct _Memfn_obj_usable<3, _Obj>
{
  typedef typename remove_cv<_Obj>::type _U;
  static const bool value = !is_void<typename _U::type>::value;
};

template <int _Cat, typename _Obj>
struct _Memfn_obj_cv_ok
{
  static const bool value = true;
};

template <typename _Obj>
struct _Memfn_obj_cv_ok<2, _Obj>
{
  static const bool value =
      !is_const<_Obj>::value && !is_volatile<_Obj>::value;
};

template <typename _MemPtr,
          bool = is_member_function_pointer<_MemPtr>::value>
struct _Memfn_class
{
  typedef typename _Memobj_class<_MemPtr>::type type;
};

template <typename _MemPtr>
struct _Memfn_class<_MemPtr, true>
{
  typedef typename _Mem_fn_traits<_MemPtr>::__class type;
};

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_form_ok
{
  typedef typename _Memfn_class<_MemFunPtr>::type _Class;
  typedef _Memfn_obj_cat<_Class, _ObjT> _Cat;

  static const bool value =
      (_Form == 0 && _Cat::value >= 0 &&
       _Memfn_obj_usable<_Cat::value, _ObjT>::value &&
       _Memfn_obj_cv_ok<_Cat::value, _ObjT>::value) ||
      ((_Form == 1 || _Form == 2) && _Cat::value == 0) ||
      (_Form == 3 && _Memfn_temp_obj_ok<_ObjT>::value && _Cat::value == 0);
};

template <typename _MemPtr, int _N,
          bool = is_member_function_pointer<_MemPtr>::value>
struct _Memfn_arity_ok
{
  static const bool value = (_N == 0);
};

template <typename _MemPtr, int _N>
struct _Memfn_arity_ok<_MemPtr, _N, true>
{
  static const bool value =
      _Mem_fn_traits<_MemPtr>::__vararg::value
          ? (static_cast<int>(_Mem_fn_traits<_MemPtr>::__arity::value) <= _N)
          : (static_cast<int>(_Mem_fn_traits<_MemPtr>::__arity::value) == _N);
};

template <int _Form, typename _MemFunPtr, typename _ObjT,
          bool = _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value>
struct _Memfn_access
{
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<0, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memobj_class<_MemFunPtr>::type _Class;
  typedef typename _Memfn_obj_access<
      _Class, _ObjT, _Memfn_obj_cat<_Class, _ObjT>::value>::type type;
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<1, _MemFunPtr, _ObjT, true>
{
  typedef _ObjT type;
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<2, _MemFunPtr, _ObjT, true>
{
  typedef _ObjT type;
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<3, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memobj_class<_MemFunPtr>::type _Class;
  typedef typename _Memfn_obj_access_const<
      _Class, _ObjT, _Memfn_obj_cat<_Class, _ObjT>::value>::type type;
};

template <int _ArgForm, typename _A>
struct _Memfn_arg_ref;

template <typename _A>
struct _Memfn_arg_ref<0, _A>
{
  typedef _A& type;
};

template <typename _A>
struct _Memfn_arg_ref<1, _A>
{
  typedef const _A& type;
};

#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

#define CXX14_MEMFN_PROBE_ARGS_1 \
  declval<typename _Memfn_arg_ref<_ArgForm, _A1>::type>()
#define CXX14_MEMFN_PROBE_ARGS_2 \
  CXX14_MEMFN_PROBE_ARGS_1,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A2>::type>()
#define CXX14_MEMFN_PROBE_ARGS_3 \
  CXX14_MEMFN_PROBE_ARGS_2,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A3>::type>()
#define CXX14_MEMFN_PROBE_ARGS_4 \
  CXX14_MEMFN_PROBE_ARGS_3,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A4>::type>()
#define CXX14_MEMFN_PROBE_ARGS_5 \
  CXX14_MEMFN_PROBE_ARGS_4,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A5>::type>()
#define CXX14_MEMFN_PROBE_ARGS_6 \
  CXX14_MEMFN_PROBE_ARGS_5,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A6>::type>()
#define CXX14_MEMFN_PROBE_ARGS_7 \
  CXX14_MEMFN_PROBE_ARGS_6,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A7>::type>()

#define CXX14_MEMFN_DEFINE_PROBE(n)                                           \
  template <int _ArgForm, typename _MemFunPtr, typename _Obj,                 \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_probe_call_##n                                                \
  {                                                                           \
    template <typename _P>                                                    \
    static char _S_test(char (*)[sizeof(                                      \
        ((declval<_Obj &>() .* declval<_P &>())(                              \
             CXX14_MEMFN_PROBE_ARGS_##n),                                     \
         0))]);                                                               \
                                                                              \
    template <typename _P>                                                    \
    static char (&_S_test(...))[2];                                           \
                                                                              \
    static const bool value = sizeof(_S_test<_MemFunPtr>(0)) == 1;            \
  };

CXX14_MEMFN_DEFINE_PROBE(1)
CXX14_MEMFN_DEFINE_PROBE(2)
CXX14_MEMFN_DEFINE_PROBE(3)
CXX14_MEMFN_DEFINE_PROBE(4)
CXX14_MEMFN_DEFINE_PROBE(5)
CXX14_MEMFN_DEFINE_PROBE(6)
CXX14_MEMFN_DEFINE_PROBE(7)

#undef CXX14_MEMFN_DEFINE_PROBE
#undef CXX14_MEMFN_PROBE_ARGS_7
#undef CXX14_MEMFN_PROBE_ARGS_6
#undef CXX14_MEMFN_PROBE_ARGS_5
#undef CXX14_MEMFN_PROBE_ARGS_4
#undef CXX14_MEMFN_PROBE_ARGS_3
#undef CXX14_MEMFN_PROBE_ARGS_2
#undef CXX14_MEMFN_PROBE_ARGS_1

template <int _ArgForm, typename _MemFunPtr, typename _Obj>
struct _Memfn_probe_call_0
{
  template <typename _P>
  static char _S_test(
      char (*)[sizeof(((declval<_Obj &>() .* declval<_P &>())(), 0))]);

  template <typename _P>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_MemFunPtr>(0)) == 1;
};

template <typename _MemObjPtr, typename _Obj>
struct _Memfn_probe_data
{
  template <typename _P>
  static char _S_test(
      char (*)[sizeof((&(declval<_Obj &>() .* declval<_P &>()), 0))]);

  template <typename _P>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_MemObjPtr>(0)) == 1;
};

#endif

template <bool _IsMemFun, int _Form, bool _Gate, typename _MemPtr,
          typename _ObjT>
struct _Memfn_gate_0
{
  static const bool value = _Gate;
};

#define CXX14_MEMFN_DEFINE_GATE(n)                                            \
  template <int _Form, int _ArgForm, bool _Gate, typename _MemFunPtr,         \
            typename _ObjT, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>             \
  struct _Memfn_gate_##n                                                      \
  {                                                                           \
    static const bool value = _Gate;                                          \
  };

CXX14_MEMFN_DEFINE_GATE(1)
CXX14_MEMFN_DEFINE_GATE(2)
CXX14_MEMFN_DEFINE_GATE(3)
CXX14_MEMFN_DEFINE_GATE(4)
CXX14_MEMFN_DEFINE_GATE(5)
CXX14_MEMFN_DEFINE_GATE(6)
CXX14_MEMFN_DEFINE_GATE(7)

#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_gate_0<true, _Form, true, _MemFunPtr, _ObjT>
{
  static const bool value =
      _Memfn_probe_call_0<
          0, _MemFunPtr,
          typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type>::value;
};

template <int _Form, typename _MemObjPtr, typename _ObjT>
struct _Memfn_gate_0<false, _Form, true, _MemObjPtr, _ObjT>
{
  static const bool value =
      _Memfn_probe_data<
          _MemObjPtr,
          typename _Memfn_access<_Form, _MemObjPtr, _ObjT>::type>::value;
};

#define CXX14_MEMFN_GATE_IMPL(n)                                              \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_gate_##n<                                                     \
      _Form, _ArgForm, true, _MemFunPtr, _ObjT,                               \
      CXX14_FUNCTIONAL_TYPE_PARAMS_##n>                                       \
  {                                                                           \
    static const bool value =                                                 \
        _Memfn_probe_call_##n<                                                \
            _ArgForm, _MemFunPtr,                                             \
            typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type,           \
            CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value;                         \
  };

CXX14_MEMFN_GATE_IMPL(1)
CXX14_MEMFN_GATE_IMPL(2)
CXX14_MEMFN_GATE_IMPL(3)
CXX14_MEMFN_GATE_IMPL(4)
CXX14_MEMFN_GATE_IMPL(5)
CXX14_MEMFN_GATE_IMPL(6)
CXX14_MEMFN_GATE_IMPL(7)

#undef CXX14_MEMFN_GATE_IMPL

#endif

#undef CXX14_MEMFN_DEFINE_GATE

#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_extra_ok_0 : public true_type
{
};

#define CXX14_MEMFN_DEFINE_EXTRA_OK(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_extra_ok_##n : public true_type                               \
  {                                                                           \
  };

#else

template <typename _Obj>
struct _Memfn_cv_bits
    : public integral_constant<int, (is_const<_Obj>::value ? 1 : 0) |
                                       (is_volatile<_Obj>::value ? 2 : 0)>
{
};

template <int _I, typename _List>
struct _Memfn_arg_at
{
  typedef _Memfn_no_check type;
};

template <typename _List>
struct _Memfn_arg_at<1, _List>
{
  typedef typename _List::_1 type;
};

template <typename _List>
struct _Memfn_arg_at<2, _List>
{
  typedef typename _List::_2 type;
};

template <typename _List>
struct _Memfn_arg_at<3, _List>
{
  typedef typename _List::_3 type;
};

template <typename _List>
struct _Memfn_arg_at<4, _List>
{
  typedef typename _List::_4 type;
};

template <typename _List>
struct _Memfn_arg_at<5, _List>
{
  typedef typename _List::_5 type;
};

template <typename _List>
struct _Memfn_arg_at<6, _List>
{
  typedef typename _List::_6 type;
};

template <typename _List>
struct _Memfn_arg_at<7, _List>
{
  typedef typename _List::_7 type;
};

template <typename _List>
struct _Memfn_arg_at<8, _List>
{
  typedef typename _List::_8 type;
};

template <typename _ArgRef, typename _Param>
struct _Memfn_conv_ok
    : public integral_constant<bool, is_convertible<_ArgRef, _Param>::value>
{
};

template <typename _ArgRef>
struct _Memfn_conv_ok<_ArgRef, _Memfn_no_check> : public true_type
{
};

#define CXX14_MEMFN_CONV_OK(I, A)                                             \
  _Memfn_conv_ok<                                                             \
      typename _Memfn_arg_ref<_ArgForm, A>::type,                             \
      typename _Memfn_arg_at<I, typename _Traits::__args>::type>::value

#define CXX14_MEMFN_DEFINE_ARGS_OK(n)                                         \
  template <typename _MemFunPtr, int _ArgForm,                                \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_args_ok_##n                                                   \
  {                                                                           \
    typedef _Mem_fn_traits<_MemFunPtr> _Traits;                               \
    static const bool value = CXX14_MEMFN_ARGS_EXPR_##n;                      \
  };

#define CXX14_MEMFN_ARGS_EXPR_1 CXX14_MEMFN_CONV_OK(1, _A1)
#define CXX14_MEMFN_ARGS_EXPR_2 \
  CXX14_MEMFN_ARGS_EXPR_1 && CXX14_MEMFN_CONV_OK(2, _A2)
#define CXX14_MEMFN_ARGS_EXPR_3 \
  CXX14_MEMFN_ARGS_EXPR_2 && CXX14_MEMFN_CONV_OK(3, _A3)
#define CXX14_MEMFN_ARGS_EXPR_4 \
  CXX14_MEMFN_ARGS_EXPR_3 && CXX14_MEMFN_CONV_OK(4, _A4)
#define CXX14_MEMFN_ARGS_EXPR_5 \
  CXX14_MEMFN_ARGS_EXPR_4 && CXX14_MEMFN_CONV_OK(5, _A5)
#define CXX14_MEMFN_ARGS_EXPR_6 \
  CXX14_MEMFN_ARGS_EXPR_5 && CXX14_MEMFN_CONV_OK(6, _A6)
#define CXX14_MEMFN_ARGS_EXPR_7 \
  CXX14_MEMFN_ARGS_EXPR_6 && CXX14_MEMFN_CONV_OK(7, _A7)

CXX14_MEMFN_DEFINE_ARGS_OK(1)
CXX14_MEMFN_DEFINE_ARGS_OK(2)
CXX14_MEMFN_DEFINE_ARGS_OK(3)
CXX14_MEMFN_DEFINE_ARGS_OK(4)
CXX14_MEMFN_DEFINE_ARGS_OK(5)
CXX14_MEMFN_DEFINE_ARGS_OK(6)
CXX14_MEMFN_DEFINE_ARGS_OK(7)

#undef CXX14_MEMFN_ARGS_EXPR_7
#undef CXX14_MEMFN_ARGS_EXPR_6
#undef CXX14_MEMFN_ARGS_EXPR_5
#undef CXX14_MEMFN_ARGS_EXPR_4
#undef CXX14_MEMFN_ARGS_EXPR_3
#undef CXX14_MEMFN_ARGS_EXPR_2
#undef CXX14_MEMFN_ARGS_EXPR_1
#undef CXX14_MEMFN_DEFINE_ARGS_OK
#undef CXX14_MEMFN_CONV_OK

template <int _Form, typename _MemFunPtr, typename _ObjT,
          bool = _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value>
struct _Memfn_object_cv_ok
{
  static const bool value = false;
};

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type _Access;
  typedef _Memfn_cv_bits<_Access> _ObjCv;
  static const bool value =
      ((_ObjCv::value & _Mem_fn_traits<_MemFunPtr>::__cv::value) ==
       _ObjCv::value);
};

template <bool _IsMemFun, int _Form, typename _MemPtr, typename _ObjT>
struct _Memfn_obj_ok
    : public integral_constant<bool,
          _Memfn_form_ok<_Form, _MemPtr, _ObjT>::value>
{
};

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_obj_ok<true, _Form, _MemFunPtr, _ObjT>
    : public _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT>
{
};

template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_extra_ok_0
    : public _Memfn_obj_ok<is_member_function_pointer<_MemPtr>::value, _Form,
                           _MemPtr, _ObjT>
{
};

#define CXX14_MEMFN_DEFINE_EXTRA_OK(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_extra_ok_##n                                                  \
      : public integral_constant<                                             \
            bool,                                                             \
            _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT>::value &&           \
                _Memfn_args_ok_##n<_MemFunPtr, _ArgForm,                      \
                                   CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value>  \
  {                                                                           \
  };

#endif

CXX14_MEMFN_DEFINE_EXTRA_OK(1)
CXX14_MEMFN_DEFINE_EXTRA_OK(2)
CXX14_MEMFN_DEFINE_EXTRA_OK(3)
CXX14_MEMFN_DEFINE_EXTRA_OK(4)
CXX14_MEMFN_DEFINE_EXTRA_OK(5)
CXX14_MEMFN_DEFINE_EXTRA_OK(6)
CXX14_MEMFN_DEFINE_EXTRA_OK(7)

#undef CXX14_MEMFN_DEFINE_EXTRA_OK

template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_callable_0
    : public _Memfn_gate_0<
          is_member_function_pointer<_MemPtr>::value, _Form,
          _Memfn_form_ok<_Form, _MemPtr, _ObjT>::value &&
              _Memfn_arity_ok<_MemPtr, 0>::value &&
              _Memfn_extra_ok_0<_Form, _ArgForm, _MemPtr, _ObjT>::value,
          _MemPtr, _ObjT>
{
};

#define CXX14_MEMFN_DEFINE_CALLABLE(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_callable_##n                                                  \
      : public _Memfn_gate_##n<                                               \
            _Form, _ArgForm,                                                  \
            _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value &&                \
                _Memfn_arity_ok<_MemFunPtr, n>::value &&                      \
                _Memfn_extra_ok_##n<_Form, _ArgForm, _MemFunPtr, _ObjT,        \
                                    CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value, \
            _MemFunPtr, _ObjT, CXX14_FUNCTIONAL_TYPE_PARAMS_##n>              \
  {                                                                           \
  };

CXX14_MEMFN_DEFINE_CALLABLE(1)
CXX14_MEMFN_DEFINE_CALLABLE(2)
CXX14_MEMFN_DEFINE_CALLABLE(3)
CXX14_MEMFN_DEFINE_CALLABLE(4)
CXX14_MEMFN_DEFINE_CALLABLE(5)
CXX14_MEMFN_DEFINE_CALLABLE(6)
CXX14_MEMFN_DEFINE_CALLABLE(7)

#undef CXX14_MEMFN_DEFINE_CALLABLE

#define CXX14_MEMFN_CALLABLE(FORM, ARG_FORM, MEMPTR, OBJ, n)                  \
  _Memfn_callable_##n<FORM, ARG_FORM, MEMPTR, OBJ,                            \
                      CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value
#define CXX14_MEMFN_CALLABLE_0(FORM, ARG_FORM, MEMPTR, OBJ)                   \
  _Memfn_callable_0<FORM, ARG_FORM, MEMPTR, OBJ>::value

#define CXX14_MEMFN_DIRECT_1                                                  \
  typename enable_if<_Memfn_callable_0<0, 0, _MemFunPtr, _A1>::value,         \
                     typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_2                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_1<0, 0, _MemFunPtr, _A1, _A2>::value,                   \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_3                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_2<0, 0, _MemFunPtr, _A1, _A2, _A3>::value,              \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_4                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_3<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4>::value,         \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_5                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_4<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5>::value,    \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_6                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_5<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5,            \
                        _A6>::value,                                          \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_7                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_6<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5, _A6,       \
                        _A7>::value,                                          \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_8                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_7<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5, _A6,       \
                        _A7, _A8>::value,                                     \
      typename _Traits::__result_type>::type

template <typename _MemFunPtr,
          bool __is_mem_fn = is_member_function_pointer<_MemFunPtr>::value>
class _Mem_fn_base : public _Memfn_typedefs_holder<_MemFunPtr>
{
  typedef _Mem_fn_traits<_MemFunPtr> _Traits;

public:
  typedef typename _Traits::__result_type result_type;

  explicit _Mem_fn_base(_MemFunPtr __pmf) throw() : _M_pmf(__pmf) { }

#define CXX14_FUNCTIONAL_MEMFN_OP(n)                                          \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  CXX14_MEMFN_DIRECT_##n                                                      \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, CXX14_FUNCTIONAL_ARG_NAMES_##n);           \
  }

  CXX14_FUNCTIONAL_MEMFN_OP(1)
  CXX14_FUNCTIONAL_MEMFN_OP(2)
  CXX14_FUNCTIONAL_MEMFN_OP(3)
  CXX14_FUNCTIONAL_MEMFN_OP(4)
  CXX14_FUNCTIONAL_MEMFN_OP(5)
  CXX14_FUNCTIONAL_MEMFN_OP(6)
  CXX14_FUNCTIONAL_MEMFN_OP(7)
  CXX14_FUNCTIONAL_MEMFN_OP(8)

#undef CXX14_FUNCTIONAL_MEMFN_OP

#define CXX14_FUNCTIONAL_MEMFN_PTR_OP(n)                                      \
  template <typename _Obj, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>              \
  typename enable_if<                                                         \
      CXX14_MEMFN_CALLABLE(1, 0, _MemFunPtr, _Obj, n),                        \
      typename _Traits::__result_type>::type                                  \
  operator()(_Obj* __o, CXX14_FUNCTIONAL_REF_PARAMS_##n) const                \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  template <typename _Obj>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(1, 0, _MemFunPtr, _Obj),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_PTR_OP(1)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(2)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(3)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(4)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(5)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(6)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_PTR_OP

#define CXX14_FUNCTIONAL_MEMFN_REF_OP(n)                                        template <typename _Tp, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                 typename enable_if<CXX14_MEMFN_CALLABLE(2, 0, _MemFunPtr, _Tp, n), typename _Traits::__result_type>::type                                               operator()(reference_wrapper<_Tp> __o, CXX14_FUNCTIONAL_REF_PARAMS_##n)           const                                                                     {                                                                               return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);        }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(2, 0, _MemFunPtr, _Tp),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_REF_OP(1)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(2)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(3)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(4)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(5)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(6)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_REF_OP

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Tp, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 1),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Tp, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 2),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 3),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 4),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 5),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 6),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 7),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(3, 0, _MemFunPtr, _Obj),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)();
  }

private:
  _MemFunPtr _M_pmf;
};

template <typename _MemObjPtr, typename _Obj,
          bool = _Memfn_temp_obj_ok<_Obj>::value>
struct _Memfn_data_temp_result
{
};

template <typename _MemObjPtr, typename _Obj>
struct _Memfn_data_temp_result<_MemObjPtr, _Obj, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, const _Obj>::type type;
};

template <int _Form, typename _MemObjPtr, typename _Tp,
          bool = _Memfn_form_ok<_Form, _MemObjPtr, _Tp>::value>
struct _Memfn_data_result
{
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<0, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, _Tp>::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<1, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, _Tp>::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<2, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr,
                                      reference_wrapper<_Tp> >::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<3, _MemObjPtr, _Tp, true>
{
  typedef typename _Memfn_data_temp_result<_MemObjPtr, _Tp>::type type;
};

template <typename _MemObjPtr>
class _Mem_fn_base<_MemObjPtr, false>
{
  typedef integral_constant<size_t, 0> _Arity;
  typedef false_type _Varargs;

public:
  typedef typename _Memobj_result<_MemObjPtr>::type result_type;

  explicit _Mem_fn_base(_MemObjPtr __pm) throw() : _M_pm(__pm) { }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(0, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<0, _MemObjPtr, _Tp>::type>::type
  operator()(_Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(1, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<1, _MemObjPtr, _Tp>::type>::type
  operator()(_Tp* __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(2, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<2, _MemObjPtr, _Tp>::type>::type
  operator()(reference_wrapper<_Tp> __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(3, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<3, _MemObjPtr, _Tp>::type>::type
  operator()(const _Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

private:
  _MemObjPtr _M_pm;
};

#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)() const>
    : public _Mem_fn_base<_Res (_Class::*)() const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)() const) throw()
      : _Mem_fn_base<_Res (_Class::*)() const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, true>(__pm) { }
};
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)(...) const>
    : public _Mem_fn_base<_Res (_Class::*)(...) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(...) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(...) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1, ...) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, ...) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, ...) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, ...) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, ...) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, ...) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, ...) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) const, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, ...) const) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const, true>(__pm) { }
};
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)() volatile>
    : public _Mem_fn_base<_Res (_Class::*)() volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)() volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)() volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)(...) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(...) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(...) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(...) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1, ...) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, ...) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, ...) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, ...) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, ...) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, ...) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, ...) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, ...) volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile, true>(__pm) { }
};
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)() const volatile>
    : public _Mem_fn_base<_Res (_Class::*)() const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)() const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)() const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class>
class _Mem_fn<_Res (_Class::*)(...) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(...) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(...) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(...) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1>
class _Mem_fn<_Res (_Class::*)(_A1, ...) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, ...) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, ...) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, ...) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, ...) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, ...) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, ...) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, ...) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile, true>(__pm) { }
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Mem_fn<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
    : public _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile, true>
{
 public:
  explicit _Mem_fn(_Res (_Class::*__pm)(_A1, _A2, _A3, _A4, ...) const volatile) throw()
      : _Mem_fn_base<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile, true>(__pm) { }
};
#endif

template <typename _Res, typename _Class>
class _Mem_fn<_Res _Class::*> : public _Mem_fn_base<_Res _Class::*>
{
 public:
  explicit _Mem_fn(_Res _Class::*__pm) throw()
      : _Mem_fn_base<_Res _Class::*>(__pm) { }
};

#undef CXX14_MEMFN_CALLABLE_0
#undef CXX14_MEMFN_CALLABLE
#undef CXX14_MEMFN_DIRECT_1
#undef CXX14_MEMFN_DIRECT_2
#undef CXX14_MEMFN_DIRECT_3
#undef CXX14_MEMFN_DIRECT_4
#undef CXX14_MEMFN_DIRECT_5
#undef CXX14_MEMFN_DIRECT_6
#undef CXX14_MEMFN_DIRECT_7
#undef CXX14_MEMFN_DIRECT_8

}
}

#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename _MemberPointer>
inline typename enable_if<
    is_member_pointer<_MemberPointer>::value,
    detail::functional::_Mem_fn<_MemberPointer> >::type
mem_fn(_MemberPointer __pm) throw()
{
  return detail::functional::_Mem_fn<_MemberPointer>(__pm);
}
#else
template <typename _Tp, typename _Class>
inline detail::functional::_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*__pm) throw()
{
  return detail::functional::_Mem_fn<_Tp _Class::*>(__pm);
}
#endif

}

#endif
