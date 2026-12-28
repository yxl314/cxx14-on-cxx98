// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>


namespace
{

void check_array_shared_ordered()
{
  cxx14::shared_ptr<int[]> first(new int[2]);
  cxx14::shared_ptr<int[]> second(new int[2]);
  cxx14::shared_ptr<int[]> first_copy(first);

  EXPECT_TRUE(first < second || second < first);
  EXPECT_FALSE(first < first_copy);
  EXPECT_FALSE(first > first_copy);
  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_TRUE((first < second) != (second < first));
  EXPECT_TRUE(first < second ? second > first : first > second);

  cxx14::shared_ptr<int[]> empty;
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
  EXPECT_TRUE((first < 0) != (0 < first));
  EXPECT_EQ(!(0 < first), first <= 0);
  EXPECT_EQ(0 < first, first > 0);
  EXPECT_EQ(!(first < 0), first >= 0);
}

void check_fixed_array_shared_ordered()
{
  cxx14::shared_ptr<int[3]> first(new int[3]);
  cxx14::shared_ptr<int[3]> second(new int[3]);
  cxx14::shared_ptr<int[3]> first_copy(first);

  EXPECT_FALSE(first < first_copy);
  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_TRUE((first < second) != (second < first));

  cxx14::shared_ptr<int[3]> empty;
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
}

void check_const_and_mixed_array_shared_ordered()
{
  cxx14::shared_ptr<const int[]> const_first(new int[2]);
  cxx14::shared_ptr<const int[]> const_first_copy(const_first);
  EXPECT_FALSE(const_first < const_first_copy);
  EXPECT_TRUE(const_first <= const_first_copy);
  EXPECT_TRUE(const_first >= const_first_copy);
  EXPECT_TRUE((const_first < 0) != (0 < const_first));
  EXPECT_EQ(!(0 < const_first), const_first <= 0);
  EXPECT_EQ(!(const_first < 0), 0 <= const_first);
  EXPECT_EQ(0 < const_first, const_first > 0);
  EXPECT_EQ(!(const_first < 0), const_first >= 0);

  cxx14::shared_ptr<int[]> dynamic_array(new int[2]);
  cxx14::shared_ptr<int[3]> fixed_array(new int[3]);
  EXPECT_TRUE((dynamic_array < fixed_array) != (fixed_array < dynamic_array));
  EXPECT_FALSE(dynamic_array == fixed_array);
}

}

TEST(SmartPtrRegression, HuntR1C403ArraySharedOrderedComparison)
{
  check_array_shared_ordered();
  check_fixed_array_shared_ordered();
  check_const_and_mixed_array_shared_ordered();
}
