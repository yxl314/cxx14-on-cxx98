// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>


namespace
{

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_null_ordered()
{
  cxx14::__shared_ptr<int, _Lp> nonnull(new int(10));
  cxx14::__shared_ptr<int, _Lp> empty;

  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(empty != 0);

  EXPECT_TRUE((nonnull < 0) != (0 < nonnull));
  EXPECT_FALSE(nonnull == 0);
  EXPECT_TRUE(nonnull != 0);

  EXPECT_EQ(!(0 < nonnull), nonnull <= 0);
  EXPECT_EQ(!(nonnull < 0), 0 <= nonnull);
  EXPECT_EQ(0 < nonnull, nonnull > 0);
  EXPECT_EQ(nonnull < 0, 0 > nonnull);
  EXPECT_EQ(!(nonnull < 0), nonnull >= 0);
  EXPECT_EQ(!(0 < nonnull), 0 >= nonnull);

}

}

TEST(SmartPtrRegression, HuntR1C402InternalSharedNullptrOrderedComparison)
{
  check_internal_shared_null_ordered<cxx14::_S_single>();
  check_internal_shared_null_ordered<cxx14::_S_mutex>();
  check_internal_shared_null_ordered<cxx14::_S_atomic>();
}
