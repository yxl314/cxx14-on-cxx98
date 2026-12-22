// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 B 类边界：vector 的 tag 移动插入在容量富余（不重分配）路径上，
// 以 aligned_buffer<_Tp> 作临时槽构造元素（aligned_storage 1..256 对齐桶），
// 故 alignas(512) 元素在 reserve 后 insert(pos, cxx14::move(x)) 实例化期编译失败；
// 无富余容量时该入口改走重分配路径（不经临时槽），可正常工作——同一容器内
// 随容量状态而异的边界，登记为 B 类（与 type-traits #43 / move #33 同源）。
// 说明：标准要求 vector 支持 over-aligned 元素；本库受 aligned_storage 桶上限
// 约束，非 GCC 6.4 基线行为，故按 B 类登记而非 A 类承诺。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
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
