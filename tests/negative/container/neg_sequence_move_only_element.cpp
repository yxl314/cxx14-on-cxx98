// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>

class MoveOnly
{
public:
  explicit MoveOnly(int) { }
private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};

int main()
{
  cxx14::vector<MoveOnly> v;
  MoveOnly x(1);
  v.push_back(x); // NEG-LINE: 拷贝入口对 move-only 类型必须被拒绝
  return 0;
}

// NEG-EXPECT: is private|within this context|cannot access|no matching function|calling a private constructor

