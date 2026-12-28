// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace cxx14_test_chrono_link
{
const cxx14::intmax_t* ratio_num_address_from_other_tu();
const cxx14::intmax_t* ratio_den_address_from_other_tu();
const cxx14::intmax_t* ratio_add_num_address_from_other_tu();
const cxx14::intmax_t* ratio_multiply_den_address_from_other_tu();
const cxx14::intmax_t* ratio_divide_num_address_from_other_tu();
const cxx14::intmax_t* ratio_subtract_den_address_from_other_tu();
const bool* system_is_steady_address_from_other_tu();
const bool* steady_is_steady_address_from_other_tu();
cxx14::chrono::system_clock::time_point system_now_from_other_tu();
cxx14::chrono::steady_clock::time_point steady_now_from_other_tu();
long long system_roundtrip_time_from_other_tu(long long seconds);
cxx14::chrono::nanoseconds duration_cast_from_other_tu(cxx14::chrono::seconds s);
cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::milliseconds>
time_point_cast_from_other_tu(cxx14::chrono::seconds s);
}

namespace
{
namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;
typedef ch::system_clock sys_clock;
typedef ch::steady_clock steady_clock_type;
typedef ch::milliseconds ms;
typedef ch::seconds sec;
typedef ch::time_point<sys_clock, ms> sys_tp_ms;
typedef ch::time_point<sys_clock, sec> sys_tp_s;
typedef ch::time_point<steady_clock_type, ms> steady_tp_ms;
typedef cxx14::ratio<1, 2> r_half;
typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > r_add;
typedef cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> > r_mul;
typedef cxx14::ratio_divide<cxx14::ratio<1, 2>, cxx14::ratio<3, 4> > r_div;
typedef cxx14::ratio_subtract<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > r_sub;
}

TEST(ChronoLinkOdr, RatioStaticMembersAreOdrUsableAcrossTus)
{
  const cxx14::intmax_t* half_num = &r_half::num;
  const cxx14::intmax_t* half_den = &r_half::den;
  const cxx14::intmax_t* add_num = &r_add::num;
  const cxx14::intmax_t* mul_den = &r_mul::den;
  const cxx14::intmax_t* div_num = &r_div::num;
  const cxx14::intmax_t* sub_den = &r_sub::den;

  EXPECT_EQ(1, *half_num);
  EXPECT_EQ(2, *half_den);
  EXPECT_EQ(1, *add_num);
  EXPECT_EQ(2, *mul_den);
  EXPECT_EQ(2, *div_num);
  EXPECT_EQ(6, *sub_den);

  EXPECT_EQ(half_num, cxx14_test_chrono_link::ratio_num_address_from_other_tu());
  EXPECT_EQ(half_den, cxx14_test_chrono_link::ratio_den_address_from_other_tu());
  EXPECT_EQ(add_num, cxx14_test_chrono_link::ratio_add_num_address_from_other_tu());
  EXPECT_EQ(mul_den, cxx14_test_chrono_link::ratio_multiply_den_address_from_other_tu());
  EXPECT_EQ(div_num, cxx14_test_chrono_link::ratio_divide_num_address_from_other_tu());
  EXPECT_EQ(sub_den, cxx14_test_chrono_link::ratio_subtract_den_address_from_other_tu());

  EXPECT_TRUE((::std::is_same<r_add::type, r_half>::value));
  EXPECT_TRUE((::std::is_same<r_mul::type, r_half>::value));
  EXPECT_TRUE((::std::is_same<r_div::type, cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((::std::is_same<r_sub::type, cxx14::ratio<1, 6> >::value));
}

TEST(ChronoLinkOdr, ClockIsSteadyAndNowLinkAcrossTus)
{
  const bool* sys_flag = &sys_clock::is_steady;
  const bool* steady_flag = &steady_clock_type::is_steady;
  EXPECT_FALSE(*sys_flag);
  EXPECT_TRUE(*steady_flag);
  EXPECT_EQ(sys_flag,
            cxx14_test_chrono_link::system_is_steady_address_from_other_tu());
  EXPECT_EQ(steady_flag,
            cxx14_test_chrono_link::steady_is_steady_address_from_other_tu());

  EXPECT_TRUE((::std::is_same<ch::high_resolution_clock, sys_clock>::value));

  const sys_clock::time_point other_sys_now =
      cxx14_test_chrono_link::system_now_from_other_tu();
  const sys_clock::time_point local_sys_now = sys_clock::now();
  EXPECT_TRUE((::std::is_same<sys_clock::time_point,
                              ::std::decay<decltype(other_sys_now)>::type>::value));
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(other_sys_now)), 0LL);
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(local_sys_now)), 0LL);
  EXPECT_EQ(1234567890LL,
            cxx14_test_chrono_link::system_roundtrip_time_from_other_tu(1234567890LL));

  const steady_clock_type::time_point before = steady_clock_type::now();
  const steady_clock_type::time_point other_steady =
      cxx14_test_chrono_link::steady_now_from_other_tu();
  const steady_clock_type::time_point after = steady_clock_type::now();
  EXPECT_TRUE(before <= other_steady);
  EXPECT_TRUE(other_steady <= after);

  EXPECT_EQ(3000000000LL,
            cxx14_test_chrono_link::duration_cast_from_other_tu(sec(3)).count());
  const sys_tp_ms cast_tp =
      cxx14_test_chrono_link::time_point_cast_from_other_tu(sec(3));
  EXPECT_EQ(3000, cast_tp.time_since_epoch().count());

  sys_clock::time_point (*now_fn)() = &sys_clock::now;
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(now_fn())), 0LL);
}

TEST(ChronoLinkOdr, ConstructorConstraintMatrixMatchesGcc64AndStandard)
{
  EXPECT_TRUE((::std::is_constructible<ch::duration<int>, int>::value));
  EXPECT_TRUE((::std::is_constructible<sch::duration<int>, int>::value));
  EXPECT_FALSE((::std::is_convertible<int, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_convertible<int, sch::duration<int> >::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, double>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, double>::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<double>, int>::value));
  EXPECT_FALSE((::std::is_convertible<int, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_convertible<int, sch::duration<double> >::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<int>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, sch::duration<double> >::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<double>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_convertible<ch::duration<double>, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_convertible<sch::duration<double>, sch::duration<int> >::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<long long>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<long long> >::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, sch::milliseconds>::value));
  EXPECT_TRUE((::std::is_constructible<ms, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ms>::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, int, int>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, int, int>::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, int, long>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, int, long>::value));

  EXPECT_TRUE((::std::is_constructible<sys_tp_ms, ms>::value));
  EXPECT_FALSE((::std::is_convertible<ms, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_convertible<sch::milliseconds,
                                       sch::time_point<sch::system_clock,
                                                       sch::milliseconds> >::value));
  EXPECT_TRUE((::std::is_constructible<sys_tp_ms, sys_tp_s>::value));
  EXPECT_TRUE((::std::is_convertible<sys_tp_s, sys_tp_ms>::value));
  EXPECT_TRUE((::std::is_convertible<sch::time_point<sch::system_clock, sch::seconds>,
                                     sch::time_point<sch::system_clock,
                                                     sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_s, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::system_clock, sch::seconds>,
                                        sch::time_point<sch::system_clock,
                                                        sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_convertible<sys_tp_ms, sys_tp_s>::value));
  EXPECT_FALSE((::std::is_constructible<steady_tp_ms, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::steady_clock,
                                                       sch::milliseconds>,
                                        sch::time_point<sch::system_clock,
                                                        sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_ms, steady_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_ms, sys_tp_s, int>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::system_clock,
                                                       sch::milliseconds>,
                                        sch::time_point<sch::system_clock, sch::seconds>,
                                        int>::value));

  const ch::duration<int> d_tag(1, {});
  EXPECT_EQ(1, d_tag.count());
  const ch::duration<int> d_tag_third(2, {}, 0);
  EXPECT_EQ(2, d_tag_third.count());
  const sys_tp_ms tp_tag(sys_tp_s(sec(1)), {});
  EXPECT_EQ(1000, tp_tag.time_since_epoch().count());
  const sys_tp_ms tp_tag_third(sys_tp_s(sec(2)), {}, 0);
  EXPECT_EQ(2000, tp_tag_third.time_since_epoch().count());
}

TEST(ChronoLinkOdr, QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope)
{
  EXPECT_TRUE(cxx14::chrono::operator==(sec(1), ms(1000)));
  EXPECT_FALSE(cxx14::chrono::operator!=(sec(1), ms(1000)));
  EXPECT_TRUE(cxx14::chrono::operator<(sec(1), ms(1001)));
  EXPECT_TRUE(cxx14::chrono::operator<=(sec(1), ms(1000)));
  EXPECT_TRUE(cxx14::chrono::operator>(ms(1001), sec(1)));
  EXPECT_TRUE(cxx14::chrono::operator>=(ms(1000), sec(1)));
  EXPECT_EQ(1500, cxx14::chrono::operator+(sec(1), ms(500)).count());
  EXPECT_EQ(500, cxx14::chrono::operator-(sec(1), ms(500)).count());
  EXPECT_EQ(3, cxx14::chrono::operator*(sec(1), 3).count());
  EXPECT_EQ(3, cxx14::chrono::operator*(3, sec(1)).count());

  EXPECT_TRUE(cxx14::chrono::operator==(sys_tp_s(sec(1)), sys_tp_ms(ms(1000))));
  EXPECT_EQ(1500,
            cxx14::chrono::operator+(sys_tp_s(sec(1)), ms(500))
                .time_since_epoch()
                .count());
  EXPECT_EQ(500,
            cxx14::chrono::operator-(sys_tp_s(sec(1)), ms(500))
                .time_since_epoch()
                .count());
  EXPECT_EQ(1,
            cxx14::chrono::operator-(sys_tp_s(sec(2)), sys_tp_s(sec(1))).count());

  EXPECT_EQ(1000, cxx14::chrono::duration_cast<ms>(sec(1)).count());
  EXPECT_EQ(1000,
            cxx14::chrono::time_point_cast<ms>(sys_tp_s(sec(1)))
                .time_since_epoch()
                .count());

  EXPECT_EQ(1, (cxx14::ratio<1, 2>::num));
  EXPECT_EQ(2, (cxx14::ratio<1, 2>::den));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
                                               cxx14::ratio<1, 6> >::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                                    cxx14::ratio<3, 4> >::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                                  cxx14::ratio<3, 4> >::type,
                              cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                                    cxx14::ratio<1, 3> >::type,
                              cxx14::ratio<1, 6> >::value));
}
