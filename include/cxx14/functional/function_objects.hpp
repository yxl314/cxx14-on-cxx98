// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/stl_function.h（third_party 只读参考），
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
// cxx14/functional/function_objects.hpp —— 函数对象入口（GCC 6.4 C++14 分支改造）
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/stl_function.h（1130 行），
// 取 C++14 参考实现语义（C++98 词汇落地）。
//
// 1.1.10 P0（容器单头可达性）：C++14 透明的 9 个 <void> 特化
// （greater/equal_to/not_equal_to/less_equal/greater_equal/logical_and/
// logical_or/logical_not 与 less<void>）原在本文件定义，仅包含容器头时
// `cxx14::less<>` 等会命中主模板并实例化 `const void&` 而硬错误；GCC 6.4
// 将全部特化放在 bits/stl_function.h（<map> 单头可达）。现统一迁至容器
// 支撑头 include/cxx14/detail/container/functional.hpp，本文件保留为兼容
// 入口，仅引入支撑层（全部非透明/透明函数对象、less 主模板与特化）：
//   1. 容器默认比较器、smart_ptr 的 less 偏特化与公开 cxx14::less 共用
//      cxx14 顶层同一实体（1.1.9 统一）；
//   2. 透明比较/逻辑返回 bool（C++98 无 decltype；异构算术/位运算透明
//      特化仍不提供，见 docs/test-contract/functional.md #58/§1 与
//      docs/cxx14差分-02-STL.md）。
//
// C++17 移除项（negators / pointer_to_* / mem_fun* / binders / unary_function /
// binary_function）不实现。
#ifndef CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
#define CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP 1


#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/container/container.hpp>

namespace cxx14
{

// 函数对象、透明 <void> 特化与 less 主模板/特化均位于容器支撑头
// include/cxx14/detail/container/functional.hpp（1.1.10 起统一，见文件头），
// 本文件仅经上方 #include 引入；此处保留 cxx14 命名空间作为兼容入口。
// 1.1.5 边界保持：透明比较/逻辑运算符返回 bool 且无 noexcept 规范
// （C++98 无 decltype/条件 noexcept，见 docs/test-contract/functional.md §1）。

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
