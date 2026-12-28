// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/move_linkage_shared.hpp"

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

using move_linkage_test::count_fn;
using move_linkage_test::exchange_fn;
using move_linkage_test::exchange_tag_fn;
using move_linkage_test::fwd_fn;
using move_linkage_test::link_base;
using move_linkage_test::link_derived;
using move_linkage_test::link_other;
using move_linkage_test::make_rvalue_copy_fn;
using move_linkage_test::make_rvalue_fn;
using move_linkage_test::move_fn;
using move_linkage_test::move_if_noexcept_fn;
using move_linkage_test::movable;
using move_linkage_test::swap_fn;
using move_linkage_test::tag_get_fn;
using move_linkage_test::tu2_carrier_steal;
using move_linkage_test::tu2_count_addr;
using move_linkage_test::tu2_count_ref;
using move_linkage_test::tu2_exchange_addr;
using move_linkage_test::tu2_exchange_movable;
using move_linkage_test::tu2_exchange_tag_addr;
using move_linkage_test::tu2_exchange_tag_movable;
using move_linkage_test::tu2_forward_addr;
using move_linkage_test::tu2_live_count;
using move_linkage_test::tu2_make_rvalue_addr;
using move_linkage_test::tu2_make_rvalue_copy_addr;
using move_linkage_test::tu2_move_addr;
using move_linkage_test::tu2_move_if_noexcept_addr;
using move_linkage_test::tu2_swap_addr;
using move_linkage_test::tu2_swap_movable;
using move_linkage_test::tu2_tag_convert;
using move_linkage_test::tu2_tag_convert_copy_init;
using move_linkage_test::tu2_tag_get_addr;
using move_linkage_test::tu2_trait_copyonly_nothrow;
using move_linkage_test::tu2_trait_movable_nothrow;
using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::tag_ctor_copy_assign;

static_assert(std::is_constructible<cxx14::tag<link_base>,
                                    cxx14::tag<link_derived>>::value,
              "tag<Base> 必须可由 tag<Derived> 单参构造");
static_assert(std::is_convertible<cxx14::tag<link_derived>,
                                  cxx14::tag<link_base>>::value,
              "tag<Base> 转换构造为非 explicit（复制初始化合法）");
static_assert(std::is_constructible<cxx14::tag<const link_base>,
                                    cxx14::tag<link_derived>>::value,
              "tag<const Base> 必须可由 tag<Derived> 构造");
static_assert(std::is_constructible<cxx14::tag<link_base&>,
                                    cxx14::tag<link_derived>>::value,
              "tag<Base&> 必须可由 tag<Derived> 构造");
static_assert(std::is_constructible<cxx14::tag<const link_base&>,
                                    cxx14::tag<link_derived>>::value,
              "tag<const Base&> 必须可由 tag<Derived> 构造");
static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_other>>::value,
              "无继承关系的 tag<Other> 不得转换为 tag<Base>");
static_assert(!std::is_convertible<cxx14::tag<link_other>,
                                   cxx14::tag<link_base>>::value,
              "无继承关系的 tag<Other> 不得隐式转为 tag<Base>");

static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_derived>, int>::value,
              "1.1.9 P0：tag<Base>(tag<Derived>(d), 0) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_derived>,
                                     std::nullptr_t>::value,
              "1.1.9 P0：tag<Base>(tag<Derived>(d), nullptr) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::tag<const link_base>,
                                     cxx14::tag<link_derived>, int>::value,
              "1.1.9 P0：const 目标同样不得吸收越权第二实参");

static_assert(std::is_constructible<link_base&&, link_derived&&>::value,
              "C++14 参照：Base&& 可由 Derived&& 绑定");
static_assert(std::is_convertible<link_derived&&, link_base&&>::value,
              "C++14 参照：Derived&& 可隐式转为 Base&&");
static_assert(!std::is_constructible<link_base&&, link_derived&&, int>::value,
              "C++14 参照：Base&& r(std::move(d), 0) 必须被拒绝");
static_assert(!std::is_constructible<link_base&&, link_derived&&,
                                     std::nullptr_t>::value,
              "C++14 参照：Base&& r(std::move(d), nullptr) 必须被拒绝");

static_assert(!std::is_constructible<cxx14::tag<void>>::value,
              "tag<void> 占位不可默认构造");
static_assert(!std::is_constructible<cxx14::tag<void>, int>::value,
              "tag<void> 占位不可由实参构造");

static_assert(noexcept(cxx14::move(::std::declval<movable&>())),
              "move(movable&) 必须无抛");
static_assert(noexcept(cxx14::move_if_noexcept(::std::declval<movable&>())),
              "move_if_noexcept(movable&) 必须无抛");
static_assert(noexcept(cxx14::forward<movable>(
                ::std::declval<const cxx14::tag<movable>&>())),
              "forward<movable>(tag) 必须无抛");
static_assert(noexcept(cxx14::tag<movable>(::std::declval<movable&>())),
              "tag 值构造必须无抛");
static_assert(noexcept(cxx14::tag<link_base>(
                cxx14::tag<link_derived>(::std::declval<link_derived&>()))),
              "tag 转换构造（含默认实参）必须保持无抛");
static_assert(!noexcept(cxx14::swap(::std::declval<movable&>(),
                                    ::std::declval<movable&>())),
              "既有 B 边界：swap 无 noexcept 规范，不得误升为 A");
static_assert(cxx14::move_traits<movable>::nothrow_move == 1,
              "movable 有 tag 构造 -> 默认 nothrow_move=1");
static_assert(cxx14::move_traits<copy_only>::nothrow_move == 0,
              "copy_only 无 tag 构造 -> 默认 nothrow_move=0");
static_assert(cxx14::move_traits<tag_ctor_copy_assign>::nothrow_move == 1,
              "tag_ctor_copy_assign 有 tag 构造 -> nothrow_move=1");

TEST(MoveCxx14LinkOdr, InlineFunctionsAndTemplateAddressesMatchAcrossTUs)
{
  count_fn cnt = &movable::count;
  EXPECT_TRUE(tu2_count_addr() == cnt);

  tag_get_fn get = &cxx14::tag<movable>::get;
  EXPECT_TRUE(tu2_tag_get_addr() == get);

  move_fn mv = &cxx14::move<movable>;
  EXPECT_TRUE(tu2_move_addr() == mv);

  move_if_noexcept_fn mne = &cxx14::move_if_noexcept<movable>;
  EXPECT_TRUE(tu2_move_if_noexcept_addr() == mne);

  fwd_fn fwd = &cxx14::forward<movable>;
  EXPECT_TRUE(tu2_forward_addr() == fwd);

  make_rvalue_fn mr = &cxx14::make_rvalue<movable>;
  EXPECT_TRUE(tu2_make_rvalue_addr() == mr);

  make_rvalue_copy_fn mrc = &cxx14::make_rvalue_copy<movable>;
  EXPECT_TRUE(tu2_make_rvalue_copy_addr() == mrc);

  swap_fn sw = &cxx14::swap<movable>;
  EXPECT_TRUE(tu2_swap_addr() == sw);

  exchange_fn ex = &cxx14::exchange<movable>;
  exchange_tag_fn ext = &cxx14::exchange<movable>;
  EXPECT_TRUE(tu2_exchange_addr() == ex);
  EXPECT_TRUE(tu2_exchange_tag_addr() == ext);
}

TEST(MoveCxx14LinkOdr, TagConversionRuntimeAndStdParity)
{
  link_derived d(37, 5);

  cxx14::tag<link_base> direct = tu2_tag_convert(d);
  EXPECT_TRUE(&direct.get() == static_cast<link_base*>(&d));
  EXPECT_EQ(37, direct.get().value);
  EXPECT_EQ(5, d.extra);

  cxx14::tag<link_base> copy_init = tu2_tag_convert_copy_init(d);
  EXPECT_TRUE(&copy_init.get() == static_cast<link_base*>(&d));
  EXPECT_EQ(37, copy_init.get().value);

  link_derived ref_d(40, 6);
  link_base&& std_ref = ::std::move(ref_d);
  EXPECT_TRUE(&std_ref == static_cast<link_base*>(&ref_d));
  EXPECT_EQ(40, std_ref.value);
}

TEST(MoveCxx14LinkOdr, ValidConversionPathsAndCarrierSlicing)
{
  link_derived d(8, 2);

  cxx14::tag<const link_base> const_base = cxx14::move(d);
  EXPECT_TRUE(&const_base.get() == static_cast<const link_base*>(&d));
  EXPECT_EQ(8, const_base.get().value);

  cxx14::tag<link_base&> base_ref = cxx14::move(d);
  EXPECT_TRUE(&base_ref.get() == static_cast<link_base*>(&d));

  cxx14::tag<const link_base&> const_base_ref = cxx14::move(d);
  EXPECT_TRUE(&const_base_ref.get() == static_cast<const link_base*>(&d));

  movable resource(12);
  cxx14::tag<const movable> const_movable = cxx14::move(resource);
  EXPECT_TRUE(&const_movable.get() == &resource);
  EXPECT_EQ(12, const_movable.get().value);

  link_derived d2(21, 3);
  cxx14::rvalue<link_derived> carrier(cxx14::move(d2));
  cxx14::tag<link_base> borrow = carrier;
  EXPECT_TRUE(&borrow.get() == static_cast<link_base*>(&carrier.get()));
  EXPECT_EQ(21, borrow.get().value);
  borrow.get().value = 22;
  EXPECT_EQ(22, carrier.get().value);
}

TEST(MoveCxx14LinkOdr, NothrowTraitAndNoexceptStateAcrossTUs)
{
  EXPECT_TRUE(tu2_trait_movable_nothrow());
  EXPECT_FALSE(tu2_trait_copyonly_nothrow());

  movable m(3);
  cxx14::tag<movable> tagged = cxx14::move_if_noexcept(m);
  EXPECT_TRUE(&tagged.get() == &m);

  copy_only c(4);
  const copy_only& fallback = cxx14::move_if_noexcept(c);
  EXPECT_TRUE(&fallback == &c);
  EXPECT_EQ(4, fallback.value);
}

TEST(MoveCxx14LinkOdr, CarrierSwapExchangeAndSingletonAcrossTUs)
{
  movable::reset();
  EXPECT_EQ(&movable::count(), &tu2_count_ref());
  EXPECT_EQ(0, movable::count().live);
  EXPECT_EQ(0, tu2_live_count());

  {
    movable src(11);
    cxx14::rvalue<movable> carrier = tu2_carrier_steal(src);

    EXPECT_FALSE(carrier.empty());
    EXPECT_TRUE(&carrier.get() != &src);
    EXPECT_EQ(11, carrier.get().value);
    EXPECT_EQ(0, src.value);
    EXPECT_EQ(2, movable::count().live);
    EXPECT_EQ(2, tu2_live_count());
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));

  movable::reset();
  {
    movable a(1);
    movable b(2);

    tu2_swap_movable(a, b);
    EXPECT_EQ(2, a.value);
    EXPECT_EQ(1, b.value);

    movable old = tu2_exchange_movable(a, b);
    EXPECT_EQ(2, old.value);
    EXPECT_EQ(1, a.value);
    EXPECT_EQ(1, b.value);

    movable c(5);
    movable d(6);
    cxx14::rvalue<movable> carried =
      tu2_exchange_tag_movable(c, cxx14::tag<movable>(d));
    EXPECT_EQ(5, carried.get().value);
    EXPECT_EQ(6, c.value);
    EXPECT_EQ(0, d.value);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

}
