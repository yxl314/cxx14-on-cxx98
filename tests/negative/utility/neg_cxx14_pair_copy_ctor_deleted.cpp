// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.9 P0-2：拷贝构造恢复 `= default` 后，含不可拷贝元素的 pair 的拷贝构造
// 必须隐式删除（C++14 [pairs.pair] / GCC 6.4 stl_pair.h:288）。
// NEG-STD: c++14
// NEG-EXPECT: use of deleted function|implicitly-deleted copy constructor|call to deleted constructor|implicitly deleted|no matching|no match
#include <cxx14/utility/utility.hpp>

struct non_copyable_element
{
	non_copyable_element() {}
	non_copyable_element(const non_copyable_element &) = delete;
	non_copyable_element &operator=(const non_copyable_element &) = delete;
};

void case_noncopyable_pair_copy_ctor()
{
	cxx14::pair<non_copyable_element, int> a;
	cxx14::pair<non_copyable_element, int> b(a); // NEG-LINE
}
