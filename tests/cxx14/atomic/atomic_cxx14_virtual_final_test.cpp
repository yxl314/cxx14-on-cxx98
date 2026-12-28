// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>

#include <atomic>
#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

typedef cx::atomic<int> cxx_int;
typedef cx::atomic<bool> cxx_bool;
typedef cx::atomic<long long> cxx_llong;
typedef cx::atomic<int *> cxx_ptr;
typedef cx::atomic_flag cxx_flag;
typedef cx::CXX14_ATOMIC_BASE<int> cxx_base_int;
typedef cx::CXX14_ATOMIC_BASE<int *> cxx_base_ptr;
typedef cx::CXX14_ATOMIC_FLAG_BASE cxx_flag_base;
typedef cx::CXX14_ATOMIC_LOCK_GUARD<cx::spinlock> cxx_lock_guard;

typedef std::atomic<int> std_int;
typedef std::atomic<bool> std_bool;
typedef std::atomic<long long> std_llong;
typedef std::atomic<int *> std_ptr;
typedef std::atomic_flag std_flag;

struct derived_atomic_int : cxx_int
{
  derived_atomic_int() : cxx_int(7) {}
};

struct derived_atomic_bool : cxx_bool
{
  derived_atomic_bool() : cxx_bool(true) {}
};

struct derived_atomic_llong : cxx_llong
{
  derived_atomic_llong() : cxx_llong(5LL) {}
};

struct derived_atomic_ptr : cxx_ptr
{
  derived_atomic_ptr() : cxx_ptr(0) {}
};

struct derived_atomic_flag : cxx_flag
{
  derived_atomic_flag() : cxx_flag() {}
};

struct derived_base_int : cxx_base_int
{
  derived_base_int() : cxx_base_int(3) {}
};

struct derived_base_ptr : cxx_base_ptr
{
  derived_base_ptr() : cxx_base_ptr(0) {}
};

struct derived_spinlock : cx::spinlock
{
  derived_spinlock() : cx::spinlock() {}
};

struct poly_base
{
  virtual ~poly_base() {}
  virtual int kind() const { return 0; }
};

struct poly_derived : poly_base
{
  int kind() const override { return 1; }
};

struct poly_atomic_holder : poly_base
{
  cx::atomic<int> counter;

  poly_atomic_holder() : counter(0) {}

  int kind() const override { return 2; }

  void bump() { counter.fetch_add(1); }
};

struct final_atomic_holder final
{
  cx::atomic<int> value;

  final_atomic_holder() : value(0) {}

  int get() const { return value.load(); }
};

TEST(AtomicCxx14VirtualFinal, AtomicFamilyIsNonPolymorphicNonFinal)
{
derived_atomic_int d;
  cx::atomic<int> *base = &d;
  EXPECT_EQ(7, base->load());
}

TEST(AtomicCxx14VirtualFinal, PublicInheritanceAndUserDerivationWork)
{
  derived_atomic_int di;
  EXPECT_EQ(7, di.load());
  di.store(11);
  cx::atomic<int> *ibase = &di;
  ibase->fetch_add(1);
  EXPECT_EQ(12, di.load());
  EXPECT_EQ(12, static_cast<int>(di));
  cx::CXX14_ATOMIC_BASE<int> *bbase = &di;
  bbase->store(20);
  EXPECT_EQ(20, di.load());

  derived_atomic_bool db;
  EXPECT_TRUE(db.load());
  db.store(false);
  EXPECT_FALSE(db.load());

  derived_atomic_llong dl;
  EXPECT_EQ(5LL, dl.load());
  dl.fetch_add(3);
  cx::atomic<long long> *lbase = &dl;
  EXPECT_EQ(8LL, lbase->load());
  lbase->fetch_sub(2);
  EXPECT_EQ(6LL, dl.load());

  int slots[3] = {0, 0, 0};
  derived_atomic_ptr dp;
  EXPECT_TRUE(dp.load() == 0);
  dp.store(&slots[0]);
  cx::atomic<int *> *pbase = &dp;
  EXPECT_EQ(&slots[0], pbase->load());
  pbase->fetch_add(2);
  EXPECT_EQ(&slots[2], dp.load());
  EXPECT_EQ(&slots[1], dp.load() - 1);

  derived_atomic_flag df;
  EXPECT_FALSE(df.test_and_set());
  EXPECT_TRUE(df.test_and_set());
  df.clear();
  EXPECT_FALSE(df.test_and_set());
  cx::atomic_flag *fbase = &df;
  EXPECT_TRUE(fbase->test_and_set());
  fbase->clear();

  derived_base_int dbi;
  EXPECT_EQ(3, dbi.load());
  cx::CXX14_ATOMIC_BASE<int> *bb = &dbi;
  bb->store(4);
  EXPECT_EQ(4, dbi.load());
  EXPECT_EQ(4, static_cast<int>(dbi));

  int anchor = 9;
  derived_base_ptr dbp;
  EXPECT_TRUE(dbp.load() == 0);
  dbp.store(&anchor);
  EXPECT_EQ(&anchor, dbp.load());

  derived_spinlock ds;
  ds.lock();
  ds.unlock();
  cx::spinlock *sbase = &ds;
  EXPECT_TRUE(sbase->try_lock());
  sbase->unlock();
  {
    cx::CXX14_ATOMIC_LOCK_GUARD<cx::spinlock> guard(ds);
    EXPECT_FALSE(ds.try_lock());
  }
  EXPECT_TRUE(ds.try_lock());
  ds.unlock();
}

TEST(AtomicCxx14VirtualFinal, OverrideAndFinalComposeWithAtomicMembers)
{
  poly_derived pd;
  poly_base *pb = &pd;
  EXPECT_EQ(1, pb->kind());
poly_atomic_holder *holder = new poly_atomic_holder();
  poly_base *holder_base = holder;
  holder->bump();
  holder->bump();
  EXPECT_EQ(2, holder_base->kind());
  EXPECT_EQ(2, holder->counter.load());
  delete holder_base;

  final_atomic_holder fh;
  fh.value.store(6);
  EXPECT_EQ(6, fh.get());
  fh.value.fetch_add(4);
  EXPECT_EQ(10, fh.get());
}

}
