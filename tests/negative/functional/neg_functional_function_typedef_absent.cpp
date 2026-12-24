// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类：C++14 [func.wrap.func]/2 —— 仅 1 元 function 暴露
// argument_type；2 元 function 只暴露 first_argument_type/second_argument_type，
// 不得因内部统一参数包而多暴露 argument_type（GCC 6.4 functional:1835
// unary/binary 分派））。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (no type named|has no member|not a member|does not name a type)
  // NEG-LINE: function<int(int, long)> 只有 first/second_argument_type，无 argument_type
  typedef typename cxx14::function<int(int, long)>::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
