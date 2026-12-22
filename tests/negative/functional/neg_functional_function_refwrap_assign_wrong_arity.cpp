// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.5 新增 operator=(reference_wrapper<F>) 的签名匹配约束：
// F 可调用但实参个数与 function 签名不一致时，赋值必须编译失败）。
#include <cxx14/functional/functional.hpp>

struct NegNullaryCallable
{
  typedef int result_type;
  int operator()() const { return 1; }
};

int main()
{
  // NEG-EXPECT: (no match|no matching function|invalid|no viable|too many arguments)
  // NEG-LINE: 0 元可调用体的 reference_wrapper 不能赋值给 function<int(int)>
  cxx14::function<int(int)> __f;
  NegNullaryCallable __n;
  __f = cxx14::ref(__n);
  return __f ? 1 : 0;
}
