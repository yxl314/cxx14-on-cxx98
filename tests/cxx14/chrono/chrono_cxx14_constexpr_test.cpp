// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · C++14 标准模式 constexpr 对拍测试（1.1.6 constexpr 属性族审查）。
//
// 目的：锁定 C++14 模式下 chrono/ratio 的公开常量表达式能力与返回类型：
//   * ratio 的 num/den 与 ratio_* 结果、duration_values、duration/time_point 的
//     构造/观察/算术/比较/转换都可在常量表达式中求值（static_assert 直接对拍）；
//   * duration_cast/time_point_cast 是 constexpr，且截断方向与标准一致；
//   * clock::is_steady 是 constexpr 且可按地址 ODR 使用（取址类型 const bool*）；
//   * 返回类型与 ::std::chrono 对拍一致（decltype + is_same）；
//   * 运行期把编译期求值结果与 ::std::chrono 同表达式运行期结果逐项对拍。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 不含任何条件编译/平台探测/实现宏；B 类边界（C++98/C++11 无 constexpr 语义、
// duration 默认构造零初始化）不在本文件重复断言。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

// ---------------------------------------------------------------------------
// ratio：静态常量成员与 ratio_* 结果均参与常量表达式，值与 std::ratio 对拍。
// ---------------------------------------------------------------------------
static_assert(cxx14::ratio<7, -21>::num == -1, "ratio normalization num");
static_assert(cxx14::ratio<7, -21>::den == 3, "ratio normalization den");
static_assert(cxx14::ratio<7, -21>::num == ::std::ratio<7, -21>::num,
              "ratio num matches std");
static_assert(cxx14::ratio<7, -21>::den == ::std::ratio<7, -21>::den,
              "ratio den matches std");
static_assert(cxx14::ratio<1, 1>::num == 1 && cxx14::ratio<1, 1>::den == 1,
              "ratio identity");

static_assert(cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::num == 1,
              "ratio_add num");
static_assert(cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::den == 2,
              "ratio_add den");
static_assert(cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::num ==
                  ::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::num,
              "ratio_add num matches std");
static_assert(cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::den ==
                  ::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::den,
              "ratio_add den matches std");

static_assert(cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                    cxx14::ratio<1, 3> >::num == 1,
              "ratio_subtract num");
static_assert(cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                    cxx14::ratio<1, 3> >::den == 6,
              "ratio_subtract den");
static_assert(cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                    cxx14::ratio<1, 3> >::den ==
                  ::std::ratio_subtract<::std::ratio<1, 2>,
                                        ::std::ratio<1, 3> >::den,
              "ratio_subtract den matches std");

static_assert(cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                    cxx14::ratio<3, 4> >::num == 1,
              "ratio_multiply num");
static_assert(cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                    cxx14::ratio<3, 4> >::den == 2,
              "ratio_multiply den");
static_assert(cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                    cxx14::ratio<3, 4> >::den ==
                  ::std::ratio_multiply<::std::ratio<2, 3>,
                                        ::std::ratio<3, 4> >::den,
              "ratio_multiply den matches std");

static_assert(cxx14::ratio_divide<cxx14::ratio<2, 3>,
                                  cxx14::ratio<4, 5> >::num == 5,
              "ratio_divide num");
static_assert(cxx14::ratio_divide<cxx14::ratio<2, 3>,
                                  cxx14::ratio<4, 5> >::den == 6,
              "ratio_divide den");
static_assert(cxx14::ratio_divide<cxx14::ratio<2, 3>,
                                  cxx14::ratio<4, 5> >::den ==
                  ::std::ratio_divide<::std::ratio<2, 3>,
                                      ::std::ratio<4, 5> >::den,
              "ratio_divide den matches std");

static_assert(cxx14::ratio_less<cxx14::ratio<1, 3>,
                                cxx14::ratio<1, 2> >::value,
              "ratio_less");
static_assert(!cxx14::ratio_less<cxx14::ratio<1, 2>,
                                 cxx14::ratio<1, 3> >::value,
              "ratio_less false");
static_assert(cxx14::ratio_equal<cxx14::ratio<2, 4>,
                                 cxx14::ratio<1, 2> >::value,
              "ratio_equal");
static_assert(cxx14::ratio_less<cxx14::ratio<1, 3>,
                                cxx14::ratio<1, 2> >::value ==
                  ::std::ratio_less<::std::ratio<1, 3>,
                                    ::std::ratio<1, 2> >::value,
              "ratio_less matches std");

// 边界：最大可表示 ratio 的 num/den 仍在常量表达式中可用。
static_assert(cxx14::ratio<INT64_MAX, 1>::num == INT64_MAX, "ratio max num");
static_assert(cxx14::ratio<INT64_MAX, 1>::den == 1, "ratio max den");
static_assert(cxx14::ratio<1, INT64_MAX>::den == INT64_MAX, "ratio min den");

// ---------------------------------------------------------------------------
// duration_values：zero/min/max 常量表达式，且与 ::std::chrono 对拍。
// ---------------------------------------------------------------------------
static_assert(ch::duration_values<cxx14::int64_t>::zero() == 0, "dv zero");
static_assert(ch::duration_values<cxx14::int64_t>::max() == INT64_MAX,
              "dv max");
static_assert(ch::duration_values<cxx14::int64_t>::min() == INT64_MIN,
              "dv min");
static_assert(ch::duration_values<double>::max() ==
                  ::std::numeric_limits<double>::max(),
              "dv fp max");
static_assert(ch::duration_values<double>::min() ==
                  ::std::numeric_limits<double>::lowest(),
              "dv fp min is lowest (C++14)");
static_assert(ch::duration_values<cxx14::int64_t>::zero() ==
                  sch::duration_values<cxx14::int64_t>::zero(),
              "dv zero matches std");
static_assert(ch::duration_values<cxx14::int64_t>::max() ==
                  sch::duration_values<cxx14::int64_t>::max(),
              "dv max matches std");
static_assert(ch::duration_values<cxx14::int64_t>::min() ==
                  sch::duration_values<cxx14::int64_t>::min(),
              "dv min matches std");
static_assert(ch::duration_values<double>::min() ==
                  sch::duration_values<double>::min(),
              "dv fp min matches std");

// ---------------------------------------------------------------------------
// duration：构造/观察/一元/二元算术/比较/特殊值/转换均为常量表达式。
// ---------------------------------------------------------------------------
static_assert(ch::seconds(3).count() == 3, "duration rep ctor constexpr");
static_assert(ch::duration<double>(1.5).count() == 1.5, "float rep constexpr");
static_assert(ch::seconds::zero().count() == 0, "duration zero constexpr");
static_assert(ch::seconds::min().count() == INT64_MIN, "duration min constexpr");
static_assert(ch::seconds::max().count() == INT64_MAX, "duration max constexpr");
static_assert(ch::seconds::min().count() == sch::seconds::min().count(),
              "duration min matches std");
static_assert(ch::seconds::max().count() == sch::seconds::max().count(),
              "duration max matches std");

static_assert((+ch::seconds(3)).count() == 3, "unary plus constexpr");
static_assert((-ch::seconds(3)).count() == -3, "unary minus constexpr");
static_assert((ch::seconds(3) + ch::seconds(4)).count() == 7,
              "duration add constexpr");
static_assert((ch::seconds(3) - ch::seconds(4)).count() == -1,
              "duration sub constexpr");
static_assert((ch::seconds(3) * 4).count() == 12, "duration mul rep constexpr");
static_assert((4 * ch::seconds(3)).count() == 12, "rep mul duration constexpr");
static_assert((ch::seconds(12) / 4).count() == 3,
              "duration div rep constexpr");
static_assert(ch::seconds(12) / ch::seconds(4) == 3,
              "duration div duration constexpr");
static_assert((ch::seconds(13) % 5).count() == 3,
              "duration mod rep constexpr");
static_assert((ch::seconds(13) % ch::seconds(5)).count() == 3,
              "duration mod duration constexpr");

static_assert(ch::seconds(1) == ch::seconds(1), "duration == constexpr");
static_assert(ch::seconds(1) != ch::seconds(2), "duration != constexpr");
static_assert(ch::seconds(1) < ch::seconds(2), "duration < constexpr");
static_assert(ch::seconds(1) <= ch::seconds(1), "duration <= constexpr");
static_assert(ch::seconds(2) > ch::seconds(1), "duration > constexpr");
static_assert(ch::seconds(2) >= ch::seconds(2), "duration >= constexpr");
static_assert(ch::seconds(1) == ch::milliseconds(1000),
              "cross-period == constexpr");
static_assert(ch::seconds(1) < ch::milliseconds(1001),
              "cross-period < constexpr");

// duration_cast：整数截断向零、浮点 rep 保留小数、常量表达式可用。
static_assert(ch::duration_cast<ch::milliseconds>(ch::seconds(1)).count() == 1000,
              "duration_cast widening constexpr");
static_assert(ch::duration_cast<ch::seconds>(ch::milliseconds(2500)).count() == 2,
              "duration_cast truncating constexpr");
static_assert(ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count() == -1,
              "duration_cast truncation toward zero constexpr");
static_assert(ch::duration_cast<ch::seconds>(ch::duration<double>(2.5)).count() == 2,
              "duration_cast float to int constexpr");
static_assert(
    ch::duration_cast<ch::milliseconds>(ch::duration<double>(1.5)).count() == 1500,
    "duration_cast float scaling constexpr");
static_assert(ch::duration_cast<ch::milliseconds>(ch::seconds(1)).count() ==
                  sch::duration_cast<sch::milliseconds>(sch::seconds(1)).count(),
              "duration_cast matches std");
static_assert(ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count() ==
                  sch::duration_cast<sch::seconds>(sch::milliseconds(-1500)).count(),
              "duration_cast truncation matches std");

// 混合周期加减（跨单位）：结果公共 rep/period 可在常量表达式求值。
static_assert((ch::seconds(2) + ch::milliseconds(500)).count() == 2500,
              "mixed add constexpr");
static_assert((ch::seconds(2) - ch::milliseconds(500)).count() == 1500,
              "mixed sub constexpr");
static_assert(
    (ch::seconds(2) + ch::milliseconds(500)).count() ==
        (sch::seconds(2) + sch::milliseconds(500)).count(),
    "mixed add matches std");

// ---------------------------------------------------------------------------
// time_point：构造/观察/算术/比较/特殊值/转换均为常量表达式。
// ---------------------------------------------------------------------------
typedef ch::time_point<ch::system_clock, ch::seconds> tp_seconds;
typedef ch::time_point<ch::system_clock, ch::milliseconds> tp_millis;
typedef sch::time_point<sch::system_clock, sch::seconds> std_tp_seconds;

static_assert(tp_seconds::min().time_since_epoch().count() == INT64_MIN,
              "time_point min constexpr");
static_assert(tp_seconds::max().time_since_epoch().count() == INT64_MAX,
              "time_point max constexpr");
static_assert(tp_seconds::min().time_since_epoch().count() ==
                  std_tp_seconds::min().time_since_epoch().count(),
              "time_point min matches std");
static_assert(tp_seconds::max().time_since_epoch().count() ==
                  std_tp_seconds::max().time_since_epoch().count(),
              "time_point max matches std");

static_assert((tp_seconds(ch::seconds(3)) + ch::seconds(2))
                      .time_since_epoch().count() == 5,
              "time_point + duration constexpr");
static_assert((ch::seconds(2) + tp_seconds(ch::seconds(3)))
                      .time_since_epoch().count() == 5,
              "duration + time_point constexpr");
static_assert((tp_seconds(ch::seconds(3)) - ch::seconds(2))
                      .time_since_epoch().count() == 1,
              "time_point - duration constexpr");
static_assert((tp_seconds(ch::seconds(3)) - tp_seconds(ch::seconds(1))).count() == 2,
              "time_point - time_point constexpr");

static_assert(tp_seconds(ch::seconds(3)) == tp_seconds(ch::seconds(3)),
              "time_point == constexpr");
static_assert(tp_seconds(ch::seconds(3)) != tp_seconds(ch::seconds(1)),
              "time_point != constexpr");
static_assert(tp_seconds(ch::seconds(1)) < tp_seconds(ch::seconds(3)),
              "time_point < constexpr");
static_assert(tp_seconds(ch::seconds(1)) <= tp_seconds(ch::seconds(1)),
              "time_point <= constexpr");
static_assert(tp_seconds(ch::seconds(3)) > tp_seconds(ch::seconds(1)),
              "time_point > constexpr");
static_assert(tp_seconds(ch::seconds(3)) >= tp_seconds(ch::seconds(3)),
              "time_point >= constexpr");
static_assert(tp_seconds(ch::seconds(1)) == tp_millis(ch::milliseconds(1000)),
              "time_point cross-duration == constexpr");

// 宽化转换（seconds -> milliseconds）可隐式构造且为常量表达式。
static_assert(tp_millis(tp_seconds(ch::seconds(3)))
                      .time_since_epoch().count() == 3000,
              "time_point converting ctor constexpr");

static_assert(
    ch::time_point_cast<ch::milliseconds>(tp_seconds(ch::seconds(3)))
            .time_since_epoch().count() == 3000,
    "time_point_cast constexpr");
static_assert(
    ch::time_point_cast<ch::milliseconds>(tp_seconds(ch::seconds(3)))
            .time_since_epoch().count() ==
        sch::time_point_cast<sch::milliseconds>(std_tp_seconds(sch::seconds(3)))
            .time_since_epoch().count(),
    "time_point_cast matches std");

// 默认构造（零初始化，契约 B 边界下的确定值）也是常量表达式。
static_assert(tp_seconds().time_since_epoch().count() == 0,
              "time_point default ctor constexpr");

// ---------------------------------------------------------------------------
// clocks：is_steady 是常量表达式；口径以本地 GCC 6.4 参考源码为统一基准
// （third_party/gcc-6.4/include/c++/6/chrono:717/728 system_clock is_steady=false；
// :756/763 steady_clock is_steady=true；:777 high_resolution_clock = system_clock）。
// 不将宿主 ::std 的别名选择或 is_steady 实现当基准（各标准库可不同）。
// ---------------------------------------------------------------------------
static_assert(ch::system_clock::is_steady == false,
              "system_clock is_steady 应与 GCC 6.4 chrono:728 一致（false）");
static_assert(ch::steady_clock::is_steady == true,
              "steady_clock is_steady 应与 GCC 6.4 chrono:763 一致（true）");
static_assert(ch::high_resolution_clock::is_steady == false,
              "high_resolution_clock is_steady 应随 GCC 6.4 别名 system_clock 为 false");
static_assert((::std::is_same<ch::high_resolution_clock,
                              ch::system_clock>::value),
              "high_resolution_clock aliases system_clock（GCC 6.4 chrono:777 同）");

// ---------------------------------------------------------------------------
// 返回类型对拍：decltype 与 ::std::chrono 同表达式一致。
// ---------------------------------------------------------------------------
static_assert((::std::is_same<decltype(ch::seconds(1) + ch::milliseconds(1)),
                              ch::milliseconds>::value),
              "return type of duration + duration");
static_assert((::std::is_same<decltype(ch::seconds(1) - ch::milliseconds(1)),
                              ch::milliseconds>::value),
              "return type of duration - duration");
static_assert((::std::is_same<decltype(ch::seconds(1) * 2), ch::seconds>::value),
              "return type of duration * rep");
static_assert((::std::is_same<decltype(2 * ch::seconds(1)), ch::seconds>::value),
              "return type of rep * duration");
static_assert((::std::is_same<decltype(ch::seconds(1) / 2), ch::seconds>::value),
              "return type of duration / rep");
static_assert((::std::is_same<decltype(ch::seconds(1) / ch::milliseconds(1)),
                              cxx14::int64_t>::value),
              "return type of duration / duration");
static_assert((::std::is_same<decltype(ch::seconds(1) % 2), ch::seconds>::value),
              "return type of duration % rep");
static_assert((::std::is_same<decltype(ch::seconds(1) % ch::milliseconds(1)),
                              ch::milliseconds>::value),
              "return type of duration % duration");
static_assert((::std::is_same<decltype(ch::duration_cast<ch::milliseconds>(
                                  ch::seconds(1))),
                              ch::milliseconds>::value),
              "return type of duration_cast");
static_assert((::std::is_same<decltype(ch::seconds(1) == ch::milliseconds(1)),
                              bool>::value),
              "return type of duration comparison");
static_assert(
    (::std::is_same<decltype(ch::time_point_cast<ch::milliseconds>(tp_seconds())),
                    tp_millis>::value),
    "return type of time_point_cast");
static_assert((::std::is_same<decltype(tp_seconds() + ch::milliseconds(1)),
                              ch::time_point<ch::system_clock, ch::milliseconds> >::value),
              "return type of time_point + duration");
static_assert((::std::is_same<decltype(tp_seconds() - tp_seconds()),
                              ch::seconds>::value),
              "return type of time_point - time_point");
static_assert((::std::is_same<decltype(tp_seconds() == tp_millis()), bool>::value),
              "return type of time_point comparison");

// 与 std 对拍：对应表达式的返回类型与 cxx14 侧同构。
static_assert((::std::is_same<decltype(ch::seconds(1) + ch::milliseconds(1)),
                              ch::milliseconds>::value) ==
                  (::std::is_same<decltype(sch::seconds(1) + sch::milliseconds(1)),
                                  sch::milliseconds>::value),
              "return type of duration + matches std");
static_assert((::std::is_same<decltype(ch::seconds(1) * 2), ch::seconds>::value) ==
                  (::std::is_same<decltype(sch::seconds(1) * 2),
                                  sch::seconds>::value),
              "return type of duration * matches std");
static_assert((::std::is_same<decltype(ch::duration_cast<ch::milliseconds>(
                                  ch::seconds(1))),
                              ch::milliseconds>::value) ==
                  (::std::is_same<decltype(sch::duration_cast<sch::milliseconds>(
                                      sch::seconds(1))),
                                  sch::milliseconds>::value),
              "return type of duration_cast matches std");

// 编译期变量：直接以 constexpr 对象承载求值结果（非 static_assert 路径）。
constexpr ch::seconds kZero = ch::seconds::zero();
constexpr ch::seconds kMin = ch::seconds::min();
constexpr ch::seconds kMax = ch::seconds::max();
constexpr ch::milliseconds kMixed = ch::seconds(2) + ch::milliseconds(500);
constexpr tp_seconds kEpoch;
constexpr tp_seconds kThree(ch::seconds(3));
constexpr tp_seconds kFive = kThree + ch::seconds(2);
constexpr bool kSteadyFlag = ch::steady_clock::is_steady;

} // namespace

// 运行期对拍：把编译期常量与 ::std::chrono 的运行期等价表达式结果逐项比较。
TEST(ChronoConstexpr, DurationConstantEvaluationMatchesStd)
{
  EXPECT_EQ(0, kZero.count());
  EXPECT_EQ(ch::seconds::min().count(), kMin.count());
  EXPECT_EQ(sch::seconds::min().count(), kMin.count());
  EXPECT_EQ(ch::seconds::max().count(), kMax.count());
  EXPECT_EQ(sch::seconds::max().count(), kMax.count());
  EXPECT_EQ(2500, kMixed.count());
  EXPECT_EQ((sch::seconds(2) + sch::milliseconds(500)).count(), 2500);
  EXPECT_EQ(0, (ch::duration_values<cxx14::int64_t>::zero()));
  EXPECT_EQ(INT64_MIN, (ch::duration_values<cxx14::int64_t>::min()));
  EXPECT_EQ(INT64_MAX, (ch::duration_values<cxx14::int64_t>::max()));
  EXPECT_EQ((sch::duration_values<cxx14::int64_t>::min()),
            (ch::duration_values<cxx14::int64_t>::min()));
  EXPECT_EQ((sch::duration_values<double>::min()),
            (ch::duration_values<double>::min()));
  EXPECT_EQ(-2, ch::duration_cast<ch::seconds>(ch::milliseconds(-2500)).count());
  EXPECT_EQ(sch::duration_cast<sch::seconds>(sch::milliseconds(-2500)).count(),
            ch::duration_cast<ch::seconds>(ch::milliseconds(-2500)).count());
}

TEST(ChronoConstexpr, TimePointConstantEvaluationMatchesStd)
{
  EXPECT_EQ(0, kEpoch.time_since_epoch().count());
  EXPECT_EQ(3, kThree.time_since_epoch().count());
  EXPECT_EQ(5, kFive.time_since_epoch().count());
  EXPECT_EQ(5, (sch::time_point<sch::system_clock, sch::seconds>(
                    sch::seconds(3)) + sch::seconds(2))
                   .time_since_epoch()
                   .count());
  EXPECT_EQ(3000, ch::time_point_cast<ch::milliseconds>(kThree)
                      .time_since_epoch()
                      .count());
  EXPECT_EQ((ch::time_point<ch::system_clock, ch::seconds>::min()
                 .time_since_epoch()
                 .count()),
            INT64_MIN);
  EXPECT_EQ((ch::time_point<ch::system_clock, ch::seconds>::max()
                 .time_since_epoch()
                 .count()),
            INT64_MAX);
  EXPECT_TRUE((ch::time_point<ch::system_clock, ch::seconds>::min() <
               ch::time_point<ch::system_clock, ch::seconds>::max()));
}

TEST(ChronoConstexpr, RatioConstantEvaluationMatchesStd)
{
  EXPECT_EQ((::std::ratio<7, -21>::num), (cxx14::ratio<7, -21>::num));
  EXPECT_EQ((::std::ratio<7, -21>::den), (cxx14::ratio<7, -21>::den));
  EXPECT_EQ((::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::num),
            (cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::num));
  EXPECT_EQ((::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::den),
            (cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::den));
  EXPECT_EQ((::std::ratio_multiply<::std::ratio<2, 3>, ::std::ratio<3, 4> >::num),
            (cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> >::num));
  EXPECT_EQ((::std::ratio_divide<::std::ratio<2, 3>, ::std::ratio<4, 5> >::den),
            (cxx14::ratio_divide<cxx14::ratio<2, 3>, cxx14::ratio<4, 5> >::den));
  EXPECT_EQ(INT64_MAX, (cxx14::ratio<INT64_MAX, 1>::num));
  EXPECT_EQ(INT64_MAX, (cxx14::ratio<1, INT64_MAX>::den));
  EXPECT_TRUE((cxx14::ratio_less<cxx14::ratio<1, 3>,
                                 cxx14::ratio<1, 2> >::value));
}

TEST(ChronoConstexpr, ClockIsSteadyConstexprAndOdrUsable)
{
  EXPECT_TRUE(kSteadyFlag);
  // 运行期取值同样锁定本地 GCC 6.4 基准（chrono:728/763），不与宿主 ::std 比对。
  EXPECT_TRUE((bool)(ch::steady_clock::is_steady));
  EXPECT_FALSE((bool)(ch::system_clock::is_steady));
  // 取址 ODR 使用：类型为 const bool*，值与非 ODR 读取一致。
  const bool *steady_addr = &ch::steady_clock::is_steady;
  const bool *system_addr = &ch::system_clock::is_steady;
  EXPECT_TRUE(*steady_addr);
  EXPECT_FALSE(*system_addr);
  EXPECT_EQ(&ch::steady_clock::is_steady, steady_addr);
  EXPECT_EQ(&ch::system_clock::is_steady, system_addr);
}

TEST(ChronoConstexpr, ReturnTypesMatchStd)
{
  EXPECT_TRUE((::std::is_same<decltype(ch::seconds(1) + ch::milliseconds(1)),
                              ch::milliseconds>::value));
  EXPECT_TRUE((::std::is_same<decltype(ch::seconds(1) + ch::milliseconds(1)),
                              ch::milliseconds>::value) ==
              (::std::is_same<decltype(sch::seconds(1) + sch::milliseconds(1)),
                              sch::milliseconds>::value));
  EXPECT_TRUE((::std::is_same<decltype(ch::duration_cast<ch::milliseconds>(
                                  ch::seconds(1))),
                              ch::milliseconds>::value));
  EXPECT_TRUE((::std::is_same<decltype(ch::time_point_cast<ch::milliseconds>(
                                  tp_seconds(ch::seconds(1)))),
                              tp_millis>::value));
  // 转换结果值（截断向零、跨周期比较）与标准一致。
  EXPECT_EQ(sch::duration_cast<sch::seconds>(sch::milliseconds(-1500)).count(),
            ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count());
  EXPECT_EQ(-1, ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count());
  EXPECT_TRUE(ch::seconds(1) == ch::milliseconds(1000));
  EXPECT_TRUE(sch::seconds(1) == sch::milliseconds(1000));
  // 默认构造/极值在运行期同样可用。
  tp_seconds default_tp;
  EXPECT_EQ(0, default_tp.time_since_epoch().count());
  EXPECT_TRUE(tp_seconds::min() < default_tp);
  EXPECT_TRUE(default_tp < tp_seconds::max());
}
