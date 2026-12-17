// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束：bitset 的 const CharT* 构造是 explicit，禁止隐式转换）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (no match|no matching|explicit|could not convert|conversion|invalid conversion)
  // NEG-LINE: 隐式从 const char* 初始化 bitset 必须被拒绝（explicit 构造）
  cxx14::bitset<8> __b = "10101010";
  return __b.test(0) ? 0 : 1;
}
