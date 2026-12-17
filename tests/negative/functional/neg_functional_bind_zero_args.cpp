// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：bind 至少需要 1 个实参（被绑定的可调用体））。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (no matching function|no match for|candidate)
  // NEG-LINE: bind() 无零实参重载
  cxx14::bind();
  return 0;
}
