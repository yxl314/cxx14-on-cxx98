// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// tag 转发构造要求目标元素可由 tag<U> 就地构造；普通类型没有 tag 移动入口，
// 二参构造也必须相应不可行（SFINAE），不得静默接受。
// NEG-EXPECT: no matching (function|constructor)|no match for|is private|private member|calling a private constructor|private copy constructor
#include <cxx14/utility/utility.hpp>

struct NonCopy
{
	NonCopy() {}

  private:
	NonCopy(const NonCopy &);
	NonCopy &operator=(const NonCopy &);
};

void case_tag_ctor()
{
	NonCopy x;
	cxx14::pair<NonCopy, int> p(x, 1); // NEG-LINE
	(void)p;
}
