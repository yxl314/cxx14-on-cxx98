// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类：C++14 [func.memfn] —— 1 元成员函数指针的 mem_fn 结果暴露
// result_type/first_argument_type/second_argument_type，无 argument_type；
// 不得因统一 _Mem_fn_traits 机制泄漏 argument_type）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

struct S
{
  int f(int);
};

int main()
{
  // NEG-EXPECT: (no type named|has no member|not a member|does not name a type)
  // NEG-LINE: 1 元成员函数经 mem_fn 只有 first/second_argument_type，无 argument_type
  typedef typename decltype(cxx14::mem_fn(&S::f))::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
