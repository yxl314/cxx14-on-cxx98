// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 能力宏关闭档单元测试：docs/test-contract/chrono.md 的 A/B 行 #39。
//
// 契约 #39：CXX14_CHRONO_HAS_STEADY_CLOCK 是公开特性宏；允许以源码内 #define
// （等价于 -D...=0）强制关闭，复现无单调时钟源平台的裁剪档。关闭后 steady_clock
// 类型不存在（C 类诚实降级，由负向用例锁定），system_clock / high_resolution_clock
// 必须保持完好，且宏值不被头文件改写回平台默认值。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include <ctime>

#define CXX14_CHRONO_HAS_STEADY_CLOCK 0

#include <cxx14/chrono/chrono.hpp>

// CONTRACT: chrono:39 —— 强制关闭档：宏保持 0，墙钟时钟与 hires 别名不受影响
TEST(ChronoConfig, SteadyClockExplicitlyDisabled)
{
  // 强制关闭可以发生在有单调源的平台上：steady 宏为 0 而单调源宏仍可为 1。
  EXPECT_EQ(0, CXX14_CHRONO_HAS_STEADY_CLOCK);

  EXPECT_FALSE(cxx14::chrono::system_clock::is_steady);
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::high_resolution_clock,
                              cxx14::chrono::system_clock>::value));

  const cxx14::chrono::system_clock::time_point sample =
    cxx14::chrono::system_clock::now();
  EXPECT_TRUE(sample >= cxx14::chrono::system_clock::time_point());
  const std::time_t as_time_t = cxx14::chrono::system_clock::to_time_t(sample);
  EXPECT_EQ(as_time_t,
            cxx14::chrono::system_clock::to_time_t(
              cxx14::chrono::system_clock::from_time_t(as_time_t)));

  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::high_resolution_clock::duration,
                              cxx14::chrono::nanoseconds>::value));
}
