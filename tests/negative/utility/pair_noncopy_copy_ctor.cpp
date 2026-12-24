// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 元素不可拷贝构造时，pair 的拷贝构造必须不参与重载（std C++14 的 _PCC 语义；
// C++98 用条件形参退化为 pair& 表达）。
// NEG-EXPECT: no matching (function|constructor)|no match for|is private|private member|calling a private constructor|private copy constructor
#include <cxx14/utility/utility.hpp>

struct NonCopy
{
	NonCopy() {}

  private:
	NonCopy(const NonCopy &);
	NonCopy &operator=(const NonCopy &);
};

void case_copy()
{
	const cxx14::pair<NonCopy, int> src;
	cxx14::pair<NonCopy, int> dst(src); // NEG-LINE
	(void)dst;
}
