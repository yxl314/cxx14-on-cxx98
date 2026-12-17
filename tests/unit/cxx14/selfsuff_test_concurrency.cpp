// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/concurrency/concurrency.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/concurrency/concurrency.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int concurrency_probe()
{
  cxx14::mutex mutual_exclusion;
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutual_exclusion);
  }
  return cxx14::this_thread::get_id() != cxx14::thread::id() ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
