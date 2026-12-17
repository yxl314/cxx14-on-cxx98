// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/common_type 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #42–#44。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>。
// 2 元特化与 3~8 元逐级递归必须等价（多实参 common_type 的 C++14 定义），
// 且 duration 的公共 rep/period 不得被通用 3~8 元形态绕过（历史截断回归面）。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::time_point;

// common_type 只要求 Clock 有 duration；这里给最小 Clock。
struct common_type_clock
{
  typedef seconds duration;
};

} // namespace

// CONTRACT: chrono:42 —— common_type<duration,duration>：duration<公共 rep, 公共 period>
TEST(ChronoCommonType, DurationBinary)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<seconds,
                                                 milliseconds>::type,
                              milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<milliseconds,
                                                 seconds>::type,
                              milliseconds>::value));

  // 同 rep、周期 1/3 与 1/6 → 1/6（公共 period 取最小公分母）。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<1, 3> >,
                                    duration<int, cxx14::ratio<1, 6> > >::type,
                 duration<int, cxx14::ratio<1, 6> > >::value));

  // rep 公共类型：int 与 double → double，period 仍为共同最小单位。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::milli>,
                                    duration<double, cxx14::ratio<1> > >::type,
                 duration<double, cxx14::milli> >::value));

  // 窄 rep 的 common_type 不做整型提升（decay<Rep>）。
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<short>,
                                                 duration<short> >::type,
                              duration<short> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<int>,
                                                 duration<cxx14::int64_t> >::type,
                              duration<cxx14::int64_t> >::value));

  // 分数周期：gcd(num) 与分母的 lcm 组合。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<2, 3> >,
                                    duration<int, cxx14::ratio<3, 5> > >::type,
                 duration<int, cxx14::ratio<1, 15> > >::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<2, 3> >,
                                    duration<int, cxx14::ratio<3, 2> > >::type,
                 duration<int, cxx14::ratio<1, 6> > >::value));

  // 公共类型可用于无损失转换并保持精度。
  const cxx14::common_type<seconds, milliseconds>::type converted(seconds(1));
  EXPECT_EQ(cxx14::int64_t(1000), converted.count());
}

// CONTRACT: chrono:43 —— common_type<time_point<C,D1>,time_point<C,D2>> = time_point<C,公共 duration>
TEST(ChronoCommonType, TimePointBinary)
{
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<time_point<common_type_clock, seconds>,
                                    time_point<common_type_clock,
                                               milliseconds> >::type,
                 time_point<common_type_clock, milliseconds> >::value));

  // rep 提升：int → double，period 取共同最小单位。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<
                   time_point<common_type_clock,
                              duration<int, cxx14::milli> >,
                   time_point<common_type_clock,
                              duration<double, cxx14::ratio<1> > > >::type,
                 time_point<common_type_clock,
                            duration<double, cxx14::milli> > >::value));

  // 公共 time_point 可用于无损失转换。
  const cxx14::common_type<time_point<common_type_clock, seconds>,
                           time_point<common_type_clock, milliseconds> >::type
    converted(time_point<common_type_clock, seconds>(seconds(2)));
  EXPECT_EQ(cxx14::int64_t(2000), converted.time_since_epoch().count());
}

// CONTRACT: chrono:44 —— 3~8 元 common_type：逐元递归等价、不得截断、time_point 同样成立
TEST(ChronoCommonType, DurationTernaryToOctal)
{
  // 3 元：秒/毫秒/微秒 → 微秒。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds,
                                    microseconds>::type,
                 microseconds>::value));

  // 4~8 元：公共 period 取全体最小单位（纳秒是全部输入的公倍数）。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, milliseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds,
                                    duration<cxx14::int64_t,
                                             cxx14::deci> >::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds,
                                    duration<cxx14::int64_t, cxx14::deci>,
                                    duration<cxx14::int64_t,
                                             cxx14::centi> >::type,
                 nanoseconds>::value));

  // 逐元递归等价：common_type<T1,T2,T3> == common_type<common_type<T1,T2>::type,T3>。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds>::type,
                 cxx14::common_type<
                   cxx14::common_type<seconds, milliseconds>::type,
                   microseconds>::type>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds>::type,
                 cxx14::common_type<
                   cxx14::common_type<seconds, milliseconds,
                                      microseconds>::type,
                   nanoseconds>::type>::value));

  // 3 元 narrow rep 不提升。
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<short>, duration<short>,
                                    duration<short> >::type,
                 duration<short> >::value));

  // 不得截断（历史回归面）：3 元公共类型把 1e6 秒表示为 3e9 个 1/3000 秒单位。
  typedef cxx14::common_type<seconds,
                             duration<cxx14::int64_t, cxx14::ratio<1, 3000> >,
                             duration<cxx14::int64_t,
                                      cxx14::ratio<1, 3000> > >::type
    three_way_type;
  const three_way_type three_way(seconds(1000000));
  EXPECT_EQ(cxx14::int64_t(3) * 1000000000, three_way.count());
}

// CONTRACT: chrono:44 —— 3~8 元 time_point 形态：公共 duration 逐元递归
TEST(ChronoCommonType, TimePointTernaryToOctal)
{
  typedef time_point<common_type_clock, seconds> clock_seconds;
  typedef time_point<common_type_clock, milliseconds> clock_millis;
  typedef time_point<common_type_clock, microseconds> clock_micros;
  typedef time_point<common_type_clock, nanoseconds> clock_nanos;
  typedef time_point<common_type_clock,
                     duration<cxx14::int64_t, cxx14::deci> > clock_deci;
  typedef time_point<common_type_clock,
                     duration<cxx14::int64_t, cxx14::centi> > clock_centi;

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis,
                                    clock_micros>::type,
                 clock_micros>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_millis>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds,
                                    clock_millis>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds, clock_millis,
                                    clock_deci>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds, clock_millis,
                                    clock_deci, clock_centi>::type,
                 clock_nanos>::value));
}
