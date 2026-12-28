// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：1.1.8 对齐约束：`error_code` 含 `const error_category*`，自然对齐不得弱于指针；反命题必败（B/对齐边界）。保留；2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire、alignof 改 __alignof__。
// NEG-EXPECT: is negative|negative size|size of array
#include <cxx14/error/error.hpp>

typedef char neg_tripwire[((__alignof__(cxx14::error_code) < __alignof__(void *)) ? 1 : -1)]; // NEG-LINE: error_code 自然对齐不弱于指针，本 tripwire 必触发
