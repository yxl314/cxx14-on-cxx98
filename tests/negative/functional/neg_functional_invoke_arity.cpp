// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：invoke 的成员函数分派要求实参数匹配成员函数签名；
// 少给形参必须编译失败，而不是在运行期静默截断）。
#include <cxx14/functional/functional.hpp>

struct NegWidget
{
  int add(int __a, int __b) const { return __a + __b; }
};

int main()
{
  NegWidget __w;
  // NEG-EXPECT: (too few arguments|no matching function|no match)
  // NEG-LINE: add 需要 2 个实参，这里只给对象没有实参
  int __r = cxx14::invoke(&NegWidget::add, __w);
  return __r;
}
