// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_types.hpp"

TEST(VariadicTypelistBoundary, DeepTableQueries)
{
  EXPECT_EQ(64u, vtest::meta_value(cxx14::tuple_size<vtest::list64>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, vtest::list64>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<31, vtest::list64>::type,
                              vtest::numbered<31> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<63, vtest::list64>::type,
                              vtest::numbered<63> >::value));

  EXPECT_EQ(96u, vtest::meta_value(cxx14::tuple_size<vtest::list96>::value));
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<0> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<0> >::npos)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<1> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<96> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<96> >::npos)));
}

TEST(VariadicTypelistBoundary, DeepTableTransforms)
{
  typedef cxx14::push_back<vtest::list64, vtest::numbered<64> >::type back65;
  EXPECT_EQ(65u, vtest::meta_value(cxx14::tuple_size<back65>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, back65>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<63, back65>::type,
                              vtest::numbered<63> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<64, back65>::type,
                              vtest::numbered<64> >::value));

  typedef cxx14::push_front<vtest::list64, vtest::numbered<64> >::type front65;
  EXPECT_EQ(65u, vtest::meta_value(cxx14::tuple_size<front65>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front65>::type,
                              vtest::numbered<64> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, front65>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<64, front65>::type,
                              vtest::numbered<63> >::value));

  typedef cxx14::concat<vtest::list64, vtest::list64>::type concat128;
  EXPECT_EQ(128u, vtest::meta_value(cxx14::tuple_size<concat128>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<63, concat128>::type,
                              vtest::numbered<63> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<64, concat128>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<127, concat128>::type,
                              vtest::numbered<63> >::value));
}
