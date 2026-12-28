// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>

namespace
{

struct esft_owner : cxx14::enable_shared_from_this<esft_owner>
{
  int v;
  esft_owner() : v(1) { }
};

struct counted_element
{
  static int live;
  int v;
  counted_element() : v(0) { ++live; }
  ~counted_element() { --live; }
};
int counted_element::live = 0;

}

TEST(SmartPtrHuntR2, ExplicitSharedFromExpiredWeakThrows)
{
  cxx14::weak_ptr<int> empty;
  EXPECT_THROW((cxx14::shared_ptr<int>(empty)), cxx14::bad_weak_ptr);
  EXPECT_EQ(0, empty.lock().get());

  cxx14::shared_ptr<int> p(new int(1));
  cxx14::weak_ptr<int> w(p);
  EXPECT_FALSE(w.expired());
  p.reset();
  EXPECT_TRUE(w.expired());
  EXPECT_THROW((cxx14::shared_ptr<int>(w)), cxx14::bad_weak_ptr);
  EXPECT_EQ(0, w.lock().get());
}

TEST(SmartPtrHuntR2, EsftCopyAliasAndUniquePtrBinding)
{
  cxx14::shared_ptr<esft_owner> p(new esft_owner());
  cxx14::shared_ptr<esft_owner> from_self = p->shared_from_this();
  EXPECT_EQ(p.get(), from_self.get());
  EXPECT_EQ(2L, p.use_count());

  esft_owner copy(*p);
  EXPECT_THROW(copy.shared_from_this(), cxx14::bad_weak_ptr);
  EXPECT_EQ(p.get(), p->shared_from_this().get());

  cxx14::shared_ptr<esft_owner> alias(p, p.get());
  EXPECT_EQ(p.get(), alias->shared_from_this().get());

  cxx14::unique_ptr<esft_owner> u(new esft_owner());
  cxx14::shared_ptr<esft_owner> from_unique(cxx14::move(u));
  EXPECT_EQ(0, u.get());
  cxx14::shared_ptr<esft_owner> again = from_unique->shared_from_this();
  EXPECT_EQ(from_unique.get(), again.get());
  EXPECT_EQ(2L, from_unique.use_count());
}

TEST(SmartPtrHuntR2, ConstMakeSharedAndAllocateShared)
{
  cxx14::shared_ptr<const int> a = cxx14::make_shared<const int>(5);
  ASSERT_TRUE(a.get() != 0);
  EXPECT_EQ(5, *a);
  EXPECT_EQ(1L, a.use_count());

  cxx14::shared_ptr<const int> b =
      cxx14::allocate_shared<const int>(cxx14::allocator<int>(), 6);
  ASSERT_TRUE(b.get() != 0);
  EXPECT_EQ(6, *b);

  cxx14::shared_ptr<const esft_owner> c = cxx14::make_shared<const esft_owner>();
  ASSERT_TRUE(c.get() != 0);
  EXPECT_EQ(1, c->v);
}

TEST(SmartPtrHuntR2, ArrayFixedBoundAndElementAlias)
{
  counted_element::live = 0;
  {
    cxx14::shared_ptr<counted_element[]> arr(new counted_element[3]);
    EXPECT_EQ(3, counted_element::live);
    cxx14::shared_ptr<counted_element> elem(arr, arr.get() + 1);
    EXPECT_EQ(arr.get() + 1, elem.get());
    EXPECT_EQ(2L, arr.use_count());
    EXPECT_EQ(2L, elem.use_count());
  }
  EXPECT_EQ(0, counted_element::live);

  cxx14::shared_ptr<int[3]> fixed(new int[3]);
  ASSERT_TRUE(fixed.get() != 0);
  fixed.get()[0] = 7;
  EXPECT_EQ(7, fixed.get()[0]);
  cxx14::shared_ptr<int[3]> fixed_copy(fixed);
  EXPECT_EQ(2L, fixed.use_count());
}

TEST(SmartPtrHuntR2, SelfAssignSwapAndMoveSafety)
{
  cxx14::shared_ptr<int> p(new int(3));
  cxx14::shared_ptr<int> keep(p);
  cxx14::shared_ptr<int>& p_alias = p;
  p = p_alias;
  EXPECT_EQ(3, *p);
  EXPECT_EQ(2L, p.use_count());

  p.swap(p);
  EXPECT_EQ(3, *p);

  keep.reset();
  cxx14::shared_ptr<int> moved(cxx14::move(p));
  EXPECT_EQ(0, p.get());
  EXPECT_EQ(0L, p.use_count());
  EXPECT_EQ(3, *moved);

  cxx14::weak_ptr<int> w(moved);
  cxx14::weak_ptr<int>& w_alias = w;
  w = w_alias;
  EXPECT_EQ(1L, w.use_count());
  EXPECT_FALSE(w.expired());
  w.swap(w);
  EXPECT_EQ(1L, w.use_count());
}
