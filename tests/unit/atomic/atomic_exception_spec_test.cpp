// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

template <typename A>
void exercise_integral_throw_spec()
{
  typedef typename A::value_type value_type;
  const value_type one = static_cast<value_type>(1);
  const value_type two = static_cast<value_type>(2);
  const value_type three = static_cast<value_type>(3);

  try
  {
    A def;
    EXPECT_EQ(static_cast<value_type>(0), def.load());

    A a(two);
    EXPECT_EQ(two, static_cast<value_type>(a));
    a.store(two);
    EXPECT_EQ(two, a.load());
    EXPECT_EQ(two, a.exchange(three));
    EXPECT_EQ(three, a.load());

    value_type expected = three;
    EXPECT_TRUE(a.compare_exchange_strong(expected, two));
    EXPECT_EQ(two, a.load());
    expected = two;
    EXPECT_TRUE(a.compare_exchange_weak(expected, one));
    EXPECT_EQ(one, a.load());

    EXPECT_EQ(one, a.fetch_add(one));
    EXPECT_EQ(two, a.fetch_sub(one));
    EXPECT_EQ(one, a.fetch_or(two));
    EXPECT_EQ(three, a.fetch_and(one));
    EXPECT_EQ(one, a.fetch_xor(three));
    EXPECT_EQ(two, a.load());

    A c(one);
    EXPECT_EQ(one, c++);
    EXPECT_EQ(two, static_cast<value_type>(c));
    EXPECT_EQ(three, ++c);
    EXPECT_EQ(three, c--);
    EXPECT_EQ(two, static_cast<value_type>(c));
    EXPECT_EQ(one, --c);
    EXPECT_EQ(three, (c += two));
    EXPECT_EQ(one, (c -= two));
    EXPECT_EQ(one, (c &= three));
    EXPECT_EQ(three, (c |= two));
    EXPECT_EQ(two, (c ^= one));
    EXPECT_EQ(two, static_cast<value_type>(c));

    const A ca(three);
    EXPECT_EQ(three, ca.load());
    EXPECT_EQ(three, static_cast<value_type>(ca));

    volatile A va(one);
    EXPECT_EQ(one, va.load());
    EXPECT_EQ(one, static_cast<value_type>(va));
    va.store(two);
    EXPECT_EQ(two, va.load());
    EXPECT_EQ(two, va.exchange(three));
    expected = three;
    EXPECT_TRUE(va.compare_exchange_strong(expected, two));
    expected = two;
    EXPECT_TRUE(va.compare_exchange_weak(expected, one));
    EXPECT_EQ(one, va.load());
    EXPECT_EQ(one, va.fetch_add(one));
    EXPECT_EQ(two, va.fetch_sub(one));
    EXPECT_EQ(one, va.fetch_and(three));
    EXPECT_EQ(one, va.fetch_or(two));
    EXPECT_EQ(three, va.fetch_xor(one));
    EXPECT_EQ(two, va.load());
    va = one;
    EXPECT_EQ(one, static_cast<value_type>(va));
    EXPECT_EQ(one, va++);
    EXPECT_EQ(two, va--);
    EXPECT_EQ(two, ++va);
    EXPECT_EQ(one, --va);
    va += two;
    EXPECT_EQ(three, static_cast<value_type>(va));
    va -= two;
    EXPECT_EQ(one, static_cast<value_type>(va));
    va |= two;
    EXPECT_EQ(three, static_cast<value_type>(va));
    va &= one;
    EXPECT_EQ(one, static_cast<value_type>(va));
    va ^= three;
    EXPECT_EQ(two, static_cast<value_type>(va));
  }
  catch (...)
  {
    FAIL() << "throw() 声明的整型原子操作抛出了异常";
  }
}

template <typename A>
void exercise_integral_free_functions_throw_spec()
{
  typedef typename A::value_type value_type;
  const value_type one = static_cast<value_type>(1);
  const value_type two = static_cast<value_type>(2);
  const value_type three = static_cast<value_type>(3);

  try
  {
    A a(one);
    (void)cxx14::atomic_is_lock_free(&a);
    cxx14::atomic_store(&a, two);
    EXPECT_EQ(two, cxx14::atomic_load(&a));
    EXPECT_EQ(two, cxx14::atomic_exchange(&a, three));
    value_type expected = three;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &expected, two));
    expected = two;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &expected, one));
    EXPECT_EQ(one, cxx14::atomic_fetch_add(&a, one));
    EXPECT_EQ(two, cxx14::atomic_fetch_sub(&a, one));
    EXPECT_EQ(one, cxx14::atomic_fetch_or(&a, two));
    EXPECT_EQ(three, cxx14::atomic_fetch_and(&a, one));
    EXPECT_EQ(one, cxx14::atomic_fetch_xor(&a, three));

    volatile A va(one);
    (void)cxx14::atomic_is_lock_free(&va);
    cxx14::atomic_store(&va, two);
    EXPECT_EQ(two, cxx14::atomic_load(&va));
    EXPECT_EQ(two, cxx14::atomic_exchange(&va, three));
    expected = three;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&va, &expected, two));
    expected = two;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&va, &expected, one));
    EXPECT_EQ(one, cxx14::atomic_fetch_add(&va, one));
    EXPECT_EQ(two, cxx14::atomic_fetch_sub(&va, one));
  }
  catch (...)
  {
    FAIL() << "throw() 声明的整型原子自由函数抛出了异常";
  }
}

}

TEST(AtomicExceptionSpec, IntegralSpecializationsDoNotThrow)
{
  exercise_integral_throw_spec<cxx14::atomic_char>();
  exercise_integral_throw_spec<cxx14::atomic_schar>();
  exercise_integral_throw_spec<cxx14::atomic_uchar>();
  exercise_integral_throw_spec<cxx14::atomic_short>();
  exercise_integral_throw_spec<cxx14::atomic_ushort>();
  exercise_integral_throw_spec<cxx14::atomic_int>();
  exercise_integral_throw_spec<cxx14::atomic_uint>();
  exercise_integral_throw_spec<cxx14::atomic_long>();
  exercise_integral_throw_spec<cxx14::atomic_ulong>();
  exercise_integral_throw_spec<cxx14::atomic_llong>();
  exercise_integral_throw_spec<cxx14::atomic_ullong>();
  exercise_integral_throw_spec<cxx14::atomic_wchar_t>();
  cxx14::atomic_int probe(5);
  EXPECT_EQ(5, probe.load());
}

TEST(AtomicExceptionSpec, IntegralFreeFunctionsDoNotThrow)
{
  exercise_integral_free_functions_throw_spec<cxx14::atomic_int>();
  exercise_integral_free_functions_throw_spec<cxx14::atomic_llong>();
  cxx14::atomic_int probe(1);
  cxx14::atomic_store(&probe, 7);
  EXPECT_EQ(7, cxx14::atomic_load(&probe));
}

TEST(AtomicExceptionSpec, BoolPointerAndFlagDoNotThrow)
{
  int values[5] = {0, 1, 2, 3, 4};
  int &v1 = values[1];
  int &v2 = values[2];
  int &v3 = values[3];

  try
  {
    cxx14::atomic<bool> b(true);
    EXPECT_TRUE(static_cast<bool>(b));
    b.store(false);
    EXPECT_FALSE(b.load());
    EXPECT_FALSE(b.exchange(true));
    bool expected_b = true;
    EXPECT_TRUE(b.compare_exchange_strong(expected_b, false));
    expected_b = false;
    EXPECT_TRUE(b.compare_exchange_weak(expected_b, true));
    const cxx14::atomic<bool> cb(true);
    EXPECT_TRUE(cb.load());
    volatile cxx14::atomic<bool> vb(false);
    vb.store(true);
    EXPECT_TRUE(vb.load());
    EXPECT_TRUE(vb.exchange(false));
    expected_b = false;
    EXPECT_TRUE(vb.compare_exchange_strong(expected_b, true));
    expected_b = true;
    EXPECT_TRUE(vb.compare_exchange_weak(expected_b, false));

    cxx14::atomic<int *> p(&v1);
    EXPECT_TRUE(p.load() == &v1);
    p.store(&v2);
    EXPECT_TRUE(p.exchange(&v3) == &v2);
    int *expected_p = &v3;
    EXPECT_TRUE(p.compare_exchange_strong(expected_p, &v2));
    expected_p = &v2;
    EXPECT_TRUE(p.compare_exchange_weak(expected_p, &v3));
    EXPECT_TRUE(p.fetch_add(1) == &v3);
    EXPECT_TRUE(p.fetch_sub(1) == &v3 + 1);
    EXPECT_TRUE(p.load() == &v3);
    EXPECT_TRUE(p++ == &v3);
    EXPECT_TRUE(p.load() == &v3 + 1);
    EXPECT_TRUE(--p == &v3);
    EXPECT_TRUE((p += 1) == &v3 + 1);
    EXPECT_TRUE((p -= 1) == &v3);
    cxx14::atomic<int *> cp(&v1);
    EXPECT_TRUE(static_cast<int *>(cp) == &v1);
    volatile cxx14::atomic<int *> vp(&v1);
    EXPECT_TRUE(static_cast<int *>(vp) == &v1);
    vp.store(&v2);
    EXPECT_TRUE(vp.load() == &v2);
    EXPECT_TRUE(vp.exchange(&v3) == &v2);
    expected_p = &v3;
    EXPECT_TRUE(vp.compare_exchange_strong(expected_p, &v2));
    expected_p = &v2;
    EXPECT_TRUE(vp.compare_exchange_weak(expected_p, &v3));

    cxx14::atomic_flag f;
    EXPECT_FALSE(f.test_and_set());
    EXPECT_TRUE(f.test_and_set());
    f.clear();
    EXPECT_FALSE(f.test_and_set());
    volatile cxx14::atomic_flag vf;
    EXPECT_FALSE(vf.test_and_set());
    EXPECT_TRUE(vf.test_and_set());
    vf.clear();
    EXPECT_FALSE(vf.test_and_set());
  }
  catch (...)
  {
    FAIL() << "throw() 声明的 bool/指针/flag 原子操作抛出了异常";
  }

  try
  {
    cxx14::atomic_int a(1);
    int expected = 3;
    cxx14::atomic_store(&a, 2);
    EXPECT_EQ(2, cxx14::atomic_load(&a));
    EXPECT_EQ(2, cxx14::atomic_exchange(&a, 3));
    EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &expected, 4));
    expected = 4;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &expected, 5));

    cxx14::atomic<int *> p(&v1);
    EXPECT_TRUE(cxx14::atomic_load(&p) == &v1);
    cxx14::atomic_store(&p, &v2);
    EXPECT_TRUE(cxx14::atomic_exchange(&p, &v3) == &v2);
    int *expected_p = &v3;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&p, &expected_p, &v1));
    expected_p = &v1;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&p, &expected_p, &v2));
    EXPECT_TRUE(cxx14::atomic_fetch_add(&p, 1) == &v2);
    EXPECT_TRUE(cxx14::atomic_fetch_sub(&p, 1) == &v2 + 1);
    EXPECT_TRUE(cxx14::atomic_fetch_add(&p, -1) == &v2);

    cxx14::atomic_flag f;
    cxx14::atomic_flag_clear(&f);
    EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
    EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&f));
    cxx14::atomic_flag_clear(&f);
    volatile cxx14::atomic_flag vf;
    cxx14::atomic_flag_clear(&vf);
    EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&vf));
    EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&vf));
    cxx14::atomic_flag_clear(&vf);
  }
  catch (...)
  {
    FAIL() << "throw() 声明的指针/flag 自由函数抛出了异常";
  }
}

TEST(AtomicExceptionSpec, Cxx98NothrowTraitsMatchThrowSpec)
{
  using cxx14::is_nothrow_assignable;
  using cxx14::is_nothrow_constructible;
  using cxx14::is_nothrow_copy_constructible;
  using cxx14::is_nothrow_default_constructible;
  using cxx14::is_nothrow_destructible;
  using cxx14::is_nothrow_move_constructible;

  EXPECT_FALSE((is_nothrow_constructible<cxx14::atomic_int, const cxx14::atomic_int &>::value));
  EXPECT_FALSE((is_nothrow_constructible<cxx14::atomic_bool, const cxx14::atomic_bool &>::value));
  EXPECT_FALSE((is_nothrow_constructible<cxx14::atomic<int *>, const cxx14::atomic<int *> &>::value));

  EXPECT_TRUE((is_nothrow_destructible<cxx14::atomic_int>::value));
  EXPECT_TRUE((is_nothrow_destructible<cxx14::atomic_bool>::value));
  EXPECT_TRUE((is_nothrow_destructible<cxx14::atomic<int *> >::value));
  EXPECT_TRUE((is_nothrow_destructible<cxx14::atomic_flag>::value));

  EXPECT_FALSE((is_nothrow_assignable<cxx14::atomic_int &, const cxx14::atomic_int &>::value));
  EXPECT_FALSE((is_nothrow_assignable<volatile cxx14::atomic_int &,
                                      const cxx14::atomic_int &>::value));
  EXPECT_FALSE((is_nothrow_assignable<cxx14::atomic_flag &, cxx14::atomic_flag>::value));
  EXPECT_FALSE((is_nothrow_assignable<volatile cxx14::atomic_flag &,
                                      cxx14::atomic_flag>::value));

  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::atomic_int>::value));
  EXPECT_FALSE((is_nothrow_move_constructible<cxx14::atomic_int>::value));
  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::atomic_bool>::value));
  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::atomic<int *> >::value));
  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::atomic_flag>::value));

  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::CXX14_ATOMIC_BASE<int> >::value));
  EXPECT_FALSE((is_nothrow_copy_constructible<cxx14::CXX14_ATOMIC_BASE<int *> >::value));
}

TEST(AtomicExceptionSpec, SingleConstVolatileConversionMemberPointerForm)
{
  int (cxx14::atomic<int>::*to_int)() const volatile =
      &cxx14::atomic<int>::operator int;
  bool (cxx14::atomic<bool>::*to_bool)() const volatile =
      &cxx14::atomic<bool>::operator bool;
  int *(cxx14::atomic<int *>::*to_ptr)() const volatile =
      &cxx14::atomic<int *>::operator int *;

  cxx14::atomic<int> a(7);
  const cxx14::atomic<int> ca(8);
  volatile cxx14::atomic<int> va(9);
  const volatile cxx14::atomic<int> cva(10);
  EXPECT_EQ(7, (a.*to_int)());
  EXPECT_EQ(8, (ca.*to_int)());
  EXPECT_EQ(9, (va.*to_int)());
  EXPECT_EQ(10, (cva.*to_int)());

  cxx14::atomic<bool> b(true);
  const cxx14::atomic<bool> cb(false);
  volatile cxx14::atomic<bool> vb(true);
  const volatile cxx14::atomic<bool> cvb(false);
  EXPECT_TRUE((b.*to_bool)());
  EXPECT_FALSE((cb.*to_bool)());
  EXPECT_TRUE((vb.*to_bool)());
  EXPECT_FALSE((cvb.*to_bool)());

  int v1 = 1;
  int v2 = 2;
  cxx14::atomic<int *> p(&v1);
  const cxx14::atomic<int *> cp(&v2);
  volatile cxx14::atomic<int *> vp(&v1);
  const volatile cxx14::atomic<int *> cvp(&v2);
  EXPECT_TRUE((p.*to_ptr)() == &v1);
  EXPECT_TRUE((cp.*to_ptr)() == &v2);
  EXPECT_TRUE((vp.*to_ptr)() == &v1);
  EXPECT_TRUE((cvp.*to_ptr)() == &v2);

  int (cxx14::CXX14_ATOMIC_BASE<int>::*base_to_int)() const volatile =
      &cxx14::CXX14_ATOMIC_BASE<int>::operator int;
  cxx14::atomic<int> derived(11);
  const volatile cxx14::atomic<int> derived_cv(12);
  EXPECT_EQ(11, (derived.*base_to_int)());
  EXPECT_EQ(12, (derived_cv.*base_to_int)());
}

TEST(AtomicExceptionSpec, VolatilePointerBaseCompareExchangeWeakDelegatesStrong)
{
  int v1 = 1;
  int v2 = 2;
  cxx14::CXX14_ATOMIC_BASE<int *> base(&v1);
  volatile cxx14::CXX14_ATOMIC_BASE<int *> *volatile_base = &base;

  int *expected = &v1;
  EXPECT_TRUE(volatile_base->compare_exchange_weak(expected, &v2));
  EXPECT_TRUE(base.load() == &v2);
  EXPECT_TRUE(expected == &v1);

  expected = &v1;
  EXPECT_FALSE(volatile_base->compare_exchange_weak(expected, &v1));
  EXPECT_TRUE(base.load() == &v2);
  EXPECT_TRUE(expected == &v2);

  expected = &v2;
  EXPECT_TRUE(volatile_base->compare_exchange_strong(expected, &v1));
  EXPECT_TRUE(base.load() == &v1);
}
