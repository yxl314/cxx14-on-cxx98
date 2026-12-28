// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int tuple_probe()
{
  cxx14::tuple<int, char> values(1, 'a');
  return cxx14::get<0>(values) == 1 && cxx14::get<1>(values) == 'a'
             && cxx14::tuple_size<cxx14::tuple<int, char> >::value == 2
             ? 1 : 0;
}

}
