// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

struct test_clock
{
  typedef ch::milliseconds duration;
};

typedef ch::time_point<test_clock> test_time_point;

struct test_clock_ns
{
  typedef ch::nanoseconds duration;
};

typedef ch::time_point<test_clock_ns> tp_ns;

struct std_test_clock_ns
{
  typedef ::std::chrono::nanoseconds duration;
};

typedef ::std::chrono::time_point<std_test_clock_ns> std_tp_ns;

struct RepThrowDtorSpec
{
  RepThrowDtorSpec() noexcept {}
  RepThrowDtorSpec(const RepThrowDtorSpec&) noexcept {}
  RepThrowDtorSpec& operator=(const RepThrowDtorSpec&) noexcept
  {
    return *this;
  }
  ~RepThrowDtorSpec() noexcept(false) {}
};

typedef ch::duration<RepThrowDtorSpec> DurThrowDtor;
typedef ::std::chrono::duration<RepThrowDtorSpec> StdDurThrowDtor;

TEST(ChronoTraitsCxx14, ConstObjectConstructibility)
{
  EXPECT_TRUE((cxx14::is_default_constructible<const ch::seconds>::value));
  EXPECT_EQ((bool)(cxx14::is_default_constructible<const ch::seconds>::value),
            (bool)(::std::is_default_constructible<const sch::seconds>::value));

  EXPECT_TRUE(
      (cxx14::is_default_constructible<const test_time_point>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_default_constructible<const test_time_point>::value),
      (bool)(::std::is_default_constructible<
            const sch::time_point<sch::system_clock, sch::milliseconds> >::value));
}

TEST(ChronoTraitsCxx14, ConstructionMatrix)
{
  EXPECT_TRUE((cxx14::is_constructible<ch::seconds, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<ch::duration<double>, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<ch::duration<double>, double>::value));
  EXPECT_TRUE((cxx14::is_constructible<ch::seconds, short>::value));
  EXPECT_TRUE((cxx14::is_constructible<tp_ns, ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_constructible<tp_ns, const tp_ns::duration &>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<ch::seconds, int>::value),
            (bool)(::std::is_constructible<sch::seconds, int>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<ch::duration<double>, int>::value),
      (bool)(::std::is_constructible<sch::duration<double>, int>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<ch::duration<double>, double>::value),
      (bool)(::std::is_constructible<sch::duration<double>, double>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<ch::seconds, short>::value),
            (bool)(::std::is_constructible<sch::seconds, short>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<tp_ns, ch::seconds>::value),
            (bool)(::std::is_constructible<std_tp_ns, sch::seconds>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<tp_ns, const tp_ns::duration &>::value),
      (bool)(::std::is_constructible<
            std_tp_ns, const std_tp_ns::duration &>::value));
}

TEST(ChronoTraitsCxx14, TrivialityAndLayout)
{
  EXPECT_TRUE((cxx14::is_trivial<ch::system_clock>::value));
  EXPECT_EQ((bool)(cxx14::is_trivial<ch::system_clock>::value),
            (bool)(::std::is_trivial<sch::system_clock>::value));

  EXPECT_TRUE((cxx14::is_standard_layout<ch::seconds>::value));
  EXPECT_EQ((bool)(cxx14::is_standard_layout<ch::seconds>::value),
            (bool)(::std::is_standard_layout<sch::seconds>::value));

  EXPECT_TRUE((cxx14::is_standard_layout<test_time_point>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_standard_layout<test_time_point>::value),
      (bool)(::std::is_standard_layout<
            sch::time_point<sch::system_clock, sch::milliseconds> >::value));
}

TEST(ChronoTraitsCxx14, SteadyClockNothrowTraits)
{
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::steady_clock>::value));

  EXPECT_EQ(
      (bool)(cxx14::is_nothrow_default_constructible<ch::steady_clock>::value),
      (bool)(::std::is_nothrow_default_constructible<
            sch::steady_clock>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_nothrow_copy_constructible<ch::steady_clock>::value),
      (bool)(::std::is_nothrow_copy_constructible<sch::steady_clock>::value));
  EXPECT_EQ((bool)(cxx14::is_nothrow_destructible<ch::steady_clock>::value),
            (bool)(::std::is_nothrow_destructible<sch::steady_clock>::value));
}

TEST(ChronoTraitsCxx14, ThrowingDestructorRepIsHonest)
{
  EXPECT_FALSE(
      (cxx14::is_nothrow_copy_constructible<DurThrowDtor>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_nothrow_copy_constructible<DurThrowDtor>::value),
      (bool)(::std::is_nothrow_copy_constructible<StdDurThrowDtor>::value));
}

}
