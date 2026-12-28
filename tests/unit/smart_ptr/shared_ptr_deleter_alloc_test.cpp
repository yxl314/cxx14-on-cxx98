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

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::failing_allocator;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::object_deleter;
using smart_ptr_test_support::one_arg;
using smart_ptr_test_support::throwing_ctor;
using smart_ptr_test_support::tracking_allocator;

}

TEST(SharedPtrDeleter, pointer_with_deleter)
{
  del_stats stats;
  {
    cxx14::shared_ptr<int> p(new int(3), int_deleter(&stats));
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(3, *p);
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
  EXPECT_EQ(0, stats.null_calls);

  del_stats stats2;
  cxx14::shared_ptr<int> keep;
  {
    cxx14::shared_ptr<int> a(new int(4), int_deleter(&stats2));
    keep = a;
    EXPECT_EQ(2L, keep.use_count());
    EXPECT_EQ(0, stats2.calls);
  }
  EXPECT_EQ(1L, keep.use_count());
  EXPECT_EQ(0, stats2.calls);
  keep.reset();
  EXPECT_EQ(1, stats2.calls);
}

TEST(SharedPtrDeleter, pointer_with_deleter_and_allocator)
{
  del_stats stats;
  alloc_stats allocs;
  {
    cxx14::shared_ptr<int> p(
        new int(5), int_deleter(&stats), tracking_allocator<int>(&allocs));
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(5, *p);
    EXPECT_EQ(1L, allocs.allocate_calls);
    EXPECT_EQ(0L, allocs.deallocate_calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1L, allocs.allocate_calls);
  EXPECT_EQ(1L, allocs.deallocate_calls);
}

TEST(SharedPtrDeleter, null_pointer_with_deleter)
{
  del_stats stats;
  {
    cxx14::shared_ptr<int> p(0, int_deleter(&stats));
    EXPECT_EQ(static_cast<int*>(0), p.get());
    EXPECT_EQ(1L, p.use_count());
    EXPECT_FALSE(static_cast<bool>(p));
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(0, stats.nonnull_calls);
  EXPECT_EQ(1, stats.null_calls);

  del_stats stats2;
  alloc_stats allocs;
  {
    cxx14::shared_ptr<int> p(
        0, int_deleter(&stats2), tracking_allocator<int>(&allocs));
    EXPECT_EQ(static_cast<int*>(0), p.get());
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(1L, allocs.allocate_calls);
  }
  EXPECT_EQ(1, stats2.null_calls);
  EXPECT_EQ(1L, allocs.deallocate_calls);
}

TEST(SharedPtrDeleter, reference_deleter)
{
  del_stats stats;
  int_deleter deleter(&stats);
  {
    cxx14::shared_ptr<int> p(new int(6), cxx14::ref(deleter));
    EXPECT_EQ(6, *p);
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}

TEST(SharedPtrDeleter, get_deleter_matches_type)
{
  del_stats stats;
  cxx14::shared_ptr<int> p(new int(7), int_deleter(&stats));
  int_deleter* matched = cxx14::get_deleter<int_deleter>(p);
  ASSERT_NE(static_cast<int_deleter*>(0), matched);
  EXPECT_EQ(&stats, matched->stats);

  object_deleter<int>* mismatched = cxx14::get_deleter<object_deleter<int> >(p);
  EXPECT_EQ(static_cast<object_deleter<int>*>(0), mismatched);

  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(static_cast<int_deleter*>(0),
            cxx14::get_deleter<int_deleter>(empty));

  cxx14::shared_ptr<int> alias(p, p.get());
  int_deleter* from_alias = cxx14::get_deleter<int_deleter>(alias);
  EXPECT_EQ(matched, from_alias);

  alias.reset();
  p.reset();
  EXPECT_EQ(1, stats.calls);
}

TEST(SharedPtrDeleter, get_deleter_absent_on_inplace_block)
{
  cxx14::shared_ptr<int> made = cxx14::make_shared<int>(8);
  EXPECT_EQ(static_cast<int_deleter*>(0),
            cxx14::get_deleter<int_deleter>(made));
  EXPECT_EQ(8, *made);
}

TEST(SharedPtrDeleter, allocate_shared_uses_allocator_hooks)
{
  alloc_stats allocs;
  {
    cxx14::shared_ptr<one_arg> p =
        cxx14::allocate_shared<one_arg>(tracking_allocator<one_arg>(&allocs), 9);
    ASSERT_NE(static_cast<one_arg*>(0), p.get());
    EXPECT_EQ(9, p->value);
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(1L, allocs.allocate_calls);
    EXPECT_EQ(1L, allocs.construct_calls);
    EXPECT_EQ(0L, allocs.deallocate_calls);
    EXPECT_EQ(0L, allocs.destroy_calls);
  }
  EXPECT_EQ(1L, allocs.deallocate_calls);
  EXPECT_EQ(1L, allocs.destroy_calls);
}

TEST(SharedPtrDeleter, allocate_shared_allocation_failure_propagates)
{
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> p = cxx14::allocate_shared<int>(
          failing_allocator<int>(), 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 99);
    }
  EXPECT_TRUE(threw);
}

TEST(SharedPtrDeleter, allocate_shared_ctor_throw_rolls_back)
{
  alloc_stats allocs;
  throwing_ctor::reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<throwing_ctor> p = cxx14::allocate_shared<throwing_ctor>(
          tracking_allocator<throwing_ctor>(&allocs), 1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 11);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, throwing_ctor::attempts());
  EXPECT_EQ(1L, allocs.allocate_calls);
  EXPECT_EQ(1L, allocs.deallocate_calls);
}

TEST(SharedPtrDeleter, allocate_shared_forwards_bare_lvalue_to_mutable_ref)
{
  int referred = 13;
  alloc_stats allocs;
  cxx14::shared_ptr<smart_ptr_test_support::mutable_ref_ctor> p =
      cxx14::allocate_shared<smart_ptr_test_support::mutable_ref_ctor>(
          tracking_allocator<smart_ptr_test_support::mutable_ref_ctor>(&allocs),
          referred);
  EXPECT_EQ(1L, allocs.allocate_calls);
  ASSERT_NE(static_cast<smart_ptr_test_support::mutable_ref_ctor*>(0), p.get());
  EXPECT_EQ(&referred, p->referred);
}

TEST(SharedPtrDeleter, get_deleter_absent_on_plain_control_block)
{
  cxx14::shared_ptr<int> plain(new int(4));
  EXPECT_EQ(static_cast<int_deleter*>(0),
            cxx14::get_deleter<int_deleter>(plain));
  EXPECT_EQ(4, *plain);
}

TEST(SharedPtrDeleter, deleter_ctor_allocator_failure_calls_deleter)
{
  del_stats stats;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> p(
          new int(6), int_deleter(&stats), failing_allocator<int>());
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 99);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);

  del_stats stats2;
  threw = false;
  try
    {
      cxx14::shared_ptr<int> p(
          0, int_deleter(&stats2), failing_allocator<int>());
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 99);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, stats2.null_calls);
}
