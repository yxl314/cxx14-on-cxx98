// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// make_pair 的 C++98 近似：形参按值（C++14 是转发引用），因此 move-only 实参
// 不可用 —— 这是契约里登记的 B 类边界（move-only 用 tag 载体 +
// std::make_pair 互操作构造，见 pair_tag_test.cpp）；本用例固定“确实拒绝”。
// NEG-EXPECT: (is private|private within this context|deleted|no matching|calling a private constructor|private copy constructor)
#include <cxx14/utility/utility.hpp>

struct MoveOnly
{
	MoveOnly() {}

  private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
};

void case_move_only()
{
	MoveOnly m;
	cxx14::pair<MoveOnly, int> p = cxx14::make_pair(m, 1); // NEG-LINE
	(void)p;
}
