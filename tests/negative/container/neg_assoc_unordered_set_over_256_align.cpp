// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 B 类边界：无序关联容器不支持 alignof > 256 的 over-aligned 元素。
// unordered_* 节点经 aligned_buffer<_Value>（aligned_storage 1..256 对齐桶）
// 就地持有元素，alignas(512) 元素在节点实例化时编译失败；有序容器（tree 节点
// 直接内嵌 _Val 成员）不受此限。与 type-traits #43 / move #33 同一边界，
// 非 GCC 6.4 基线（GCC 6.4 hashtable 的 __aligned_buffer 无桶上限），登记 B 类。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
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
