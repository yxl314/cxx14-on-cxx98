// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类：thread::id 的 operator== 是 hidden friend（GCC 6.4 thread:90-99 同形），
// 只能经表达式或 ADL 找到；限定名 cxx14::operator==(a, b) 不可见。若未来把
// 比较改成命名空间作用域函数或把 friend 声明移到类外，本用例将不再失败。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-STD: c++14
// NEG-EXPECT: no matching function|no match|cannot resolve

int main()
{
  cxx14::thread::id a;
  cxx14::thread::id b;
  return cxx14::operator==(a, b) ? 0 : 1; // NEG-LINE: 限定名 operator== 不可见
}
