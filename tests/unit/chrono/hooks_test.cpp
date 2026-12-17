// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 配置/宏契约单元测试：docs/test-contract/chrono.md 的 A/B 行 #40、#41。
//
// 契约 #40：POSIX 文档化钩子 CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 定义后
//           聚合头必须可编译，能力宏自洽（无单调源不假实现；非 POSIX 平台钩子无效）。
// 契约 #41：include 前后用户自定义宏状态不变（push_macro/pop_macro）。
//
// 平台边界（本 TU 只锁可移植子集，契约 A/B/C/D 与计数不改）：
//   #41 的「关键字宏」形态（用户 `#define constexpr const` / `#define noexcept
//   throw()`）依赖「宿主 STL 头先于宏 include」的包含顺序：MSVC 标准头
//   <xkeycheck.h> 直接 #error 拒绝宏化关键字，libstdc++/libc++ 的头集合不同 →
//   跨编译器不可移植。本 TU 只锁可移植子集：普通用户宏在 include 前后逐字保留、
//   字符串化稳定、语义仍可用（关键字宏形态属平台边界，由契约文档登记）。
//
// 本 TU 刻意在 include 聚合头之前定义钩子宏（模拟用户 TU）；钩子宏是 chrono
// 契约的一部分，与用户宏的 include 前后快照一起锁定 push/pop 纪律。

#include <gtest/gtest.h>

#include <ctime>

#define CXX14_TEST_STRINGIZE_RAW(x) #x
#define CXX14_TEST_STRINGIZE(x) CXX14_TEST_STRINGIZE_RAW(x)

// 用户文档化钩子（平台层在非 POSIX 平台忽略它，不会造成平台分支）。
#define CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 1

// 契约 #41 的可移植用户宏（普通名字；不宏化关键字）。
#define CXX14_TEST_CHRONO_USER_VALUE 41
#define CXX14_TEST_CHRONO_USER_FUNCTION(x) ((x) + 1)

namespace
{

const char *const user_value_before =
  CXX14_TEST_STRINGIZE(CXX14_TEST_CHRONO_USER_VALUE);
const char *const user_function_before =
  CXX14_TEST_STRINGIZE(CXX14_TEST_CHRONO_USER_FUNCTION(41));

} // namespace

#include <cxx14/chrono/chrono.hpp>

namespace
{

const char *const user_value_after =
  CXX14_TEST_STRINGIZE(CXX14_TEST_CHRONO_USER_VALUE);
const char *const user_function_after =
  CXX14_TEST_STRINGIZE(CXX14_TEST_CHRONO_USER_FUNCTION(41));

} // namespace

// CONTRACT: chrono:40 —— 文档化钩子：定义后聚合头可编译，能力宏自洽且不破坏墙钟 API
TEST(ChronoHooks, ForceGettimeofdayHeaderCompilesAndCapabilitiesStayHonest)
{
  EXPECT_TRUE(CXX14_CHRONO_HAS_STEADY_CLOCK == 0
              || CXX14_CHRONO_HAS_STEADY_CLOCK == 1);

  // steady_clock 的存在性必须与「有单调时钟源」一致（不允许拿墙钟冒充单调时钟）。
  // 非 POSIX 平台（MSVC/Windows）上该钩子无效、单调源照常可用，故不断言归零：
  // 契约 #40 的「能力宏归零」只在 POSIX 生效（平台边界，不做跨平台断言）。
  // 用局部 bool 承接（不用 EXPECT_EQ(常量 != 0, ...)：gtest 1.8 C++98 的
  // 空指针字面量探测会对常量 bool false 触发 -Wconversion-null）。
  const bool has_steady = (CXX14_CHRONO_HAS_STEADY_CLOCK != 0);
  const bool has_monotonic = (CXX14_CHRONO_HAS_MONOTONIC_CLOCK != 0);
  EXPECT_EQ(has_steady, has_monotonic);

  // 钩子不影响 system_clock 的可观察行为：类型面与秒级往返仍正常。
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::system_clock::duration,
                              cxx14::chrono::nanoseconds>::value));
  const cxx14::chrono::system_clock::time_point sample =
    cxx14::chrono::system_clock::now();
  const std::time_t as_time_t = cxx14::chrono::system_clock::to_time_t(sample);
  EXPECT_EQ(as_time_t,
            cxx14::chrono::system_clock::to_time_t(
              cxx14::chrono::system_clock::from_time_t(as_time_t)));
  EXPECT_EQ(static_cast<std::time_t>(0),
            cxx14::chrono::system_clock::to_time_t(
              cxx14::chrono::system_clock::time_point()));
}

// CONTRACT: chrono:41 —— 用户宏在 include 后按用户定义继续生效（可移植子集）
TEST(ChronoHooks, UserMacrosPreservedAcrossInclude)
{
  EXPECT_STREQ(user_value_before, user_value_after);
  EXPECT_STREQ(user_function_before, user_function_after);

  // 防真空：快照必须是宏展开结果，而不是宏名拼写本身。
  EXPECT_STRNE("CXX14_TEST_CHRONO_USER_VALUE", user_value_after);
  EXPECT_STRNE("CXX14_TEST_CHRONO_USER_FUNCTION(41)", user_function_after);

  // 若宏被库头无条件 #undef（或残留成库自己的空宏），下面两行都无法体现用户语义。
  EXPECT_EQ(41, CXX14_TEST_CHRONO_USER_VALUE);
  EXPECT_EQ(42, CXX14_TEST_CHRONO_USER_FUNCTION(41));

  // 同时验证库类型在用户宏生效的环境下仍正常可用。
  const cxx14::chrono::milliseconds duration(1500);
  EXPECT_EQ(cxx14::int64_t(1500), duration.count());
  EXPECT_EQ(cxx14::int64_t(1),
            cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
              duration).count());
}
