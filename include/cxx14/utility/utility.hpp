#ifndef CXX14_UTILITY_UTILITY_HPP
#define CXX14_UTILITY_UTILITY_HPP 1

//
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
//
//

// cxx14/utility/utility.hpp —— utility 模块聚合头
//
// 来源：third_party/gcc-6.4/include/c++/6/utility + bits/stl_pair.h（C++14 语义）。
// pair / make_pair / 比较已在 detail/container/pair.hpp 实现（容器支撑层），本模块
// 把 pair 提升为公开 <utility> 面，不新建第二个 pair 模板；另提供 pair 的 tuple
// 接口（tuple_size / tuple_element / get<0>/get<1> / __pair_get）、
// piecewise_construct_t / piecewise_construct；exchange / swap / forward / move 复用
// <cxx14/move/move.hpp>（只 include，不重复定义）。
//
// 不提供：pair 的 piecewise 构造（需 tuple 模块与 C++11 变参，本库 pair 在容器支撑
// 层）；initializer_list；C++17 新增接口。

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/utility/index_sequence.hpp>

namespace cxx14
{

// GCC 6.4 <tuple>/<utility> 的 piecewise_construct_t / piecewise_construct
// （GCC 定义在 bits/stl_pair.h；本库 tuple/utility 两模块都可见，宏守卫防重复）
#ifndef CXX14_PIECEWISE_CONSTRUCT_DEFINED
#define CXX14_PIECEWISE_CONSTRUCT_DEFINED 1
struct piecewise_construct_t
{
    explicit piecewise_construct_t() {}
};
static const piecewise_construct_t piecewise_construct = piecewise_construct_t();
#endif

// GCC <utility> C++11 段：pair 的 tuple 接口（tuple_size / tuple_element /
// __pair_get 的 __get/__const_get/__move_get / get<0>/get<1>）。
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
    // 返回类型不能写 `_Tp1&`（_Tp1 为引用时形成引用的引用），否则 pair<T&,U&>
    // 的 get 在重载消解阶段被丢弃（no matching function）。
    template <typename _Tp1, typename _Tp2>
    static typename __pair_lref<_Tp1>::type __get(pair<_Tp1, _Tp2> &__pair)
    {
        return __pair.first;
    }

    template <typename _Tp1, typename _Tp2>
    static typename __pair_param<_Tp1>::type
    __const_get(const pair<_Tp1, _Tp2> &__pair)
    {
        return __pair.first;
    }

    template <typename _Tp1, typename _Tp2>
    static tag<_Tp1> __move_get(pair<_Tp1, _Tp2> &__pair)
    {
        // GCC `return std::move(__pair.first);` 的 C++98 等价：tag<T>(T&) 直接
        // 绑定元素左值，平凡/非平凡元素都成立（不能写 cxx14::move(...)：move()
        // 对平凡类型返回值副本，复制品无法绑定 tag<T> 的 explicit tag(T&)）。
        return tag<_Tp1>(__pair.first);
    }
};

template <>
struct __pair_get<1>
{
    template <typename _Tp1, typename _Tp2>
    static typename __pair_lref<_Tp2>::type __get(pair<_Tp1, _Tp2> &__pair)
    {
        return __pair.second;
    }

    template <typename _Tp1, typename _Tp2>
    static typename __pair_param<_Tp2>::type
    __const_get(const pair<_Tp1, _Tp2> &__pair)
    {
        return __pair.second;
    }

    template <typename _Tp1, typename _Tp2>
    static tag<_Tp2> __move_get(pair<_Tp1, _Tp2> &__pair)
    {
        return tag<_Tp2>(__pair.second);
    }
};

} // namespace detail

// get 的返回类型按引用折叠取（见 __pair_lref/__pair_param）。
template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
inline typename detail::__pair_lref<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
get(pair<_Tp1, _Tp2> &__pr)
{
    return detail::__pair_get<_Int>::__get(__pr);
}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
inline typename detail::__pair_param<
    typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type
get(const pair<_Tp1, _Tp2> &__pr)
{
    return detail::__pair_get<_Int>::__const_get(__pr);
}

template < ::std::size_t _Int, typename _Tp1, typename _Tp2>
inline tag<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>
get(const tag<pair<_Tp1, _Tp2> > &__pr)
{
    // GCC get(pair&&) 返回元素右值引用；C++98 用 tag 载体承接右值形态。
    return detail::__pair_get<_Int>::__move_get(__pr.get());
}

// GCC: pair 的按类型 get（C++14 [pair.astuple]/4-7；C++98 无 alias template 与
// 右值引用，返回类型经 __pair_lref/__pair_param 折叠引用元素——pair<T&,U> 的
// get<T&> 仍返回 T&；右值形态由 tag 载体承担，见上面的 get<Int>(tag<pair>)）。
// T 在 pair 中不唯一时两形态都匹配 → 与 std 一样是二义（编译期错误）。
template <typename _Tp, typename _Up>
inline typename detail::__pair_lref<_Tp>::type
get(pair<_Tp, _Up> &__pr)
{
    return __pr.first;
}

template <typename _Tp, typename _Up>
inline typename detail::__pair_param<_Tp>::type
get(const pair<_Tp, _Up> &__pr)
{
    return __pr.first;
}

template <typename _Tp, typename _Up>
inline typename detail::__pair_lref<_Tp>::type
get(pair<_Up, _Tp> &__pr)
{
    return __pr.second;
}

template <typename _Tp, typename _Up>
inline typename detail::__pair_param<_Tp>::type
get(const pair<_Up, _Tp> &__pr)
{
    return __pr.second;
}

// GCC: free swap(pair<_T1,_T2>&, pair<_T1,_T2>&)（stl_pair.h 的 pair::swap
// 之上的非成员版本；本库 pair 只有成员 swap，这里补齐 <utility> 公开面）。
template <typename _T1, typename _T2>
inline void swap(pair<_T1, _T2> &__x, pair<_T1, _T2> &__y)
{
    __x.swap(__y);
}

} // namespace cxx14

#endif // CXX14_UTILITY_UTILITY_HPP
