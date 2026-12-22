// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。


// 对齐 B 类边界（docs/test-contract/smart_ptr.md S15）：`alignas(512)` 超过
// aligned_storage 的 1..256 桶上界，make_shared 原地控制块无法保证对齐，必须
// 以编译错误显式拒绝（对齐靠对齐分配器 `allocate_shared<T>(allocator<T>)`
// 走 new_allocator 的 over-aligned 分支，S15 正例已验）。
// 错误源：include/cxx14/detail/platform/support/aligned_buffer.hpp:36
//   `aligned_storage<sizeof(_Tp), alignment_of<_Tp>::value>::type`
// → type_traits.hpp:5559 `aligned_storage_impl<512, 512>` 未定义（只有
// 1/2/4/8/16/32/64/128/256 特化）。C++14 标准未强制此限制；锁 GCC 6.4 口径
// 的诚实硬失败（GCC 6.4 用 `__attribute__((aligned(512)))` 可编译，但运行时
// `::new` 不保证超 max_align 对齐；本实现边界已在契约 S15 登记）。
// NEG-STD: c++14
// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template|invalid application of
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct alignas(512) Over512
{
  int value;
};

int main()
{
  cxx14::shared_ptr<Over512> p = cxx14::make_shared<Over512>(1); // NEG-LINE
  return p ? 0 : 1;
}
