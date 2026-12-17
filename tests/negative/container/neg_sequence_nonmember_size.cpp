// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：C 类「非成员 size/empty/data 不提供」（C++17 设施，超出 C++14 目标）。
// 证明 cxx14 公开面没有 cxx14::size 这个非成员函数。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  (void)cxx14::size(v); // NEG-LINE: C++17 非成员 size 不在提供范围
  return 0;
}

// NEG-EXPECT: is not a member|no matching function|no member named|has not been declared
