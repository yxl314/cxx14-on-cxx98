// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐边界（B 类登记，跨模块：type_traits aligned_storage 1..256 对齐桶）：
// cxx14::allocate_shared<T> 的控制块用 aligned_storage<sizeof(T), alignof(T)>
// 就地存放 T（并经 allocator<T> 的 over-aligned 路径分配控制块）；当 alignof(T)
// 超出 256 对齐桶时 aligned_storage 主模板未定义 → 必须在实例化期硬错（不得
// 静默降对齐错位）。memory 自身 allocator<T>/align 对 alignas(512) 类型正常
// （正向上界见 tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp 的
// OverAligned512），此处锁定工厂组合路径的诚实拒绝；对齐桶归属 type_traits /
// smart_ptr，本用例只锁 memory 组合面现状，若未来对齐桶扩展需同步复核。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N2 依据：C++14 合法 over-aligned allocate_shared（std 对拍 p20 rc=0），本库 C++98 对齐存储 1..256 桶边界（B-11/§13、跨模块 smart_ptr/type_traits）；替代：对齐 ≤256、堆对象/显式对齐分配器+删除器、或手工 aligned_storage 持有。
// NEG-STD: c++14
// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template
#include <cxx14/memory/memory.hpp>

struct alignas(512) OverAligned512 { char c; };

int main()
{
  cxx14::shared_ptr<OverAligned512> sp =
      cxx14::allocate_shared<OverAligned512>(cxx14::allocator<OverAligned512>()); // NEG-LINE: 256 桶外对齐在实例化期拒绝
  (void)sp;
  return 0;
}
