// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 B 类边界：forward_list 不支持 alignof > 256 的 over-aligned 元素。
// forward_list 节点经 aligned_storage<sizeof(_Tp), alignof(_Tp)>（1..256 对齐桶）
// 就地持有元素，alignas(512) 元素在节点实例化时编译失败；与 type-traits #43 /
// move #33 同一边界（非 GCC 6.4 基线：GCC 6.4 的 __aligned_buffer 无桶上限），
// 登记为 B 类；本用例锁定该不变量，防止未来静默截断对齐或误当受支持输入。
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
  cxx14::forward_list<OverAligned512> __fl; // NEG-LINE: 节点存储的 aligned_storage 对齐桶超限（>256）
  __fl.push_front(OverAligned512(1));
  return 0;
}
