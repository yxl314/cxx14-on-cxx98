// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C 类，契约 C29）：1.1.10 维持公开 `is_aggregate` 明确不提供；
// is_aggregate 为 C++17 [meta.unary.prop] 才引入的 trait，1.1.10 类型/成员/模板
// 属性复核锁定 C++14 参照口径（GCC 6.4 C++14），不得以 C++17 扩展名进入公开面；
// __is_aggregate 仅作平台/内建可用，不进入公开面。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named
#include <cxx14/type_traits/type_traits.hpp>

int tt_neg_cxx14_is_aggregate_use = cxx14::is_aggregate<int>::value;  // NEG-LINE: C++14 档不提供公开 is_aggregate
