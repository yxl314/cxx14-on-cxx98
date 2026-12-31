// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>


namespace
{

struct base
{
  virtual ~base() { }
};

struct derived : base
{
};

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_ordered()
{
  cxx14::__shared_ptr<int, _Lp> first(new int(10));
  cxx14::__shared_ptr<int, _Lp> second(new int(20));
  cxx14::__shared_ptr<int, _Lp> third(new int(30));
  cxx14::__shared_ptr<int, _Lp> first_copy(first);

  EXPECT_EQ(!(second < first), first <= second);
  EXPECT_EQ(!(first < second), second <= first);
  EXPECT_EQ(second < first, first > second);
  EXPECT_EQ(!(first < second), first >= second);

  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_FALSE(first < first_copy);
  EXPECT_FALSE(first > first_copy);

  EXPECT_FALSE(first < first);
  EXPECT_FALSE(first > first);
  EXPECT_FALSE(first < second && second < first);
  EXPECT_TRUE((first < second) != (second < first));
  if (first < second && second < third)
    {
      EXPECT_TRUE(first < third);
    }
  if (third < second && second < first)
    {
      EXPECT_TRUE(third < first);
    }

  cxx14::__shared_ptr<derived, _Lp> as_derived(new derived);
  cxx14::__shared_ptr<base, _Lp> as_base(as_derived, as_derived.get());
  cxx14::__shared_ptr<base, _Lp> unrelated_base(new base);
  EXPECT_TRUE(as_derived <= as_base);
  EXPECT_TRUE(as_derived >= as_base);
  EXPECT_FALSE(as_derived < as_base);
  EXPECT_FALSE(as_base < as_derived);
  EXPECT_TRUE(as_derived == as_base);

  EXPECT_TRUE((as_derived < unrelated_base) != (unrelated_base < as_derived));
  EXPECT_FALSE(as_derived == unrelated_base);

  cxx14::__shared_ptr<int, _Lp> as_mutable(new int(5));
  cxx14::__shared_ptr<const int, _Lp> as_const(as_mutable, as_mutable.get());
  EXPECT_TRUE(as_const <= as_mutable);
  EXPECT_TRUE(as_const >= as_mutable);
  EXPECT_FALSE(as_const < as_mutable);
  EXPECT_FALSE(as_const > as_mutable);
}

}

TEST(SmartPtrRegression, HuntR1C401InternalSharedOrderedComparison)
{
  check_internal_shared_ordered<cxx14::_S_single>();
  check_internal_shared_ordered<cxx14::_S_mutex>();
  check_internal_shared_ordered<cxx14::_S_atomic>();
}
