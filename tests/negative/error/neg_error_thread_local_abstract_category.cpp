// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：[basic.start.static]/[class.abstract] 抽象类不可定义对象；宿主 std 同拒。保留；2.0.0 纯 C++98 收敛：纯 C++98 无 thread_local，改以静态存储期局部对象表达「抽象类不可定义对象」。
// NEG-EXPECT: abstract type|cannot declare variable|is an abstract class
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/error/error.hpp>

namespace {

void abstract_category_local()
{
  static cxx14::error_category category; // NEG-LINE: 抽象类型不可定义对象（存储期与载体不豁免）
  (void)category;
}

}

int main()
{
  abstract_category_local();
  return 0;
}
