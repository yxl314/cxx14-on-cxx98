// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.4：转换构造的条件 explicit（C++14 [tuple.cnstr]/8-13）。
// 元素仅可**显式**转换（如 explicit ExplicitOnly(int)）时：
//   * 直接初始化 `tuple<ExplicitOnly> t(make_tuple(1));` 在 C++14 合法且本库
//     已支持（is_constructible 语义 + 直接初始化；见 unit/tuple/conversions_test.cpp）；
//   * 拷贝初始化 `tuple<ExplicitOnly> t = make_tuple(1);` 在 C++14 非法
//     （转换构造为 explicit 分支，不参与拷贝初始化），本库同样拒绝。
// 本负向用例锁定「仅显式可转换元素不可拷贝初始化」这一 C++14 约束。
// NEG-EXPECT: conversion from|no matching function|no known conversion|not a function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

struct ExplicitOnly
{
  int v;
  explicit ExplicitOnly(int __x) : v(__x) {}
};

void case_tuple_explicit_element_ctor()
{
  cxx14::tuple<ExplicitOnly> t = cxx14::make_tuple(1);  // NEG-LINE
  (void)t;
}
