// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 第二轮 Bug 狩猎新增覆盖（task-32，#7）：过期 weak_ptr 显式构造、
// enable_shared_from_this 的拷贝/别名/unique_ptr 互操作语义、const 元素
// make_shared/allocate_shared、数组形态别名与定长数组、自赋值/自交换安全。
//
// 纯 C++98；只用公开聚合头 <cxx14/smart_ptr/smart_ptr.hpp>；无平台/编译器/
// 语言标准分支；断言对象 = 异常类型/get()/use_count/expired/元素生命周期。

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

} // namespace

// 过期/空 weak_ptr 的显式 shared_ptr 构造必须抛 bad_weak_ptr（C++14 语义）；
// lock() 不抛，返回空 shared_ptr。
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

// enable_shared_from_this 绑定语义（与 GCC 6.4 一致）：
//  * 对象拷贝不继承 weak_this（副本 shared_from_this 抛 bad_weak_ptr）；
//  * 别名构造不改变已绑定的 weak_this；
//  * 从 unique_ptr 移交所有权的 shared_ptr 构造同样绑定 weak_this
//    （GCC 6.4 __shared_ptr(unique_ptr&&) 调用 __enable_shared_from_this_helper）。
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

// C++14 合法：make_shared<const T>/allocate_shared<const T>（T 为对象类型）。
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

// 数组形态：定长数组 shared_ptr<T[N]> 用 delete[] 释放；对数组形态做元素别名
// 时别名 shared_ptr 共享同一控制块、存元素指针。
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

// 自赋值 / 自交换 / 自 move 赋值必须保持有效（不得泄漏或重复释放）。
TEST(SmartPtrHuntR2, SelfAssignSwapAndMoveSafety)
{
  cxx14::shared_ptr<int> p(new int(3));
  cxx14::shared_ptr<int> keep(p);
  /* 经别名做自赋值：避免 clang -Wself-assign-overloaded 在 -Werror 下判错
     （语义仍是自赋值）。 */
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
