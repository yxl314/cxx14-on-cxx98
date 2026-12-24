// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类：C++14 [refwrap] 仅当 T 为 1 元函数类型等才给出
// argument_type；2 元函数类型的 reference_wrapper 只有
// first_argument_type/second_argument_type，不得多暴露 argument_type）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (no type named|has no member|not a member|does not name a type)
  // NEG-LINE: reference_wrapper<int(int, long)> 无 argument_type
  typedef typename cxx14::reference_wrapper<int(int, long)>::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
