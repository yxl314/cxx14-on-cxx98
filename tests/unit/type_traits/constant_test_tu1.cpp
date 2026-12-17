// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A31（integral_constant::value ODR）跨 TU 辅助 TU：链接进 constant_test.cpp
// 目标，不单独注册 CTest。只经公开聚合头取同一实例的地址。

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace ttfix
{

const int* integral_constant_odr_address_tu1()
{
  return &cxx14::integral_constant<int, 7>::value;
}

} // namespace ttfix
