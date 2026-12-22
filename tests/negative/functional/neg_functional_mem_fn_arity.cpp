// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：mem_fn 结果的调用实参数必须匹配成员函数签名）。
#include <cxx14/functional/functional.hpp>

struct NegWidget
{
  int add(int __a, int __b) const { return __a + __b; }
};

int main()
{
  NegWidget __w;
  int __a = 1;
  // NEG-EXPECT: (no match|no matching function|too few arguments)
  // NEG-LINE: add 需要 2 个实参，这里只给 1 个
  int __r = cxx14::mem_fn(&NegWidget::add)(__w, __a);
  return __r;
}
