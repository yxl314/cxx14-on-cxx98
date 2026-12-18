// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：容器实现细节（vector 的 _M_impl / _Vector_base 成员）是
// protected，外部代码不可访问（C++14 标准容器同样不暴露实现成员；访问控制
// 属于 1.1.3 审计维度）。派生类访问由既有测试/契约保留，外部直接访问必须失败。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  (void)v._M_impl; // NEG-LINE: 实现成员 protected，外部不可访问
  return 0;
}

// NEG-EXPECT: inaccessible|protected|private|within this context|cannot access
