// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C 类，契约 C25）：1.1.7 维持公开 `is_final` 明确不提供；
// C++14 档亦不提供（C++98 基线不可无条件暴露依赖 final 语义的 trait），
// `__is_final` 仅作平台/库内兼容入口，不进入公开面。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named
#include <cxx14/type_traits/type_traits.hpp>

int tt_neg_cxx14_is_final_use = cxx14::is_final<int>::value;  // NEG-LINE: C++14 档同样不提供公开 is_final
