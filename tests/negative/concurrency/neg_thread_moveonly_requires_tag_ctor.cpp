// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/move/move.hpp>

struct MoveOnlyNoTagCtor
{
  int v;
  explicit MoveOnlyNoTagCtor(int x) : v(x) {}
private:
  MoveOnlyNoTagCtor(const MoveOnlyNoTagCtor &);
  MoveOnlyNoTagCtor &operator=(const MoveOnlyNoTagCtor &);
public:
  typedef int result_type;
  int operator()() { return v; }
};

int main()
{
  MoveOnlyNoTagCtor m(7);
  cxx14::thread t(cxx14::move(m)); // NEG-LINE
  t.join();
  return 0;
}
// g++ 4.4/5.4 把主 error 报在私有拷贝构造声明行（第 10/11 行）而非 NEG-LINE：
// NEG-ALLOW-LINE: 10,11
// NEG-EXPECT: private|cannot be copied|deleted|no matching|no type|within this context
