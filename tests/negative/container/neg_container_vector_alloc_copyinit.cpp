// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：`vector(const allocator_type&)` 必须 explicit（C++14 [vector.cons]）。
// 分配器对象不得隐式转换为 vector；须写 `vector<int> v(alloc)`。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v = cxx14::vector<int>::allocator_type(); // NEG-LINE: allocator 构造 explicit
  (void)v;
  return 0;
}

// NEG-EXPECT: conversion from .* to non-scalar|no viable conversion|cannot convert|no matching (function|constructor)|no match for
