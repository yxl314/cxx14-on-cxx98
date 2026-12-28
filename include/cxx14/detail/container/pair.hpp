// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_pair.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_PAIR_HPP
#define CXX14_CONTAINER_PAIR_HPP 1

#include <utility>

#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/platform/support/pair_traits.hpp>

namespace cxx14_pair_swap_detail
{
using ::std::swap;

template <typename _Tp>
inline void
adl_swap(_Tp &__a, _Tp &__b)
{
    swap(__a, __b);
}
}

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{

class __pair_unusable
{
  private:
    __pair_unusable();
};

struct __pair_ctor_pass
{
};

template <typename _Tp>
struct __pair_constructible
    : is_constructible<_Tp, typename __pair_param<_Tp>::type>
{
};

template <typename _Tp, bool _Ok = __pair_constructible<_Tp>::value>
struct __pair_param_if
{
    typedef __pair_unusable type;
};

template <typename _Tp>
struct __pair_param_if<_Tp, true>
{
    typedef typename __pair_param<_Tp>::type type;
};

template <typename _Tp>
struct __pair_expr_id
{
    typedef _Tp type;
};

template <typename _Arg>
struct __pair_probe_source
{
    typedef typename remove_reference<_Arg>::type type;
};

template <typename _To, typename _Arg>
struct __pair_direct_init_ok
{
    typedef typename remove_cv<_To>::type _To0;
    typedef typename remove_cv<
        typename __pair_probe_source<_Arg>::type>::type _Arg0;
    static const bool value =
        (is_class<_To0>::value || is_union<_To0>::value) &&
        !is_same<_To0, _Arg0>::value;
};

template <typename _To, typename _Arg,
          bool = __pair_direct_init_ok<_To, _Arg>::value>
struct __pair_direct_init
    : is_constructible<_To, _Arg>
{
};

#if defined(CXX14_TT_DIRECT_INIT_EXPR_SFINAE)
template <typename _To, typename _Arg>
struct __pair_direct_init<_To, _Arg, true>
{
    template <typename _T2, typename _A2>
    static char test(typename __pair_expr_id<
                         __typeof__(_T2(*(
                             typename __pair_probe_source<_A2>::type *)0))>::type *);

    template <typename _T2, typename _A2>
    static char (&test(...))[2];

    static const bool value = sizeof(test<_To, _Arg>(0)) == 1;
};
#endif

template <typename _Tp>
struct __pair_assignable : is_assignable<_Tp &, const _Tp &>
{
};

template <typename _Tp>
struct __pair_assignable<_Tp &> : is_assignable<_Tp &, _Tp &>
{
};

template <typename _To, typename _From>
struct __pair_constructible_from
    : __pair_direct_init<_To, typename __pair_param<_From>::type>
{
};

template <typename _To, typename _From,
          bool _Constructible = __pair_constructible_from<_To, _From>::value>
struct __pair_implicitly_convertible_from : false_type
{
};

template <typename _From>
struct __pair_is_tag : false_type
{
};

template <typename _U>
struct __pair_is_tag<cxx14::tag<_U> > : true_type
{
};

template <typename _To, typename _From,
          bool _IsTag = __pair_is_tag<_From>::value>
struct __pair_conv_probe
    : is_convertible<typename __pair_param<_From>::type, _To>
{
};

template <typename _To, typename _U>
struct __pair_conv_probe<_To, cxx14::tag<_U>, true> : true_type
{
};

template <typename _To, typename _From>
struct __pair_implicitly_convertible_from<_To, _From, true>
    : __pair_conv_probe<_To, _From>
{
};

template <typename _To, typename _From>
struct __pair_tag_constructible : __pair_direct_init<_To, const tag<_From> &>
{
};

template <typename _To, typename _From>
struct __pair_assignable_from
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};

template <typename _To, typename _From>
struct __pair_assignable_from<_To &, _From>
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};

template <typename _Tp>
struct __pair_strip_reference_wrapper
{
    typedef _Tp __type;
};

template <typename _Tp>
struct __pair_strip_reference_wrapper<reference_wrapper<_Tp> >
{
    typedef _Tp &__type;
};

template <typename _Tp>
struct __pair_decay_and_strip
{
    typedef typename __pair_strip_reference_wrapper<
        typename decay<_Tp>::type>::__type __type;
};

template <typename _Tp>
CXX14_DETAIL_CONSTEXPR inline _Tp &
__pair_unwrap_ref(_Tp &__v)
{
    return __v;
}

template <typename _Tp>
CXX14_DETAIL_CONSTEXPR inline _Tp &
__pair_unwrap_ref(reference_wrapper<_Tp> &__v)
{
    return __v.get();
}

struct __pair_swap_fallback
{
    template <typename _Tp>
    static void apply(_Tp &__a, _Tp &__b)
    {
        ::cxx14_pair_swap_detail::adl_swap(__a, __b);
    }
};

template <typename _Tp>
inline void
__pair_swap_one(_Tp &__a, _Tp &__b)
{
    cxx14::move_detail::element_swap_dispatch<
        _Tp, __pair_swap_fallback>::apply(__a, __b);
}

template <typename _Tp>
struct __pair_has_tag_assign
#if defined(CXX14_TT_ASSIGNABLE)
    : is_assignable<_Tp &, const tag<_Tp> &>
{
};
#else
{
    template <typename _U>
    static move_detail::yes_type test(char (*)[sizeof(static_cast<_U &>(*(_U *)0)
                                                  = *(const tag<_U> *)0)]);

    template <typename _U>
    static move_detail::no_type test(...);

    enum
    {
        value = sizeof(test<_Tp>(0)) == sizeof(move_detail::yes_type)
    };
    typedef integral_constant<bool, value> type;
};
#endif

template <typename _Tp>
inline void
__pair_tag_assign_tag(_Tp &__a, const tag<_Tp> &__b, true_type)
{
    __a = __b;
}

template <typename _Tp>
inline void
__pair_tag_assign_tag(_Tp &__a, const tag<_Tp> &__b, false_type)
{
    __a = __b.get();
}

template <typename _Tp,
          bool _HasTagCtor = move_detail::has_tag_ctor<_Tp>::value>
struct __pair_tag_assign_dispatch;

template <typename _Tp>
struct __pair_tag_assign_dispatch<_Tp, true>
{
    static void apply(_Tp &__a, _Tp &__b)
    {
        __pair_tag_assign_tag(__a, cxx14::move(__b),
                              typename __pair_has_tag_assign<_Tp>::type());
    }
};

template <typename _Tp>
struct __pair_tag_assign_dispatch<_Tp, false>
{
    static void apply(_Tp &__a, _Tp &__b) { __a = __b; }
};

template <typename _Tp>
inline void
__pair_tag_assign_element(_Tp &__a, _Tp &__b)
{
    __pair_tag_assign_dispatch<_Tp>::apply(__a, __b);
}

template <typename _Tp, bool _Copy = __pair_assignable<_Tp>::value>
struct __pair_tag_assign_ok : true_type
{
};

template <typename _Tp>
struct __pair_tag_assign_ok<_Tp, false>
    : __pair_has_tag_assign<typename remove_reference<_Tp>::type>
{
};

template <typename _Tp, bool _Move>
struct __pair_tag_ctor_arg;

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp, true>
{
    static tag<_Tp> apply(_Tp &__e) { return cxx14::move(__e); }
};

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp, false>
{
    static const _Tp &apply(_Tp &__e) { return __e; }
};

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp &, true>
{
    static _Tp &apply(_Tp &__e) { return __e; }
};

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp &, false>
{
    static _Tp &apply(_Tp &__e) { return __e; }
};

template <typename _Tp, bool _IsRef = is_reference<_Tp>::value>
struct __pair_tag_ctor_elem
    : move_detail::has_tag_ctor<typename remove_reference<_Tp>::type>
{
};

template <typename _Tp>
struct __pair_tag_ctor_elem<_Tp, true> : true_type
{
};

template <typename _Tp>
struct __pair_tag_ctor_elem<const _Tp, false> : false_type
{
};

template <typename _Tp, bool _IsRef = is_reference<_Tp>::value>
struct __pair_tag_ctor_ok
    : integral_constant<
          bool,
          __pair_tag_ctor_elem<_Tp>::value || __pair_constructible<_Tp>::value>
{
};

template <typename _Tp>
struct __pair_tag_ctor_ok<_Tp, true> : true_type
{
};

template <typename _Tp>
struct __pair_tag_ctor_ok<const _Tp, false> : true_type
{
};

#if CXX14_TT_CXX11
template <typename _Tp>
struct __pair_implicit_default_probe
{
  private:
    template <typename _U1>
    static void __helper(const _U1 &);

    template <typename _U1>
    static true_type __test(const _U1 &,
                            decltype(__helper<const _U1 &>({})) * = 0);

    static false_type __test(...);

  public:
    typedef decltype(__test(declval<_Tp>())) type;
    static const bool value = type::value;
};

template <typename _Tp>
struct __pair_implicitly_default_constructible
    : integral_constant<bool,
                        is_default_constructible<_Tp>::value
                            && __pair_implicit_default_probe<_Tp>::value>
{
};
#endif

}

template <typename _T1, typename _T2>
struct pair
{
    typedef _T1 first_type;
    typedef _T2 second_type;

    _T1 first;
    _T2 second;

#if CXX14_TT_CXX11
    template <typename _U1 = _T1, typename _U2 = _T2,
              typename enable_if<
                  detail::__pair_implicitly_default_constructible<_U1>::value
                      && detail::__pair_implicitly_default_constructible<_U2>::value,
                  bool>::type = true>
    CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}

    template <typename _U1 = _T1, typename _U2 = _T2,
              typename enable_if<
                  is_default_constructible<_U1>::value
                      && is_default_constructible<_U2>::value
                      && !(detail::__pair_implicitly_default_constructible<_U1>::value
                           && detail::__pair_implicitly_default_constructible<_U2>::value),
                  bool>::type = false>
    explicit CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}
#else
    CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}
#endif

    CXX14_DETAIL_CONSTEXPR pair(typename detail::__pair_param_if<_T1>::type __a,
                                typename detail::__pair_param_if<_T2>::type __b)
        : first(__a), second(__b)
    {
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(const tag<_U1> &__a, const tag<_U2> &__b,
                                typename enable_if<
                                    detail::__pair_tag_constructible<_T1, _U1>::value
                                        && detail::__pair_tag_constructible<_T2, _U2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

    template <typename _U1>
    CXX14_DETAIL_CONSTEXPR pair(const tag<_U1> &__a,
                                typename detail::__pair_param<_T2>::type __b,
                                typename enable_if<
                                    detail::__pair_tag_constructible<_T1, _U1>::value
                                        && detail::__pair_constructible<_T2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

    template <typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(typename detail::__pair_param<_T1>::type __a,
                                const tag<_U2> &__b,
                                typename enable_if<
                                    detail::__pair_constructible<_T1>::value
                                        && detail::__pair_tag_constructible<_T2, _U2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

#if CXX14_TT_CXX11
    constexpr pair(const pair &) = default;
#else
    CXX14_DETAIL_CONSTEXPR pair(typename conditional<
                                detail::__pair_constructible<_T1>::value
                                    && detail::__pair_constructible<_T2>::value,
                                const pair &,
                                const detail::__pair_unusable &>::type __p)
        : first(__p.first), second(__p.second)
    {
    }
#endif

    explicit CXX14_DETAIL_CONSTEXPR pair(
        typename conditional<detail::__pair_tag_ctor_ok<_T1>::value
                                 && detail::__pair_tag_ctor_ok<_T2>::value,
                             const tag< pair<_T1, _T2> > &,
                             detail::__pair_unusable &>::type __p)
        : first(detail::__pair_tag_ctor_arg<
                    _T1, detail::__pair_tag_ctor_elem<_T1>::value>::apply(
                    __p.get().first)),
          second(detail::__pair_tag_ctor_arg<
                     _T2, detail::__pair_tag_ctor_elem<_T2>::value>::apply(
                     __p.get().second))
    {
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(
        const pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
            && detail::__pair_constructible_from<_T2, _U2>::value
            && detail::__pair_implicitly_convertible_from<_T1, _U1>::value
            && detail::__pair_implicitly_convertible_from<_T2, _U2>::value
            && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR pair(
        const pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
            && detail::__pair_constructible_from<_T2, _U2>::value
            && !(detail::__pair_implicitly_convertible_from<_T1, _U1>::value
                 && detail::__pair_implicitly_convertible_from<_T2, _U2>::value)
            && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    pair &operator=(typename conditional<
                   detail::__pair_assignable<_T1>::value
                           && detail::__pair_assignable<_T2>::value,
                   const pair &,
                   const detail::__pair_unusable &>::type __p)
    {
        first = __p.first;
        second = __p.second;
        return *this;
    }

    template <typename _U1, typename _U2>
    typename enable_if<detail::__pair_assignable_from<_T1, _U1>::value
                           && detail::__pair_assignable_from<_T2, _U2>::value,
                       pair &>::type
    operator=(const pair<_U1, _U2> &__p)
    {
        first = __p.first;
        second = __p.second;
        return *this;
    }

    pair &operator=(typename conditional<detail::__pair_tag_assign_ok<_T1>::value
                                                && detail::__pair_tag_assign_ok<
                                                       _T2>::value,
                                            const tag< pair<_T1, _T2> > &,
                                            detail::__pair_unusable &>::type __p)
    {
        detail::__pair_tag_assign_element(this->first, __p.get().first);
        detail::__pair_tag_assign_element(this->second, __p.get().second);
        return *this;
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(
        const ::std::pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
                && detail::__pair_constructible_from<_T2, _U2>::value,
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    void
    swap(pair &__p)
    {
        detail::__pair_swap_one(this->first, __p.first);
        detail::__pair_swap_one(this->second, __p.second);
    }
};

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline pair<
    typename detail::__pair_decay_and_strip<_T1>::__type,
    typename detail::__pair_decay_and_strip<_T2>::__type>
make_pair(_T1 __x, _T2 __y)
{
    typedef typename detail::__pair_decay_and_strip<_T1>::__type __ds_type1;
    typedef typename detail::__pair_decay_and_strip<_T2>::__type __ds_type2;
    typedef pair<__ds_type1, __ds_type2> __pair_type;
    return __pair_type(detail::__pair_unwrap_ref(__x), detail::__pair_unwrap_ref(__y));
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator==(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first == __y.first && __x.second == __y.second;
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator!=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x == __y);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator<(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first < __y.first ||
           (!(__y.first < __x.first) && __x.second < __y.second);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator>(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __y < __x;
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator<=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__y < __x);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator>=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x < __y);
}

}

#endif
