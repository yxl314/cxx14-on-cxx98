// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_CONTAINER_HPP
#define CXX14_CONTAINER_HPP 1

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/string_hash.hpp>

#include <cxx14/container/array.hpp>
#include <cxx14/container/vector.hpp>
#include <cxx14/container/deque.hpp>
#include <cxx14/container/list.hpp>
#include <cxx14/container/forward_list.hpp>

#include <cxx14/container/map.hpp>
#include <cxx14/container/multimap.hpp>
#include <cxx14/container/set.hpp>
#include <cxx14/container/multiset.hpp>

#include <cxx14/container/unordered_map.hpp>
#include <cxx14/container/unordered_multimap.hpp>
#include <cxx14/container/unordered_set.hpp>
#include <cxx14/container/unordered_multiset.hpp>

#include <cxx14/container/stack.hpp>
#include <cxx14/container/queue.hpp>
#include <cxx14/container/priority_queue.hpp>

namespace cxx14
{
namespace container
{

using detail::container::allocator;
using detail::container::new_allocator;
using detail::container::__alloc_rebind;
using detail::container::__alloc_traits;
using detail::container::__alloc_rebind_traits;
using detail::container::less;
using detail::container::__hash_base;
using detail::container::_Hash_impl;

}
}
#endif
