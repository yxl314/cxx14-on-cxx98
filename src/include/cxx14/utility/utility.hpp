#ifndef _CXX14_UTILITY_UTILITY_HPP
#define _CXX14_UTILITY_UTILITY_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <utility> 的 C++14 分支，
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/utility/utility.hpp —— utility 模块聚合头
//
// 来源（third_party/gcc-6.4/include/c++/6/utility + bits/stl_pair.h，按
// __cplusplus == 201402L 取 C++14 分支）：
//   - pair / make_pair / 比较：已在 detail/container/pair.hpp 实现（容器支撑层），
//     本模块把 pair 提升为公开 <utility> 面（GCC <utility> 引入 bits/stl_pair.h）；
//     不新建第二个 pair 模板，避免与容器/智能指针的既有 cxx14::pair 冲突。
//   - pair 的 tuple 接口：tuple_size / tuple_element / get<0>/get<1> /
//     __pair_get（GCC <utility> C++11 段）。
//   - piecewise_construct_t / piecewise_construct（GCC bits/stl_pair.h）。
//   - index_sequence / integer_sequence 族：见 <cxx14/utility/index_sequence.hpp>。
//   - exchange / swap / forward / move：复用既有 <cxx14/move/move.hpp> 模块，
//     本模块只做 include（不重复定义）。
//
// 说明：
//   - GCC <utility> 的 pair piecewise 构造（pair(piecewise_construct_t,
//     tuple<_Args1...>, tuple<_Args2...>)）需要 tuple 模块与 C++11 变参，
//     且本库 pair 位于容器支撑层（不在本任务写范围）；本轮跳过并在
//     docs/cxx14差分-02-STL.md 矩阵记录。
//   - initializer_list 不实现；C++17 以下新增接口不实现。
// ===========================================================================

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/utility/index_sequence.hpp>

namespace cxx14
{

// GCC 6.4 <tuple>/<utility> 的 piecewise_construct_t / piecewise_construct
// （GCC 定义在 bits/stl_pair.h；本库 tuple/utility 两模块都可见，宏守卫防重复）
#ifndef _CXX14_PIECEWISE_CONSTRUCT_DEFINED
#define _CXX14_PIECEWISE_CONSTRUCT_DEFINED 1
/// piecewise_construct_t
struct piecewise_construct_t
{
    explicit piecewise_construct_t() {}
};
/// piecewise_construct
static const piecewise_construct_t piecewise_construct = piecewise_construct_t();
#endif

// ===========================================================================
// GCC <utility> C++11 段：pair 的 tuple 接口
//   template<class _Tp1, class _Tp2> struct tuple_size<pair<_Tp1,_Tp2>>
//   template<class _Tp1, class _Tp2> struct tuple_element<0/1, pair<...>>
//   struct __pair_get<0>/<1>（__get/__const_get/__move_get）
//   get<0>/get<1>(pair&) / get<1>(const pair&) / get<1>(pair&&)
// ===========================================================================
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
    // BUG-UTILITY-001：返回类型不能写 `_Tp1&`（_Tp1 为引用时形成引用的引用），
    // 否则 pair<T&,U&> 的 get 在重载消解阶段被丢弃（"no matching function"）。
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
        // 绑定元素左值，平凡/非平凡元素都成立。
        // （旧实现写 cxx14::move(__pair.first)：move() 对平凡类型返回值副本，
        //  int 复制品无法绑定 tag<T> 的 explicit tag(T&) -> 硬错，BUG-UTILITY-004。）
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

// BUG-UTILITY-001：get 的返回类型按引用折叠取（见 __pair_lref/__pair_param）。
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

// GCC: free swap(pair<_T1,_T2>&, pair<_T1,_T2>&)（stl_pair.h 的 pair::swap
// 之上的非成员版本；本库 pair 只有成员 swap，这里补齐 <utility> 公开面）。
template <typename _T1, typename _T2>
inline void swap(pair<_T1, _T2> &__x, pair<_T1, _T2> &__y)
{
    __x.swap(__y);
}

} // namespace cxx14

#endif // _CXX14_UTILITY_UTILITY_HPP
