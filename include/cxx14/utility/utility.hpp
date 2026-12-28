// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <utility> 的 C++14 分支，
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

#ifndef CXX14_UTILITY_UTILITY_HPP
#define CXX14_UTILITY_UTILITY_HPP 1


#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/utility/index_sequence.hpp>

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
static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t piecewise_construct =
    piecewise_construct_t();
#endif

template <typename _Tp1, typename _Tp2>
struct tuple_size<pair<_Tp1, _Tp2> > : public integral_constant< ::std::size_t, 2>
{
};

template <typename _Tp1, typename _Tp2>
struct tuple_element<0, pair<_Tp1, _Tp2> >
{
    typedef _Tp1 type;
};

template <typename _Tp1, typename _Tp2>
struct tuple_element<1, pair<_Tp1, _Tp2> >
{
    typedef _Tp2 type;
};

namespace detail
{

template < ::std::size_t _Int>
struct __pair_get;

template <>
struct __pair_get<0>
{
    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR typename __pair_lref<_Tp1>::type
    __get(pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return __pair.first;
    }

    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR typename __pair_param<_Tp1>::type
    __const_get(const pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return __pair.first;
    }

    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR tag<_Tp1>
    __move_get(pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return tag<_Tp1>(__pair.first);
    }
};

template <>
struct __pair_get<1>
{
    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR typename __pair_lref<_Tp2>::type
    __get(pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return __pair.second;
    }

    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR typename __pair_param<_Tp2>::type
    __const_get(const pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return __pair.second;
    }

    template <typename _Tp1, typename _Tp2>
    static CXX14_DETAIL_CONSTEXPR tag<_Tp2>
    __move_get(pair<_Tp1, _Tp2> &__pair) CXX14_DETAIL_NOEXCEPT
    {
        return tag<_Tp2>(__pair.second);
    }
};

template <typename _Tp, bool = is_reference<_Tp>::value>
struct __pair_rvalue_get_result
{
    typedef tag<_Tp> type;
};

template <typename _Tp>
struct __pair_rvalue_get_result<_Tp, true>
{
    typedef _Tp type;
};

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
__pair_rvalue_get(pair<_Tp1, _Tp2> &__pair, false_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<_Int>::__move_get(__pair);
}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
__pair_rvalue_get(pair<_Tp1, _Tp2> &__pair, true_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<_Int>::__get(__pair);
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<_Tp>::type
__pair_bytype_rvalue_get_first(pair<_Tp, _Up> &__pair, false_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<0>::__move_get(__pair);
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<_Tp>::type
__pair_bytype_rvalue_get_first(pair<_Tp, _Up> &__pair, true_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<0>::__get(__pair);
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<_Tp>::type
__pair_bytype_rvalue_get_second(pair<_Up, _Tp> &__pair, false_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<1>::__move_get(__pair);
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename __pair_rvalue_get_result<_Tp>::type
__pair_bytype_rvalue_get_second(pair<_Up, _Tp> &__pair, true_type) CXX14_DETAIL_NOEXCEPT
{
    return __pair_get<1>::__get(__pair);
}

}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_lref<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
get(pair<_Tp1, _Tp2> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return detail::__pair_get<_Int>::__get(__pr);
}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_param<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
get(const pair<_Tp1, _Tp2> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return detail::__pair_get<_Int>::__const_get(__pr);
}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_rvalue_get_result<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
get(const tag<pair<_Tp1, _Tp2> > &__pr) CXX14_DETAIL_NOEXCEPT
{
    return detail::__pair_rvalue_get<_Int>(
        __pr.get(),
        integral_constant<
            bool,
            is_reference<
                typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::value>());
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_lref<_Tp>::type
get(pair<_Tp, _Up> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return __pr.first;
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_param<_Tp>::type
get(const pair<_Tp, _Up> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return __pr.first;
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_lref<_Tp>::type
get(pair<_Up, _Tp> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return __pr.second;
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_param<_Tp>::type
get(const pair<_Up, _Tp> &__pr) CXX14_DETAIL_NOEXCEPT
{
    return __pr.second;
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_rvalue_get_result<_Tp>::type
get(const tag<pair<_Tp, _Up> > &__pr) CXX14_DETAIL_NOEXCEPT
{
    return detail::__pair_bytype_rvalue_get_first(
        __pr.get(),
        integral_constant<bool, is_reference<_Tp>::value>());
}

template <typename _Tp, typename _Up>
CXX14_DETAIL_CONSTEXPR inline typename detail::__pair_rvalue_get_result<_Tp>::type
get(const tag<pair<_Up, _Tp> > &__pr) CXX14_DETAIL_NOEXCEPT
{
    return detail::__pair_bytype_rvalue_get_second(
        __pr.get(),
        integral_constant<bool, is_reference<_Tp>::value>());
}

template <typename _T1, typename _T2>
inline void swap(pair<_T1, _T2> &__x, pair<_T1, _T2> &__y)
{
    __x.swap(__y);
}

}

#endif
