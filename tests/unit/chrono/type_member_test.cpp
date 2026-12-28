// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

namespace ch = cxx14::chrono;

struct test_clock
{
  typedef ch::milliseconds duration;
};

typedef ch::time_point<test_clock> test_time_point;

TEST(ChronoTypeMemberCxx98, DefaultTemplateArguments)
{
  EXPECT_TRUE((cxx14::is_same<ch::duration<cxx14::int64_t>,
                              ch::duration<cxx14::int64_t, cxx14::ratio<1> > >::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>,
                              ch::time_point<ch::system_clock,
                                             ch::system_clock::duration> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<test_clock>,
                              ch::time_point<test_clock,
                                             test_clock::duration> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock,
                              ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<1>,
                              cxx14::ratio<1, 1> >::value));
}

TEST(ChronoTypeMemberCxx98, RatioMembersAndArithmetic)
{
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio<2, 4>::num));
  EXPECT_EQ(2, static_cast<int>(cxx14::ratio<2, 4>::den));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<2, 4>::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio<1, 1000>::num));
  EXPECT_EQ(1000, static_cast<int>(cxx14::ratio<1, 1000>::den));

  EXPECT_EQ(5, static_cast<int>(cxx14::ratio_add<cxx14::ratio<1, 2>,
                                                 cxx14::ratio<1, 3> >::num));
  EXPECT_EQ(6, static_cast<int>(cxx14::ratio_add<cxx14::ratio<1, 2>,
                                                 cxx14::ratio<1, 3> >::den));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_add<cxx14::ratio<1, 2>,
                                cxx14::ratio<1, 3> >::type,
               cxx14::ratio<5, 6> >::value));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio_subtract<cxx14::ratio<3, 4>,
                                                      cxx14::ratio<1, 4> >::num));
  EXPECT_EQ(2, static_cast<int>(cxx14::ratio_subtract<cxx14::ratio<3, 4>,
                                                      cxx14::ratio<1, 4> >::den));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                                      cxx14::ratio<3, 2> >::num));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                                      cxx14::ratio<3, 2> >::den));
  EXPECT_EQ(2, static_cast<int>(cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                                    cxx14::ratio<1, 4> >::num));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                                    cxx14::ratio<1, 4> >::den));

  EXPECT_TRUE((cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                  cxx14::ratio<2, 4> >::value));
  EXPECT_FALSE((cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                   cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<1, 3>,
                                 cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::ratio_greater<cxx14::ratio<1, 2>,
                                    cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_less_equal<cxx14::ratio<1, 3>,
                                       cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::ratio_greater_equal<cxx14::ratio<1, 2>,
                                          cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
                                      cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                  cxx14::ratio<2, 4> >::type,
               cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                  cxx14::ratio<1, 3> >::type,
               cxx14::false_type>::value));
}

TEST(ChronoTypeMemberCxx98, DurationTimePointMembers)
{
  EXPECT_TRUE((cxx14::is_same<ch::duration<cxx14::int64_t>::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::duration<cxx14::int64_t>::period,
                              cxx14::ratio<1> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::seconds::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::seconds::period,
                              cxx14::ratio<1> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::duration<int>::rep, int>::value));
  EXPECT_TRUE((cxx14::is_same<ch::duration<double>::rep, double>::value));

  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::clock,
                              ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::duration,
                              ch::system_clock::duration>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::period,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<
               ch::time_point<ch::steady_clock, ch::milliseconds>::duration,
               ch::milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::steady_clock,
                                             ch::milliseconds>::clock,
                              ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::clock, test_clock>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::duration,
                              ch::milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::period,
                              cxx14::ratio<1, 1000> >::value));
}

TEST(ChronoTypeMemberCxx98, ClockMembersAndSteadyConstants)
{
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::period,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::time_point,
                              ch::time_point<ch::system_clock> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::steady_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::steady_clock::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::steady_clock::time_point,
                              ch::time_point<ch::steady_clock> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock::time_point,
                              ch::time_point<ch::high_resolution_clock> >::value));

  EXPECT_FALSE((ch::system_clock::is_steady));
  EXPECT_TRUE((ch::steady_clock::is_steady));
  EXPECT_FALSE((ch::high_resolution_clock::is_steady));
}

TEST(ChronoTypeMemberCxx98, HelperTraitsAndLayout)
{
  EXPECT_FALSE((ch::treat_as_floating_point<int>::value));
  EXPECT_TRUE((ch::treat_as_floating_point<double>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::false_type,
                                 ch::treat_as_floating_point<int> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::true_type,
                                 ch::treat_as_floating_point<double> >::value));

  EXPECT_EQ(0, ch::duration_values<int>::zero());
  EXPECT_EQ(-2147483647 - 1, ch::duration_values<int>::min());
  EXPECT_GT(ch::duration_values<int>::max(), 0);
  EXPECT_EQ(0.0, ch::duration_values<double>::zero());
  EXPECT_LT(ch::duration_values<double>::min(), 0.0);
  EXPECT_GT(ch::duration_values<double>::max(), 0.0);
  EXPECT_TRUE((ch::duration_values<double>::min() ==
               -ch::duration_values<double>::max()));
  EXPECT_EQ(0, ch::duration_values<cxx14::int64_t>::zero());
  EXPECT_GT(ch::duration_values<cxx14::int64_t>::max(), 0);

  EXPECT_TRUE((cxx14::is_empty<cxx14::ratio<1, 1000> >::value));
  EXPECT_TRUE((cxx14::is_empty<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<ch::steady_clock>::value));
  EXPECT_EQ(1, static_cast<int>(sizeof(cxx14::ratio<1, 1000>)));
  EXPECT_EQ(1, static_cast<int>(sizeof(ch::system_clock)));
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(ch::seconds));
  EXPECT_EQ(sizeof(ch::system_clock::duration),
            sizeof(ch::time_point<ch::system_clock>));
}

}
