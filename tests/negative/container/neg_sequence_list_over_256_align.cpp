// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 B 类边界：list 不支持 alignof > 256 的 over-aligned 元素。
// list 节点把元素存进 aligned_storage<sizeof(_Tp), alignof(_Tp)>（1..256 对齐桶），
// 因此 alignas(512) 的元素在节点实例化时触发编译期硬错误；该边界与本库
// type-traits 契约 #43（aligned_storage 超 256 对齐桶拒绝）及 move 契约 #33
// 同源，非 GCC 6.4 基线（GCC 6.4 __aligned_membuf 无桶上限），登记为 B 类。
// 本用例在 C++14 档锁定其不可用，防止未来误把 >256 对齐元素当作受支持输入。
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
  cxx14::list<OverAligned512> __l; // NEG-LINE: 节点存储的 aligned_storage 对齐桶超限（>256）
  __l.push_back(OverAligned512(1));
  return 0;
}
