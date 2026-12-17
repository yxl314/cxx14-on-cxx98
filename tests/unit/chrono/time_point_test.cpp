// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/time_point 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #26–#34。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>。
// 用测试内定义的两个满足 "Clock 需有 duration" 的假时钟，避免依赖真实时钟的可观察值。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

// 仅提供 duration 的最小 Clock：验证 time_point<Clock,Dur> 对 Clock 的全部要求。
struct test_clock
{
  typedef milliseconds duration;
};

struct other_clock
{
  typedef seconds duration;
};

} // namespace

// CONTRACT: chrono:26 —— time_point<Clock,Dur>：clock/duration/rep/period 类型别名精确
TEST(ChronoTimePoint, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::clock,
                              test_clock>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::duration,
                              milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::duration,
                              test_clock::duration>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::period,
                              cxx14::milli>::value));

  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::duration,
                              seconds>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::period,
                              cxx14::ratio<1> >::value));
}

// CONTRACT: chrono:27 —— 默认构造 = duration::zero()（epoch）；duration 构造必须 explicit
TEST(ChronoTimePoint, ConstructAndObserve)
{
  const time_point<test_clock> epoch;
  EXPECT_EQ(cxx14::int64_t(0), epoch.time_since_epoch().count());

  const time_point<test_clock> from_duration(milliseconds(5));
  EXPECT_EQ(cxx14::int64_t(5), from_duration.time_since_epoch().count());

  EXPECT_FALSE((cxx14::is_convertible<milliseconds,
                                      time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::int64_t,
                                      time_point<test_clock> >::value));

  // 同 clock、duration 可隐式转换时允许转换构造。
  const time_point<test_clock, seconds> seconds_point(seconds(2));
  const time_point<test_clock> milli_point(seconds_point);
  EXPECT_EQ(cxx14::int64_t(2000), milli_point.time_since_epoch().count());
}

// CONTRACT: chrono:28 —— 转换构造仅当 is_convertible<Dur2,Dur>；跨 clock / 有损方向不参与
TEST(ChronoTimePoint, ConvertingConstruction)
{
  EXPECT_TRUE((cxx14::is_convertible<time_point<test_clock, seconds>,
                                     time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<time_point<test_clock>,
                                      time_point<test_clock, seconds> >::value));

  // 跨 clock：不存在这样的转换。
  EXPECT_FALSE((cxx14::is_convertible<time_point<other_clock, seconds>,
                                      time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<time_point<test_clock, seconds>,
                                      time_point<other_clock, seconds> >::value));

  // 浮点 duration 目标：可隐式转换。
  EXPECT_TRUE((cxx14::is_convertible<time_point<test_clock, milliseconds>,
                                     time_point<test_clock,
                                                duration<double> > >::value));
}

// CONTRACT: chrono:29 —— time_since_epoch() 精确返回 duration
TEST(ChronoTimePoint, TimeSinceEpoch)
{
  const time_point<test_clock> point(milliseconds(7));

  // 绑定 const 引用：若返回类型不是 duration（例如 rep），此处无法编译。
  const milliseconds &elapsed = point.time_since_epoch();
  EXPECT_EQ(cxx14::int64_t(7), elapsed.count());
  EXPECT_EQ(cxx14::int64_t(7), point.time_since_epoch().count());

  const time_point<test_clock, seconds> seconds_point(seconds(-3));
  const seconds &seconds_elapsed = seconds_point.time_since_epoch();
  EXPECT_EQ(cxx14::int64_t(-3), seconds_elapsed.count());
}

// CONTRACT: chrono:30 —— 成员 operator+=/-= 就地加减并返回 *this
TEST(ChronoTimePoint, MemberArithmetic)
{
  time_point<test_clock> point(milliseconds(100));

  time_point<test_clock> &after_add = (point += milliseconds(50));
  EXPECT_TRUE((&point == &after_add));
  EXPECT_EQ(cxx14::int64_t(150), point.time_since_epoch().count());

  time_point<test_clock> &after_sub = (point -= milliseconds(30));
  EXPECT_TRUE((&point == &after_sub));
  EXPECT_EQ(cxx14::int64_t(120), point.time_since_epoch().count());

  point -= milliseconds(120);
  EXPECT_EQ(cxx14::int64_t(0), point.time_since_epoch().count());
}

// CONTRACT: chrono:31 —— time_point::min()/max() = duration::min()/max()，且 min() < max()
TEST(ChronoTimePoint, SpecialValues)
{
  const time_point<test_clock> lowest = time_point<test_clock>::min();
  const time_point<test_clock> highest = time_point<test_clock>::max();

  EXPECT_EQ(milliseconds::min().count(), lowest.time_since_epoch().count());
  EXPECT_EQ(milliseconds::max().count(), highest.time_since_epoch().count());

  EXPECT_TRUE(lowest < highest);
  EXPECT_TRUE(lowest != highest);
  EXPECT_TRUE(lowest <= highest);
  EXPECT_FALSE(highest < lowest);
  EXPECT_TRUE(highest >= lowest);
}

// CONTRACT: chrono:32 —— time_point_cast<ToDur>：结果 time_point<Clock,ToDur>，内部 duration_cast 截断
TEST(ChronoTimePoint, Cast)
{
  const time_point<test_clock, seconds> seconds_point(seconds(2));
  const time_point<test_clock> milli_point =
    time_point_cast<milliseconds>(seconds_point);
  EXPECT_EQ(cxx14::int64_t(2000), milli_point.time_since_epoch().count());

  // 有损方向：向零截断（-1500ms → -1s）。
  const time_point<test_clock, seconds> truncated =
    time_point_cast<seconds>(time_point<test_clock>(milliseconds(-1500)));
  EXPECT_EQ(cxx14::int64_t(-1), truncated.time_since_epoch().count());

  // 浮点目标 duration：保留小数。
  typedef duration<double> double_seconds;
  const time_point<test_clock, double_seconds> floating =
    time_point_cast<double_seconds>(
      time_point<test_clock>(milliseconds(1500)));
  EXPECT_EQ(1.5, floating.time_since_epoch().count());

  // 同一 duration：值不变。
  const time_point<test_clock> identity =
    time_point_cast<milliseconds>(time_point<test_clock>(milliseconds(42)));
  EXPECT_EQ(cxx14::int64_t(42), identity.time_since_epoch().count());
}

// CONTRACT: chrono:33 —— 自由 tp±duration / duration+tp / tp-tp：结果 duration 为公共类型
TEST(ChronoTimePoint, FreeArithmetic)
{
  const time_point<test_clock, seconds> point(seconds(2));

  const time_point<test_clock> after_add = point + milliseconds(500);
  EXPECT_EQ(cxx14::int64_t(2500), after_add.time_since_epoch().count());

  const time_point<test_clock> add_commuted = milliseconds(500) + point;
  EXPECT_EQ(cxx14::int64_t(2500), add_commuted.time_since_epoch().count());

  const time_point<test_clock> after_sub = point - milliseconds(500);
  EXPECT_EQ(cxx14::int64_t(1500), after_sub.time_since_epoch().count());

  // tp - tp：返回公共 duration（毫秒），跨 duration 精度不丢。
  const milliseconds difference =
    time_point<test_clock, seconds>(seconds(3)) -
    time_point<test_clock>(milliseconds(500));
  EXPECT_EQ(cxx14::int64_t(2500), difference.count());

  const milliseconds same_duration_difference =
    time_point<test_clock>(milliseconds(900)) -
    time_point<test_clock>(milliseconds(400));
  EXPECT_EQ(cxx14::int64_t(500), same_duration_difference.count());
}

// CONTRACT: chrono:34 —— 同 clock 的比较：转公共 duration 后比较
TEST(ChronoTimePoint, Comparisons)
{
  const time_point<test_clock, seconds> one_second(seconds(1));
  const time_point<test_clock> thousand_millis(milliseconds(1000));
  const time_point<test_clock> later(milliseconds(1500));

  EXPECT_TRUE(one_second == thousand_millis);
  EXPECT_FALSE(one_second != thousand_millis);
  EXPECT_FALSE(one_second == later);
  EXPECT_TRUE(one_second != later);

  EXPECT_TRUE(one_second < later);
  EXPECT_FALSE(later < one_second);
  EXPECT_TRUE(one_second <= thousand_millis);
  EXPECT_TRUE(later > one_second);
  EXPECT_TRUE(later >= thousand_millis);
  EXPECT_FALSE(one_second > thousand_millis);

  // epoch 是下界：普通 time_point 都 >= 默认构造。
  EXPECT_TRUE(one_second > time_point<test_clock>());
  EXPECT_FALSE(one_second < time_point<test_clock>());
}
