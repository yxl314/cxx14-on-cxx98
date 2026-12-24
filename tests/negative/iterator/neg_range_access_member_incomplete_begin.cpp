// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向测试（A 类：1.1.10/iterator 成员-only range 返回类型精确化）：
 * 成员 begin()/end() 按值返回**不完整类型**时，按标准 [iterator.range]/[expr.type]
 * 该表达式不可求值、返回类型不可确定，cxx14::begin/end 不应当编译通过。
 * 修复前（逗号表达式 + sizeof 探测）此翻译单元可通过编译（随后才在调用处因
 * 不完整类型报错）；修复后（C++11+ decltype 直接探针）在访问器调用处即报错。
 * GCC 6.4 对应实现（third_party/gcc-6.4/.../bits/range_access.h:39）同样编译失败。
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
