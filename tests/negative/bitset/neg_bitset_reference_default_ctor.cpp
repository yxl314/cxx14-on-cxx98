// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束：bitset<N>::reference 只能由 bitset::operator[] 产生，
// 默认构造被删除/私有；用户不能自行默认构造代理对象）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (is private|private within|no matching|no default|deleted|not declared|protect)|calling a private constructor
  // NEG-LINE: reference 无公开默认构造
  cxx14::bitset<8>::reference __r;
  __r = true;
  return 0;
}
