// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: not a positive power of 2|not a power of 2|requested alignment.*power of 2
#include <cxx14/memory/memory.hpp>

struct alignas(3) BadAlignedType { cxx14::pointer_safety value; }; // NEG-LINE: alignas(3) 非 2 的幂，编译期拒绝

int main() { return 0; }

