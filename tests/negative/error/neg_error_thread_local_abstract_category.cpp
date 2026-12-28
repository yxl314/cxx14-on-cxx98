// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [basic.start.static]/[class.abstract] 抽象类不可定义 `thread_local` 对象；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: abstract type|abstract class|cannot declare variable
#include <cxx14/error/error.hpp>

namespace {

void thread_local_abstract_category()
{
  thread_local cxx14::error_category category; // NEG-LINE: 抽象类型不可作为 thread_local 对象定义
  (void)category;
}

}

int main()
{
  thread_local_abstract_category();
  return 0;
}

