#ifndef _CXX14_CONTAINER_ITERATOR_HPP
#define _CXX14_CONTAINER_ITERATOR_HPP 1

// -----------------------------------------------------------------------------
// 许可与来源（派生作品，必须随分发保留）
//
// 本文件改造自 GCC 6.4 libstdc++（GNU ISO C++ Library）对应实现，属
// GCC 6.4 libstdc++ 的衍生作品。版权归 Free Software Foundation, Inc. 所有，
// 按 GNU GPL v3（或更新版本）+ GCC Runtime Library Exception v3.1 授权发布；
// 原文件版权行与许可声明如下（逐字保留）。
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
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
// -----------------------------------------------------------------------------


// ===========================================================================
// cxx14/detail/container/iterator.hpp —— 兼容转发头（task-43 起）
//
// 迭代器设施已从容器支撑层迁到公开模块 <cxx14/iterator/iterator.hpp>
// （直接拷贝 GCC 6.4 C++14 分支的 bits/stl_iterator*.h / stream_iterator.h /
//  streambuf_iterator.h / range_access.h 改造）。本头保留为转发层，保证容器
// 模块及其它内部使用者（memory/algorithm/tree/hashtable/各容器）的
// `#include <cxx14/detail/container/iterator.hpp>` 与全部 cxx14:: 名字
// 100% 兼容；不再重复定义任何名字（迁移细节见 docs/cxx14差分-02-STL.md）。
// ===========================================================================
#include <cxx14/iterator/iterator.hpp>

#endif // _CXX14_CONTAINER_ITERATOR_HPP
