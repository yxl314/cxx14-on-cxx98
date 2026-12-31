// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: conversion from|no matching function|no known conversion|not a function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

struct ExplicitOnly
{
  int v;
  explicit ExplicitOnly(int __x) : v(__x) {}
};

void case_tuple_explicit_element_ctor()
{
  cxx14::tuple<ExplicitOnly> t = cxx14::make_tuple(1); // NEG-LINE
  (void)t;
}

