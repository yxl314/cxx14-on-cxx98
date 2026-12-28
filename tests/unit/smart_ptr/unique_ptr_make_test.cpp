// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::const_ref_ctor;
using smart_ptr_test_support::many_args;
using smart_ptr_test_support::mutable_ref_ctor;
using smart_ptr_test_support::throwing_ctor;
using smart_ptr_test_support::value_initialized;

}

TEST(UniquePtrMakeUnique, zero_args_value_initializes)
{
  cxx14::unique_ptr<value_initialized> p(
      cxx14::make_unique<value_initialized>());
  ASSERT_NE(static_cast<value_initialized*>(0), p.get());
  EXPECT_EQ(0, p->value);

  cxx14::unique_ptr<many_args> m(cxx14::make_unique<many_args>());
  ASSERT_NE(static_cast<many_args*>(0), m.get());
  EXPECT_EQ(0, m->arity);
  EXPECT_EQ(0, m->sum);
}

TEST(UniquePtrMakeUnique, arities_one_to_eight)
{
  cxx14::unique_ptr<many_args> a1(cxx14::make_unique<many_args>(1));
  EXPECT_EQ(1, a1->arity);
  EXPECT_EQ(1, a1->sum);

  cxx14::unique_ptr<many_args> a2(cxx14::make_unique<many_args>(1, 2));
  EXPECT_EQ(2, a2->arity);
  EXPECT_EQ(3, a2->sum);

  cxx14::unique_ptr<many_args> a3(cxx14::make_unique<many_args>(1, 2, 3));
  EXPECT_EQ(3, a3->arity);
  EXPECT_EQ(6, a3->sum);

  cxx14::unique_ptr<many_args> a4(cxx14::make_unique<many_args>(1, 2, 3, 4));
  EXPECT_EQ(4, a4->arity);
  EXPECT_EQ(10, a4->sum);

  cxx14::unique_ptr<many_args> a5(cxx14::make_unique<many_args>(1, 2, 3, 4, 5));
  EXPECT_EQ(5, a5->arity);
  EXPECT_EQ(15, a5->sum);

  cxx14::unique_ptr<many_args> a6(
      cxx14::make_unique<many_args>(1, 2, 3, 4, 5, 6));
  EXPECT_EQ(6, a6->arity);
  EXPECT_EQ(21, a6->sum);

  cxx14::unique_ptr<many_args> a7(
      cxx14::make_unique<many_args>(1, 2, 3, 4, 5, 6, 7));
  EXPECT_EQ(7, a7->arity);
  EXPECT_EQ(28, a7->sum);

  cxx14::unique_ptr<many_args> a8(
      cxx14::make_unique<many_args>(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(8, a8->arity);
  EXPECT_EQ(36, a8->sum);

  EXPECT_NE(a1.get(), a2.get());
  EXPECT_EQ(1, a1->arity);
}

TEST(UniquePtrMakeUnique, ref_unwraps_to_mutable_lvalue)
{
  int referred = 31;
  cxx14::unique_ptr<mutable_ref_ctor> p(
      cxx14::make_unique<mutable_ref_ctor>(cxx14::ref(referred)));
  ASSERT_NE(static_cast<mutable_ref_ctor*>(0), p.get());
  ASSERT_NE(static_cast<int*>(0), p->referred);
  EXPECT_EQ(&referred, p->referred);
  *p->referred = 32;
  EXPECT_EQ(32, referred);

  cxx14::unique_ptr<many_args> m(
      cxx14::make_unique<many_args>(cxx14::ref(referred)));
  EXPECT_EQ(32, m->sum);
}

TEST(UniquePtrMakeUnique, cref_unwraps_to_const_lvalue)
{
  int referred = 41;
  cxx14::unique_ptr<const_ref_ctor> p(
      cxx14::make_unique<const_ref_ctor>(cxx14::cref(referred)));
  ASSERT_NE(static_cast<const_ref_ctor*>(0), p.get());
  EXPECT_EQ(&referred, p->referred);
}

TEST(UniquePtrMakeUnique, raw_lvalue_forwarded_by_const_reference)
{
  int value = 7;
  cxx14::unique_ptr<many_args> p(cxx14::make_unique<many_args>(value));
  ASSERT_NE(static_cast<many_args*>(0), p.get());
  EXPECT_EQ(7, p->sum);
  value = 8;
  EXPECT_EQ(7, p->sum);

  const int const_value = 9;
  cxx14::unique_ptr<many_args> q(cxx14::make_unique<many_args>(const_value));
  EXPECT_EQ(9, q->sum);
}

TEST(UniquePtrMakeUnique, ctor_throw_rolls_back_allocation)
{
  throwing_ctor::reset();
  bool threw = false;
  try
    {
      cxx14::unique_ptr<throwing_ctor> p(cxx14::make_unique<throwing_ctor>(1));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 11);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::attempts());
  EXPECT_EQ(1, throwing_ctor::allocations());
  EXPECT_EQ(1, throwing_ctor::frees());

  throwing_ctor::reset();
  threw = false;
  try
    {
      cxx14::unique_ptr<throwing_ctor> p(
          cxx14::make_unique<throwing_ctor>(1, 2, 3));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 13);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::allocations());
  EXPECT_EQ(1, throwing_ctor::frees());

  throwing_ctor::reset();
  threw = false;
  try
    {
      cxx14::unique_ptr<throwing_ctor> p(
          cxx14::make_unique<throwing_ctor>(1, 2, 3, 4, 5, 6, 7, 8));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 18);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::allocations());
  EXPECT_EQ(1, throwing_ctor::frees());
}
