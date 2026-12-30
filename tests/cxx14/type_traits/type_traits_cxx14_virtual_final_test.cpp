// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <type_traits>
#include <utility>

namespace
{

struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct poly_mid : poly_base
{
  int id() const override { return 2; }
};

struct final_poly final : poly_mid
{
  int id() const override { return 3; }
};

struct abstract_mixed
{
  virtual ~abstract_mixed() {}
  virtual int f() const { return 1; }
  virtual void g() const = 0;
};

struct abstract_base
{
  virtual ~abstract_base() {}
  virtual int compute(int x) const = 0;
};

struct abstract_bridge : abstract_base
{
  int compute(int x) const override { return x + 10; }
};

struct final_abstract final : abstract_bridge
{
  int compute(int x) const override { return x + 20; }
};

struct poly_nonvirtual_dtor_base
{
  poly_nonvirtual_dtor_base() : pings(0) {}
  virtual int ping() const { return 1; }
  int pings;
};

struct final_poly_nonvirtual_dtor final : poly_nonvirtual_dtor_base
{
};

struct nonpoly_base
{
  ~nonpoly_base() {}
  int b;
  nonpoly_base() : b(0) {}
};

struct final_nonpoly final : nonpoly_base
{
  int data;
  final_nonpoly() : data(0) {}
};

struct final_empty final
{
};

struct nonfinal_empty
{
};

union plain_union
{
  int i;
  float f;
};

struct override_base
{
  override_base() : touched(0) {}
  virtual ~override_base() {}
  virtual int value() const { return 1; }
  virtual long scale(long x) const { return x; }
  virtual void touch() { touched += 1; }
  virtual override_base* clone() { return 0; }
  virtual int fixed() const noexcept { return 0; }
  int touched;
};

struct override_mid : override_base
{
  ~override_mid() override {}
  int value() const override { return 7; }
  long scale(long x) const override { return x * 2; }
  void touch() override { touched += 10; }
  override_mid* clone() override { return this; }
  int fixed() const noexcept override { return 1; }
};

struct override_leaf final : override_mid
{
  ~override_leaf() override {}
  int value() const override { return 9; }
  void touch() override { touched += 100; }
  override_leaf* clone() override { return this; }
};

struct delete_base
{
  virtual ~delete_base() {}
  virtual int kind() const { return 0; }
};

struct delete_leaf final : delete_base
{
  explicit delete_leaf(int* counter) : counter_(counter) {}
  ~delete_leaf() override { ++*counter_; }
  int kind() const override { return 1; }
  int* counter_;
};

struct noexcept_base
{
  virtual ~noexcept_base() noexcept {}
  virtual int run(int x) const noexcept { return x; }
};

struct final_noexcept final : noexcept_base
{
  ~final_noexcept() noexcept override {}
  int run(int x) const noexcept override { return x + 1; }
};

TEST(Cxx14TypeTraitsVirtualFinal, OverrideSignaturesAndDispatchWork)
{
  override_leaf leaf;
  override_base& base = leaf;

  EXPECT_EQ(base.value(), 9);
  EXPECT_EQ(base.scale(21), 42);
  base.touch();
  EXPECT_EQ(leaf.touched, 100);
  EXPECT_EQ(base.fixed(), 1);
  EXPECT_EQ(base.clone(), static_cast<override_base*>(&leaf));

  override_base* cloned = base.clone();
  EXPECT_EQ(cloned, static_cast<override_base*>(&leaf));
  override_leaf* leaf_ptr = static_cast<override_leaf*>(cloned);
  EXPECT_EQ(leaf_ptr, &leaf);
  EXPECT_EQ(leaf_ptr->value(), 9);

  override_leaf another;
  EXPECT_EQ(another.value(), 9);
  EXPECT_EQ(another.touched, 0);
}

TEST(Cxx14TypeTraitsVirtualFinal, PolymorphicDispatchThroughBaseAndMemberPointer)
{
  // v31（u16 clang3.8 语法扫一手×4：无状态 final 类 const 默认初始化同族，
  // `= {}` 全标准合法零语义漂移）
  const final_poly leaf = {};
  const poly_base& ref = leaf;
  const poly_base* ptr = &leaf;
  int (poly_base::*pmf)() const = &poly_base::id;

  EXPECT_EQ(ref.id(), 3);
  EXPECT_EQ(ptr->id(), 3);
  EXPECT_EQ((leaf.*pmf)(), 3);
  EXPECT_EQ((ptr->*pmf)(), 3);
  EXPECT_EQ((ref.*pmf)(), 3);
  EXPECT_TRUE(pmf == &poly_base::id);

  const final_abstract leaf_abstract = {};
  const abstract_base& abstract_ref = leaf_abstract;
  const abstract_bridge bridge = {};
  const abstract_base& bridge_ref = bridge;
  EXPECT_EQ(abstract_ref.compute(5), 25);
  EXPECT_EQ(bridge_ref.compute(5), 15);
}

TEST(Cxx14TypeTraitsVirtualFinal, VirtualDestructorRunsOnPolymorphicDelete)
{
  int destroyed = 0;
  delete_base* p = new delete_leaf(&destroyed);
  EXPECT_EQ(p->kind(), 1);
  EXPECT_EQ(destroyed, 0);
  delete p;
  EXPECT_EQ(destroyed, 1);
}

TEST(Cxx14TypeTraitsVirtualFinal, NoexceptVirtualOverrideAndHelpers)
{
  const final_noexcept leaf = {};
  const noexcept_base& ref = leaf;
  EXPECT_EQ(ref.run(4), 5);
}

}
