// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <stddef.h>

#include <cxx14/cstddef.hpp>

#include "unit/cxx14/support_cstddef.hpp"

namespace cxx14_test_cstddef
{

int host_header_first_probe()
{
  size_t host_size = 0;
  cxx14::size_t lib_size = host_size;
  host_size = lib_size;

  ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t lib_diff = host_diff;
  host_diff = lib_diff;

  cxx14::max_align_t aligned_value;
  aligned_value = cxx14::max_align_t();
  (void)aligned_value;
  return 1;
}

}
