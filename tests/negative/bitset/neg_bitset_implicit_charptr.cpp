// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.8 起 C++14 标准模式负向用例）。
//
// 契约点：docs/test-contract/bitset.md §3 #1。
// C++14 依据：[bitset.cons] 声明
//   template<class charT, class traits, class Allocator>
//     explicit bitset(const charT* str, ...);
// `explicit` 禁止复制初始化（[dcl.init]/17、[over.match.copy]），故
// `bitset<8> b = "..."` 必须被拒绝。GCC 6.4 `bitset:937-938` 同为 explicit；
// 宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 同拒（`conversion from
// 'const char [9]' to non-scalar type` / `no viable conversion from
// 'const char[9]' to 'std::bitset<8>'`）。若未来误去掉 explicit 使隐式转换
// 构造合法，本用例编译通过（COMPILED）。
// N 类：N1（C++14 [bitset.cons] explicit；GCC 6.4 与宿主 std 均拒绝）。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (no match|no matching|explicit|could not convert|conversion|invalid conversion)
  // NEG-LINE: 隐式从 const char* 初始化 bitset 必须被拒绝（explicit 构造）
  cxx14::bitset<8> __b = "10101010";
  return __b.test(0) ? 0 : 1;
}
