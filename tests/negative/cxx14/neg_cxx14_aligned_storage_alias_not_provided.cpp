// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C 类，契约 §1 #25）：C++14 档下 `aligned_storage_t` / `aligned_union_t`
// 别名模板维持明确不提供（与 type_traits 契约 C07/C08 同一口径）——公开面只提供
// `aligned_storage<Len, Align>` / `aligned_union<Len, T...>` 类模板；C++14 用户
// 如需别名模板应使用宿主 std 的 `std::aligned_storage_t` / `std::aligned_union_t`。
// 本用例锁定伞头不转出这两个 C++14 别名名。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: does not name a template type|no template named|is not a member|no member named|has not been declared
#include <cxx14/cxx14.hpp>

using umbrella_neg_aligned_storage_alias = cxx14::aligned_storage_t<64, 64>; // NEG-LINE: C++14 档不提供公开 aligned_storage_t（契约 §1 #25）
using umbrella_neg_aligned_union_alias = cxx14::aligned_union_t<16, int>;   // 同一 C 类，邻近行同属 NEG-LINE 容差内
