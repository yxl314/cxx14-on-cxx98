#ifndef CXX14_MEMORY_MEMORY_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/{stl_construct,stl_uninitialized,allocated_ptr}.h（third_party 只读参考），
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
#define CXX14_MEMORY_MEMORY_HPP 1

// cxx14/memory/memory.hpp —— <memory> 公开模块聚合头
//
// 来源：GCC 6.4 libstdc++ <memory> 及其依赖的 C++14 分支头（allocator/
// alloc_traits/ptr_traits/uses_allocator/stl_construct/stl_uninitialized/
// allocated_ptr/new_allocator；default_delete/make_unique 复用 smart_ptr）。
// 组成：allocator 族见 memory/allocator.hpp；pointer_traits 与 align 见
// detail/memory/；addressof/uninitialized_*/destroy 直接复用容器支撑层
// （detail/container/memory.hpp，本头只 include 不重复定义）；
// default_delete/make_unique 的唯一实体在 smart_ptr，本头 using 转发。
// [util.dynamic.safety] 的 pointer_safety 等 6 个名字实体在
// detail/memory/pointer_safety.hpp（空操作，只支持 relaxed pointer safety；
// C++98 用库内 enum-class 模拟 scoped enum 拼写）。
// 明确不做（C++17 废弃/移除/新增）：get_temporary_buffer/return_temporary_buffer/
// raw_storage_iterator/auto_ptr、allocator<T>::address/construct/destroy、
// destroy_at/uninitialized_default_construct、C++20 to_address。
// 包含顺序：smart_ptr.hpp 先包含时本头走 using 转发且不重复定义顶层 allocator；
// 单独包含本头则提供完整独立公开面，两模块不要交叉重定义。

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/container/container.hpp>   // addressof/destroy/uninitialized_*
#include <cxx14/detail/memory/pointer_traits.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>   // default_delete/make_unique 唯一实体 owner=smart_ptr
#include <cxx14/detail/memory/align.hpp>
#include <cxx14/detail/memory/pointer_safety.hpp>

#include <cxx14/memory/allocator.hpp>

namespace cxx14
{

// 公开转发（同一实体，不重复定义）
using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;
using detail::memory::align;
using detail::memory::default_delete;

// addressof / destroy / destroy_n / uninitialized_* 已由
// detail/container/memory.hpp 定义在 cxx14 顶层（GCC bits/stl_construct.h 与
// bits/stl_uninitialized.h 改造），这里不再 using（避免自引用声明混乱）。

// make_unique 是 smart_ptr/unique_ptr.hpp 的实体；仅在该头已包含时提升到
// cxx14 顶层（unique_ptr.hpp 末尾同时把它转发进 cxx14::memory，故两个模块
// 任意顺序包含后 cxx14::make_unique / cxx14::memory::make_unique 都可用）。
#if defined(CXX14_UNIQUE_PTR_H)
using ::cxx14::make_unique;
#endif

// [util.dynamic.safety]：最小 GC / 指针安全钩子，公开 pointer_safety /
// get_pointer_safety / declare_reachable / undeclare_reachable /
// declare_no_pointers / undeclare_no_pointers 6 个名字（实体与语义见
// detail/memory/pointer_safety.hpp：只支持 relaxed pointer safety，钩子均为空操作）。
using detail::memory::pointer_safety;
using detail::memory::get_pointer_safety;
using detail::memory::declare_reachable;
using detail::memory::undeclare_reachable;
using detail::memory::declare_no_pointers;
using detail::memory::undeclare_no_pointers;

} // namespace cxx14

#endif // CXX14_MEMORY_MEMORY_HPP
