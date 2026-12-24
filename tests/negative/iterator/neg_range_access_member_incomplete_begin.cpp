// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1/A 类（[iterator.range] 24.7 / [expr.call]：按值返回不完整类型不可调用）：
 * 成员 begin()/end() 按值返回**不完整类型**时，该表达式不可求值、返回类型不可
 * 确定，cxx14::begin/end 必须编译失败；GCC 6.4 bits/range_access.h:48 报
 * return type 'struct X' is incomplete，宿主 std::begin 同报 invalid use of
 * incomplete type。1.1.10 修复前（逗号表达式 + sizeof 探测）会假命中后产生另一
 * 形态硬错误；修复后（C++11+ decltype 直接探针）在访问器调用处即报错（P0-1）。
 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: incomplete

struct incomplete_element;

struct IncompleteMemberRange
{
	incomplete_element begin();
	incomplete_element end();
};

int main()
{
	IncompleteMemberRange r;
	(void)cxx14::begin(r); // NEG-LINE: begin() 按值返回不完整类型 → void 探测后仍不可求值
	return 0;
}
