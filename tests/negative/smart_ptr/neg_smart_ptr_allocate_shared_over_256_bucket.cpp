// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。


// 对齐 B 类边界（docs/test-contract/smart_ptr.md S15）；1.1.11 负向修订：N2（保留）
// `allocate_shared<Over512>` 虽把分配器 rebind 到控制块类型，但控制块
// `_Sp_counted_ptr_inplace` 的 `_M_storage`（aligned_buffer<Over512>）仍依赖
// `aligned_storage<512, 512>`，超出 1..256 桶 → 编译期硬失败。
// 错误链：aligned_buffer.hpp:36 → type_traits.hpp `aligned_storage_impl<512,512>`
// 未定义 → `_Sp_counted_ptr_inplace` 实例化失败；与 make_shared 同边界（NEG-29）。
// 替代写法：用显式对齐分配器 + `shared_ptr<Over512>(raw, deleter)`（删除器保存
// 分配器并在释放时先析构、再按对齐释放），或改用 ≤256 对齐；C++14 标准未强制
// 256 桶上限，属本库实现边界。
// NEG-STD: c++14
// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template|invalid application of
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct alignas(512) Over512
{
  int value;
};

int main()
{
  cxx14::allocator<Over512> a;
  cxx14::shared_ptr<Over512> p = cxx14::allocate_shared<Over512>(a, 1); // NEG-LINE
  return p ? 0 : 1;
}
