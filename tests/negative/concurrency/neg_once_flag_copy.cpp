// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束：once_flag 不可拷贝（std = deleted）；拷贝构造在 private 区声明，
 * 必须编译期被拒绝（不是链接期）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::once_flag a;
  cxx14::once_flag b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
