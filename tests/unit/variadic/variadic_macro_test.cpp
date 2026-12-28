// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef CXX14_TYPELIST_1(int) fixed1;
typedef CXX14_TYPELIST_2(int, char) fixed2;
typedef CXX14_TYPELIST_3(int, char, double) fixed3;
typedef CXX14_TYPELIST_4(int, char, double, long) fixed4;
typedef CXX14_TYPELIST_5(int, char, double, long, float) fixed5;
typedef CXX14_TYPELIST_6(int, char, double, long, float, short) fixed6;
typedef CXX14_TYPELIST_7(int, char, double, long, float, short, unsigned) fixed7;
typedef CXX14_TYPELIST_8(int, char, double, long, float, short, unsigned, bool)
  fixed8;

typedef CXX14_TYPELIST(int) unified1;
typedef CXX14_TYPELIST(int, char) unified2;
typedef CXX14_TYPELIST(int, char, double) unified3;
typedef CXX14_TYPELIST(int, char, double, long) unified4;
typedef CXX14_TYPELIST(int, char, double, long, float) unified5;
typedef CXX14_TYPELIST(int, char, double, long, float, short) unified6;
typedef CXX14_TYPELIST(int, char, double, long, float, short, unsigned) unified7;
typedef CXX14_TYPELIST(int, char, double, long, float, short, unsigned, bool)
  unified8;

typedef cxx14::typelist<bool> manual8_tail;
typedef cxx14::typelist<unsigned, manual8_tail> manual8_7;
typedef cxx14::typelist<short, manual8_7> manual8_6;
typedef cxx14::typelist<float, manual8_6> manual8_5;
typedef cxx14::typelist<long, manual8_5> manual8_4;
typedef cxx14::typelist<double, manual8_4> manual8_3;
typedef cxx14::typelist<char, manual8_3> manual8_2;
typedef cxx14::typelist<int, manual8_2> manual8_1;

}

TEST(VariadicMacro, FixedArityMacros)
{
  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<fixed1>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<fixed2>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<fixed3>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<fixed4>::value));
  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<fixed5>::value));
  EXPECT_EQ(6u, vtest::meta_value(cxx14::tuple_size<fixed6>::value));
  EXPECT_EQ(7u, vtest::meta_value(cxx14::tuple_size<fixed7>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<fixed8>::value));

  EXPECT_TRUE((cxx14::is_same<fixed1, cxx14::typelist<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, fixed2>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, fixed2>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, fixed3>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, fixed3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, fixed3>::type, double>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, fixed8>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, fixed8>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<7, fixed8>::type, bool>::value));
  EXPECT_TRUE((cxx14::is_same<fixed8, manual8_1>::value));
}

TEST(VariadicMacro, UnifiedEntry)
{
  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<unified1>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<unified2>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<unified3>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<unified4>::value));
  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<unified5>::value));
  EXPECT_EQ(6u, vtest::meta_value(cxx14::tuple_size<unified6>::value));
  EXPECT_EQ(7u, vtest::meta_value(cxx14::tuple_size<unified7>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<unified8>::value));

  EXPECT_TRUE((cxx14::is_same<unified1, fixed1>::value));
  EXPECT_TRUE((cxx14::is_same<unified2, fixed2>::value));
  EXPECT_TRUE((cxx14::is_same<unified3, fixed3>::value));
  EXPECT_TRUE((cxx14::is_same<unified4, fixed4>::value));
  EXPECT_TRUE((cxx14::is_same<unified5, fixed5>::value));
  EXPECT_TRUE((cxx14::is_same<unified6, fixed6>::value));
  EXPECT_TRUE((cxx14::is_same<unified7, fixed7>::value));
  EXPECT_TRUE((cxx14::is_same<unified8, fixed8>::value));

  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::push_front<cxx14::null_type, int>::type,
                              fixed1>::value));
}

TEST(VariadicMacro, MacroAsTypeArgument)
{
  const unsigned size2 = cxx14::tuple_size<CXX14_TYPELIST_2(int, char) >::value;
  EXPECT_EQ(2u, size2);

  typedef CXX14_TYPELIST_4(int, char, double, long) inline4;
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<inline4>::value));

  vtest::Recorder* p =
    cxx14::variadic::construct<vtest::Recorder, CXX14_TYPELIST_3(int, int, int)>::apply(
      1, 2, 3);
  EXPECT_EQ(3, p->arity);
  EXPECT_EQ(321, p->sum);
  delete p;

  typedef cxx14::push_back<CXX14_TYPELIST_2(int, char), double>::type appended;
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<appended>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, appended>::type, double>::value));
}

TEST(VariadicMacro, NargCount)
{
  EXPECT_EQ(1, CXX14_PP_NARG(a));
  EXPECT_EQ(2, CXX14_PP_NARG(a, b));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(4, CXX14_PP_NARG(a, b, c, d));
  EXPECT_EQ(5, CXX14_PP_NARG(a, b, c, d, e));
  EXPECT_EQ(6, CXX14_PP_NARG(a, b, c, d, e, f));
  EXPECT_EQ(7, CXX14_PP_NARG(a, b, c, d, e, f, g));
  EXPECT_EQ(8, CXX14_PP_NARG(a, b, c, d, e, f, g, h));
  EXPECT_EQ(9, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i));
  EXPECT_EQ(10, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j));
  EXPECT_EQ(11, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k));
  EXPECT_EQ(12, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l));
  EXPECT_EQ(13, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m));
  EXPECT_EQ(14, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n));
  EXPECT_EQ(15, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o));
  EXPECT_EQ(16, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p));
}

TEST(VariadicMacro, CommaTypeViaTypedef)
{
  typedef vtest::pair_like<int, int> pair_ii;
  typedef CXX14_TYPELIST_1(pair_ii) relayed_fixed;
  typedef CXX14_TYPELIST(pair_ii, int) relayed_unified;

  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<relayed_fixed>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, relayed_fixed>::type,
                              pair_ii>::value));

  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<relayed_unified>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, relayed_unified>::type,
                              pair_ii>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, relayed_unified>::type,
                              int>::value));
}
