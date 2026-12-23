// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束违反：cref 只能绑定左值；C++14 由 deleted 右值重载拒绝）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (deleted|use of deleted function|call to deleted function)
  // NEG-LINE: cref(42) 命中 deleted 右值重载，不得把临时量交给 const _Tp& 重载
  cxx14::reference_wrapper<const int> __r = cxx14::cref(42);
  return __r.get();
}
