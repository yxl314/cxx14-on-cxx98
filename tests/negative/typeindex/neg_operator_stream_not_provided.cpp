// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：type_index 不提供 operator<<（C 类：标准 [type.index] 未要求该接口）
 *
 * 契约：C++14 [type.index] 只规定构造/比较/hash_code/name；流输出运算符属于
 * 非标准扩展，cxx14 诚实地不提供（要输出请先取 name() 再 <<）。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
// 1.1.11 N1 依据：C++14 [type.index] 未规定 operator<<(basic_ostream&, const type_index&)；GCC 6.4 typeindex:52-105 无；宿主 std 同无（探针 s03）。
#include <cxx14/typeindex/typeindex.hpp>

#include <iostream>
#include <typeinfo>

// NEG-EXPECT: no match for .operator<<|no operator matches|cannot be used with|invalid operands
void ti_neg_operator_stream()
{
	std::cout << cxx14::type_index(typeid(int));  // NEG-LINE: 标准未要求 type_index 的流输出
}
