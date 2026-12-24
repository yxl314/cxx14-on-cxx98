// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · 1.1.10 标准属性（类型/成员/模板属性）C++98 单元测试：
//   锁定 C++98 可见的声明面——默认模板实参、成员 typedef、类型身份、
//   静态常量值与 ratio 归一化/四则/比较的成员语义；均经公开聚合头。
//   与 C++14 对拍矩阵（tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp）
//   互补：C++98 档不比较宿主 std，只断言标准/GCC 6.4 参照口径在本库的落点。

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

// 默认模板实参：duration 的 Period 默认 ratio<1>；time_point 的 Duration
// 默认 Clock::duration；ratio 的 Den 默认 1；high_resolution_clock 是
// system_clock 的类型别名（GCC 6.4 chrono:777 `using high_resolution_clock
// = system_clock;`）。
// CONTRACT: chrono:62 —— C++98 侧默认模板实参（time_point 默认 duration、clock 默认 duration）与公开成员可用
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

// ratio 成员：归一化后的 num/den、::type、四则与比较的 ::num/::den/::value、
// ::type 为 true_type/false_type（GCC 6.4 ratio:279-283, 306-313, 340-359）。
// CONTRACT: chrono:62 —— ratio 成员 typedef/静态常量；1.1.10 复核 B-1 边界（别名 vs 类模板的 ::type/::num/::den 等价用法）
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

// duration / time_point 成员 typedef（GCC 6.4 chrono:249-... 的 rep/period）。
// CONTRACT: chrono:62 —— duration/time_point 公开成员（rep/period、duration、clock、duration_type 等）与默认/转换构造约束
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

// 时钟成员 typedef 与 is_steady 常量（GCC 6.4 chrono:717-777）。
// CONTRACT: chrono:62 —— 时钟公开成员（rep/period/duration/time_point）与 is_steady 静态常量 ODR 可用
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
  // C++98 无 decltype；is_steady 的 bool 常量类型由 C++14 对拍矩阵覆盖。
}

// 辅助 trait 与值语义：treat_as_floating_point / duration_values 成员函数；
// 空/平凡/标准布局/单字节尺寸（GCC 6.4 基准：ratio 与时钟无数据成员）。
// CONTRACT: chrono:62 —— 辅助 traits/布局（treat_as_floating_point、duration_values、common_type）在 C++98 侧可用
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

} // namespace
