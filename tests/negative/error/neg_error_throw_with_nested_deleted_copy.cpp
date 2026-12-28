// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

struct neg_final_noncopyable final
{
  neg_final_noncopyable() {}
  neg_final_noncopyable(const neg_final_noncopyable &) = delete;
  neg_final_noncopyable &operator=(const neg_final_noncopyable &) = delete;
};

void neg_throw_final_noncopyable()
{
  cxx14::throw_with_nested(neg_final_noncopyable());
}
