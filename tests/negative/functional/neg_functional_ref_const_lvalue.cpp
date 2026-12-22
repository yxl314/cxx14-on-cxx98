// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：reference_wrapper 只能以「cv 不增的左值」构造）。
#include <cxx14/functional/functional.hpp>

int main()
{
  const int value = 5;
  // NEG-EXPECT: (no matching function|no match for|invalid initialization|cannot bind|is private|private|no matching constructor)
  // NEG-LINE: const 左值不能构造 reference_wrapper<int>（应使用 cref / reference_wrapper<const int>）
  cxx14::reference_wrapper<int> __r(value);
  return __r.get();
}
