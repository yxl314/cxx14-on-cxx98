// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：`stack(const Container&)` 必须 explicit（C++14 [stack.defn] /
// GCC 6.4 `explicit stack(const _Sequence&)`）；底层容器不得隐式转换为 stack。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::stack<int> s = cxx14::deque<int>(); // NEG-LINE: 底层容器构造 explicit
  (void)s;
  return 0;
}

// NEG-EXPECT: conversion from .* to non-scalar|no viable conversion|cannot convert|no matching (function|constructor)|no match for
