// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++17 新增）：for_each_n 超出 C++14 目标范围，本库不提供。 */
/* N1 依据（1.1.11）：C++17 [alg.foreach]；GCC 6.4 bits/stl_algo.h 无 for_each_n；宿主 std C++14 对拍 std::for_each_n 不存在。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

struct F
{
	void operator()(int) const {}
};

int main()
{
	int a[3] = {1, 2, 3};
	F f;
	cxx14::for_each_n(a, 3, f); // NEG-LINE: for_each_n 为 C++17 名字，未提供
	return 0;
}
