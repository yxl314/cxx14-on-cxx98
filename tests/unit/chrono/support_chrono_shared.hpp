// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 模块单元测试共享辅助头：64 位边界常量 + 契约 #2/#38 的跨 TU ODR 探针声明。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp>；无平台/编译器分支。
// 常量全部由常量表达式构造（intmax_t 上限写成 2^62 + (2^62 - 1)），
// 避免 C++98 下超出 long 范围的超长字面量在不同数据模型上产生告警/差异。

#ifndef CXX14_TEST_UNIT_CHRONO_SUPPORT_CHRONO_SHARED_HPP
#define CXX14_TEST_UNIT_CHRONO_SUPPORT_CHRONO_SHARED_HPP 1

#include <cxx14/chrono/chrono.hpp>

namespace cxx14_test_chrono
{

// intmax_t 的最大值与最大值的一半（2^63-1 与 2^62-1）。
const cxx14::intmax_t intmax_max_value =
  (cxx14::intmax_t(1) << 62) + ((cxx14::intmax_t(1) << 62) - 1);

const cxx14::intmax_t intmax_half_max_value =
  (cxx14::intmax_t(1) << 62) - 1;

// 契约 #2：ratio 的 static 常量成员在 -O0 下被 ODR 使用（取地址/绑定引用）
// 时必须有类外定义。辅助 TU 与本 TU 各自取同一成员的地址，链接后必须是同一实体。
const cxx14::intmax_t *ratio_num_address();
const cxx14::intmax_t *ratio_den_address();
cxx14::intmax_t ratio_num_value();

// 契约 #38：clock 的 is_steady 静态成员同样必须可 ODR 使用，且多 TU 链接通过。
const bool *system_clock_steady_address();
bool system_clock_steady_value();

// 契约 #36/#38：steady_clock 的 is_steady 只在有单调时钟源的平台存在，
// 辅助 TU 仅在 CXX14_CHRONO_HAS_STEADY_CLOCK 为真时定义该函数；
// 不提供该类型的平台上测试不会引用它（不会产生未定义符号）。
const bool *steady_clock_steady_address();
bool steady_clock_steady_value();

} // namespace cxx14_test_chrono

#endif
