// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 类型属性审查（1.1.10，cxx14 契约行 18）：C99 7.18.1.4 / C++14 要求
 * intptr_t 是「可容纳 void* 转换结果的有符号整型」；故其位宽不得小于指针，
 * 本题把「intptr_t 比 void* 窄」写成断言，预期编译失败，防止误缩窄指针
 * 整型（如用 32 位 int 充当 intptr_t 而指针为 64 位）。 */
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

static_assert(sizeof(cxx14::intptr_t) < sizeof(void *),
              "intptr_t must be wide enough to hold a void*"); // NEG-LINE
