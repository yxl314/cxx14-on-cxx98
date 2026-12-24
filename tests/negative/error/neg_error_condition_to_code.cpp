// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 `error_condition` 到 `error_code` 须显式 `make_error_code`，无隐式转换；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* A 类约束：error_condition 与 error_code 是不同维度，标准不提供 condition→code
 * 隐式转换（[syserr] 只有 error_code↔error_condition 的比较，没有互转构造）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::make_error_condition(cxx14::errc::invalid_argument);  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: conversion from|no matching constructor|cannot convert
