// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒，保留并补依据。2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire，is_trivial 使用本库 traits。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is negative|negative size|size of array

typedef char neg_tripwire[((cxx14::is_trivial<cxx14::chrono::seconds>::value) ? 1 : -1)]; // NEG-LINE: B #11：duration 默认构造必须保持用户给出（非 trivial），若被平凡化则本 tripwire 触发

int main() { return 0; }
