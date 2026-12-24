// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 类型属性审查（1.1.10，cxx14 契约行 18）：C99 7.18.1.5 规定 intmax_t 是能
 * 表示任何有符号整型值的最大有符号整型；C++14 由其承载 int64_t 的值域。
 * 本题断言「intmax_t 比 int64_t 窄」，预期编译失败，固化 intmax_t 的最大
 * 宽度关系（不可因宿主 ABI 变化而把 intmax_t 缩成 32 位）。 */
// 1.1.11 N1 依据：C99 7.18.1.5（C++14 [cstdint.syn] 同）：intmax_t 能表示任意有符号
// 整型值（含 int64_t），故宽度不小于 int64_t。GCC 6.4/宿主 x86_64 二者均 long(8 字节)；
// std:: 对拍：sizeof(std::intmax_t) < sizeof(std::int64_t) 同样 static_assert 失败。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

static_assert(sizeof(cxx14::intmax_t) < sizeof(cxx14::int64_t),
              "intmax_t must not be narrower than int64_t"); // NEG-LINE
