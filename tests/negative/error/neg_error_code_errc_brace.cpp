// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：1.1.10 P0：`is_error_code_enum<errc>` 为 false，`error_code` 不得借 `errc{}` 值初始化；C++14 标准同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::errc{}; // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: conversion from|no viable conversion|cannot convert|no matching constructor|expected .\(. for function-style cast
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。

