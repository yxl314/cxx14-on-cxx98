// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。


// 对齐 B 类边界（docs/test-contract/smart_ptr.md S14/S15）；1.1.11 负向修订：N2（保留）
// `alignas(512)`（C++11 对齐说明符，C++98 不可表达）超过 aligned_storage 的
// 1..256 桶上界；make_shared 原地控制块 `_M_storage`（aligned_buffer<T>）依赖
// `aligned_storage<sizeof(T), alignof(T)>` → 无法保证对齐，编译期硬失败。
// 错误链：aligned_buffer.hpp:36 → type_traits.hpp `aligned_storage_impl<512,512>`
// 未定义（只有 1/2/4/8/16/32/64/128/256 特化）。
// 注意：allocate_shared<Over512> 同样经 `_Sp_counted_ptr_inplace` 的 `_M_storage`
// 硬失败（见 NEG-30），并不存在可绕过桶的 over-aligned 正例；旧注释该句有误，
// 1.1.11 已更正。
// 替代写法：需要 >256 对齐元素时改用显式对齐分配器 + `shared_ptr<Over512>(raw, deleter)`
// （删除器保存自定义对齐分配）或改用 ≤256 对齐；C++14 标准本身不强制 256 上限，
// 属本库实现边界（锁 GCC 6.4 对齐桶口径的诚实硬失败）。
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
