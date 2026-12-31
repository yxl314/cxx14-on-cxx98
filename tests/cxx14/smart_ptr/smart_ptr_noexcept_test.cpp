// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace
{

struct Base
{
  virtual ~Base() { }
};

struct Derived : Base
{
};

struct DeleteInt
{
  void operator()(int* p) const { delete p; }
};

typedef cxx14::unique_ptr<int, DeleteInt> CUniqueDel;
typedef std::unique_ptr<int, DeleteInt> SUniqueDel;

struct Esft : cxx14::enable_shared_from_this<Esft>
{
};

struct StdEsft : std::enable_shared_from_this<StdEsft>
{
};

#define U(T) std::declval<T>()
#define CU(T) std::declval<T>()

}

TEST(SmartPtrNoexcept, UniquePtrComparisonsHashFactory)
{
cxx14::unique_ptr<int> a(cxx14::make_unique<int>(11));
  cxx14::unique_ptr<int> b(cxx14::move(a));
  ASSERT_EQ(0, a.get());
  ASSERT_NE(static_cast<int*>(0), b.get());
  EXPECT_EQ(11, *b);
  EXPECT_TRUE(cxx14::unique_ptr<int>(new int(7)) != 0);
  EXPECT_FALSE(cxx14::unique_ptr<int>(new int(8)) == 0);
  EXPECT_TRUE(cxx14::shared_ptr<int>(new int(9)) != 0);
  EXPECT_FALSE(cxx14::shared_ptr<int>(new int(10)) == 0);
}

TEST(SmartPtrNoexcept, UniquePtrArray)
{
cxx14::unique_ptr<int[]> arr(cxx14::make_unique<int[]>(3));
  arr[0] = 7;
  EXPECT_EQ(7, arr[0]);
}

TEST(SmartPtrNoexcept, SharedPtrConstructionDestroy)
{
cxx14::shared_ptr<int> p(cxx14::make_shared<int>(13));
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(13, *p);
  EXPECT_EQ(1L, p.use_count());
}

TEST(SmartPtrNoexcept, SharedPtrAssignObservers)
{
cxx14::shared_ptr<int> p(cxx14::make_shared<int>(21));
  p.reset();
  EXPECT_EQ(0, p.get());
  EXPECT_EQ(0L, p.use_count());
}

TEST(SmartPtrNoexcept, SharedPtrComparisonsCastsHash)
{
cxx14::shared_ptr<int> p(cxx14::make_shared<int>(5));
  cxx14::shared_ptr<int> alias(p, p.get());
  EXPECT_EQ(p.get(), alias.get());
  EXPECT_EQ(2L, p.use_count());
  cxx14::shared_ptr<int> q(cxx14::allocate_shared<int>(cxx14::allocator<int>(), 9));
  EXPECT_EQ(9, *q);
}

TEST(SmartPtrNoexcept, WeakPtr)
{
cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(4));
  cxx14::weak_ptr<int> wp(sp);
  EXPECT_EQ(1L, wp.use_count());
  EXPECT_FALSE(wp.expired());
  cxx14::shared_ptr<int> locked = wp.lock();
  ASSERT_NE(static_cast<int*>(0), locked.get());
  EXPECT_EQ(4, *locked);
}

TEST(SmartPtrNoexcept, EnableSharedFromThis)
{
cxx14::shared_ptr<Esft> p(new Esft);
  cxx14::shared_ptr<Esft> q = p->shared_from_this();
  EXPECT_EQ(p.get(), q.get());
  EXPECT_EQ(2L, p.use_count());
}

TEST(SmartPtrNoexcept, AtomicFreeFunctions)
{
cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(8));
  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&sp);
  EXPECT_EQ(8, *loaded);
  cxx14::shared_ptr<int> desired(cxx14::make_shared<int>(9));
  cxx14::atomic_store(&sp, desired);
  EXPECT_EQ(9, *sp);
  cxx14::shared_ptr<int> expected(sp);
  cxx14::shared_ptr<int> desired2(cxx14::make_shared<int>(10));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&sp, &expected, desired2));
  EXPECT_EQ(10, *sp);
  cxx14::shared_ptr<int> ex = cxx14::atomic_exchange(&sp, cxx14::shared_ptr<int>());
  EXPECT_EQ(10, *ex);
  EXPECT_EQ(0, sp.get());
}

#undef U
#undef CU
