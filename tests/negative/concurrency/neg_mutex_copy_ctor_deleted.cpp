// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.10 类型/成员/模板属性 P0-2）：mutex 不可拷贝构造。
// GCC 6.4 bits/std_mutex.h:96-98 `mutex(const mutex&) = delete;`；
// 1.1.10 起 C++11+ 档改为 = delete（此前 private 未定义声明），
// 被删除函数在编译期被拒绝（错误形态对齐 GCC 6.4）。
// NEG-STD: c++14
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex a;
  cxx14::mutex b(a); // NEG-LINE
  b.unlock();
  return 0;
}
// NEG-EXPECT: deleted|cannot be copied|private
