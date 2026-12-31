// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::reverse_iterator<int *> reverse_int;
typedef cxx14::reverse_iterator<const int *> reverse_const_int;
typedef cxx14::ostream_iterator<int> ostream_int;

template <typename T>
void check_copy_assignable()
{
}

TEST(IteratorCxx14CopyAssign, ReverseIteratorAssignmentIsTrivialAndUsable)
{
check_copy_assignable<reverse_int>();

  int values[5] = {10, 20, 30, 40, 50};
  reverse_int at_end(values + 5);
  reverse_int at_third(values + 3);
  at_third = at_end;
  EXPECT_TRUE(at_third.base() == values + 5);
  EXPECT_EQ(50, *at_third);

  (at_third = at_end) = reverse_int(values + 2);
  EXPECT_TRUE(at_third.base() == values + 2);
  EXPECT_EQ(20, *at_third);

  reverse_const_int const_view(values + 5);
  const_view = reverse_int(values + 4);
  EXPECT_TRUE(const_view.base() == values + 4);
  EXPECT_EQ(40, *const_view);
}

TEST(IteratorCxx14CopyAssign, OstreamIteratorAssignmentCopiesStreamAndDelimiter)
{
check_copy_assignable<ostream_int>();

  std::ostringstream output;
  ostream_int target(output, "?");
  ostream_int source(output, ",");
  target = source;
  *target = 7;
  *target = 8;
  EXPECT_EQ("7,8,", output.str());

  ostream_int second(output, "|");
  (second = source) = 9;
  EXPECT_EQ("7,8,9,", output.str());
  second = source;
  *second = 10;
  EXPECT_EQ("7,8,9,10,", output.str());
}

}
