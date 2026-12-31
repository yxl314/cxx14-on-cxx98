// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>


#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

TEST(AtomicSpecialMembers, CvCopyAssignmentBoundary)
{
  typedef cxx14::atomic<int> ai;
  typedef cxx14::CXX14_ATOMIC_BASE<int> ib;

  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ai &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const volatile ai &, ai &>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ai &, int>::value));

  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ib &, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<ib &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ib &, int>::value));
}

TEST(AtomicSpecialMembers, ValueConstructionAndAssignmentStillWork)
{
  cxx14::atomic<int> a(1);
  a = 5;
  EXPECT_EQ(5, a.load());
  a += 3;
  ++a;
  EXPECT_EQ(9, a.load());

  volatile cxx14::atomic<int> va(1);
  va = 6;
  va += 2;
  ++va;
  EXPECT_EQ(9, va.load());

  cxx14::atomic<char> c('a');
  c = 'z';
  EXPECT_EQ('z', c.load());

  cxx14::atomic<short> s(1);
  s = 2;
  EXPECT_EQ(2, s.load());

  cxx14::atomic<unsigned int> u(1);
  u = 3;
  EXPECT_EQ(3u, u.load());

  cxx14::atomic<bool> flag(false);
  flag = true;
  EXPECT_TRUE(flag.load());

  int x = 0;
  int y = 0;
  cxx14::atomic<int *> p(&x);
  p = &y;
  EXPECT_TRUE(p.load() == &y);

  cxx14::CXX14_ATOMIC_BASE<int> ib(4);
  ib = 6;
  EXPECT_EQ(6, ib.load());
  ib += 1;
  EXPECT_EQ(7, ib.load());
  volatile cxx14::CXX14_ATOMIC_BASE<int> vib(1);
  vib = 2;
  EXPECT_EQ(2, vib.load());

  int z = 0;
  int w = 0;
  cxx14::CXX14_ATOMIC_BASE<int *> pb(&z);
  pb = &w;
  EXPECT_TRUE(pb.load() == &w);
}

TEST(AtomicSpecialMembers, CopyInitAndConversionBoundaries)
{
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<bool>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int *>, int *>::value));

  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>,
                                   volatile cxx14::atomic<int> &>::value));

  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::CXX14_ATOMIC_BASE<int>, int>::value));
}

TEST(AtomicSpecialMembers, DefaultConstructionAndDestruction)
{

  cxx14::atomic<int> zi;
  cxx14::atomic<bool> zb;
  cxx14::atomic<int *> zp;
  cxx14::atomic_flag zf;
  EXPECT_EQ(0, zi.load());
  EXPECT_FALSE(zb.load());
  EXPECT_TRUE(zp.load() == 0);
  EXPECT_FALSE(zf.test_and_set());

  {
    cxx14::atomic<char> c(1);
    cxx14::atomic<short> s(2);
    cxx14::atomic<unsigned int> u(3);
    cxx14::atomic<int> i(4);
    cxx14::atomic<bool> b(true);
    int x = 0;
    cxx14::atomic<int *> p(&x);
    cxx14::atomic_flag f;
    cxx14::CXX14_ATOMIC_BASE<int> ib(5);
    cxx14::CXX14_ATOMIC_BASE<int *> pb(&x);
    EXPECT_EQ(1, c.load());
    EXPECT_EQ(2, s.load());
    EXPECT_EQ(3u, u.load());
    EXPECT_EQ(4, i.load());
    EXPECT_TRUE(b.load());
    EXPECT_TRUE(p.load() == &x);
    (void)f; (void)ib; (void)pb;
  }
}
