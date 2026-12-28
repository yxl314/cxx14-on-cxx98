// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

namespace functional_cxx14_decl_link_test
{

struct tu4_functor
{
	typedef int result_type;
	int operator()(int x) const { return x + 1; }
};

int tu4_result_of_standalone()
{
	typedef int (*fn_pointer)(int);
	typedef cxx14::result_of<fn_pointer(int)>::type fn_result;
	typedef cxx14::result_of<tu4_functor(int)>::type functor_result;
	fn_result a = 40;
	functor_result b = 2;
	return a + b;
}

}
