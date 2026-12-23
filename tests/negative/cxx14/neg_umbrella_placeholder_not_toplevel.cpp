// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C 类，契约 §1 #26）：函数对象占位符只在 cxx14::placeholders
// 命名空间公开，不提升到顶层 cxx14 命名空间（对齐 GCC 6.4 的
// std::placeholders::_1.._29；顶层仅 _Placeholder 模板与 bind 族）。
// 本用例锁定 `cxx14::_1` 不可经伞头访问。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named|has not been declared|does not name

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)&::cxx14::_1; // NEG-LINE: 占位符只在 cxx14::placeholders 命名空间公开
}
