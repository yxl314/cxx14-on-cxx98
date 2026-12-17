// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_shared_ptr_copyinit_from_weak.cpp —— shared_ptr(weak_ptr) 是 explicit
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   template<typename _Tp1>
//     explicit shared_ptr(const weak_ptr<_Tp1>& __r);
// 从 weak_ptr 提升可能失败（expired 抛 bad_weak_ptr），因此必须显式
// 构造；copy-initialization 必须编译失败。
// NEG-EXPECT: conversion from .*weak_ptr|no viable conversion|cannot convert
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::weak_ptr<int> w;
	cxx14::shared_ptr<int> p = w; // NEG-LINE: explicit 构造拒绝 copy-init
	return 0;
}
