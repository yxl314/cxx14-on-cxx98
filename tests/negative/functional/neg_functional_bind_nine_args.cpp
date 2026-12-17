// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B/C 类边界：C++98 定长分派，bind 最多 8 个绑定实参；
// 更多实参没有重载 —— 文档化为定长分派上限，不是静默截断）。
#include <cxx14/functional/functional.hpp>

int NegAdd(int __a, int __b) { return __a + __b; }

int main()
{
  // NEG-EXPECT: (no matching function|no match for|candidate)
  // NEG-LINE: 9 个绑定实参超出 bind 的定长重载上限
  cxx14::bind(&NegAdd, 1, 2, 3, 4, 5, 6, 7, 8, 9);
  return 0;
}
