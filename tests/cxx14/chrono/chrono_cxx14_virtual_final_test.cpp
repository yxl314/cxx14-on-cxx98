// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

struct user_poly_base
{
  virtual ~user_poly_base() { }
  virtual int value() const { return 0; }
};

struct user_poly_derived final : user_poly_base
{
  ~user_poly_derived() override { }
  int value() const override { return 7; }
};

struct user_plain_final final
{
  int data;
};

constexpr int user_constexpr_value()
{
  return 42;
}

void user_noexcept_fn() noexcept { }

struct derived_duration : ch::duration<int>
{
  derived_duration() : ch::duration<int>(7) { }
};

struct derived_time_point : ch::time_point<ch::system_clock, ch::seconds>
{
  derived_time_point() : ch::time_point<ch::system_clock, ch::seconds>(ch::seconds(3)) { }
};

struct derived_ratio : cxx14::ratio<1, 3>
{
};

struct derived_system_clock : ch::system_clock
{
};

struct derived_steady_clock : ch::steady_clock
{
};

TEST(ChronoVirtualFinalCxx14, PublicTypesRemainDerivableAndAccessible)
{
  derived_duration dd;
  EXPECT_EQ(dd.count(), 7);
  derived_time_point dt;
  EXPECT_EQ(dt.time_since_epoch().count(), 3);
  EXPECT_EQ(derived_ratio::num, 1);
  EXPECT_EQ(derived_ratio::den, 3);
  EXPECT_FALSE(derived_system_clock::is_steady);
  EXPECT_TRUE(derived_steady_clock::is_steady);

  ch::seconds s(5);
  EXPECT_EQ(s.count(), 5);
  ch::time_point<ch::system_clock, ch::seconds> tp(ch::seconds(2));
  EXPECT_EQ(tp.time_since_epoch().count(), 2);
  EXPECT_EQ((cxx14::ratio<6, 8>::num), 3);
  EXPECT_EQ((cxx14::ratio<6, 8>::den), 4);
  EXPECT_FALSE(ch::system_clock::is_steady);
  EXPECT_TRUE(ch::steady_clock::is_steady);
}

TEST(ChronoVirtualFinalCxx14, UserOverrideAndFinalWorkAfterInclude)
{
  user_poly_derived derived;
  user_poly_base *base = &derived;
  EXPECT_EQ(base->value(), 7);
user_plain_final plain;
  plain.data = 11;
  EXPECT_EQ(plain.data, 11);

  user_noexcept_fn();
  EXPECT_EQ(user_constexpr_value(), 42);
}

}
