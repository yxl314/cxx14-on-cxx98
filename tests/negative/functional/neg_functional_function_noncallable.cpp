// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：function 的模板构造只接受可调用体；
// 与签名不匹配的调用必须编译失败）。
#include <cxx14/functional/functional.hpp>

struct NegVoid0
{
  void operator()() const {}
};

int main()
{
  // NEG-EXPECT: (no match|no matching function|invalid|no viable|too many arguments)
  // NEG-LINE: 0 元无参可调用体不能被 function<int(int)> 接受
  cxx14::function<int(int)> __f((NegVoid0()));
  return __f ? 1 : 0;
}
