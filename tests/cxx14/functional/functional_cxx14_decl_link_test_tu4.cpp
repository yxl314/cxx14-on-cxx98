// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_decl_link_test_tu4.cpp
//
// functional · 1.1.9「声明与链接」辅助 TU（P0-4）：
// 另一 TU 仅经公开聚合头 <cxx14/functional/functional.hpp> 使用
// `cxx14::result_of`，验证公开名与弱结果类型推导跨 TU 一致（独立头
// <cxx14/functional/result_of.hpp> 的单独包含可见性由独立编译探针验证：
// 测试包含粒度规则禁止测试直接包含细粒度公开头）。由
// tests/CMakeLists.txt 的 `<stem>_test_*.cpp` 规则自动链入
// functional_cxx14_decl_link_test 目标。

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

} // namespace functional_cxx14_decl_link_test
