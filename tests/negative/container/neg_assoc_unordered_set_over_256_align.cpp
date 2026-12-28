// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
#include <cxx14/container/container.hpp>

#include <cstddef>

struct alignas(512) OverAligned512
{
  int value;

  OverAligned512() : value(0) {}
  explicit OverAligned512(int __v) : value(__v) {}

  bool operator==(const OverAligned512& __other) const { return value == __other.value; }
  bool operator<(const OverAligned512& __other) const { return value < __other.value; }
};

struct OverAligned512Hash
{
  std::size_t operator()(const OverAligned512& __x) const
  { return static_cast<std::size_t>(__x.value); }
};

int main()
{
  cxx14::unordered_set<OverAligned512, OverAligned512Hash> __us; // NEG-LINE: 节点存储的 aligned_storage 对齐桶超限（>256）
  __us.insert(OverAligned512(1));
  return 0;
}

