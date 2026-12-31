// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（-std=c++14）同拒，保留并补依据。2.0.0 纯 C++98 收敛：=delete 非 C++98，元素改私有拷贝构造表达「不可拷贝」。

// NEG-EXPECT: is private|private within this context|no matching|cannot access|has private copy constructor|within this context
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/utility/utility.hpp>

struct non_copyable_element
{
	non_copyable_element() {}
	non_copyable_element& operator=(const non_copyable_element&);

 private:
	non_copyable_element(const non_copyable_element&);
};

void case_noncopyable_pair_copy_ctor()
{
	cxx14::pair<non_copyable_element, int> a;
	cxx14::pair<non_copyable_element, int> b(a); // NEG-LINE: 元素拷贝构造私有，pair 拷贝构造必须被拒
}
