// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 版本宏作用域（1.1.10 契约行 27；B-18 类边界：版本宏为全局预处理宏，不是命名空间成员）
 *
 * `CXX14_VERSION_ATLEAST` 等版本宏由 `<cxx14/version.hpp>` 以 `#define` 提供，
 * 只在预处理命名空间可见； `cxx14::` 命名空间里只有智能指针版本函数与公开类型。
 * 若未来把版本宏改成 `cxx14` 命名空间内的 constexpr 变量/函数，本用例会编译
 * 通过（COMPILED），从而暴露公开面形态回归。
 */
// NEG-STD: c++14
// NEG-EXPECT: is not a member of|no member named

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)&::cxx14::CXX14_VERSION_ATLEAST; // NEG-LINE: 版本宏不是 cxx14 命名空间成员，取址必须编译失败
}
