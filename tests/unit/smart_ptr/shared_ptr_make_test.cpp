// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：make_shared / allocate_shared 工厂（0~8 元、ref/cref 解包、回滚）。
//
// 契约行：S14、S15。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；断言对象 = 实参落位、use_count、分配器调用计次、异常类型。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::const_ref_ctor;
using smart_ptr_test_support::many_args;
using smart_ptr_test_support::mutable_ref_ctor;
using smart_ptr_test_support::throwing_ctor;
using smart_ptr_test_support::throwing_default;
using smart_ptr_test_support::tracking_allocator;
using smart_ptr_test_support::value_initialized;

} // namespace

// CONTRACT: smart_ptr:S14
// make_shared<T>()：0 元值初始化；use_count()==1。
TEST(SharedPtrMake, zero_args_value_initializes)
{
  cxx14::shared_ptr<value_initialized> p =
      cxx14::make_shared<value_initialized>();
  ASSERT_NE(static_cast<value_initialized*>(0), p.get());
  EXPECT_EQ(0, p->value);
  EXPECT_EQ(1L, p.use_count());

  cxx14::shared_ptr<many_args> m = cxx14::make_shared<many_args>();
  ASSERT_NE(static_cast<many_args*>(0), m.get());
  EXPECT_EQ(0, m->arity);
  EXPECT_EQ(0, m->sum);
}

// CONTRACT: smart_ptr:S14
// make_shared<T>(args...) 1~8 元：实参落位，单控制块、use_count()==1。
TEST(SharedPtrMake, arities_one_to_eight)
{
  cxx14::shared_ptr<many_args> a1 = cxx14::make_shared<many_args>(1);
  EXPECT_EQ(1, a1->arity);
  EXPECT_EQ(1, a1->sum);
  EXPECT_EQ(1L, a1.use_count());

  cxx14::shared_ptr<many_args> a2 = cxx14::make_shared<many_args>(1, 2);
  EXPECT_EQ(2, a2->arity);
  EXPECT_EQ(3, a2->sum);

  cxx14::shared_ptr<many_args> a3 = cxx14::make_shared<many_args>(1, 2, 3);
  EXPECT_EQ(3, a3->arity);
  EXPECT_EQ(6, a3->sum);

  cxx14::shared_ptr<many_args> a4 = cxx14::make_shared<many_args>(1, 2, 3, 4);
  EXPECT_EQ(4, a4->arity);
  EXPECT_EQ(10, a4->sum);

  cxx14::shared_ptr<many_args> a5 =
      cxx14::make_shared<many_args>(1, 2, 3, 4, 5);
  EXPECT_EQ(5, a5->arity);
  EXPECT_EQ(15, a5->sum);

  cxx14::shared_ptr<many_args> a6 =
      cxx14::make_shared<many_args>(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, a6->arity);
  EXPECT_EQ(21, a6->sum);

  cxx14::shared_ptr<many_args> a7 =
      cxx14::make_shared<many_args>(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, a7->arity);
  EXPECT_EQ(28, a7->sum);

  cxx14::shared_ptr<many_args> a8 =
      cxx14::make_shared<many_args>(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, a8->arity);
  EXPECT_EQ(36, a8->sum);

  EXPECT_NE(a1.get(), a2.get());
}

// CONTRACT: smart_ptr:S14
// cxx14::ref 解包为 T&：可绑定 ctor(T&) 并写穿透原左值。
TEST(SharedPtrMake, ref_unwraps_to_mutable_lvalue)
{
  int referred = 17;
  cxx14::shared_ptr<mutable_ref_ctor> p =
      cxx14::make_shared<mutable_ref_ctor>(cxx14::ref(referred));
  ASSERT_NE(static_cast<mutable_ref_ctor*>(0), p.get());
  EXPECT_EQ(&referred, p->referred);
  *p->referred = 18;
  EXPECT_EQ(18, referred);

  cxx14::shared_ptr<many_args> m =
      cxx14::make_shared<many_args>(cxx14::ref(referred));
  EXPECT_EQ(18, m->sum);
}

// CONTRACT: smart_ptr:S14
// cxx14::cref 解包为 const T&：可绑定 ctor(const T&)。
TEST(SharedPtrMake, cref_unwraps_to_const_lvalue)
{
  int referred = 19;
  cxx14::shared_ptr<const_ref_ctor> p =
      cxx14::make_shared<const_ref_ctor>(cxx14::cref(referred));
  ASSERT_NE(static_cast<const_ref_ctor*>(0), p.get());
  EXPECT_EQ(&referred, p->referred);
}

// CONTRACT: smart_ptr:S14
// 1 元裸非 const 左值转发（HUNT-MEMORY-REF-001）：目标构造需要 T& 时仍可工厂构造。
TEST(SharedPtrMake, bare_lvalue_constructs_mutable_ref_target)
{
  int referred = 21;
  cxx14::shared_ptr<mutable_ref_ctor> p =
      cxx14::make_shared<mutable_ref_ctor>(referred);
  ASSERT_NE(static_cast<mutable_ref_ctor*>(0), p.get());
  EXPECT_EQ(&referred, p->referred);
  *p->referred = 22;
  EXPECT_EQ(22, referred);

  cxx14::shared_ptr<mutable_ref_ctor> q =
      cxx14::allocate_shared<mutable_ref_ctor>(
          tracking_allocator<mutable_ref_ctor>(static_cast<alloc_stats*>(0)),
          referred);
  ASSERT_NE(static_cast<mutable_ref_ctor*>(0), q.get());
  EXPECT_EQ(&referred, q->referred);
}

// CONTRACT: smart_ptr:S14
// 元素构造抛出：异常传播、构造只尝试一次，不泄漏（进程不残留控制块）。
TEST(SharedPtrMake, ctor_throw_propagates)
{
  throwing_ctor::reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<throwing_ctor> p = cxx14::make_shared<throwing_ctor>(1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 11);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::attempts());

  throwing_ctor::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_ctor> p =
          cxx14::make_shared<throwing_ctor>(1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 13);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::attempts());
}

// CONTRACT: smart_ptr:S15
// allocate_shared<T>(A)：0~8 元每次创建都调用用户分配器 allocate 1 次，
// 释放时 deallocate 1 次（单次 inplace 分配）。
TEST(SharedPtrMake, allocate_shared_arities_zero_to_eight)
{
  alloc_stats s0;
  {
    cxx14::shared_ptr<many_args> p =
        cxx14::allocate_shared<many_args>(tracking_allocator<many_args>(&s0));
    EXPECT_EQ(0, p->arity);
    EXPECT_EQ(1L, s0.allocate_calls);
  }
  EXPECT_EQ(1L, s0.deallocate_calls);

  alloc_stats s1;
  {
    cxx14::shared_ptr<many_args> p = cxx14::allocate_shared<many_args>(
        tracking_allocator<many_args>(&s1), 1);
    EXPECT_EQ(1, p->sum);
    EXPECT_EQ(1L, s1.allocate_calls);
  }
  EXPECT_EQ(1L, s1.deallocate_calls);

  alloc_stats s2;
  {
    cxx14::shared_ptr<many_args> p = cxx14::allocate_shared<many_args>(
        tracking_allocator<many_args>(&s2), 1, 2);
    EXPECT_EQ(3, p->sum);
    EXPECT_EQ(1L, s2.allocate_calls);
  }
  EXPECT_EQ(1L, s2.deallocate_calls);

  alloc_stats s3;
  {
    cxx14::shared_ptr<many_args> p = cxx14::allocate_shared<many_args>(
        tracking_allocator<many_args>(&s3), 1, 2, 3);
    EXPECT_EQ(6, p->sum);
  }
  EXPECT_EQ(1L, s3.deallocate_calls);

  alloc_stats s4;
  cxx14::shared_ptr<many_args> p4 = cxx14::allocate_shared<many_args>(
      tracking_allocator<many_args>(&s4), 1, 2, 3, 4);
  EXPECT_EQ(10, p4->sum);
  EXPECT_EQ(1L, s4.allocate_calls);

  alloc_stats s5;
  cxx14::shared_ptr<many_args> p5 = cxx14::allocate_shared<many_args>(
      tracking_allocator<many_args>(&s5), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, p5->sum);
  EXPECT_EQ(1L, s5.allocate_calls);

  alloc_stats s6;
  cxx14::shared_ptr<many_args> p6 = cxx14::allocate_shared<many_args>(
      tracking_allocator<many_args>(&s6), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, p6->sum);
  EXPECT_EQ(1L, s6.allocate_calls);

  alloc_stats s7;
  cxx14::shared_ptr<many_args> p7 = cxx14::allocate_shared<many_args>(
      tracking_allocator<many_args>(&s7), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, p7->sum);
  EXPECT_EQ(1L, s7.allocate_calls);

  alloc_stats s8;
  cxx14::shared_ptr<many_args> p8 = cxx14::allocate_shared<many_args>(
      tracking_allocator<many_args>(&s8), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, p8->sum);
  EXPECT_EQ(1L, s8.allocate_calls);

  p4.reset();
  p5.reset();
  p6.reset();
  p7.reset();
  p8.reset();
  EXPECT_EQ(1L, s4.deallocate_calls);
  EXPECT_EQ(1L, s5.deallocate_calls);
  EXPECT_EQ(1L, s6.deallocate_calls);
  EXPECT_EQ(1L, s7.deallocate_calls);
  EXPECT_EQ(1L, s8.deallocate_calls);
}

// CONTRACT: smart_ptr:S15
// allocate_shared 的 ref/cref 解包：可绑定 ctor(T&) / ctor(const T&)。
TEST(SharedPtrMake, allocate_shared_unwraps_ref_and_cref)
{
  int referred = 23;
  alloc_stats stats;
  {
    cxx14::shared_ptr<mutable_ref_ctor> p =
        cxx14::allocate_shared<mutable_ref_ctor>(
            tracking_allocator<mutable_ref_ctor>(&stats), cxx14::ref(referred));
    ASSERT_NE(static_cast<mutable_ref_ctor*>(0), p.get());
    EXPECT_EQ(&referred, p->referred);
  }
  EXPECT_EQ(1L, stats.allocate_calls);
  EXPECT_EQ(1L, stats.deallocate_calls);

  alloc_stats stats2;
  {
    cxx14::shared_ptr<const_ref_ctor> q =
        cxx14::allocate_shared<const_ref_ctor>(
            tracking_allocator<const_ref_ctor>(&stats2),
            cxx14::cref(referred));
    ASSERT_NE(static_cast<const_ref_ctor*>(0), q.get());
    EXPECT_EQ(&referred, q->referred);
  }
  EXPECT_EQ(1L, stats2.deallocate_calls);
}

// CONTRACT: smart_ptr:S14
// 控制块与对象同块：共享计数在复制/释放中保持一致（单次分配语义的可观察面）。
TEST(SharedPtrMake, control_block_shares_object_allocation)
{
  cxx14::shared_ptr<many_args> p = cxx14::make_shared<many_args>(2, 3);
  EXPECT_EQ(5, p->sum);
  EXPECT_EQ(1L, p.use_count());
  {
    cxx14::shared_ptr<many_args> copy(p);
    EXPECT_EQ(2L, p.use_count());
    EXPECT_EQ(p.get(), copy.get());
  }
  EXPECT_EQ(1L, p.use_count());
  EXPECT_EQ(5, p->sum);
}

// CONTRACT: smart_ptr:S14
// CONTRACT: smart_ptr:S15
// 各元数工厂的构造抛出：异常从 make_shared / allocate_shared 传播，分配回滚。
TEST(SharedPtrMake, ctor_throw_through_public_factory_arities)
{
  throwing_default::reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::make_shared<throwing_default>();
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::make_shared<throwing_default>(1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::make_shared<throwing_default>(1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::make_shared<throwing_default>(1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::make_shared<throwing_default>(1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);

  // allocate_shared 同档（用户分配器路径）：构造抛出后分配回滚。
  alloc_stats s0;
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::allocate_shared<throwing_default>(
              tracking_allocator<throwing_default>(&s0));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, s0.allocate_calls);
  EXPECT_EQ(1L, s0.deallocate_calls);

  alloc_stats s1;
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::allocate_shared<throwing_default>(
              tracking_allocator<throwing_default>(&s1), 1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, s1.deallocate_calls);

  alloc_stats s2;
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::allocate_shared<throwing_default>(
              tracking_allocator<throwing_default>(&s2), 1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, s2.deallocate_calls);

  alloc_stats s3;
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::allocate_shared<throwing_default>(
              tracking_allocator<throwing_default>(&s3), 1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, s3.deallocate_calls);

  alloc_stats s4;
  threw = false;
  try
    {
      cxx14::shared_ptr<throwing_default> p =
          cxx14::allocate_shared<throwing_default>(
              tracking_allocator<throwing_default>(&s4), 1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, s4.deallocate_calls);
}
