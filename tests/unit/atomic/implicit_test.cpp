// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>


#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

int pick_int_bool(int) { return 10; }
int pick_int_bool(bool) { return 20; }

int pick_ptr_bool(int *) { return 30; }
int pick_ptr_bool(bool) { return 40; }

int pick_cptr_bool(const int *) { return 50; }
int pick_cptr_bool(bool) { return 60; }

int take_const_atomic_ref(const cxx14::atomic<int> &a) { return a.load(); }

}

TEST(AtomicImplicit, ImplicitConversionFromAtomicValues)
{
  cxx14::atomic<int> a(42);
  int i = a;
  long l = a;
  double d = a;
  bool b = a;
  unsigned u = a;
  EXPECT_EQ(42, i);
  EXPECT_EQ(42L, l);
  EXPECT_EQ(42.0, d);
  EXPECT_TRUE(b);
  EXPECT_EQ(42u, u);
  EXPECT_EQ(42, static_cast<int>(a));
  EXPECT_EQ(42L, static_cast<long>(a));
  EXPECT_EQ(42, a + 0);
  EXPECT_EQ(43, a + 1);
  EXPECT_EQ(43, 1 + a);
  EXPECT_EQ(84, a * 2);
  EXPECT_EQ(21, a / 2);
  EXPECT_EQ(0, a % 2);
  EXPECT_TRUE(a == 42);
  EXPECT_TRUE(42 == a);
  EXPECT_TRUE(a != 41);
  EXPECT_TRUE(a < 43);
  EXPECT_EQ(43, -(-a - 1));
  EXPECT_EQ(42, ~(~a));
  EXPECT_EQ(43, a | 1);
  EXPECT_EQ(21, a >> 1);
  EXPECT_TRUE(static_cast<bool>(a));
  EXPECT_FALSE(!a);
  int ternary = a ? 1 : 0;
  EXPECT_EQ(1, ternary);
  int arr[4] = { 0, 0, 0, 0 };
  arr[a % 4] = 9;
  EXPECT_EQ(9, arr[2]);
  switch (a)
    {
    case 42:
      i = 100;
      break;
    default:
      i = -1;
      break;
    }
  EXPECT_EQ(100, i);

  volatile cxx14::atomic<int> vsw(3);
  int sw = 0;
  switch (vsw)
    {
    case 3:
      sw = 1;
      break;
    default:
      break;
    }
  EXPECT_EQ(1, sw);
  const volatile cxx14::atomic<int> cvsw(4);
  sw = 0;
  switch (cvsw)
    {
    case 4:
      sw = 2;
      break;
    default:
      break;
    }
  EXPECT_EQ(2, sw);
  cxx14::CXX14_ATOMIC_BASE<int> bsw(5);
  sw = 0;
  switch (bsw)
    {
    case 5:
      sw = 3;
      break;
    default:
      break;
    }
  EXPECT_EQ(3, sw);

  int assigned = (a = 7);
  EXPECT_EQ(7, assigned);
  EXPECT_EQ(7, static_cast<int>(a));
  int compound = (a += 3);
  EXPECT_EQ(10, compound);
  EXPECT_EQ(10, static_cast<int>(a));
  compound = (a |= 1);
  EXPECT_EQ(11, compound);
  compound = (a ^= 3);
  EXPECT_EQ(8, compound);

  const cxx14::atomic<int> ca(5);
  volatile cxx14::atomic<int> va(6);
  const volatile cxx14::atomic<int> cva(7);
  int ci = ca;
  int vi = va;
  int cvi = cva;
  EXPECT_EQ(5, ci);
  EXPECT_EQ(6, vi);
  EXPECT_EQ(7, cvi);
  EXPECT_EQ(7, va + 1);
  EXPECT_TRUE(va == 6);
  bool vbool = va;
  EXPECT_TRUE(vbool);

  cxx14::atomic<bool> ab(true);
  bool bb = ab;
  int bi = ab;
  double bd = ab;
  EXPECT_TRUE(bb);
  EXPECT_EQ(1, bi);
  EXPECT_EQ(1.0, bd);
  EXPECT_TRUE(ab == true);
  EXPECT_TRUE(true == ab);
  EXPECT_TRUE(ab && ab);
  EXPECT_FALSE(!ab);
  int btern = ab ? 5 : 6;
  EXPECT_EQ(5, btern);
  volatile cxx14::atomic<bool> vab(false);
  bool vb = vab;
  int vbi = vab;
  EXPECT_FALSE(vb);
  EXPECT_EQ(0, vbi);
  const volatile cxx14::atomic<bool> cvab(true);
  EXPECT_TRUE(static_cast<bool>(cvab));
  bool rb = (ab = false);
  EXPECT_FALSE(rb);
  EXPECT_FALSE(static_cast<bool>(ab));

  int v1 = 0;
  int v2 = 0;
  cxx14::atomic<int *> p(&v1);
  int *pi = p;
  bool pb = p;
  void *pv = p;
  const int *pc = p;
  EXPECT_TRUE(pi == &v1);
  EXPECT_TRUE(pb);
  EXPECT_TRUE(pv == &v1);
  EXPECT_TRUE(pc == &v1);
  EXPECT_TRUE(p == &v1);
  EXPECT_TRUE(&v1 == p);
  EXPECT_TRUE(p != 0);
  EXPECT_FALSE(0 == p);
  EXPECT_TRUE(p == &v1);
  EXPECT_FALSE(p == &v2);
  int arr2[2] = { 0, 0 };
  cxx14::atomic<int *> pa(&arr2[0]);
  EXPECT_TRUE(pa < &arr2[1]);
  int *pn = p + 1;
  EXPECT_TRUE(pn == &v1 + 1);
  const long diff = static_cast<long>(p - &v1);
  EXPECT_EQ(0L, diff);
  *p = 11;
  EXPECT_EQ(11, v1);
  p[0] = 12;
  EXPECT_EQ(12, v1);
  int *assigned_ptr = (p = &v2);
  EXPECT_TRUE(assigned_ptr == &v2);
  int *compound_ptr = (p += 1);
  EXPECT_TRUE(compound_ptr == &v2 + 1);
  compound_ptr = (p -= 1);
  EXPECT_TRUE(compound_ptr == &v2);
  int *nulled = (p = 0);
  EXPECT_TRUE(nulled == 0);
  EXPECT_FALSE(static_cast<bool>(p));
  volatile cxx14::atomic<int *> vp(&v1);
  int *vpi = vp;
  void *vpv = vp;
  EXPECT_TRUE(vpi == &v1);
  EXPECT_TRUE(vpv == &v1);
  const volatile cxx14::atomic<int *> cvp(&v1);
  EXPECT_TRUE(static_cast<int *>(cvp) == &v1);
  const int cv = 0;
  cxx14::atomic<const int *> cp(&cv);
  const int *cpi = cp;
  EXPECT_TRUE(cpi == &cv);

  cxx14::atomic<char> ac('x');
  char cc = ac;
  int cci = ac;
  EXPECT_EQ('x', cc);
  EXPECT_EQ(120, cci);
  cxx14::atomic<unsigned char> auc(200);
  unsigned char ucc = auc;
  int uci = auc;
  EXPECT_EQ(200, static_cast<int>(ucc));
  EXPECT_EQ(200, uci);
  cxx14::atomic<short> as(-3);
  short ss = as;
  long sl = as;
  EXPECT_EQ(-3, ss);
  EXPECT_EQ(-3L, sl);
  cxx14::atomic<unsigned int> au(7u);
  unsigned int uu = au;
  double ud = au;
  EXPECT_EQ(7u, uu);
  EXPECT_EQ(7.0, ud);
  cxx14::atomic<long> al(9L);
  long ll = al;
  double ld = al;
  EXPECT_EQ(9L, ll);
  EXPECT_EQ(9.0, ld);
  cxx14::atomic<wchar_t> aw(L'w');
  wchar_t ww = aw;
  int wi = aw;
  EXPECT_EQ(L'w', ww);
  EXPECT_EQ(static_cast<int>(L'w'), wi);
  typedef cxx14::atomic_llong::value_type llong_t;
  typedef cxx14::atomic_ullong::value_type ullong_t;
  cxx14::atomic_llong all(static_cast<llong_t>(11));
  llong_t llv = all;
  int lli = static_cast<int>(all);
  EXPECT_EQ(static_cast<llong_t>(11), llv);
  EXPECT_EQ(11, lli);
  cxx14::atomic_ullong aull(static_cast<ullong_t>(12));
  ullong_t ullv = aull;
  EXPECT_EQ(static_cast<ullong_t>(12), ullv);

  cxx14::CXX14_ATOMIC_BASE<int> ib(3);
  int ibv = ib;
  int iba = ib + 1;
  EXPECT_EQ(3, ibv);
  EXPECT_EQ(4, iba);
  EXPECT_TRUE(ib == 3);
  ib += 1;
  EXPECT_EQ(4, static_cast<int>(ib));
  volatile cxx14::CXX14_ATOMIC_BASE<int> vib(5);
  int vibv = vib;
  EXPECT_EQ(5, vibv);
  EXPECT_TRUE(vib + 1 == 6);
  cxx14::CXX14_ATOMIC_BASE<int *> ipb(&v1);
  int *ipv = ipb;
  EXPECT_TRUE(ipv == &v1);
  EXPECT_TRUE(ipb == &v1);
  EXPECT_FALSE(ipb == 0);
  volatile cxx14::CXX14_ATOMIC_BASE<int *> vipb(&v1);
  int *vipv = vipb;
  EXPECT_TRUE(vipv == &v1);
}

TEST(AtomicImplicit, ValueToAtomicImplicitConversionIsRejected)
{
  EXPECT_FALSE((bool)(cxx14::is_convertible<bool, cxx14::atomic_flag>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::atomic_flag>::value));

  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>, double>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<bool>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<bool>, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int *>, int *>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::atomic<int *>, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::atomic<int>, void *>::value));

  cxx14::atomic<int> a(5);
  double dv = 2.9;
  cxx14::atomic<int> a2(static_cast<int>(dv));
  cxx14::atomic<bool> b(true);
  cxx14::atomic<bool> b2(static_cast<bool>(2));
  int v = 0;
  cxx14::atomic<int *> p(&v);
  cxx14::atomic<int *> p0(0);
  EXPECT_EQ(5, a.load());
  EXPECT_EQ(2, a2.load());
  EXPECT_TRUE(b.load());
  EXPECT_TRUE(b2.load());
  EXPECT_TRUE(p.load() == &v);
  EXPECT_TRUE(p0.load() == 0);

  EXPECT_EQ(9, static_cast<cxx14::atomic<int> >(9).load());
}

TEST(AtomicImplicit, OverloadResolutionAndContexts)
{
  cxx14::atomic<int> a(2);
  cxx14::atomic<bool> b(true);
  int v = 0;
  cxx14::atomic<int *> p(&v);

  EXPECT_EQ(10, pick_int_bool(a));
  EXPECT_EQ(20, pick_int_bool(b));
  EXPECT_EQ(30, pick_ptr_bool(p));
  EXPECT_EQ(40, pick_ptr_bool(true));
  EXPECT_EQ(50, pick_cptr_bool(p));
  EXPECT_EQ(60, pick_cptr_bool(true));
  EXPECT_EQ(10, pick_int_bool(cxx14::atomic<int>(3)));
  EXPECT_EQ(20, pick_int_bool(cxx14::atomic<bool>(false)));
  volatile cxx14::atomic<int> va(1);
  EXPECT_EQ(10, pick_int_bool(va));

  EXPECT_EQ(5, take_const_atomic_ref(5));
  cxx14::atomic<int> lv(6);
  EXPECT_EQ(6, take_const_atomic_ref(lv));
}

TEST(AtomicImplicit, MoveOnlyAndSafeBoolBoundaries)
{

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::atomic<int>, int &>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::atomic<int>,
                                           const int &>::value));

  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::atomic<int>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::atomic<bool>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::atomic<int *>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::atomic<int>, void *>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::atomic<int *>, long>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::atomic<int>, int &>::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::atomic_flag, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<bool, cxx14::atomic_flag>::value));
  cxx14::atomic_flag f;
  EXPECT_FALSE(f.test_and_set());
  bool old = f.test_and_set();
  EXPECT_TRUE(old);
  f.clear();
  EXPECT_FALSE(f.test_and_set());
}

TEST(AtomicImplicit, DocumentedDClassInitializationBoundaries)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::atomic_flag, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::atomic_flag, int>::value));

  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<bool>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int *>, int *>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<bool, cxx14::atomic_flag>::value));

  cxx14::atomic<int> di;
  cxx14::atomic<bool> db;
  cxx14::atomic<int *> dp;
  cxx14::atomic_flag df;
  EXPECT_EQ(0, di.load());
  EXPECT_FALSE(db.load());
  EXPECT_TRUE(dp.load() == 0);
  EXPECT_FALSE(df.test_and_set());
}
