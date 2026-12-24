// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// make_integer_sequence 的 N 形参类型是 _Tp（与 C++14 参考实现 一致）；
// signed char 越界值 200 必须在编译期被拒绝（std C++14 侧因窄化同样拒绝）。
// 不用 char：部分架构 char 无符号，200 合法，会造成环境假失败。
// NEG-EXPECT: incomplete (type|template)|undefined template|no type named
#include <cxx14/utility/utility.hpp>

typedef cxx14::make_integer_sequence<signed char, 200>::type bad_seq; // NEG-LINE
