// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类边界（docs/test-contract/concurrency.md #10）：call_once 的「调用并丢弃结果」
// 分派为 0~8 元定长重载；fn + 9 个实参必须被拒绝。
#include <cxx14/concurrency/concurrency.hpp>

void nine_args(int, int, int, int, int, int, int, int, int) { }

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::once_flag flag;
  cxx14::call_once(flag, nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return 0;
}
