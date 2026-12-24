// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.8 起负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #3。
// C++14 依据：[bitset.members] 的赋值运算符只有
// `bitset& operator=(const bitset&) noexcept;`（以及 C++11 起的移动赋值），
// 没有 `operator=(const charT*)`；`const charT*` 构造是 explicit
// （[bitset.cons]），也不能参与赋值。GCC 6.4 `bitset` 无字符指针赋值（grep `operator=` 仅命中
// reference 两处 `:820/:831` 与 `operator==:1298`，bitset 只经隐式拷贝赋值）；
// 宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 同拒（`no match for
// 'operator='` / `no viable overloaded '='`）。若未来误提供字符串赋值重载，
// 本用例通过（COMPILED）。
// N 类：N1（C++14 [bitset.members] 无 charT* 赋值；GCC 6.4 与宿主 std 均
// 拒绝）。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>

int main()
{
  cxx14::bitset<8> __b;
  // NEG-EXPECT: (no match|no matching|no operator|could not convert|invalid conversion|ambiguous)|no viable overloaded
  // NEG-LINE: 不能用字符串字面量给 bitset 赋值
  __b = "10101010";
  return 0;
}
