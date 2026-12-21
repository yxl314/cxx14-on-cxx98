// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · C++14 标准模式 steady_clock 契约测试（契约行 39：默认能力档）。
// steady_clock 默认提供：无条件断言类型面、is_steady、单调不倒退、now() 的
// noexcept（标准强制项）并与 ::std::chrono 严格对拍；不做任何能力/平台分档。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

typedef ch::steady_clock clock_type;
typedef sch::steady_clock std_clock_type;

} // namespace

// CONTRACT: chrono:39
TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)
{
  // 契约行 39：steady_clock 默认可用且 is_steady == true。
  EXPECT_TRUE(clock_type::is_steady);
  EXPECT_EQ((bool)(clock_type::is_steady), (bool)(std_clock_type::is_steady));

  // 类型面：duration/rep/period 与标准一致（均为纳秒、64 位、1/1e9）。
  EXPECT_TRUE((::std::is_same<clock_type::duration, ch::nanoseconds>::value));
  EXPECT_TRUE((::std::is_same<clock_type::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((::std::is_same<clock_type::period, cxx14::nano>::value));
  EXPECT_TRUE(
      (::std::is_same<std_clock_type::duration, sch::nanoseconds>::value));
  EXPECT_TRUE((::std::is_same<clock_type::rep, std_clock_type::rep>::value));
  EXPECT_EQ(clock_type::period::num, std_clock_type::period::num);
  EXPECT_EQ(clock_type::period::den, std_clock_type::period::den);
  EXPECT_EQ(sizeof(clock_type::time_point),
            sizeof(std_clock_type::time_point));

  // 标准强制项：steady_clock::now() 为 noexcept，与 std 对拍。
  EXPECT_TRUE(noexcept(clock_type::now()));
  EXPECT_TRUE(noexcept(std_clock_type::now()));
  EXPECT_EQ(noexcept(clock_type::now()), noexcept(std_clock_type::now()));

  // now() 两次采样非递减（契约行 39 单调性）。
  bool nondecreasing = true;
  clock_type::time_point previous = clock_type::now();
  for (int i = 0; i < 100; ++i)
    {
      const clock_type::time_point current = clock_type::now();
      if (!(current >= previous))
        {
          nondecreasing = false;
          break;
        }
      previous = current;
    }
  EXPECT_TRUE(nondecreasing);

  // time_point/duration 运算与 std::chrono 对拍（C++14 模式严格对拍）。
  const clock_type::time_point a = clock_type::now();
  const clock_type::time_point b = a + ch::milliseconds(5);
  EXPECT_TRUE(b == a + ch::milliseconds(5));
  EXPECT_TRUE(b >= a);
  EXPECT_EQ(5000000, ch::duration_cast<ch::nanoseconds>(b - a).count());
  EXPECT_EQ(0, ch::duration_cast<ch::seconds>(a - a).count());
  const ch::milliseconds ms = ch::duration_cast<ch::milliseconds>(b - a);
  EXPECT_EQ(5, ms.count());

  const std_clock_type::time_point sa = std_clock_type::now();
  const std_clock_type::time_point sb = sa + sch::milliseconds(5);
  EXPECT_TRUE(sb == sa + sch::milliseconds(5));
  EXPECT_TRUE(sb >= sa);
  EXPECT_EQ(5000000,
            sch::duration_cast<sch::nanoseconds>(sb - sa).count());
  EXPECT_EQ(0, sch::duration_cast<sch::seconds>(sa - sa).count());
  EXPECT_EQ(5, sch::duration_cast<sch::milliseconds>(sb - sa).count());

  // 跨时钟运算被禁止：steady_clock 的 time_point 不能与 system_clock 的混用。
  EXPECT_FALSE(
      (cxx14::is_constructible<clock_type::time_point,
                               ch::system_clock::time_point>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<clock_type::time_point,
                                     ch::system_clock::time_point>::value),
      (bool)(::std::is_constructible<std_clock_type::time_point,
                                     sch::system_clock::time_point>::value));
}

namespace
{

// 同一 static const 成员跨 TU 可 ODR 使用：本翻译单元内取地址/绑定引用可用。
const bool *steady_flag_address()
{
  return &clock_type::is_steady;
}

} // namespace

TEST(ChronoSteadyContract, SteadyFlagIsOdrUsable)
{
  const bool *flag = steady_flag_address();
  EXPECT_TRUE(*flag);
  EXPECT_TRUE(flag == &clock_type::is_steady);
}
