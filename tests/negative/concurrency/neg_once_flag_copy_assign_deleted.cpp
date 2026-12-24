// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.10 类型/成员/模板属性 P0-2）：once_flag 不可拷贝赋值。
// GCC 6.4 <mutex>:559,570,572 `once_flag& operator=(const once_flag&) = delete;`；
// 1.1.10 起 C++11+ 档改为 = delete，赋值为编译期错误。
// NEG-STD: c++14
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::once_flag a;
  cxx14::once_flag b;
  b = a; // NEG-LINE
  return 0;
}
// NEG-EXPECT: deleted|cannot be copied|private
