// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：cbegin() 返回 const_iterator，不能赋给可变 iterator
// （[container.requirements] 的 const 正确性；禁止 const_iterator → iterator 隐式转换）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  cxx14::vector<int>::iterator it = v.cbegin(); // NEG-LINE: 单向转换，反向必须拒绝
  (void)it;
  return 0;
}

// NEG-EXPECT: cannot convert|no viable conversion|no matching (function|constructor)|conversion from|cannot initialize a member subobject
