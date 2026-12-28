// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t), // NEG-LINE: intmax_t 不得过对齐超出 max_align_t，本断言必失败
              "intmax_t must not be over-aligned beyond max_align_t");

