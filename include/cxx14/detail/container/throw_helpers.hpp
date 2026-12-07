#ifndef _CXX14_CONTAINER_THROW_HELPERS_HPP
#define _CXX14_CONTAINER_THROW_HELPERS_HPP 1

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
// cxx14/detail/container/throw_helpers.hpp —— GCC 内部名
// detail::container::__throw_* 的薄转发（P22 / D4）
//
// 唯一实现见 <detail/error/throw_helpers.hpp>。GCC 6.4 容器源码行里直接写
// `__throw_length_error` / `__throw_out_of_range` / `__throw_bad_alloc` 等
// （来自 bits/functexcept.h，位于 std 命名空间）；本移植把原文行放进
// cxx14::detail::container 后需要同名可见。本头把统一实现一次 using 到该
// 命名空间，容器细头（vector/array/deque/map/unordered_map/allocator…）只
// include 本头即可，避免每个头各写一份 using / 宏保护（旧
// _CXX14_CONTAINER_THROW_HELPERS 宏已删除）。
// ===========================================================================

#include <cxx14/detail/error/throw_helpers.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

using ::cxx14::detail::error::__throw_length_error;
using ::cxx14::detail::error::__throw_out_of_range;
using ::cxx14::detail::error::__throw_out_of_range_fmt;
using ::cxx14::detail::error::__throw_logic_error;
using ::cxx14::detail::error::__throw_invalid_argument;
using ::cxx14::detail::error::__throw_overflow_error;
using ::cxx14::detail::error::__throw_runtime_error;
using ::cxx14::detail::error::__throw_bad_alloc;

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_CONTAINER_THROW_HELPERS_HPP
