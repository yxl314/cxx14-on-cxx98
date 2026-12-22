// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 [class.derived]/1：final 类不可作基类。1.1.7 按 GCC 6.4 参考把内部计数块
// `_Sp_counted_deleter` 标注为 `CXX14_DETAIL_FINAL`；本用例在 C++14 档锁定该 final
// 属性确实落实（派生必须被拒绝）。内部实现类不属 A/B 公开契约，仅锁定属性。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct ControlBlockDeleterDerived : cxx14::_Sp_counted_deleter<int*, cxx14::default_delete<int>, cxx14::allocator<int>, cxx14::_S_atomic> { }; // NEG-LINE: _Sp_counted_deleter 是 final 控制块，不可派生

int main()
{
  return 0;
}
