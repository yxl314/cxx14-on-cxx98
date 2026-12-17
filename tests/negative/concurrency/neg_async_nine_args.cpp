// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类边界（docs/test-contract/concurrency.md #19）：C++98 无变参模板/完美转发，
// async 以 0~8 元定长重载展开；第 9 个实参（fn + 9 个实参）必须被拒绝，
// 不得静默截断/忽略多余实参。
#include <cxx14/concurrency/concurrency.hpp>

int nine_args(int, int, int, int, int, int, int, int, int)
{
  return 0;
}

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::future<int> f =
      cxx14::async(nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return f.get();
}
