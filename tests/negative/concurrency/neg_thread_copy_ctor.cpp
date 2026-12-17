// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束：thread 不可拷贝（标准 = delete；C++98 私有未定义声明）。 */
#include <cxx14/concurrency/concurrency.hpp>

void noop() { }

int main()
{
  cxx14::thread a(noop);
  cxx14::thread b(a); // NEG-LINE
  b.join();
  a.join();
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
