// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is private|within this context|private constructor|cannot access
#include <cxx14/algorithm/algorithm.hpp>

struct alignas(64) neg_overaligned_private_copy
{
  int key;
  neg_overaligned_private_copy() : key(0) {}
  bool operator<(const neg_overaligned_private_copy& other) const
  {
    return key < other.key;
  }

 private:
  neg_overaligned_private_copy(const neg_overaligned_private_copy&) = default;
  neg_overaligned_private_copy& operator=(
      const neg_overaligned_private_copy&) = default;
};

int main()
{
  alignas(64) neg_overaligned_private_copy values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = 3 - i;
  cxx14::stable_sort(values, values + 4); // NEG-LINE: over-aligned 缓冲区仍须构造/赋值元素，不得字节拷贝绕过私有拷贝
  return 0;
}

