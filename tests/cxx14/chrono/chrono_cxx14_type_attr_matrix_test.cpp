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

struct std_test_clock
{
  typedef sch::milliseconds duration;
};

typedef sch::time_point<std_test_clock> std_test_time_point;

typedef cxx14::ratio<1, 2> cr12;
typedef ::std::ratio<1, 2> sr12;
typedef cxx14::ratio<1, 3> cr13;
typedef ::std::ratio<1, 3> sr13;
typedef cxx14::ratio<3, 4> cr34;
typedef ::std::ratio<3, 4> sr34;
typedef cxx14::ratio<1, 4> cr14;
typedef ::std::ratio<1, 4> sr14;
typedef cxx14::ratio<2, 3> cr23;
typedef ::std::ratio<2, 3> sr23;
typedef cxx14::ratio<3, 2> cr32;
typedef ::std::ratio<3, 2> sr32;

typedef ch::duration<int> DInt;
typedef sch::duration<int> SDInt;
typedef ch::duration<long long> DLL;
typedef sch::duration<long long> SDLL;
typedef ch::duration<double> DDbl;
typedef sch::duration<double> SDDbl;
typedef ch::duration<const int> DCInt;
typedef ch::duration<volatile int> DVInt;
typedef ch::duration<const volatile int> DCVInt;
typedef ch::duration<const double> DCDbl;
typedef const ch::duration<int> CDInt;
typedef const sch::duration<int> SCDInt;
typedef const ch::seconds CSeconds;
typedef const sch::seconds SCSeconds;

typedef ch::time_point<ch::system_clock> TPS;
typedef sch::time_point<sch::system_clock> STPS;
typedef ch::time_point<ch::steady_clock, ch::milliseconds> TPSt;
typedef sch::time_point<sch::steady_clock, sch::milliseconds> STPSt;
typedef test_time_point TPM;
typedef std_test_time_point STPM;

typedef ch::duration_values<int> DVI;
typedef sch::duration_values<int> SDVI;
typedef ch::duration_values<double> DVD;
typedef sch::duration_values<double> SDVD;
typedef ch::treat_as_floating_point<int> TAFI;
typedef sch::treat_as_floating_point<int> STAFI;
typedef ch::treat_as_floating_point<double> TAFD;
typedef sch::treat_as_floating_point<double> STAFD;

typedef cxx14::ratio<1, 1000> R1K;
typedef ::std::ratio<1, 1000> SR1K;
typedef cxx14::ratio<2, 4> R24;
typedef ::std::ratio<2, 4> SR24;
typedef cxx14::ratio<1> R1;
typedef ::std::ratio<1> SR1;
typedef cxx14::ratio_add<cr12, cr13> RA;
typedef ::std::ratio_add<sr12, sr13> SRA;
typedef cxx14::ratio_subtract<cr34, cr14> RS;
typedef ::std::ratio_subtract<sr34, sr14> SRS;
typedef cxx14::ratio_multiply<cr23, cr32> RM;
typedef ::std::ratio_multiply<sr23, sr32> SRM;
typedef cxx14::ratio_divide<cr12, cr14> RD;
typedef ::std::ratio_divide<sr12, sr14> SRD;
typedef cxx14::ratio_equal<cr12, cxx14::ratio<2, 4> > RE;
typedef ::std::ratio_equal<sr12, ::std::ratio<2, 4> > SRE;
typedef cxx14::ratio_less<cr13, cr12> RL;
typedef ::std::ratio_less<sr13, sr12> SRL;
typedef cxx14::ratio_greater<cr12, cr13> RG;
typedef ::std::ratio_greater<sr12, sr13> SRG;
typedef cxx14::ratio_less_equal<cr13, cr13> RLE;
typedef ::std::ratio_less_equal<sr13, sr13> SRLE;
typedef cxx14::ratio_greater_equal<cr12, cr12> RGE;
typedef ::std::ratio_greater_equal<sr12, sr12> SRGE;
typedef cxx14::ratio_not_equal<cr12, cr13> RNE;
typedef ::std::ratio_not_equal<sr12, sr13> SRNE;

template <typename C, typename S>
struct attr_parity_common
{
  static void check_common()
  {
}
};

template <typename C, typename S>
struct attr_parity : attr_parity_common<C, S>
{
  static void check()
  {
    attr_parity_common<C, S>::check_common();
}
};

TEST(ChronoTypeAttrCxx14, DefaultTemplateArgumentsAndMemberTypes)
{
EXPECT_TRUE((cxx14::ratio<2, 4>::num == 1));
  EXPECT_TRUE((cxx14::ratio<2, 4>::den == 2));
EXPECT_TRUE((::std::ratio<2, 4>::num == 1));
  EXPECT_TRUE((::std::ratio<2, 4>::den == 2));

  EXPECT_TRUE((cxx14::ratio_add<cr12, cr13>::num == 5));
  EXPECT_TRUE((cxx14::ratio_add<cr12, cr13>::den == 6));
EXPECT_TRUE((cxx14::ratio_subtract<cr34, cr14>::num == 1));
  EXPECT_TRUE((cxx14::ratio_subtract<cr34, cr14>::den == 2));
  EXPECT_TRUE((cxx14::ratio_multiply<cr23, cr32>::num == 1));
  EXPECT_TRUE((cxx14::ratio_multiply<cr23, cr32>::den == 1));
  EXPECT_TRUE((cxx14::ratio_divide<cr12, cr14>::num == 2));
  EXPECT_TRUE((cxx14::ratio_divide<cr12, cr14>::den == 1));
EXPECT_FALSE((ch::system_clock::is_steady));
  EXPECT_TRUE((ch::steady_clock::is_steady));
  EXPECT_FALSE((ch::high_resolution_clock::is_steady));
}

TEST(ChronoTypeAttrCxx14, SfinaeAndConversionBoundaries)
{
EXPECT_EQ(0, ch::duration_values<int>::zero());
  EXPECT_EQ(-2147483647 - 1, ch::duration_values<int>::min());
  EXPECT_GT(ch::duration_values<int>::max(), 0);
  EXPECT_EQ(0.0, ch::duration_values<double>::zero());
  EXPECT_LT(ch::duration_values<double>::min(), 0.0);
  EXPECT_GT(ch::duration_values<double>::max(), 0.0);
  EXPECT_TRUE((ch::duration_values<double>::min() ==
               -ch::duration_values<double>::max()));
}

}
