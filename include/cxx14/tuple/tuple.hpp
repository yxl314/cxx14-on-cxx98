// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <tuple>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2007-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_TUPLE_TUPLE_HPP
#define CXX14_TUPLE_TUPLE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/override_spec.hpp>

#include <cstddef>
#include <algorithm>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)


namespace cxx14_tuple_swap_detail
{
using ::std::swap;

template <typename _Tp>
inline void adl_swap(_Tp &__a, _Tp &__b)
{
    swap(__a, __b);
}

struct tuple_swap_fallback
{
    template <typename _Tp>
    static void apply(_Tp &__a, _Tp &__b) { adl_swap(__a, __b); }
};
}

namespace cxx14
{

#ifndef CXX14_PIECEWISE_CONSTRUCT_DEFINED
#define CXX14_PIECEWISE_CONSTRUCT_DEFINED 1
struct piecewise_construct_t
{
#if CXX14_TT_CXX11
    explicit piecewise_construct_t() = default;
#else
    explicit CXX14_DETAIL_CONSTEXPR piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}
#endif
};
static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t piecewise_construct = piecewise_construct_t();
#endif

template < ::std::size_t _Idx, typename _Head, bool _IsEmptyNotFinal>
struct _Head_base;

template < ::std::size_t _Idx, typename _TL>
struct _Tuple_impl;

template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
class tuple;

template <typename _Tp>
class reference_wrapper;

namespace detail
{

struct __tuple_ctor_pass
{
    explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass() {}
};

#if CXX14_TT_CXX11

struct __tuple_implicit_default_probe
{
    template <typename _Up>
    static void __helper(const _Up &);

    template <typename _Up>
    static true_type __test(const _Up &,
                            decltype(__helper<const _Up &>({})) * = 0);

    static false_type __test(...);
};

template <typename _Tp, bool = is_default_constructible<_Tp>::value>
struct __tuple_implicitly_default_constructible : false_type
{
};

template <typename _Tp>
struct __tuple_implicitly_default_constructible<_Tp, true>
    : decltype(__tuple_implicit_default_probe::__test(declval<_Tp>()))
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_all_default_constructible
    : integral_constant<bool,
          is_default_constructible<_T0>::value &&
              is_default_constructible<_T1>::value &&
              is_default_constructible<_T2>::value &&
              is_default_constructible<_T3>::value &&
              is_default_constructible<_T4>::value &&
              is_default_constructible<_T5>::value &&
              is_default_constructible<_T6>::value &&
              is_default_constructible<_T7>::value>
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_all_implicitly_default_constructible
    : integral_constant<bool,
          __tuple_implicitly_default_constructible<_T0>::value &&
              __tuple_implicitly_default_constructible<_T1>::value &&
              __tuple_implicitly_default_constructible<_T2>::value &&
              __tuple_implicitly_default_constructible<_T3>::value &&
              __tuple_implicitly_default_constructible<_T4>::value &&
              __tuple_implicitly_default_constructible<_T5>::value &&
              __tuple_implicitly_default_constructible<_T6>::value &&
              __tuple_implicitly_default_constructible<_T7>::value>
{
};

template <typename _Dummy, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct __tuple_default_ctor_implicit_ok
    : __tuple_all_implicitly_default_constructible<
          _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>
{
};

template <typename _Dummy, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct __tuple_default_ctor_explicit_ok
    : integral_constant<
          bool,
          __tuple_all_default_constructible<_T0, _T1, _T2, _T3, _T4, _T5,
                                            _T6, _T7>::value &&
              !__tuple_all_implicitly_default_constructible<
                  _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value>
{
};
#endif

template <typename _A>
struct tuple_param
{
    typedef const _A &type;
};

template <typename _A>
struct tuple_param<_A &>
{
    typedef _A &type;
};

template <typename _A>
struct tuple_ref
{
    typedef _A &type;
};

template <typename _A>
struct tuple_ref<_A &>
{
    typedef _A &type;
};

template <typename _A>
struct tuple_cref
{
    typedef const _A &type;
};

template <typename _A>
struct tuple_cref<_A &>
{
    typedef _A &type;
};

template <typename _H, typename _TailTrim>
struct tuple_trim_tail;

template <typename _TL>
struct tuple_trim;

template <>
struct tuple_trim<null_type>
{
    typedef null_type type;
};

template <typename _H, typename _T>
struct tuple_trim<typelist<_H, _T> >
{
    typedef typename tuple_trim<_T>::type _TailTrim;
    typedef typename tuple_trim_tail<_H, _TailTrim>::type type;
};

template <typename _H>
struct tuple_trim_tail<_H, null_type>
{
    typedef typelist<_H, null_type> type;
};

template <typename _H, typename _T, typename _Tail>
struct tuple_trim_tail<_H, typelist<_T, _Tail> >
{
    typedef typelist<_H, typelist<_T, _Tail> > type;
};

template <>
struct tuple_trim_tail<null_type, null_type>
{
    typedef null_type type;
};

template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
struct tuple_types
{
    typedef typename tuple_trim<
        typelist<_T0,
                 typelist<_T1,
                          typelist<_T2,
                                   typelist<_T3,
                                            typelist<_T4,
                                                     typelist<_T5,
                                                              typelist<_T6,
                                                                       typelist<_T7, null_type> > > > > > > > >::type type;
};

template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
struct tuple_arity
    : tuple_size<typename tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                      _T7>::type>
{
};

#if defined(CXX14_TT_CONSTRUCTIBLE)
template <typename _To, typename _Arg>
struct __tuple_direct_init : __pair_direct_init<_To, _Arg>
{
};
#else
template <typename _To>
struct __tuple_safe_probe_target
    : integral_constant<
          bool,
          !is_class<typename remove_cv<
              typename remove_reference<_To>::type>::type>::value &&
              !is_array<typename remove_cv<
                  typename remove_reference<_To>::type>::type>::value &&
              !is_function<typename remove_cv<
                  typename remove_reference<_To>::type>::type>::value>
{
};

template <typename _To, typename _Arg,
          bool = __tuple_safe_probe_target<_To>::value>
struct __tuple_direct_init : true_type
{
};

template <typename _To, typename _Arg>
struct __tuple_direct_init<_To, _Arg, true> : is_constructible<_To, _Arg>
{
};
#endif

template <typename _To, typename _From>
struct __tuple_constructible_from
    : __tuple_direct_init<_To, typename __pair_param<_From>::type>
{
};

template <typename _To, typename _From>
struct __tuple_tag_constructible_from
    : __tuple_direct_init<
          _To, const tag<typename remove_reference<_From>::type> &>
{
};

#if defined(CXX14_TT_ASSIGNABLE)
template <typename _To, typename _From>
struct __tuple_assignable_from : __pair_assignable_from<_To, _From>
{
};
#else
template <typename _To>
struct __tuple_safe_assign_target
    : integral_constant<bool,
                        __tuple_safe_probe_target<_To>::value &&
                            !is_reference<_To>::value>
{
};

template <typename _To, typename _From,
          bool = __tuple_safe_assign_target<_To>::value>
struct __tuple_assignable_from : true_type
{
};

template <typename _To, typename _From>
struct __tuple_assignable_from<_To, _From, true>
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};
#endif

template <typename _TargetTL, typename _SourceTL>
struct __tuple_constructible_list : false_type
{
};

template <>
struct __tuple_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_constructible_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_constructible_from<_TH, _SH>::value &&
                            __tuple_constructible_list<_TT, _ST>::value>
{
};

template <typename _To, typename _From,
          bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_constructible_elem
    : integral_constant<
          bool,
          __tuple_constructible_from<_To, _From>::value ||
              __tuple_tag_constructible_from<_To, _From>::value ||
              (is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               move_detail::has_tag_ctor<
                   typename remove_cv<_To>::type>::value) ||
              (is_const<_To>::value &&
               is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value)>
{
};

template <typename _To, typename _From>
struct __tuple_tag_constructible_elem<_To, _From, true>
    : __tuple_constructible_from<_To, _From>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_constructible_list : false_type
{
};

template <>
struct __tuple_tag_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_constructible_list<typelist<_TH, _TT>,
                                      typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_tag_constructible_elem<_TH, _SH>::value &&
                            __tuple_tag_constructible_list<_TT, _ST>::value>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_assignable_list : false_type
{
};

template <>
struct __tuple_assignable_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_assignable_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_assignable_from<_TH, _SH>::value &&
                            __tuple_assignable_list<_TT, _ST>::value>
{
};

#if defined(CXX14_TT_ASSIGNABLE)
template <typename _To, typename _From, bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_assignable_elem
    : integral_constant<
          bool,
          __tuple_assignable_from<_To, _From>::value ||
              (is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               __pair_tag_assign_ok<typename remove_cv<_To>::type>::value) ||
              is_assignable<
                  _To &, const tag<typename remove_reference<_From>::type>
                              &>::value>
{
};

template <typename _To, typename _From>
struct __tuple_tag_assignable_elem<_To, _From, true>
    : integral_constant<
          bool,
          __tuple_assignable_from<_To, _From>::value ||
              (is_same<typename remove_cv<
                           typename remove_reference<_To>::type>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               __pair_tag_assign_ok<typename remove_cv<
                   typename remove_reference<_To>::type>::type>::value) ||
              is_assignable<
                  typename remove_reference<_To>::type &,
                  const tag<typename remove_reference<_From>::type> &>::value>
{
};
#else
template <typename _To, typename _From,
          bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_assignable_elem : true_type
{
};
#endif

template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_assignable_list : false_type
{
};

template <>
struct __tuple_tag_assignable_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_assignable_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_tag_assignable_elem<_TH, _SH>::value &&
                            __tuple_tag_assignable_list<_TT, _ST>::value>
{
};

template <typename _To, typename _Arg,
          bool _IsTagForm = move_detail::is_tag_impl<_Arg>::value>
struct __tuple_forward_arg_constructible
    : __tuple_constructible_from<_To, _Arg>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_constructible<_To, tag<_X>, true>
    : __tuple_tag_constructible_elem<_To, _X>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_constructible<_To, rvalue<_X>, true>
    : __tuple_tag_constructible_elem<_To, _X>
{
};

template <typename _TargetTL, typename _ArgTL>
struct __tuple_forward_constructible_list : false_type
{
};

template <>
struct __tuple_forward_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _AH, typename _AT>
struct __tuple_forward_constructible_list<typelist<_TH, _TT>,
                                          typelist<_AH, _AT> >
    : integral_constant<
          bool,
          __tuple_forward_arg_constructible<_TH, _AH>::value &&
              __tuple_forward_constructible_list<_TT, _AT>::value>
{
};

template <typename _To, typename _From>
struct __tuple_implicitly_convertible_from
    : __pair_implicitly_convertible_from<_To, _From>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_implicitly_convertible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_implicitly_convertible_list<typelist<_TH, _TT>,
                                           typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_implicitly_convertible_from<_TH, _SH>::value &&
                            __tuple_implicitly_convertible_list<_TT, _ST>::value>
{
};

template <typename _To, typename _From,
          bool _IsRef = is_reference<_From>::value>
struct __tuple_tag_implicitly_convertible_elem
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _From>::value ||
              __pair_tag_constructible<_To, _From>::value>
{
};

template <typename _To, typename _From>
struct __tuple_tag_implicitly_convertible_elem<_To, _From, true>
    : __pair_implicitly_convertible_from<_To, _From>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_tag_implicitly_convertible_list<null_type, null_type>
    : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_implicitly_convertible_list<typelist<_TH, _TT>,
                                               typelist<_SH, _ST> >
    : integral_constant<
          bool,
          __tuple_tag_implicitly_convertible_elem<_TH, _SH>::value &&
              __tuple_tag_implicitly_convertible_list<_TT, _ST>::value>
{
};

template <typename _To, typename _Arg,
          bool _IsTagForm = move_detail::is_tag_impl<_Arg>::value>
struct __tuple_forward_arg_implicitly_convertible
    : __pair_implicitly_convertible_from<_To, _Arg>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_implicitly_convertible<_To, tag<_X>, true>
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _X>::value ||
              __pair_tag_constructible<_To, _X>::value>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_implicitly_convertible<_To, rvalue<_X>, true>
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _X>::value ||
              __pair_tag_constructible<_To, _X>::value>
{
};

template <typename _TargetTL, typename _ArgTL>
struct __tuple_forward_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_forward_implicitly_convertible_list<null_type, null_type>
    : true_type
{
};

template <typename _TH, typename _TT, typename _AH, typename _AT>
struct __tuple_forward_implicitly_convertible_list<typelist<_TH, _TT>,
                                                   typelist<_AH, _AT> >
    : integral_constant<
          bool,
          __tuple_forward_arg_implicitly_convertible<_TH, _AH>::value &&
              __tuple_forward_implicitly_convertible_list<_TT, _AT>::value>
{
};

template <typename _To, typename _A, bool _IsLvalue>
struct __tuple_hybrid_first_ok;

template <typename _To, typename _A>
struct __tuple_hybrid_first_ok<_To, _A, true>
    : integral_constant<
          bool,
          __tuple_direct_init<_To, _A &>::value &&
              __pair_implicitly_convertible_from<_To, _A &>::value>
{
};

template <typename _To, typename _A>
struct __tuple_hybrid_first_ok<_To, _A, false>
    : integral_constant<
          bool,
          __tuple_direct_init<_To, typename __pair_param<_A>::type>::value &&
              __pair_implicitly_convertible_from<_To, _A>::value>
{
};

template <typename _T>
struct __tuple_is_cxx14_tuple : false_type
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_is_cxx14_tuple<
    tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > : true_type
{
};

template <typename _H, bool _IsRef = is_reference<_H>::value,
          bool _IsTuple =
              __tuple_is_cxx14_tuple<typename remove_cv<_H>::type>::value>
struct __tuple_hybrid_tag_bind : false_type
{
};

template <typename _H>
struct __tuple_hybrid_tag_bind<_H, false, false>
    : is_convertible<tag<_H>, _H>
{
};

template <typename _TL>
struct __tuple_hybrid_rest_ok : false_type
{
};

template <>
struct __tuple_hybrid_rest_ok<null_type> : true_type
{
};

template <typename _H, typename _T>
struct __tuple_hybrid_rest_ok<typelist<_H, _T> >
    : integral_constant<
          bool,
          __tuple_direct_init<_H, typename tuple_param<_H>::type>::value &&
              __pair_implicitly_convertible_from<
                  _H, typename tuple_param<_H>::type>::value &&
              !__tuple_hybrid_tag_bind<_H>::value &&
              __tuple_hybrid_rest_ok<_T>::value>
{
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences;

template <typename _Tp>
struct __tuple_occurrences<null_type, _Tp>
{
    static const ::std::size_t value = 0;
};

template <typename _H, typename _Tail, typename _Tp>
struct __tuple_occurrences<typelist<_H, _Tail>, _Tp>
{
    static const ::std::size_t value =
        (is_same<_H, _Tp>::value ? 1u : 0u) +
        __tuple_occurrences<_Tail, _Tp>::value;
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences<const _TL, _Tp> : __tuple_occurrences<_TL, _Tp>
{
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences<volatile _TL, _Tp> : __tuple_occurrences<_TL, _Tp>
{
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences<const volatile _TL, _Tp>
    : __tuple_occurrences<_TL, _Tp>
{
};

template <typename _Tp>
const ::std::size_t __tuple_occurrences<null_type, _Tp>::value;

template <typename _H, typename _Tail, typename _Tp>
const ::std::size_t __tuple_occurrences<typelist<_H, _Tail>, _Tp>::value;

template <typename _TL, typename _Tp, typename _T,
          bool = (__tuple_occurrences<_TL, _Tp>::value == 1)>
struct __tuple_get_enable
{
};

template <typename _TL, typename _Tp, typename _T>
struct __tuple_get_enable<_TL, _Tp, _T, true>
{
    typedef _T type;
};

template < ::std::size_t _N, typename _TL>
struct tuple_sublist;

template <typename _H, typename _T>
struct tuple_sublist<0, typelist<_H, _T> >
{
    typedef typelist<_H, _T> type;
};

template < ::std::size_t _N, typename _H, typename _T>
struct tuple_sublist<_N, typelist<_H, _T> >
{
    typedef typename tuple_sublist<_N - 1, _T>::type type;
};

template < ::std::size_t _NU, typename _TL>
struct tuple_impl_at
{
    typedef _Tuple_impl<_NU, typename tuple_sublist<_NU, _TL>::type> type;
};

template <typename _Tp>
struct __is_empty_non_tuple : is_empty<_Tp>
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __is_empty_non_tuple<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : false_type
{
};

template <typename _Tp>
struct __empty_not_final
    : integral_constant<bool, is_class<_Tp>::value && !is_const<_Tp>::value &&
                    !is_volatile<_Tp>::value &&
                    !CXX14_DETAIL_IS_FINAL(_Tp) &&
                    __is_empty_non_tuple<_Tp>::value>
{
};

template <typename _Tp>
struct is_tuple_type : false_type
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct is_tuple_type<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : true_type
{
};

template <typename _A>
struct tuple_forward
{
    typedef const _A &type;
    static CXX14_DETAIL_CONSTEXPR type get(const _A &__a) { return __a; }
};

template <typename _X>
struct tuple_forward<tag<_X> >
{
    typedef tag<_X> type;
    static CXX14_DETAIL_CONSTEXPR type get(const tag<_X> &__a) { return __a; }
};

template <typename _To, bool _IsRef = is_reference<_To>::value>
struct __tuple_forward_arg_get
{
    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR _A &get(_A &__a) { return __a; }

    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR const _A &get(const _A &__a) { return __a; }
};

template <typename _To>
struct __tuple_forward_arg_get<_To, true>
{
    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR typename tuple_param<_To>::type get(_A &__a)
    {
        return static_cast<typename tuple_param<_To>::type>(__a);
    }

    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR typename tuple_param<_To>::type get(const _A &__a)
    {
        return static_cast<typename tuple_param<_To>::type>(__a);
    }

    template <typename _X>
    static CXX14_DETAIL_CONSTEXPR tag<_X> get(const tag<_X> &__a)
    {
        return __a;
    }
};

template <typename _Head>
struct tuple_move_marker
{
    template <typename _U>
    static tag<_U> make(_U &__x) { return tag<_U>(__x); }
};

template <typename _Head>
struct tuple_ref_carrier
{
    explicit tuple_ref_carrier(_Head &__r) : _M_ref(__r) {}
    _Head &get() const { return _M_ref; }
    _Head &_M_ref;
};

template <typename _Head>
struct tuple_move_marker<_Head &>
{
    template <typename _U>
    static tuple_ref_carrier<_Head> make(_U &__x)
    {
        return tuple_ref_carrier<_Head>(__x);
    }
};

template <typename _Tp>
inline void tuple_swap_one(_Tp &__a, _Tp &__b)
{
    cxx14::move_detail::element_swap_dispatch<
        _Tp, ::cxx14_tuple_swap_detail::tuple_swap_fallback>::apply(__a, __b);
}

}

template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head, true> : public _Head
{
    CXX14_DETAIL_CONSTEXPR _Head_base() : _Head() {}

    CXX14_DETAIL_CONSTEXPR _Head_base(const _Head &__h) : _Head(__h) {}

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const _UHead &__h) : _Head(__h)
    {
    }

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h)
        : _Head(cxx14::move_if_noexcept(__h.get()))
    {
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_Head>::type _M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b; }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_Head>::type _M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b; }
};

template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head, false>
{
    CXX14_DETAIL_CONSTEXPR _Head_base() : _M_head_impl() {}

    CXX14_DETAIL_CONSTEXPR _Head_base(typename detail::tuple_param<_Head>::type __h) : _M_head_impl(__h) {}

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const _UHead &__h) : _M_head_impl(__h)
    {
    }

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h)
        : _M_head_impl(cxx14::move_if_noexcept(__h.get()))
    {
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_Head>::type _M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_Head>::type _M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT
    {
        return __b._M_head_impl;
    }

    _Head _M_head_impl;
};

template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head &, false>
{
    CXX14_DETAIL_CONSTEXPR _Head_base(typename detail::tuple_param<_Head &>::type __h) : _M_head_impl(__h) {}

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h) : _M_head_impl(__h.get())
    {
    }

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const detail::tuple_ref_carrier<_UHead> &__h)
        : _M_head_impl(__h.get())
    {
    }

    static CXX14_DETAIL_CONSTEXPR _Head &_M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    static CXX14_DETAIL_CONSTEXPR _Head &_M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    _Head &_M_head_impl;
};

template < ::std::size_t _Idx, typename _T0>
struct _Tuple_impl<_Idx, typelist<_T0, null_type > >
    : private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0)
        : _Base(__a0)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0)
        : _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, null_type > > &__other)
        : _Base(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, null_type > > > &__other)
        : _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        return *this;
    }

    template <typename _U0>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, null_type > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other);
        return *this;
    }

    template <typename _U0>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, null_type > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, null_type > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, null_type > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, null_type > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1)
        : _Inherited(__a1), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, null_type > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, null_type > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, null_type > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, null_type > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, null_type > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2)
        : _Inherited(__a1, __a2), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, null_type > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, null_type > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3)
        : _Inherited(__a1, __a2, __a3), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4)
        : _Inherited(__a1, __a2, __a3, __a4), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5)
        : _Inherited(__a1, __a2, __a3, __a4, __a5), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6)
        : _Inherited(__a1, __a2, __a3, __a4, __a5, __a6), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5), detail::tuple_forward<_A6>::get(__a6)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7)
        : _Inherited(__a1, __a2, __a3, __a4, __a5, __a6, __a7), _Base(__a0)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5), detail::tuple_forward<_A6>::get(__a6), detail::tuple_forward<_A7>::get(__a7)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > &>(__other);
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};
template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
{
private:
    CXX14_STATIC_ASSERT_DEPENDENT(
        (__i < detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value),
        _tuple_element_index_out_of_bounds);
public:
    typedef typename cxx14::tuple_element<
        __i, typename detail::tuple_types<
                 _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::type type;
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct tuple_size<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : public integral_constant< ::std::size_t,
        detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value>
{
};

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_cref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &__t) CXX14_DETAIL_NOEXCEPT;

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_ref<_Tp>::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_cref<_Tp>::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
class tuple
    : public _Tuple_impl<0, typename detail::tuple_types<
          _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>
{
    typedef _Tuple_impl<0, typename detail::tuple_types<
        _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type> _Inherited;

public:
#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR tuple(const tuple&) = default;
#endif
#if CXX14_TT_CXX11
    template <typename _Dummy = void,
              typename cxx14::enable_if<
                  detail::__tuple_default_ctor_implicit_ok<
                      _Dummy, _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value,
                  bool>::type = true>
    CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}

    template <typename _Dummy = void,
              typename cxx14::enable_if<
                  detail::__tuple_default_ctor_explicit_ok<
                      _Dummy, _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value,
                  bool>::type = false>
    explicit CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}
#else
    CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}
#endif

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    template <typename _A0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1)
    {
    }

    template <typename _A0, typename _A1>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1))
    {
    }

    template <typename _A0, typename _A1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2)
    {
    }

    template <typename _A0, typename _A1, typename _A2>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2))
    {
    }

    template <typename _A0, typename _A1, typename _A2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3))
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4))
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5))
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6))
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6))
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6, __a7)
    {
    }

    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6, __a7)
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6), detail::__tuple_forward_arg_get<_T7>::get(__a7))
    {
    }

    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6), detail::__tuple_forward_arg_get<_T7>::get(__a7))
    {
    }

    template <typename _U0>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other))
    {
    }

    template <typename _U0>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get())))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get())))
    {
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const pair<_U1, _U2> &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(__pair_in.first, __pair_in.second)
    {
    }

    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const pair<_U1, _U2> &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(__pair_in.first, __pair_in.second)
    {
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<pair<_U1, _U2> > &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::tuple_move_marker<_T0>::make(__pair_in.get().first),
                     detail::tuple_move_marker<_T1>::make(__pair_in.get().second))
    {
    }

    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<pair<_U1, _U2> > &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::tuple_move_marker<_T0>::make(__pair_in.get().first),
                     detail::tuple_move_marker<_T1>::make(__pair_in.get().second))
    {
    }

    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple> &__other)
        : _Inherited(cxx14::move(static_cast<_Inherited &>(__other.get())))
    {
    }

    tuple &operator=(typename cxx14::conditional<
        detail::__tuple_assignable_list<
            typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                         _T7>::type,
            typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                         _T7>::type>::value,
        const tuple &, volatile tuple &>::type __other)
    {
        static_cast<_Inherited &>(*this) = __other;
        return *this;
    }

    tuple &operator=(const tag<tuple> &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Inherited &>(__other.get()));
        return *this;
    }

    template <typename _U0>
    typename cxx14::enable_if<detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0>::type>::value, tuple &>::type
    operator=(const tuple<_U0> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other);
        return *this;
    }
    template <typename _U0>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2, typename _U3>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other);
        return *this;
    }
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get()));
        return *this;
    }


    template <typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_T0, _T1>::value == 2 &&
            detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple &>::type
    operator=(const pair<_U1, _U2> &__pair_in)
    {
        this->_M_head(*this) = __pair_in.first;
        this->_M_tail(*this)._M_head(*this) = __pair_in.second;
        return *this;
    }

    template <typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_T0, _T1>::value == 2 &&
            detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple &>::type
    operator=(const tag<pair<_U1, _U2> > &__pair_in)
    {
        this->_M_head(*this) = cxx14::move_if_noexcept(__pair_in.get().first);
        this->_M_tail(*this)._M_head(*this) = cxx14::move_if_noexcept(__pair_in.get().second);
        return *this;
    }

    void swap(tuple &__other) { _Inherited::_M_swap(__other); }
};

template <>
class tuple<>
{
public:
#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR tuple() = default;
    CXX14_DETAIL_CONSTEXPR tuple(const tuple&) = default;
#endif
    void swap(tuple &) CXX14_DETAIL_NOEXCEPT {}
};

namespace detail
{

template <>
struct __is_empty_non_tuple<tuple<> > : is_empty<tuple<> >
{
};

}

template <typename _Tp, typename _Up, ::std::size_t __i, ::std::size_t __size>
struct __tuple_compare
{
    static CXX14_DETAIL_CONSTEXPR bool __eq(const _Tp &__t, const _Up &__u)
    {
        return bool(cxx14::get<__i>(__t) == cxx14::get<__i>(__u)) &&
               __tuple_compare<_Tp, _Up, __i + 1, __size>::__eq(__t, __u);
    }

    static CXX14_DETAIL_CONSTEXPR bool __less(const _Tp &__t, const _Up &__u)
    {
        return bool(cxx14::get<__i>(__t) < cxx14::get<__i>(__u)) ||
               (!bool(cxx14::get<__i>(__u) < cxx14::get<__i>(__t)) &&
                __tuple_compare<_Tp, _Up, __i + 1, __size>::__less(__t, __u));
    }
};

template <typename _Tp, typename _Up, ::std::size_t __size>
struct __tuple_compare<_Tp, _Up, __size, __size>
{
    static CXX14_DETAIL_CONSTEXPR bool __eq(const _Tp &, const _Up &) { return true; }

    static CXX14_DETAIL_CONSTEXPR bool __less(const _Tp &, const _Up &) { return false; }
};

namespace detail
{

template <typename _Tp>
struct __decay_and_strip
{
    typedef typename decay<_Tp>::type __type;
};

template <typename _X>
struct __decay_and_strip<tag<_X> >
{
    typedef _X __type;
};

template <typename _Tp>
struct __decay_and_strip<const tag<_Tp> >
{
    typedef _Tp __type;
};

template <typename _Tp>
struct __decay_and_strip<reference_wrapper<_Tp> >
{
    typedef _Tp &__type;
};

template < ::std::size_t __i, typename _TL>
CXX14_DETAIL_CONSTEXPR inline typename tuple_ref<typename tuple_element<0, _TL>::type>::type
__get_helper(_Tuple_impl<__i, _TL> &__t) CXX14_DETAIL_NOEXCEPT
{
    return _Tuple_impl<__i, _TL>::_M_head(__t);
}

template < ::std::size_t __i, typename _TL>
CXX14_DETAIL_CONSTEXPR inline typename tuple_cref<typename tuple_element<0, _TL>::type>::type
__get_helper(const _Tuple_impl<__i, _TL> &__t) CXX14_DETAIL_NOEXCEPT
{
    return _Tuple_impl<__i, _TL>::_M_head(__t);
}

}

struct _Swallow_assign
{
    template <typename _Tp>
    CXX14_DETAIL_CONSTEXPR const _Swallow_assign &operator=(const _Tp &) const
    {
        return *this;
    }
};

static CXX14_DETAIL_CONSTEXPR const _Swallow_assign ignore = _Swallow_assign();

namespace detail
{

template <typename _M,
          bool _Trivial = is_trivially_copyable<_M>::value &&
                          !move_detail::is_tag_impl<_M>::value>
struct __make_tuple_forward
{
    typedef tag<_M> type;
    static type get(_M &__a) { return cxx14::move(__a); }
};

template <typename _M>
struct __make_tuple_forward<_M, true>
{
    typedef const _M &type;
    static CXX14_DETAIL_CONSTEXPR type get(const _M &__a) CXX14_DETAIL_NOEXCEPT { return __a; }
};

template <typename _X>
struct __make_tuple_forward<tag<_X>, false>
{
    typedef tag<_X> type;
    static type get(tag<_X> &__a) { return cxx14::move(__a); }
};

template <typename _X>
struct __make_tuple_forward<rvalue<_X>, false>
{
    typedef tag<_X> type;
    static type get(rvalue<_X> &__a) { return cxx14::move(__a); }
};

}

CXX14_DETAIL_CONSTEXPR inline tuple<> make_tuple() { return tuple<>(); }

template <typename _M0>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type>
make_tuple(_M0 __a0)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0));
}

template <typename _M0, typename _M1>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type>
make_tuple(_M0 __a0, _M1 __a1)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1));
}

template <typename _M0, typename _M1, typename _M2>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2));
}

template <typename _M0, typename _M1, typename _M2, typename _M3>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5, typename _M6>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5, _M6 __a6)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5), detail::__make_tuple_forward<_M6>::get(__a6));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5, typename _M6, typename _M7>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type, typename detail::__decay_and_strip<_M7>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5, _M6 __a6, _M7 __a7)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type, typename detail::__decay_and_strip<_M7>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5), detail::__make_tuple_forward<_M6>::get(__a6), detail::__make_tuple_forward<_M7>::get(__a7));
}

CXX14_DETAIL_CONSTEXPR inline tuple<> tie() CXX14_DETAIL_NOEXCEPT { return tuple<>(); }

template <typename _T0>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &>
tie(_T0 &__a0) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &>(__a0);
}

template <typename _T0, typename _T1>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &>
tie(_T0 &__a0, _T1 &__a1) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &>(__a0, __a1);
}

template <typename _T0, typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &>(__a0, __a1, __a2);
}

template <typename _T0, typename _T1, typename _T2, typename _T3>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &>(__a0, __a1, __a2, __a3);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>(__a0, __a1, __a2, __a3, __a4);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>(__a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

CXX14_DETAIL_CONSTEXPR inline tuple<> forward_as_tuple() CXX14_DETAIL_NOEXCEPT { return tuple<>(); }

template <typename _T0>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &>
forward_as_tuple(_T0 &__a0) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &>(__a0);
}

template <typename _T0, typename _T1>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &>(__a0, __a1);
}

template <typename _T0, typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &>(__a0, __a1, __a2);
}

template <typename _T0, typename _T1, typename _T2, typename _T3>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &>(__a0, __a1, __a2, __a3);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>(__a0, __a1, __a2, __a3, __a4);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>(__a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    typedef typename detail::tuple_impl_at<__i, _M_Types>::type _M_Impl;
    return detail::__get_helper<__i>(static_cast<_M_Impl &>(__t));
}

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_cref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    typedef typename detail::tuple_impl_at<__i, _M_Types>::type _M_Impl;
    return detail::__get_helper<__i>(static_cast<const _M_Impl &>(__t));
}

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &__t) CXX14_DETAIL_NOEXCEPT
{
    return cxx14::get<__i>(__t.get());
}

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_ref<_Tp>::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    return cxx14::get<cxx14::index_of<_M_Types, _Tp>::value>(__t);
}

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_cref<_Tp>::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    return cxx14::get<cxx14::index_of<_M_Types, _Tp>::value>(__t);
}

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
inline void swap(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__x,
                 tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__y)
{
    __x.swap(__y);
}

namespace detail
{

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7,
          typename _U0, typename _U1, typename _U2, typename _U3,
          typename _U4, typename _U5, typename _U6, typename _U7>
struct __tuple_compare_arity
    : ::cxx14::integral_constant<
          bool,
          ::cxx14::detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                       _T7>::value ==
              ::cxx14::detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6,
                                           _U7>::value>
{
};

}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator==(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__eq(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator!=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__eq(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator<(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__less(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator>(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Up, _Tp, 0, detail::tuple_arity<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value>::__less(__y, __x);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator<=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Up, _Tp, 0, detail::tuple_arity<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value>::__less(__y, __x);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator>=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__less(__x, __y);
}

CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat() { return tuple<>(); }

template <typename _A0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0> tuple_cat(const tuple<_A0> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0>(cxx14::get<0>(__t0));
}

template <typename _A0, typename _A1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1> tuple_cat(const tuple<_A0, _A1> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0));
}

template <typename _A0, typename _A1, typename _A2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2> tuple_cat(const tuple<_A0, _A1, _A2> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value == 8,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<7>(__t0));
}

template <typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0> tuple_cat(const tuple<> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0>(cxx14::get<0>(__t1));
}

template <typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1>(cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7>::value == 8,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1), cxx14::get<7>(__t1));
}

template <typename _A0, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0>(cxx14::get<0>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5, _B6> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5, _B6>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1));
}

template <typename _A0, typename _A1, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<0>(__t1));
}

CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat(const tuple<> &__t0)
{
    (void)__t0;
    return tuple<>();
}

CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat(const tuple<> &__t0, const tuple<> &__t1)
{
    (void)__t0;
    (void)__t1;
    return tuple<>();
}

template <typename _A0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0>
tuple_cat(const tuple<_A0> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0>::value == 1, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0>(cxx14::get<0>(__t0));
}

template <typename _A0, typename _A1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1>
tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1>::value == 2, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0));
}

template <typename _A0, typename _A1, typename _A2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2>
tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2>::value == 3, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3>
tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value == 8, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<7>(__t0));
}

}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
