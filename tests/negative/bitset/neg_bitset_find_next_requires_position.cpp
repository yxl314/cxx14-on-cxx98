// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.9 声明与链接，C++14 档）：SGI 扩展 _Find_next 必须显式给出
// 起始位 prev，没有默认实参（GCC 6.4 bitset:1206 同形；默认实参只存在于
// 构造函数、set/reset/flip 与 to_string 重载族，见契约 §1 对应行）。
// 若未来给 _Find_next 加默认实参，本用例将不再失败。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>
// NEG-EXPECT: no matching|no match|cannot resolve|too few arguments|requires

int main()
{
  cxx14::bitset<8> __b;
  return static_cast<int>(__b._Find_next()); // NEG-LINE: _Find_next 缺 prev 实参
}
