// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（reference_wrapper / ref / cref / _Reference_wrapper_base）（third_party 只读参考），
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

#ifndef CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP
#define CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{

namespace detail
{
namespace functional
{
template <typename _Tp>
class _Refwrap_has_argument_type
{
  template <typename _Up>
  struct _Wrap_type
  {
  };

  template <typename _Up>
  static char __test(_Wrap_type<typename _Up::argument_type> *);

  template <typename _Up>
  static char (&__test(...))[2];

 public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
class _Refwrap_has_first_argument_type
{
  template <typename _Up>
  struct _Wrap_type
  {
  };

  template <typename _Up>
  static char __test(_Wrap_type<typename _Up::first_argument_type> *);

  template <typename _Up>
  static char (&__test(...))[2];

 public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
class _Refwrap_has_second_argument_type
{
  template <typename _Up>
  struct _Wrap_type
  {
  };

  template <typename _Up>
  static char __test(_Wrap_type<typename _Up::second_argument_type> *);

  template <typename _Up>
  static char (&__test(...))[2];

 public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <bool _Unary, bool _Binary, typename _Tp>
struct _Reference_wrapper_base_impl : public _Weak_result_type<_Tp>
{
};

template <bool _Binary, typename _Tp>
struct _Reference_wrapper_base_impl<true, _Binary, _Tp>
    : public _Weak_result_type<_Tp>
{
  typedef typename _Tp::argument_type argument_type;
};

template <bool _Unary, typename _Tp>
struct _Reference_wrapper_base_impl<_Unary, true, _Tp>
    : public _Weak_result_type<_Tp>
{
  typedef typename _Tp::first_argument_type first_argument_type;
  typedef typename _Tp::second_argument_type second_argument_type;
};

template <typename _Tp>
struct _Reference_wrapper_base_impl<true, true, _Tp>
    : public _Weak_result_type<_Tp>
{
  typedef typename _Tp::argument_type argument_type;
  typedef typename _Tp::first_argument_type first_argument_type;
  typedef typename _Tp::second_argument_type second_argument_type;
};

template <typename _Tp>
struct _Reference_wrapper_base
    : public _Reference_wrapper_base_impl<
          _Refwrap_has_argument_type<_Tp>::value,
          _Refwrap_has_first_argument_type<_Tp>::value &&
              _Refwrap_has_second_argument_type<_Tp>::value,
          _Tp>
{
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res(_T1)>
{
  typedef _Res result_type;
  typedef _T1 argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res(_T1) const>
{
  typedef _Res result_type;
  typedef _T1 argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res(_T1) volatile>
{
  typedef _Res result_type;
  typedef _T1 argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res(_T1) const volatile>
{
  typedef _Res result_type;
  typedef _T1 argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res(_T1, _T2)>
{
  typedef _Res result_type;
  typedef _T1 first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res(_T1, _T2) const>
{
  typedef _Res result_type;
  typedef _T1 first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res(_T1, _T2) volatile>
{
  typedef _Res result_type;
  typedef _T1 first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res(_T1, _T2) const volatile>
{
  typedef _Res result_type;
  typedef _T1 first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res (*)(_T1)>
{
  typedef _Res result_type;
  typedef _T1 argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res (*)(_T1, _T2)>
{
  typedef _Res result_type;
  typedef _T1 first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res (_T1::*)()>
{
  typedef _Res result_type;
  typedef _T1 *argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res (_T1::*)(_T2)>
{
  typedef _Res result_type;
  typedef _T1 *first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res (_T1::*)() const>
{
  typedef _Res result_type;
  typedef const _T1 *argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res (_T1::*)(_T2) const>
{
  typedef _Res result_type;
  typedef const _T1 *first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res (_T1::*)() volatile>
{
  typedef _Res result_type;
  typedef volatile _T1 *argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res (_T1::*)(_T2) volatile>
{
  typedef _Res result_type;
  typedef volatile _T1 *first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Res, typename _T1>
struct _Reference_wrapper_base<_Res (_T1::*)() const volatile>
{
  typedef _Res result_type;
  typedef const volatile _T1 *argument_type;
};

template <typename _Res, typename _T1, typename _T2>
struct _Reference_wrapper_base<_Res (_T1::*)(_T2) const volatile>
{
  typedef _Res result_type;
  typedef const volatile _T1 *first_argument_type;
  typedef _T2 second_argument_type;
};

template <typename _Functor>
struct _Refwrap_pmd_member;

template <typename _Res, typename _Class>
struct _Refwrap_pmd_member<_Res _Class::*>
{
  typedef _Res type;
};

template <typename _Arg>
struct _Refwrap_pmd_obj
{
  typedef _Arg type;
};

template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};

template <typename _Res, typename _Obj, bool _C = is_const<_Obj>::value,
          bool _V = is_volatile<_Obj>::value>
struct _Refwrap_pmd_cv;

template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, false>
{
  typedef _Res type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, false>
{
  typedef typename add_const<_Res>::type type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, true>
{
  typedef typename add_volatile<_Res>::type type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, true>
{
  typedef typename add_cv<_Res>::type type;
};

template <typename _Res, typename _Arg>
struct _Refwrap_pmd_result
{
  typedef typename remove_reference<_Arg>::type _Arg0;
  typedef typename _Refwrap_pmd_obj<_Arg0>::type _Obj;
  typedef typename _Refwrap_pmd_cv<_Res, _Obj>::type _ResCv;
  typedef _ResCv &type;
};

template <typename _Functor, typename _Arg,
          bool = is_member_object_pointer<_Functor>::value>
struct _Refwrap_result_select
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _Functor, typename _Arg>
struct _Refwrap_result_select<_Functor, _Arg, true>
    : public _Refwrap_pmd_result<
          typename _Refwrap_pmd_member<_Functor>::type, _Arg>
{
};


template <typename _Functor, typename _Arg>
struct _Refwrap_result : public _Refwrap_result_select<_Functor, _Arg>
{
};

template <typename _Tp, bool = is_function<_Tp>::value,
          bool = is_const<_Tp>::value>
struct _Refwrap_addressof;

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, false>
{
  static _Tp*
  get(_Tp& __r)
  {
    return ::cxx14::addressof(__r);
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, true>
{
  static _Tp*
  get(_Tp& __r)
  {
    return const_cast<_Tp*>(::cxx14::addressof(__r));
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, true, false>
{
  static _Tp*
  get(_Tp& __r)
  {
    return &__r;
  }
};

template <typename _Tp, typename _Up,
          bool = is_class<_Tp>::value && is_class<_Up>::value>
struct _Refwrap_ctor_same_or_derived
{
  static const bool value = is_same<_Tp, _Up>::value;
};

template <typename _Tp, typename _Up>
struct _Refwrap_ctor_same_or_derived<_Tp, _Up, true>
{
  static const bool value =
      is_same<_Tp, _Up>::value || is_base_of<_Tp, _Up>::value;
};

template <typename _Tp, typename _Up>
struct _Refwrap_ctor_ok
{
  typedef typename remove_cv<_Tp>::type _Tp0;
  typedef typename remove_cv<_Up>::type _Up0;
  static const bool value =
      _Refwrap_ctor_same_or_derived<_Tp0, _Up0>::value &&
      (!is_const<_Up>::value || is_const<_Tp>::value) &&
      (!is_volatile<_Up>::value || is_volatile<_Tp>::value);
};

}
}

template <typename _Tp>
class reference_wrapper
    : public detail::functional::_Reference_wrapper_base<typename remove_cv<_Tp>::type>
{
  _Tp* _M_data;

public:
  typedef _Tp type;

  template <typename _Up>
  reference_wrapper(
      _Up& __indata,
      typename enable_if<
          detail::functional::_Refwrap_ctor_ok<_Tp, _Up>::value,
          int>::type = 0) CXX14_DETAIL_NOEXCEPT
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__indata))
  {
  }

  template <typename _Up>
  reference_wrapper(
      const reference_wrapper<_Up>& __other,
      typename enable_if<
          detail::functional::_Refwrap_ctor_ok<_Tp, _Up>::value,
          int>::type = 0) CXX14_DETAIL_NOEXCEPT
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__other.get()))
  {
  }

  operator _Tp&() const CXX14_DETAIL_NOEXCEPT { return this->get(); }

  _Tp&
  get() const CXX14_DETAIL_NOEXCEPT
  {
    return *_M_data;
  }

  typename detail::functional::_Refwrap_result<
      typename remove_cv<_Tp>::type, _Tp>::type
  operator()() const
  {
    return ::cxx14::invoke(this->get());
  }

#define CXX14_FUNCTIONAL_REFWRAP_OP(n)                                        \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename detail::functional::_Refwrap_result<                               \
      typename remove_cv<_Tp>::type, _A1>::type                               \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(this->get(), CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  CXX14_FUNCTIONAL_REFWRAP_OP(1)
  CXX14_FUNCTIONAL_REFWRAP_OP(2)
  CXX14_FUNCTIONAL_REFWRAP_OP(3)
  CXX14_FUNCTIONAL_REFWRAP_OP(4)
  CXX14_FUNCTIONAL_REFWRAP_OP(5)
  CXX14_FUNCTIONAL_REFWRAP_OP(6)
  CXX14_FUNCTIONAL_REFWRAP_OP(7)
  CXX14_FUNCTIONAL_REFWRAP_OP(8)

#define CXX14_FUNCTIONAL_REFWRAP_OPC(n)                                       \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename detail::functional::_Refwrap_result<                               \
      typename remove_cv<_Tp>::type, const _A1>::type                         \
  operator()(CXX14_FUNCTIONAL_CONSTREF_PARAMS_##n) const                      \
  {                                                                           \
    return ::cxx14::invoke(this->get(), CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  CXX14_FUNCTIONAL_REFWRAP_OPC(1)
  CXX14_FUNCTIONAL_REFWRAP_OPC(2)
  CXX14_FUNCTIONAL_REFWRAP_OPC(3)
  CXX14_FUNCTIONAL_REFWRAP_OPC(4)
  CXX14_FUNCTIONAL_REFWRAP_OPC(5)
  CXX14_FUNCTIONAL_REFWRAP_OPC(6)
  CXX14_FUNCTIONAL_REFWRAP_OPC(7)
  CXX14_FUNCTIONAL_REFWRAP_OPC(8)

#undef CXX14_FUNCTIONAL_REFWRAP_OPC

};

template <typename _Tp>
inline reference_wrapper<_Tp>
ref(_Tp& __t) CXX14_DETAIL_NOEXCEPT
{
  return reference_wrapper<_Tp>(__t);
}

template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(const _Tp& __t) CXX14_DETAIL_NOEXCEPT
{
  return reference_wrapper<const _Tp>(__t);
}

#if CXX14_TT_CXX11
template <typename _Tp>
void ref(const _Tp&&) = delete;

template <typename _Tp>
void cref(const _Tp&&) = delete;
#endif


template <typename _Tp>
inline reference_wrapper<_Tp>
ref(reference_wrapper<_Tp> __t) CXX14_DETAIL_NOEXCEPT
{
  return __t;
}


template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(reference_wrapper<_Tp> __t) CXX14_DETAIL_NOEXCEPT
{
  return cref(__t.get());
}


}

#endif
