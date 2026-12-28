// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::copy_only;
using move_test_support::movable;

struct base_obj
{
  int value;

  explicit base_obj(int v) : value(v) { }
  base_obj(const cxx14::tag<base_obj> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
  }
  base_obj &operator=(const cxx14::tag<base_obj> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  base_obj(const base_obj &other) : value(other.value) { }
  base_obj &operator=(const base_obj &other)
  {
    value = other.value;
    return *this;
  }
};

struct derived_obj : base_obj
{
  int extra;

  derived_obj() : base_obj(7), extra(8) { }
};

struct derived_tagged : base_obj
{
  int extra;

  derived_tagged() : base_obj(9), extra(10) { }
  derived_tagged(const cxx14::tag<derived_tagged> &other)
    : base_obj(other.get().value), extra(other.get().extra)
  {
    other.get().value = 0;
    other.get().extra = 0;
  }
};

struct custom_tagged
{
  int value;

  explicit custom_tagged(int v) : value(v) { }
  custom_tagged(const cxx14::tag<custom_tagged> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
  }
};

struct move_only
{
  int value;

  static int &live()
  {
    static int count = 0;
    return count;
  }
  static int &tag_ctors()
  {
    static int count = 0;
    return count;
  }
  static void reset()
  {
    live() = 0;
    tag_ctors() = 0;
  }

  explicit move_only(int v) : value(v) { ++live(); }
  move_only(const cxx14::tag<move_only> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
    ++live();
    ++tag_ctors();
  }
  move_only &operator=(const cxx14::tag<move_only> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  ~move_only() { --live(); }

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

}

namespace cxx14
{

template<>
struct move_traits<custom_tagged> : move_traits_base<custom_tagged>
{
  enum { nothrow_move = 0 };
};

}

TEST(MoveExplicit, TagExplicitValueConstructionAndCopy)
{
  int value = 1;
  cxx14::tag<int> tag_value(value);
  EXPECT_TRUE(&tag_value.get() == &value);
  tag_value.get() = 2;
  EXPECT_EQ(2, value);

  cxx14::tag<int> copied(tag_value);
  copied.get() = 3;
  EXPECT_EQ(3, value);

  cxx14::tag<int> other(value);
  other.get() = 4;
  tag_value = other;
  tag_value.get() = 5;
  EXPECT_EQ(5, value);

  movable resource(6);
  cxx14::tag<movable> resource_tag(resource);
  EXPECT_TRUE(&resource_tag.get() == &resource);
  resource_tag.get().value = 7;
  EXPECT_EQ(7, resource.value);
}

TEST(MoveExplicit, TagDerivedToBaseAndCvConversions)
{
  derived_obj derived;

  cxx14::tag<base_obj> base_copy_init = cxx14::move(derived);
  EXPECT_TRUE(&base_copy_init.get() == static_cast<base_obj *>(&derived));
  EXPECT_EQ(7, base_copy_init.get().value);
  base_copy_init.get().value = 70;
  EXPECT_EQ(70, derived.value);

  cxx14::tag<base_obj> base_direct_init(cxx14::move(derived));
  EXPECT_TRUE(&base_direct_init.get() == static_cast<base_obj *>(&derived));

  cxx14::tag<const base_obj> const_base = cxx14::move(derived);
  EXPECT_TRUE(&const_base.get() == static_cast<const base_obj *>(&derived));
  EXPECT_EQ(70, const_base.get().value);

  cxx14::tag<base_obj &> base_reference = cxx14::move(derived);
  EXPECT_TRUE(&base_reference.get() == static_cast<base_obj *>(&derived));

  cxx14::tag<const base_obj &> const_base_reference = cxx14::move(derived);
  EXPECT_TRUE(&const_base_reference.get()
              == static_cast<const base_obj *>(&derived));

  movable resource(8);
  cxx14::tag<const movable> const_movable = cxx14::move(resource);
  EXPECT_TRUE(&const_movable.get() == &resource);
  EXPECT_EQ(8, const_movable.get().value);

  int scalar = 9;
  cxx14::tag<int> scalar_tag = cxx14::tag<int &>(scalar);
  EXPECT_TRUE(&scalar_tag.get() == &scalar);
  cxx14::tag<int &> scalar_reference_tag = cxx14::tag<int>(scalar);
  EXPECT_TRUE(&scalar_reference_tag.get() == &scalar);
  scalar_reference_tag.get() = 10;
  EXPECT_EQ(10, scalar);

  cxx14::tag<const int> const_scalar = scalar_tag;
  EXPECT_TRUE(&const_scalar.get() == &scalar);
  cxx14::tag<volatile int> volatile_scalar = scalar_tag;
  EXPECT_TRUE(&volatile_scalar.get() == &scalar);
}

TEST(MoveExplicit, DerivedMoveConsumptionThroughBaseTagConstructor)
{
  derived_obj derived;
  base_obj base(cxx14::move(derived));
  EXPECT_EQ(7, base.value);
  EXPECT_EQ(0, derived.value);

  derived_tagged tagged;
  base_obj from_tagged(cxx14::move(tagged));
  EXPECT_EQ(9, from_tagged.value);
  EXPECT_EQ(0, tagged.value);
  EXPECT_EQ(10, tagged.extra);

  derived_tagged tagged2;
  base_obj from_noexcept(cxx14::move_if_noexcept(tagged2));
  EXPECT_EQ(9, from_noexcept.value);
  EXPECT_EQ(0, tagged2.value);

  derived_obj derived2;
  base_obj from_fwd(cxx14::fwd(cxx14::move(derived2)));
  EXPECT_EQ(7, from_fwd.value);
  EXPECT_EQ(0, derived2.value);

  base_obj from_carrier(cxx14::make_rvalue(new derived_obj));
  EXPECT_EQ(7, from_carrier.value);

  derived_obj derived3;
  cxx14::rvalue<derived_obj> carrier(cxx14::move(derived3));
  cxx14::tag<base_obj> base_borrow = carrier;
  EXPECT_TRUE(&base_borrow.get()
              == static_cast<base_obj *>(&carrier.get()));
  EXPECT_EQ(7, base_borrow.get().value);
  base_borrow.get().value = 11;
  EXPECT_EQ(11, carrier.get().value);

  base_obj from_carrier_move(cxx14::move(carrier));
  EXPECT_EQ(11, from_carrier_move.value);
  EXPECT_EQ(0, carrier.get().value);
}

TEST(MoveExplicit, RvalueCarrierExplicitAndImplicitConstruction)
{
  movable source(1);
  cxx14::rvalue<movable> explicit_value(source);
  EXPECT_EQ(0, source.value);
  EXPECT_FALSE(explicit_value.empty());
  EXPECT_EQ(1, explicit_value.get().value);

  movable source2(2);
  cxx14::rvalue<movable> tag_copy_init = cxx14::move(source2);
  EXPECT_EQ(0, source2.value);
  EXPECT_EQ(2, tag_copy_init.get().value);

  cxx14::rvalue<movable> from_pointer_factory =
      cxx14::make_rvalue(new movable(3));
  EXPECT_EQ(3, from_pointer_factory.get().value);

  movable source4(4);
  cxx14::rvalue<movable> from_copy_factory = cxx14::make_rvalue_copy(source4);
  EXPECT_EQ(4, from_copy_factory.get().value);

  cxx14::rvalue<movable> transferred(tag_copy_init);
  EXPECT_TRUE(tag_copy_init.empty());
  EXPECT_FALSE(transferred.empty());
  EXPECT_EQ(2, transferred.get().value);

  cxx14::tag<movable> sliced = transferred;
  EXPECT_TRUE(&sliced.get() == &transferred.get());
  sliced.get().value = 20;
  EXPECT_EQ(20, transferred.get().value);
}

TEST(MoveExplicit, MoveResultConsumptionAndConstRefBoundary)
{
  movable source(3);
  movable copy_init = cxx14::move(source);
  EXPECT_EQ(3, copy_init.value);
  EXPECT_EQ(0, source.value);

  movable source2(4);
  movable direct_init(cxx14::move(source2));
  EXPECT_EQ(4, direct_init.value);
  EXPECT_EQ(0, source2.value);

  movable source3(5);
  const movable &const_ref = cxx14::move(source3);
  EXPECT_EQ(5, const_ref.value);
  EXPECT_EQ(0, source3.value);

  movable source4(6);
  const movable &noexcept_ref = cxx14::move_if_noexcept(source4);
  EXPECT_EQ(6, noexcept_ref.value);
  EXPECT_EQ(0, source4.value);

  movable source5(7);
  movable noexcept_copy = cxx14::move_if_noexcept(source5);
  EXPECT_EQ(7, noexcept_copy.value);
  EXPECT_EQ(0, source5.value);
}

TEST(MoveExplicit, MoveOnlyResourceThroughTagAndCarrier)
{
  move_only::reset();
  {
    move_only source(11);
    EXPECT_EQ(1, move_only::live());
    move_only target(cxx14::move(source));
    EXPECT_EQ(11, target.value);
    EXPECT_EQ(0, source.value);
    EXPECT_EQ(1, move_only::tag_ctors());
  }
  EXPECT_EQ(0, move_only::live());

  move_only::reset();
  {
    move_only source(12);
    cxx14::rvalue<move_only> carrier = cxx14::move(source);
    EXPECT_EQ(0, source.value);
    move_only target(cxx14::move(carrier));
    EXPECT_EQ(12, target.value);
    EXPECT_FALSE(carrier.empty());
  }
  EXPECT_EQ(0, move_only::live());
  EXPECT_EQ(2, move_only::tag_ctors());

  move_only::reset();
  {
    move_only target(cxx14::make_rvalue(new move_only(13)));
    EXPECT_EQ(13, target.value);
    EXPECT_EQ(1, move_only::live());
  }
  EXPECT_EQ(0, move_only::live());
}

TEST(MoveExplicit, TraitsIntegralConstantAndMoveTraitsConversions)
{
  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<const cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value);
  EXPECT_FALSE((cxx14::is_tag<cxx14::tag<int> &>::value));
  EXPECT_FALSE((cxx14::is_tag<int>::value));

  EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);
  EXPECT_TRUE(cxx14::is_rvalue<const cxx14::rvalue<int> >::value);
  EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<int> >::value));
  EXPECT_FALSE((cxx14::is_rvalue<int>::value));

  const bool from_object = cxx14::is_tag<cxx14::tag<int> >();
  EXPECT_TRUE(from_object);
  const bool false_object = cxx14::is_rvalue<cxx14::tag<int> >();
  EXPECT_FALSE(false_object);
  const int as_int = cxx14::is_tag<cxx14::tag<int> >();
  EXPECT_EQ(1, as_int);

  EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<movable>::nothrow_move));
  EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<int>::nothrow_move));
  const bool nothrow_flag = cxx14::move_traits<movable>::nothrow_move != 0;
  EXPECT_TRUE(nothrow_flag);
}

TEST(MoveExplicit, MoveIfNoexceptBranchesAndCopyFallback)
{
  movable source(1);
  movable moved(cxx14::move_if_noexcept(source));
  EXPECT_EQ(1, moved.value);
  EXPECT_EQ(0, source.value);

  copy_only copy_source;
  copy_source.value = 2;
  const copy_only &fallback_ref = cxx14::move_if_noexcept(copy_source);
  EXPECT_TRUE(&fallback_ref == &copy_source);
  copy_only copied = cxx14::move_if_noexcept(copy_source);
  EXPECT_EQ(2, copied.value);
  EXPECT_EQ(2, copy_source.value);

  custom_tagged custom(3);
  const custom_tagged &custom_ref = cxx14::move_if_noexcept(custom);
  EXPECT_TRUE(&custom_ref == &custom);
  EXPECT_EQ(3, custom.value);
}

TEST(MoveExplicit, FwdForwardSingleHopConversions)
{
  movable plain(1);
  const movable &plain_ref = cxx14::fwd(plain);
  EXPECT_TRUE(&plain_ref == &plain);
  const movable &forward_ref = cxx14::forward(plain);
  EXPECT_TRUE(&forward_ref == &plain);

  movable tagged(2);
  movable consumed(cxx14::fwd(cxx14::move(tagged)));
  EXPECT_EQ(2, consumed.value);
  EXPECT_EQ(0, tagged.value);

  movable forwarded(3);
  movable consumed2(cxx14::forward(cxx14::move(forwarded)));
  EXPECT_EQ(3, consumed2.value);
  EXPECT_EQ(0, forwarded.value);

  movable copy_init(4);
  movable via_copy_init = cxx14::fwd(cxx14::move(copy_init));
  EXPECT_EQ(4, via_copy_init.value);
  EXPECT_EQ(0, copy_init.value);

  movable explicit_tag(5);
  movable consumed3(cxx14::forward<movable>(cxx14::move(explicit_tag)));
  EXPECT_EQ(5, consumed3.value);

  movable lvalue_explicit(6);
  const movable &explicit_ref = cxx14::forward<movable>(lvalue_explicit);
  EXPECT_TRUE(&explicit_ref == &lvalue_explicit);

  move_only resource(7);
  move_only moved_resource(cxx14::fwd(cxx14::move(resource)));
  EXPECT_EQ(7, moved_resource.value);
  EXPECT_EQ(0, resource.value);

  move_only carrier_resource(cxx14::fwd(cxx14::make_rvalue(new move_only(8))));
  EXPECT_EQ(8, carrier_resource.value);
}

TEST(MoveExplicit, ExchangeImplicitConversions)
{
  movable left(1);
  movable right(2);
  movable old_copy = cxx14::exchange(left, right);
  EXPECT_EQ(1, old_copy.value);
  EXPECT_EQ(2, left.value);
  EXPECT_EQ(2, right.value);

  movable left2(3);
  movable right2(4);
  cxx14::rvalue<movable> old_move = cxx14::exchange(left2, cxx14::move(right2));
  EXPECT_EQ(3, old_move.get().value);
  EXPECT_EQ(4, left2.value);
  EXPECT_EQ(0, right2.value);

  move_only::reset();
  {
    move_only left3(5);
    move_only right3(6);
    cxx14::rvalue<move_only> old_carrier =
        cxx14::exchange(left3, cxx14::move(right3));
    EXPECT_EQ(5, old_carrier.get().value);
    EXPECT_EQ(6, left3.value);
    EXPECT_EQ(0, right3.value);
  }
  EXPECT_EQ(0, move_only::live());

  movable self(8);
  cxx14::rvalue<movable> old_self = cxx14::exchange(self, cxx14::move(self));
  EXPECT_EQ(8, old_self.get().value);
  EXPECT_EQ(0, self.value);

  int scalar = 1;
  int old_scalar = cxx14::exchange(scalar, 42);
  EXPECT_EQ(1, old_scalar);
  EXPECT_EQ(42, scalar);

  movable first(9);
  movable second(10);
  cxx14::swap(first, second);
  EXPECT_EQ(10, first.value);
  EXPECT_EQ(9, second.value);
}
