// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_private_copy
{
  int base;

  explicit over_aligned_private_copy(int __b = 0) : base(__b) {}

  int operator()() const { return this->base; }

private:
  over_aligned_private_copy(const over_aligned_private_copy&);
  over_aligned_private_copy& operator=(const over_aligned_private_copy&);
};

}

int main()
{
  over_aligned_private_copy __f(1);
  cxx14::function<int()> __fn(__f);
  return __fn ? 1 : 0;
}
