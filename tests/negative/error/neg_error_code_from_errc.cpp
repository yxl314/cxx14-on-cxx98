// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 `errc` 只能经 `make_error_code` 转 `error_code`，无隐式转换；GCC 6.4/宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* A 类约束：errc 是 error_condition 枚举，is_error_code_enum<errc::_enum> 为 false；
 * error_code 的枚举模板构造必须被 enable_if 排除。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::errc::invalid_argument;  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: conversion from|no matching constructor|cannot convert
