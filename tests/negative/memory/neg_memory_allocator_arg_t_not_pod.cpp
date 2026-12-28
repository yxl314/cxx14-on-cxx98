// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/memory/memory.hpp>

static_assert(!(cxx14::is_trivial<cxx14::allocator_arg_t>::value
                && cxx14::is_standard_layout<cxx14::allocator_arg_t>::value),
              "allocator_arg_t must stay POD (GCC 6.4 = default)"); // NEG-LINE: 反命题必失败

int main() { return 0; }

