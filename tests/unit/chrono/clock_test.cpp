// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/clock 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #35–#39、#56。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>。
// 时钟源/精度/epoch 属实现定义（B 类）：本文件不断言绝对时刻，只用类型面、epoch 下界、
// 秒级往返误差与单调性等契约承诺的可观察量。
//
// steady_clock 只在有单调时钟源的平台提供（契约 #36）：其用例按公开能力宏
// CXX14_CHRONO_HAS_STEADY_CLOCK 分档（能力宏不是平台/编译器探测，是公开接口）。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <ctime>

#include "unit/chrono/support_chrono_shared.hpp"

namespace
{

using cxx14::chrono::duration_cast;
using cxx14::chrono::high_resolution_clock;
using cxx14::chrono::milliseconds;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;

} // namespace

// CONTRACT: chrono:35 —— system_clock：类型面、is_steady==false、now()、to_time_t/from_time_t
TEST(ChronoClock, SystemClockTypeAndTimeConversion)
{
  EXPECT_TRUE((cxx14::is_same<system_clock::duration, nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::period, cxx14::nano>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::time_point,
                              time_point<system_clock, nanoseconds> >::value));
  EXPECT_FALSE(system_clock::is_steady);

  // epoch = Unix 纪元（B 类平台前提）：不断言绝对时刻，只断言墙钟不早于 epoch。
  const system_clock::time_point sample = system_clock::now();
  EXPECT_TRUE(sample >= system_clock::time_point());

  // to_time_t 秒级截断（与库的 duration_cast 向零截断一致）。
  const system_clock::time_point epoch;
  EXPECT_EQ(static_cast<std::time_t>(0), system_clock::to_time_t(epoch));
  EXPECT_TRUE(system_clock::from_time_t(static_cast<std::time_t>(0)) == epoch);
  EXPECT_EQ(static_cast<std::time_t>(1),
            system_clock::to_time_t(
              system_clock::time_point(milliseconds(1999))));
  EXPECT_EQ(static_cast<std::time_t>(-1),
            system_clock::to_time_t(
              system_clock::time_point(milliseconds(-1500))));

  // from_time_t → to_time_t 对整秒精确往返。
  const std::time_t whole_second = static_cast<std::time_t>(1234567890);
  EXPECT_EQ(whole_second,
            system_clock::to_time_t(system_clock::from_time_t(whole_second)));

  // 同一时刻 to_time_t/from_time_t 往返误差 ≤ 1s。
  const system_clock::time_point back =
    system_clock::from_time_t(system_clock::to_time_t(sample));
  const nanoseconds drift = sample - back;
  EXPECT_TRUE(drift.count() >= -1000000000);
  EXPECT_TRUE(drift.count() <= 1000000000);
}

// CONTRACT: chrono:37 —— high_resolution_clock：最短 tick 时钟，本库为 system_clock 别名
TEST(ChronoClock, HighResolutionClock)
{
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock, system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock::duration,
                              system_clock::duration>::value));
  EXPECT_FALSE(high_resolution_clock::is_steady);

  const high_resolution_clock::time_point sample = high_resolution_clock::now();
  EXPECT_TRUE(sample >= high_resolution_clock::time_point());
}

// CONTRACT: chrono:38 —— is_steady 的 ODR 定义：取地址/绑定引用、多 TU 链接、布局不变
TEST(ChronoClock, SteadyFlagIsOdrUsable)
{
  const bool *flag = &system_clock::is_steady;
  EXPECT_FALSE(*flag);

  const bool &flag_reference = system_clock::is_steady;
  EXPECT_FALSE(flag_reference);

  // 类模板基类方案不改变 clock 的布局/空性。
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(system_clock));
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));

  // 多 TU：辅助 TU 取同一静态成员的地址/值，链接后必须是同一实体。
  EXPECT_TRUE((flag == cxx14_test_chrono::system_clock_steady_address()));
  EXPECT_EQ(system_clock::is_steady,
            cxx14_test_chrono::system_clock_steady_value());
}

// CONTRACT: chrono:39 —— 公开特性宏 CXX14_CHRONO_HAS_STEADY_CLOCK 的值为 0 或 1
TEST(ChronoClock, CapabilityMacroValue)
{
  EXPECT_TRUE(CXX14_CHRONO_HAS_STEADY_CLOCK == 0
              || CXX14_CHRONO_HAS_STEADY_CLOCK == 1);
  // 不提供假实现：steady_clock 的存在性与「有单调时钟源」一致。
  // 用局部 bool 承接（不用 EXPECT_EQ(宏 != 0, ...)：gtest 1.8 C++98 的空指针
  // 字面量探测会对常量 bool false 触发 -Wconversion-null；无单调源平台
  // （两宏均为 0）在严格告警扫描下会因此失败）。
  const bool has_steady = (CXX14_CHRONO_HAS_STEADY_CLOCK != 0);
  const bool has_monotonic = (CXX14_CHRONO_HAS_MONOTONIC_CLOCK != 0);
  EXPECT_EQ(has_steady, has_monotonic);
}

// CONTRACT: chrono:56 —— 时钟源/精度/epoch/别名属实现定义：只断言契约承诺的可观察量
TEST(ChronoClock, PrecisionAndEpochBoundaries)
{
  // duration/rep 的宽度与 period 是契约承诺（精度本身不断言）。
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(system_clock::rep)));
  EXPECT_EQ(cxx14::intmax_t(1), system_clock::period::num);
  EXPECT_EQ(cxx14::intmax_t(1000000000), system_clock::period::den);
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock::duration,
                              nanoseconds>::value));

  // 同一采样上，to_time_t 与该库的「秒级截断」换算一致。
  const system_clock::time_point sample = system_clock::now();
  const std::time_t via_api = system_clock::to_time_t(sample);
  const std::time_t via_cast = static_cast<std::time_t>(
    duration_cast<seconds>(sample.time_since_epoch()).count());
  EXPECT_EQ(via_cast, via_api);

  // 不断言绝对时刻：墙钟不早于 epoch，且秒级往返落在 1s 窗口内。
  EXPECT_TRUE(sample >= system_clock::time_point());
  const system_clock::time_point round_trip =
    system_clock::from_time_t(system_clock::to_time_t(sample));
  EXPECT_TRUE(round_trip <= sample + seconds(1));
}

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK

// CONTRACT: chrono:36 —— steady_clock（有条件提供）：类型面、is_steady==true、now() 单调不倒退
// CONTRACT: chrono:38 —— steady_clock::is_steady 同样可 ODR 使用（多 TU 链接）
TEST(ChronoClock, SteadyClockMonotonicAndOdr)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::duration,
                              nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::period,
                              cxx14::nano>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::time_point,
                              time_point<cxx14::chrono::steady_clock,
                                         nanoseconds> >::value));
  EXPECT_TRUE(cxx14::chrono::steady_clock::is_steady);

  // 单调不倒退：连续采样必须非降（epoch 未指定，故只比较差值顺序）。
  bool nondecreasing = true;
  cxx14::chrono::steady_clock::time_point previous =
    cxx14::chrono::steady_clock::now();
  for (int i = 0; i < 100; ++i)
    {
      const cxx14::chrono::steady_clock::time_point current =
        cxx14::chrono::steady_clock::now();
      if (!(current >= previous))
        {
          nondecreasing = false;
          break;
        }
      previous = current;
    }
  EXPECT_TRUE(nondecreasing);

  // ODR：取地址/绑定引用，且在辅助 TU 中指向同一实体。
  const bool *flag = &cxx14::chrono::steady_clock::is_steady;
  EXPECT_TRUE(*flag);
  EXPECT_TRUE((flag == cxx14_test_chrono::steady_clock_steady_address()));
  EXPECT_TRUE(cxx14_test_chrono::steady_clock_steady_value());
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::chrono::steady_clock));
  EXPECT_TRUE((cxx14::is_empty<cxx14::chrono::steady_clock>::value));

  // duration 算术在同一 steady_clock 内自洽（epoch 未指定，不做绝对时刻断言）。
  const cxx14::chrono::steady_clock::time_point a =
    cxx14::chrono::steady_clock::now();
  const nanoseconds zero = a - a;
  EXPECT_EQ(cxx14::int64_t(0), zero.count());
}

#endif
