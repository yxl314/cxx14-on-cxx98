// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.8 起负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #2。
// C++14 依据：[bitset.reference] 只列出代理的公开成员（拷贝构造、析构、
// operator bool / operator= / flip / operator~），不含公开默认构造；代理
// 只能由 `bitset::operator[]` 产生（[bitset.members]）。实现不得随意新增
// 公开构造（[member.functions]/1 仅允许增加非虚成员函数签名，构造函数
// 没有名字）。GCC 6.4 `bitset:806-807` 的 `reference()` 位于 `private:`；
// 宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 同拒（`no matching function
// for call to 'reference::reference()'` / `no matching constructor for
// initialization`）。若未来误提供公开默认构造，本用例通过（COMPILED）。
// N 类：N1（C++14 [bitset.reference] 无公开默认构造；GCC 6.4 与宿主 std 均
// 拒绝）。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (is private|private within|no matching|no default|deleted|not declared|protect)|calling a private constructor
  // NEG-LINE: reference 无公开默认构造
  cxx14::bitset<8>::reference __r;
  __r = true;
  return 0;
}
