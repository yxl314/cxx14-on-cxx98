// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（__inv_unwrap / __invoke_impl / __invoke）（third_party 只读参考），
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

#ifndef CXX14_FUNCTIONAL_INVOKE_HPP
#define CXX14_FUNCTIONAL_INVOKE_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace functional
{

template <typename _Tp>
struct __inv_unwrap
{
  typedef _Tp type;
};

template <typename _Tp>
struct __inv_unwrap<reference_wrapper<_Tp> >
{
  typedef _Tp& type;
};

template <typename _Tp, typename _C>
struct _Invoke_obj_direct
    : public integral_constant<
          bool, is_same<typename remove_cv<_Tp>::type, _C>::value ||
                    is_base_of<_C, typename remove_cv<_Tp>::type>::value>
{
};

template <typename _Tp>
struct _Invoke_obj_deref
{
  typedef typename _Tp::element_type& type;

  static type
  __get(_Tp& __t)
  {
    return *__t;
  }
};

template <typename _Tp>
struct _Invoke_obj_deref<_Tp*>
{
  typedef _Tp& type;

  static type
  __get(_Tp* __t)
  {
    return *__t;
  }
};

template <typename _Tp>
struct _Invoke_obj_deref<reference_wrapper<_Tp> >
{
  typedef _Tp& type;

  static type
  __get(reference_wrapper<_Tp> __t)
  {
    return __t.get();
  }
};

template <typename _Tp, typename _C, bool = _Invoke_obj_direct<_Tp, _C>::value>
struct _Invoke_obj_get
    : public _Invoke_obj_deref<typename remove_cv<_Tp>::type>
{
  typedef typename remove_cv<_Tp>::type _Tp_nc;
  typedef typename _Invoke_obj_deref<_Tp_nc>::type type;
  using _Invoke_obj_deref<_Tp_nc>::__get;
};

template <typename _Tp, typename _C>
struct _Invoke_obj_get<_Tp, _C, true>
{
  typedef _Tp& type;

  static type
  __get(_Tp& __t)
  {
    return __t;
  }
};

template <typename _MemObjPtr>
struct _Memobj_class;

template <typename _R, typename _C>
struct _Memobj_class<_R _C::*>
{
  typedef _C type;
};
#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)() const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
{
  typedef _C type;
};
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)(...) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1, ...) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2, ...) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, ...) const>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, ...) const>
{
  typedef _C type;
};
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)() volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)(...) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1, ...) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2, ...) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, ...) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, ...) volatile>
{
  typedef _C type;
};
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)() const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C>
struct _Memobj_class<_R (_C::*)(...) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1>
struct _Memobj_class<_R (_C::*)(_A1, ...) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2>
struct _Memobj_class<_R (_C::*)(_A1, _A2, ...) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, ...) const volatile>
{
  typedef _C type;
};
template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Memobj_class<_R (_C::*)(_A1, _A2, _A3, _A4, ...) const volatile>
{
  typedef _C type;
};
#endif


template <typename _MemObjPtr, typename _Obj>
struct _Memobj_ref;

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, _Obj>
{
  typedef _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, const _Obj>
{
  typedef const _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, volatile _Obj>
{
  typedef volatile _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, const volatile _Obj>
{
  typedef const volatile _R& type;
};

template <typename _MemObjPtr>
struct _Memobj_result;

template <typename _R, typename _C>
struct _Memobj_result<_R _C::*>
{
  typedef _R& type;
};

template <typename _MemObjPtr, typename _Obj,
          bool = is_member_object_pointer<_MemObjPtr>::value>
struct _Memobj_ref_result
{
};

template <typename _MemObjPtr, typename _Obj>
struct _Memobj_ref_result<_MemObjPtr, _Obj, true>
{
  typedef typename _Memobj_class<_MemObjPtr>::type _Class;
  typedef typename remove_reference<
      typename _Invoke_obj_get<_Obj, _Class>::type>::type _Objval;
  typedef typename _Memobj_ref<_MemObjPtr, _Objval>::type type;
};

template <bool, typename _MemPtr>
struct _Memfn_result_if
{
};

template <typename _MemPtr>
struct _Memfn_result_if<true, _MemPtr>
{
  typedef typename _Weak_result_type_or_void<_MemPtr>::type type;
};

template <typename _Tp>
struct _Invoke_is_refwrap : public false_type
{
};

template <typename _Tp>
struct _Invoke_is_refwrap<reference_wrapper<_Tp> > : public true_type
{
};

template <bool _Void, typename _Res>
struct _Invoke_weak_return;

template <typename _Res>
struct _Invoke_weak_return<false, _Res>
{
  template <typename _Fn>
  static _Res call0(_Fn& __f)
  {
    return __f();
  }
  template <typename _Fn, typename _A1>
  static _Res call1(_Fn& __f, _A1& __a1)
  {
    return __f(__a1);
  }
  template <typename _Fn, typename _A1, typename _A2>
  static _Res call2(_Fn& __f, _A1& __a1, _A2& __a2)
  {
    return __f(__a1, __a2);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3>
  static _Res call3(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
  {
    return __f(__a1, __a2, __a3);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
  static _Res call4(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    return __f(__a1, __a2, __a3, __a4);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  static _Res call5(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    return __f(__a1, __a2, __a3, __a4, __a5);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  static _Res call6(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  static _Res call7(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  static _Res call8(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

template <typename _Res>
struct _Invoke_weak_return<true, _Res>
{
  template <typename _Fn>
  static void call0(_Fn& __f)
  {
    (void)__f();
  }
  template <typename _Fn, typename _A1>
  static void call1(_Fn& __f, _A1& __a1)
  {
    (void)__f(__a1);
  }
  template <typename _Fn, typename _A1, typename _A2>
  static void call2(_Fn& __f, _A1& __a1, _A2& __a2)
  {
    (void)__f(__a1, __a2);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3>
  static void call3(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__f(__a1, __a2, __a3);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
  static void call4(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__f(__a1, __a2, __a3, __a4);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  static void call5(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  static void call6(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  static void call7(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  static void call8(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

template <typename _Fn>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call0(__f);
}

template <typename _Fn, typename _A1>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call1(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call2(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call3(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call4(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call5(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call6(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call7(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call8(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _Fn>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call0(__f);
}

template <typename _Fn, typename _A1>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call1(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call2(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call3(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call4(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call5(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call6(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call7(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call8(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(), _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)(), _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1), _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1), _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2), _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2), _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() const, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) const, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) const, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() volatile, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) volatile, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() const volatile, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) const volatile, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _MemPtr, typename _Obj>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)();
}

template <typename _MemPtr, typename _Obj>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o)
{
  return ((__o->*__f))();
}

template <typename _MemPtr, typename _Tp>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o)
{
  return ((__o.get().*__f))();
}

template <typename _MemPtr, typename _Obj, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1);
}

template <typename _MemPtr, typename _Obj, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1)
{
  return ((__o->*__f))(__a1);
}

template <typename _MemPtr, typename _Tp, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1)
{
  return ((__o.get().*__f))(__a1);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((__o->*__f))(__a1, __a2);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2)
{
  return ((__o.get().*__f))(__a1, __a2);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((__o->*__f))(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((__o.get().*__f))(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename _Memobj_ref_result<_R _C::*, _Obj>::type
invoke(_R _C::*__f, _Obj& __o)
{
  return _Invoke_obj_get<_Obj, _C>::__get(__o).*__f;
}

template <typename _R, typename _C, typename _Obj>
typename _Memobj_ref_result<_R _C::*, _Obj>::type
invoke(_R _C::*__f, _Obj* __o)
{
  return (*__o).*__f;
}

template <typename _R, typename _C, typename _Tp>
typename _Memobj_ref_result<_R _C::*, reference_wrapper<_Tp> >::type
invoke(_R _C::*__f, reference_wrapper<_Tp> __o)
{
  return __o.get().*__f;
}

template <typename _Fn>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f)
{
  return invoke(__f);
}

template <typename _Fn, typename _A1>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1)
{
  return invoke(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  return invoke(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return invoke(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return invoke(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}


}
}

using detail::functional::invoke;

}

#endif
