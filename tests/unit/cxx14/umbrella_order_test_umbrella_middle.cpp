// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头包含顺序辅助 TU：伞头在中间（umbrella-middle）：前 9 个聚合头 → 伞头 → 后 8 个聚合头。
// 链接进 umbrella_order_test 目标，不单独注册 CTest。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/cxx14.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/variadic/variadic.hpp>

#include "unit/cxx14/support_order.hpp"

namespace cxx14_test_order
{

int umbrella_middle_checksum()
{
  return checksum();
}

std::size_t umbrella_middle_vector_sizeof()
{
  return vector_sizeof();
}

const std::type_info *umbrella_middle_vector_type()
{
  return vector_type();
}

const char *umbrella_middle_version()
{
  return cxx14::smart_ptr_module_version();
}

} // namespace cxx14_test_order
