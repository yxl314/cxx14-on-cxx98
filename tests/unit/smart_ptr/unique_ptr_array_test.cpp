// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：unique_ptr<T[]> 数组特化、default_delete、make_unique 数组事实。
//
// 契约行：U14、U15、U17。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 数组释放的可观察量 = delete[] 逐元素析构计数（UMR/坏 free 会体现为计数不符或崩溃）。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::array_deleter;
using smart_ptr_test_support::array_element;
using smart_ptr_test_support::base;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::tracked;

} // namespace

// CONTRACT: smart_ptr:U14
// 默认构造：不持有数组、get()==0、operator bool 为假。
TEST(UniquePtrArray, default_construct)
{
  cxx14::unique_ptr<int[]> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_FALSE(empty ? true : false);
}

// CONTRACT: smart_ptr:U14
// 裸数组指针构造：接管、operator[]、get()、operator bool；析构 delete[]。
TEST(UniquePtrArray, pointer_construct_index_and_bool)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(new array_element[3]);
    ASSERT_NE(static_cast<array_element*>(0), p.get());
    EXPECT_TRUE(static_cast<bool>(p));
    EXPECT_EQ(0, p[0].value);
    p[1].value = 7;
    EXPECT_EQ(7, p[1].value);
    EXPECT_EQ(3, array_element::count().live);
    EXPECT_EQ(3, array_element::count().ctor);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());
}

// CONTRACT: smart_ptr:U14
// 数组 + 删除器构造：get_deleter 返回所存数组删除器；析构调用删除器 1 次。
TEST(UniquePtrArray, pointer_with_deleter_and_get_deleter)
{
  del_stats stats;
  {
    cxx14::unique_ptr<int[], array_deleter<int> > p(
        new int[2], array_deleter<int>(&stats));
    p[0] = 1;
    p[1] = 2;
    EXPECT_EQ(1, p[0]);
    EXPECT_EQ(2, p[1]);
    array_deleter<int>& deleter = p.get_deleter();
    EXPECT_EQ(&stats, deleter.stats);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}

// CONTRACT: smart_ptr:U14
// 同型移动构造/移动赋值：指针转移、源置空；删除器（含自定义数组删除器）随之转移。
TEST(UniquePtrArray, move_construct_and_assign)
{
  del_stats stats;
  cxx14::unique_ptr<int[], array_deleter<int> > src(
      new int[2], array_deleter<int>(&stats));
  int* const raw = src.get();

  cxx14::unique_ptr<int[], array_deleter<int> > moved(cxx14::move(src));
  EXPECT_EQ(raw, moved.get());
  EXPECT_EQ(static_cast<int*>(0), src.get());
  EXPECT_EQ(&stats, moved.get_deleter().stats);

  cxx14::unique_ptr<int[], array_deleter<int> > target(
      new int[1], array_deleter<int>(&stats));
  target = cxx14::move(moved);
  EXPECT_EQ(raw, target.get());
  EXPECT_EQ(static_cast<int*>(0), moved.get());
  EXPECT_EQ(1, stats.calls);      // 旧数组在接管前被删除
}

// CONTRACT: smart_ptr:U14
// 转换移动：元素类型可转换的数组（加 const 限定）转移所有权；delete[] 语义保持。
TEST(UniquePtrArray, converting_move_preserves_array_delete)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> src(new array_element[2]);
    src[0].value = 3;
    src[1].value = 4;
    array_element* const raw = src.get();

    cxx14::unique_ptr<const array_element[]> converted(cxx14::move(src));
    EXPECT_EQ(static_cast<array_element*>(0), src.get());
    EXPECT_EQ(raw, converted.get());
    EXPECT_EQ(3, converted[0].value);
    EXPECT_EQ(4, converted[1].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  // 转换移动赋值形态。
  cxx14::unique_ptr<array_element[]> src2(new array_element[1]);
  cxx14::unique_ptr<const array_element[]> assigned;
  assigned = cxx14::move(src2);
  EXPECT_EQ(static_cast<array_element*>(0), src2.get());
  ASSERT_NE(static_cast<const array_element*>(0), assigned.get());
}

// CONTRACT: smart_ptr:U14
// release/reset：release 不删除、reset 删除旧数组并接管新数组、reset() 置空。
TEST(UniquePtrArray, release_and_reset)
{
  del_stats stats;
  cxx14::unique_ptr<int[], array_deleter<int> > p(
      new int[1], array_deleter<int>(&stats));

  int* const raw = p.release();
  ASSERT_NE(static_cast<int*>(0), raw);
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(0, stats.calls);
  delete[] raw;

  p.reset(new int[2]);
  EXPECT_NE(static_cast<int*>(0), p.get());
  p.reset(new int[3]);
  EXPECT_EQ(1, stats.calls);

  p.reset();
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(2, stats.calls);

  p.reset(new int[4]);
  p.reset(0);
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(3, stats.calls);
}

// CONTRACT: smart_ptr:U14
// swap（成员与非成员）：数组指针与删除器同时交换。
TEST(UniquePtrArray, swap)
{
  del_stats stats_a;
  del_stats stats_b;
  cxx14::unique_ptr<int[], array_deleter<int> > a(
      new int[1], array_deleter<int>(&stats_a));
  cxx14::unique_ptr<int[], array_deleter<int> > b(
      new int[2], array_deleter<int>(&stats_b));
  int* const raw_a = a.get();
  int* const raw_b = b.get();

  a.swap(b);
  EXPECT_EQ(raw_b, a.get());
  EXPECT_EQ(raw_a, b.get());
  EXPECT_EQ(&stats_b, a.get_deleter().stats);
  EXPECT_EQ(&stats_a, b.get_deleter().stats);

  cxx14::swap(a, b);
  EXPECT_EQ(raw_a, a.get());
  EXPECT_EQ(raw_b, b.get());
  EXPECT_EQ(&stats_a, a.get_deleter().stats);
  EXPECT_EQ(&stats_b, b.get_deleter().stats);
}

// CONTRACT: smart_ptr:U14
// 数组析构走 delete[]：默认删除器逐元素析构（非 delete 单对象）。
TEST(UniquePtrArray, destructor_uses_delete_array)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(new array_element[4]);
    EXPECT_EQ(4, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(4, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  // 用户删除器形态同样可以按 delete[] 释放。
  del_stats stats;
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[], array_deleter<array_element> > p(
        new array_element[2], array_deleter<array_element>(&stats));
    EXPECT_EQ(2, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
  EXPECT_EQ(1, stats.calls);
}

// CONTRACT: smart_ptr:U15
// default_delete<T>：单对象 delete；default_delete<T[]>：delete[]；可转换构造。
TEST(UniquePtrArray, default_delete_single_and_array)
{
  tracked::reset();
  {
    cxx14::default_delete<tracked> single;
    single(new tracked(5));
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(1, tracked::count().dtor);
  }

  tracked::reset();
  {
    cxx14::default_delete<tracked[]> array;
    array(new tracked[3]);
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(3, tracked::count().dtor);
  }

  // 派生 -> 基的删除器转换构造（多态删除安全）。
  cxx14::default_delete<derived> derived_deleter;
  cxx14::default_delete<base> base_deleter(derived_deleter);
  base* p = new derived(1);
  base_deleter(p);

  // 同型拷贝/赋值可用。
  cxx14::default_delete<base> copied(base_deleter);
  cxx14::default_delete<base> assigned;
  assigned = copied;
  assigned(new base(2));
}

// CONTRACT: smart_ptr:U17
// make_unique<T[]>(n)：new T[n]() 值初始化数组；元素默认构造；析构 delete[]。
TEST(UniquePtrArray, make_unique_array_value_initializes)
{
  cxx14::unique_ptr<int[]> zeros(cxx14::make_unique<int[]>(4));
  ASSERT_NE(static_cast<int*>(0), zeros.get());
  EXPECT_EQ(0, zeros[0]);
  EXPECT_EQ(0, zeros[1]);
  EXPECT_EQ(0, zeros[2]);
  EXPECT_EQ(0, zeros[3]);

  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(cxx14::make_unique<array_element[]>(3));
    EXPECT_EQ(3, array_element::count().ctor);
    EXPECT_EQ(3, array_element::count().live);
    EXPECT_EQ(0, p[0].value);
    p[2].value = 9;
    EXPECT_EQ(9, p[2].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  // 长度 0 的数组：合法、get() 非空但不是可解引用元素。
  cxx14::unique_ptr<int[]> none(cxx14::make_unique<int[]>(0));
  EXPECT_NE(static_cast<int*>(0), none.get());
}
