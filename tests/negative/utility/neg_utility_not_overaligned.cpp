// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B2 边界：`pair<T1,T2>` 自然对齐 == max(元素对齐)；C++14 合法但本库不支持的 B 类边界，保留并写替代。2.0.0 纯 C++98 收敛：alignas 探针非 C++98，改以 long double 自然对齐基准做负数组 tripwire。
// NEG-EXPECT: is negative|negative size|size of array
#include <cxx14/utility/utility.hpp>

typedef char neg_tripwire[((__alignof__(cxx14::pair<int, int>) > __alignof__(long double)) ? 1 : -1)]; // NEG-LINE: pair<int,int> 仅元素自然对齐、不过对齐，本 tripwire 必触发
