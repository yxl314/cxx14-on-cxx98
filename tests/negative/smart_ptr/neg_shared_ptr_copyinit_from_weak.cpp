// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: conversion from .*weak_ptr|no viable conversion|cannot convert
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::weak_ptr<int> w;
	cxx14::shared_ptr<int> p = w; // NEG-LINE: explicit 构造拒绝 copy-init
	return 0;
}

