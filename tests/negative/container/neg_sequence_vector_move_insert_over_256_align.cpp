// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
#include <cxx14/container/container.hpp>

struct alignas(512) OverAligned512
{
  int value;

  OverAligned512() : value(0) {}
  explicit OverAligned512(int __v) : value(__v) {}

  bool operator==(const OverAligned512& __other) const { return value == __other.value; }
  bool operator<(const OverAligned512& __other) const { return value < __other.value; }
};

int main()
{
  cxx14::vector<OverAligned512> __v;
  __v.reserve(4);
  OverAligned512 __x(1);
  __v.insert(__v.begin(), cxx14::move(__x)); // NEG-LINE: 容量富余时走 aligned_buffer 临时槽，超 256 对齐桶
  return 0;
}

