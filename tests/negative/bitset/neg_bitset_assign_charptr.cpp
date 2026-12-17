// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束：bitset 没有 operator=(const CharT*)；
// const char* 构造是 explicit，因此赋值也不可行）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  cxx14::bitset<8> __b;
  // NEG-EXPECT: (no match|no matching|no operator|could not convert|invalid conversion|ambiguous)|no viable overloaded
  // NEG-LINE: 不能用字符串字面量给 bitset 赋值
  __b = "10101010";
  return 0;
}
