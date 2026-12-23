// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.9 声明与链接，C++14 档）：bitset 不提供 npos 静态成员。
// GCC 6.4 bitset 与宿主 std::bitset 均无 npos；默认实参里的“取全部字符”用
// basic_string<_CharT>::npos（见 char* 构造函数默认实参），不是 bitset 成员。
// 若未来把 npos 加进 bitset 公开面（或把 basic_string::npos 误 using 进来），
// 本用例将不再失败。该断言锁定的是公开声明的“不存在”，不是值。
// NEG-STD: c++14
#include <cxx14/bitset/bitset.hpp>
// NEG-EXPECT: not a member of|no member named|has no member|no member

int main()
{
  return static_cast<int>(cxx14::bitset<8>::npos); // NEG-LINE: bitset 无 npos 成员
}
