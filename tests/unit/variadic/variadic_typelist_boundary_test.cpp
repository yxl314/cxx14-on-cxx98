// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（二）：类型表深表 / 无元数上限边界。
//
// 契约来源：docs/test-contract/variadic.md 的 A/B 行（#2、#12、#13、#15）。
// 类型表本身没有元数上限（“0~8”只是 construct 的上限），深表只受编译器模板
// 实例化深度限制；这里用公开 typelist 拼出 64/96 元表验证查询与变换。
// 契约标记格式（一行一个）：// CONTRACT: variadic:<契约行号>

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_types.hpp"

// CONTRACT: variadic:2
// CONTRACT: variadic:15
// 64 元深表：tuple_size 与首/中/尾 tuple_element 均可编译且正确
TEST(VariadicTypelistBoundary, DeepTableQueries)
{
  EXPECT_EQ(64u, vtest::meta_value(cxx14::tuple_size<vtest::list64>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, vtest::list64>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<31, vtest::list64>::type,
                              vtest::numbered<31> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<63, vtest::list64>::type,
                              vtest::numbered<63> >::value));

  // 96 元深表首元命中：index_of 命中头部即止，value 为 0；npos 取表长。
  EXPECT_EQ(96u, vtest::meta_value(cxx14::tuple_size<vtest::list96>::value));
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<0> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<0> >::npos)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<1> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<96> >::value)));
  EXPECT_EQ(96u, vtest::meta_value((cxx14::index_of<vtest::list96, vtest::numbered<96> >::npos)));
}

// CONTRACT: variadic:12
// CONTRACT: variadic:13
// CONTRACT: variadic:15
// 深表变换：64 元尾插 = 65 元、首插 = 65 元；元素顺序保持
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

  // 深表拼接：32+32 = 64，且两段边界元素位置正确。
  typedef cxx14::concat<vtest::list64, vtest::list64>::type concat128;
  EXPECT_EQ(128u, vtest::meta_value(cxx14::tuple_size<concat128>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<63, concat128>::type,
                              vtest::numbered<63> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<64, concat128>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<127, concat128>::type,
                              vtest::numbered<63> >::value));
}
