// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_CALLABLE_INVOKE_HPP
#define CXX14_DETAIL_CALLABLE_INVOKE_HPP 1

#include <cxx14/detail/platform/support/callable_store.hpp>
#include <cxx14/functional/functional.hpp>

namespace cxx14
{
namespace detail
{
namespace callable
{

template <typename _Fn, typename _TL>
struct _Bound_call;

template <typename _Fn, typename _TL>
struct _Bound_result;

template <typename _Fn>
struct _Bound_type0
{
  typedef _Bound_call<_Fn, null_type> type;
};

template <typename _Fn, typename _A0>
struct _Bound_type1
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, null_type > > type;
};

template <typename _Fn, typename _A0, typename _A1>
struct _Bound_type2
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, null_type > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_type3
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, null_type > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_type4
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, null_type > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_type5
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, null_type > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_type6
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, null_type > > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_type7
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, null_type > > > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_type8
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, typelist<typename decay<const _A7 &>::type, null_type > > > > > > > > > type;
};
template <typename _Fn, bool = is_member_pointer<_Fn>::value>
struct _Invoke_discard
{
  template <typename _F>
  static void
  _M_call (_F &__f) { __f (); }

  template <typename _F, typename _A0>
  static void
  _M_call (_F &__f, _A0 &__a0) { __f (__a0); }

  template <typename _F, typename _A0, typename _A1>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1) { __f (__a0, __a1); }

  template <typename _F, typename _A0, typename _A1, typename _A2>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2)
  { __f (__a0, __a1, __a2); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3)
  { __f (__a0, __a1, __a2, __a3); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
  { __f (__a0, __a1, __a2, __a3, __a4); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7,
            typename _A8>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
};

template <typename _Fn>
struct _Invoke_discard<_Fn, true>
{
  template <typename _F>
  static void
  _M_call (_F &__f) { cxx14::invoke (__f); }

  template <typename _F, typename _A0>
  static void
  _M_call (_F &__f, _A0 &__a0) { cxx14::invoke (__f, __a0); }

  template <typename _F, typename _A0, typename _A1>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1) { cxx14::invoke (__f, __a0, __a1); }

  template <typename _F, typename _A0, typename _A1, typename _A2>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2)
  { cxx14::invoke (__f, __a0, __a1, __a2); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7,
            typename _A8>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7,
                   __a8); }
};

template <typename _Fn>
struct _Bound_call<_Fn, null_type>
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)) { }

  _Fn _M_fn;

  explicit
  _Bound_call (const _Fn &__f) : _M_fn (__f) { }

  void
  _M_invoke () { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn); }
};
template <typename _Fn, typename _A0>
struct _Bound_call<_Fn, typelist<_A0, null_type> >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0)); }
};
template <typename _Fn, typename _A0, typename _A1>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6)); }
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6, typename _Bind_store<_A7>::param __a7)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)), _M_a7 (_Bind_store<_A7>::_M_make (__a7)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;
  typename _Bind_store<_A7>::type _M_a7;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6, typename _Bind_store<_A7>::param __a7)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)), _M_a7 (_Bind_store<_A7>::_M_make (__a7))
  {
  }

  void
  _M_invoke ()
  { _Invoke_discard<_Fn, is_member_pointer<_Fn>::value>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6), _Unwrap_arg<typename _Bind_store<_A7>::type>::_M_get (_M_a7)); }

  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6), _Unwrap_arg<typename _Bind_store<_A7>::type>::_M_get (_M_a7)); }
};

template <typename _Fn>
struct _Bound_result<_Fn, null_type>
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type()>::type result_type;
};
template <typename _Fn, typename _A0>
struct _Bound_result<_Fn, typelist<_A0, null_type> >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>::type result_type;
};
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>::type result_type;
};

template <typename _Fn>
typename _Bound_type0<typename decay<_Fn>::type>::type
_Make_bound (const _Fn &__f)
{
  typedef typename _Bound_type0<typename decay<_Fn>::type>::type _Tp;
  return _Tp (__f);
}
template <typename _Fn, typename _A0>
typename _Bound_type1< typename decay<_Fn>::type, _A0 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0)
{
  typedef typename _Bound_type1< typename decay<_Fn>::type, _A0 >::type _Tp;
  return _Tp (__f, __a0);
}
template <typename _Fn, typename _A0, typename _A1>
typename _Bound_type2< typename decay<_Fn>::type, _A0, _A1 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1)
{
  typedef typename _Bound_type2< typename decay<_Fn>::type, _A0, _A1 >::type _Tp;
  return _Tp (__f, __a0, __a1);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2>
typename _Bound_type3< typename decay<_Fn>::type, _A0, _A1, _A2 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  typedef typename _Bound_type3< typename decay<_Fn>::type, _A0, _A1, _A2 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
typename _Bound_type4< typename decay<_Fn>::type, _A0, _A1, _A2, _A3 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  typedef typename _Bound_type4< typename decay<_Fn>::type, _A0, _A1, _A2, _A3 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Bound_type5< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  typedef typename _Bound_type5< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Bound_type6< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  typedef typename _Bound_type6< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Bound_type7< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  typedef typename _Bound_type7< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Bound_type8< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  typedef typename _Bound_type8< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

}
}
}

#endif
