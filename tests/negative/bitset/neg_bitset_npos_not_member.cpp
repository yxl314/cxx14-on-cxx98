// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.9 起声明与链接负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #9。
// C++14 依据：[bitset] 不声明 `npos` 静态成员；[member.functions]/1 只允许
// 增加成员函数签名，不允许新增静态数据成员。GCC 6.4 bitset 全文无 `npos`；
// 默认实参里的“取全部字符”用 basic_string<_CharT>::npos（见 char* 构造
// 函数默认实参），不是 bitset 成员。宿主 g++ 15.2.0 / clang++ 22.1.2
// `-std=c++14` 同拒（`'npos' is not a member of 'std::bitset<8>'` /
// `no member named 'npos' in 'std::bitset<8>'`）。若未来把 npos 加进 bitset
// 公开面（或把 basic_string::npos 误 using 进来），本用例将不再失败。
// N 类：N1（C++14 [bitset] 无 npos；GCC 6.4 与宿主 std 均拒绝）。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>
// NEG-EXPECT: not a member of|no member named|has no member|no member

int main()
{
  return static_cast<int>(cxx14::bitset<8>::npos); // NEG-LINE: bitset 无 npos 成员
}
