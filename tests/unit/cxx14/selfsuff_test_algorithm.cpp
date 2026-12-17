// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/algorithm/algorithm.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/algorithm/algorithm.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int algorithm_probe()
{
  int values[3] = { 3, 1, 2 };
  cxx14::sort(values, values + 3);
  return cxx14::count(values, values + 3, 2) == 1
             && values[0] == 1 && values[2] == 3 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
