// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_decl_link_test_tu5.cpp
//
// functional · 1.1.9「声明与链接」辅助 TU（P0-5）：
// 另一 TU 仅经公开聚合头 <cxx14/functional/functional.hpp> 使用
// `ref`/`cref`/`reference_wrapper`（左值、const 左值与包装器重载），
// 验证跨 TU 同一实体；独立头 <cxx14/functional/reference_wrapper.hpp>
// 的单独包含可见性由独立编译探针验证（测试包含粒度规则禁止测试直接
// 包含细粒度公开头）。右值被 `= delete` 重载拒绝由
// tests/negative/functional/ 锁定。

#include <cxx14/functional/functional.hpp>

namespace functional_cxx14_decl_link_test
{

int tu5_ref_cref_standalone()
{
	int x = 13;
	const int cx = 17;
	cxx14::reference_wrapper<int> r = cxx14::ref(x);
	cxx14::reference_wrapper<const int> c = cxx14::cref(cx);
	cxx14::reference_wrapper<int> rr = cxx14::ref(r);
	return r.get() + c.get() + rr.get();
}

} // namespace functional_cxx14_decl_link_test
