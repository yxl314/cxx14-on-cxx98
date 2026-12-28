// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>

class PrivCopy
{
public:
  PrivCopy() { }
private:
  PrivCopy(const PrivCopy &);
  PrivCopy &operator=(const PrivCopy &);
};

int main()
{
  cxx14::array<PrivCopy, 2> a;
  cxx14::array<PrivCopy, 2> b(a); // NEG-LINE: 元素不可拷贝 → array 拷贝失败
  (void)b;
  return 0;
}

// NEG-EXPECT: is private|within this context|calling a private|private constructor|inaccessible|cannot access|deleted|has private copy constructor

