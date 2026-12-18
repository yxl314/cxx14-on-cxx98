// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：C++14 get<I>(array&&) 的 C++98 载体是 tag<元素>，不隐式转成元素值；
// 直接取值必须写移植形态 `cxx14::get<0>(cxx14::move(a)).get()`（1.1.2 ref 轮次
// 的 B 类近似：tag 载体交付 xvalue 语义，不做隐式值转换，避免误拷贝/误移动）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::array<int, 3> a = {{1, 2, 3}};
  int value = cxx14::get<0>(cxx14::move(a)); // NEG-LINE: tag<元素> 不隐式转元素值
  (void)value;
  return 0;
}

// NEG-EXPECT: cannot convert|no viable conversion|no matching (function|constructor)|conversion from
