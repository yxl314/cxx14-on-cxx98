// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|too many arguments

#include <cxx14/smart_ptr/smart_ptr.hpp>

enum legacy_order
{
	legacy_relaxed,
	legacy_seq_cst
};

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load(&p, legacy_seq_cst); // NEG-LINE: atomic_load() 不接受 order 实参
	(void)q;
	return 0;
}

