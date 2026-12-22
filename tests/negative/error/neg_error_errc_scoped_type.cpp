// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（scoped enum 模拟）：C++98 无 enum class，errc 用
 * `struct errc { enum _enum {...}; }` 模拟 `errc::xxx` 拼写；`errc` 类型本身
 * 不是枚举类型，因此 `errc e = errc::invalid_argument;` 这种 C++14 合法写法
 * 在 cxx14 上必须被拒绝（合法替代：直接用 errc::_enum，或 make_error_condition）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::errc value = cxx14::errc::invalid_argument;  // NEG-LINE
	return (int)value;
}
// NEG-EXPECT: conversion from|non-scalar type|cannot convert
