// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 类型属性审查（1.1.10，cxx14 契约行 18）：C99 7.18.2.1 规定 INT64_MAX
 * 恰为 2^63-1 且表达式类型为 64 位有符号整型；本题断言其大于 2^63-1，
 * 预期编译失败，固化 64 位宏边界值与宿主极限一致（不因宿主宏写成无符号
 * 或扩宽而改变可观察值/符号性——若宏被误定义为 unsigned 则比较告警且
 * 值不变；本断言同时锁定数值边界）。 */
// 1.1.11 N1 依据：C99 7.18.2.1（C++14 [cstdint.syn] 同）：INT64_MAX 恰为 2^63-1；
// std:: 对拍：INT64_MAX > 9223372036854775807LL 同样 static_assert 失败（g++/clang++）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

static_assert(INT64_MAX > 9223372036854775807LL,
              "INT64_MAX must equal 2^63-1"); // NEG-LINE
