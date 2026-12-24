// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 类型属性审查（1.1.10，cxx14 契约行 18 + cstddef 行 19 跨头一致性）：
 * C99 7.18.2.1 的 SIZE_MAX 与 cstddef 的 size_t 同值同型；本题断言
 * 「SIZE_MAX 表达式比 cxx14::size_t 窄」，预期编译失败（防止 SIZE_MAX 与
 * size_t 类型/宽度脱节，例如以 unsigned long long 常量配 32 位 size_t）。 */
// 1.1.11 N1 依据：C99 7.18.2.1/7.18.3（C++14 [cstdint.syn] 同）：SIZE_MAX 为 size_t 的
// 最大值、其表达式类型与 size_t 同宽（x86_64 均 8 字节）。std:: 对拍：
// sizeof(SIZE_MAX) < sizeof(std::size_t) 同样 static_assert 失败（g++/clang++）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

static_assert(sizeof(SIZE_MAX) < sizeof(cxx14::size_t),
              "SIZE_MAX must match cxx14::size_t width"); // NEG-LINE
