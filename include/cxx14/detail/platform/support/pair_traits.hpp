// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

template <typename _Tp, bool = is_function<_Tp>::value>
struct __pair_param_impl
{
    typedef const _Tp &type;
};

template <typename _Tp>
struct __pair_param_impl<_Tp, true>
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_param
{
    typedef typename __pair_param_impl<_Tp>::type type;
};

template <typename _Tp>
struct __pair_param<_Tp &>
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref<_Tp &>
{
    typedef _Tp &type;
};

}
}

#endif
