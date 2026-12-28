// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/move_linkage_shared.hpp"

namespace
{

using move_linkage_test::count_fn;
using move_linkage_test::counters;
using move_linkage_test::exchange_fn;
using move_linkage_test::exchange_tag_fn;
using move_linkage_test::fwd_fn;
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
using move_linkage_test::tu2_move_derived;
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

TEST(MoveLinkage, InlineFunctionsAndTemplateInstantiationsShareAddresses)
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

  movable a(3);
  movable b(4);
  cxx14::swap(a, b);
  EXPECT_EQ(4, a.value);
  EXPECT_EQ(3, b.value);
  EXPECT_EQ(3, mv(b).get().value);
  EXPECT_TRUE(&mne(a).get() == &a);
  cxx14::rvalue<movable> carrier = mr(new movable(9));
  EXPECT_EQ(9, carrier.get().value);
  EXPECT_TRUE(&fwd(carrier).get() == &carrier.get());
}

TEST(MoveLinkage, FunctionLocalSingletonStateIsSharedAcrossTUs)
{
  movable::reset();
  EXPECT_EQ(&movable::count(), &tu2_count_ref());
  EXPECT_EQ(0, movable::count().live);
  EXPECT_EQ(0, tu2_live_count());

  {
    movable m(7);
    EXPECT_EQ(7, m.value);
    EXPECT_EQ(1, movable::count().live);
    EXPECT_EQ(1, tu2_live_count());
  }

  EXPECT_EQ(0, movable::count().live);
  EXPECT_EQ(0, tu2_live_count());
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));

  EXPECT_TRUE(tu2_trait_movable_nothrow());
  EXPECT_FALSE(tu2_trait_copyonly_nothrow());
  EXPECT_TRUE(cxx14::move_traits<movable>::nothrow_move != 0);
  EXPECT_TRUE(cxx14::move_traits<copy_only>::nothrow_move == 0);
}

TEST(MoveLinkage, TagConversionBindsSameBaseSubobjectAcrossTUs)
{
  move_linkage_test::link_derived d(42, 9);

  cxx14::tag<move_linkage_test::link_base> direct = tu2_tag_convert(d);
  EXPECT_TRUE(&direct.get() == static_cast<move_linkage_test::link_base*>(&d));
  EXPECT_EQ(42, direct.get().value);
  EXPECT_EQ(42, d.value);
  EXPECT_EQ(9, d.extra);

  move_linkage_test::link_derived d2(43, 10);
  cxx14::tag<move_linkage_test::link_base> copy_init =
    tu2_tag_convert_copy_init(d2);
  EXPECT_TRUE(&copy_init.get()
              == static_cast<move_linkage_test::link_base*>(&d2));
  EXPECT_EQ(43, copy_init.get().value);
  EXPECT_EQ(10, d2.extra);

  move_linkage_test::link_derived d3(44, 11);
  cxx14::tag<move_linkage_test::link_derived> tagged = tu2_move_derived(d3);
  EXPECT_TRUE(&tagged.get() == &d3);
  EXPECT_EQ(44, tagged.get().value);
  EXPECT_EQ(11, tagged.get().extra);

  direct.get().value = 77;
  EXPECT_EQ(77, d.value);
}

TEST(MoveLinkage, CarrierSwapAndExchangeAcrossTUs)
{
  movable::reset();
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
