// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：array<move-only, N> 的拷贝构造必须失败（C++14：聚合的隐式拷贝
// 构造在元素不可拷贝时被定义为 deleted；本库 C++98 档在实例化处因元素私有
// 拷贝构造失败——「可编译性」一致，错误形态为 private 而非 deleted）。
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
