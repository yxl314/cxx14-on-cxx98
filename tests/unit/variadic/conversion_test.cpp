// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

struct Base
{
  Base() : b(1) {}
  int b;
};

struct Derived : Base
{
  Derived() : d(2) {}
  int d;
};

struct A1
{
  A1() : a(3) {}
  int a;
};

struct B1
{
  B1() : b(4) {}
  int b;
};

struct Multi : A1, B1
{
};

struct VBase
{
  VBase() : v(5) {}
  int v;
};

struct VDerived : virtual VBase
{
};

struct VolBase
{
  VolBase() : v(6) {}
  int v;
};

struct VolDerived : VolBase
{
};

struct ConvObj
{
  ConvObj() : value(7) {}
  operator int&() { return value; }
  int value;
};

struct MoveOnly
{
  explicit MoveOnly(int x) : v(x) {}
  explicit MoveOnly(const cxx14::tag<MoveOnly> &o) : v(o.get().v)
  {
    o.get().v = -1;
  }
  int v;

 private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct BaseRefTarget
{
  explicit BaseRefTarget(Base &x) : ptr(&x) { ++x.b; }
  Base *ptr;
};

struct BaseValTarget
{
  explicit BaseValTarget(Base x) : v(x.b) {}
  int v;
};

struct BaseCRefTarget
{
  explicit BaseCRefTarget(const Base &x) : v(x.b) {}
  int v;
};

struct DerivedRefTarget
{
  explicit DerivedRefTarget(Derived &x) : ptr(&x) { ++x.d; }
  Derived *ptr;
};

struct A1RefTarget
{
  explicit A1RefTarget(A1 &x) : ptr(&x) { ++x.a; }
  A1 *ptr;
};

struct VBaseRefTarget
{
  explicit VBaseRefTarget(VBase &x) : ptr(&x) { ++x.v; }
  VBase *ptr;
};

struct VolBaseRefTarget
{
  explicit VolBaseRefTarget(volatile VolBase &x) : ptr(&x) { x.v = 9; }
  volatile VolBase *ptr;
};

struct VolIntRefTarget
{
  explicit VolIntRefTarget(volatile int &x) : ptr(&x) { x = 11; }
  volatile int *ptr;
};

struct ConstVolIntRefTarget
{
  explicit ConstVolIntRefTarget(const volatile int &x) : v(x) {}
  int v;
};

struct IntRefTarget
{
  explicit IntRefTarget(int &x) : ptr(&x) { ++x; }
  int *ptr;
};

struct IntValTarget
{
  explicit IntValTarget(int x) : v(x) {}
  int v;
};

struct IntCRefTarget
{
  explicit IntCRefTarget(const int &x) : v(x) {}
  int v;
};

struct ShortRefTarget
{
  explicit ShortRefTarget(short &x) : ptr(&x) { ++x; }
  short *ptr;
};

struct PairTarget
{
  PairTarget(Base &x, int &y) : px(&x), py(&y)
  {
    ++x.b;
    ++y;
  }
  Base *px;
  int *py;
};

struct ExplicitBaseRefTarget
{
  explicit ExplicitBaseRefTarget(Base &x) : ptr(&x) { ++x.b; }
  Base *ptr;
};

struct NoCopyTarget
{
  explicit NoCopyTarget(int x) : v(x) {}
  int v;

 private:
  NoCopyTarget(const NoCopyTarget &);
  NoCopyTarget &operator=(const NoCopyTarget &);
};

struct MoveOnlyRefTarget
{
  explicit MoveOnlyRefTarget(MoveOnly &m) : ptr(&m) { ++m.v; }
  MoveOnly *ptr;
};

struct MoveOnlyCRefTarget
{
  explicit MoveOnlyCRefTarget(const MoveOnly &m) : v(m.v) {}
  int v;
};

struct MoveOnlyTagTarget
{
  explicit MoveOnlyTagTarget(const cxx14::tag<MoveOnly> &o) : m(o) {}
  MoveOnly m;
};

struct MoveOnlyRValueTarget
{
  explicit MoveOnlyRValueTarget(const cxx14::rvalue<MoveOnly> &o) : m(o) {}
  MoveOnly m;
};

template <typename T>
union AlignedBuf
{
  void *align;
  char bytes[sizeof(T)];
};

}

TEST(VariadicConversion, DerivedLvalueBindsBaseReference)
{
  Derived d;
  BaseRefTarget *via_base = cxx14::variadic::construct<
      BaseRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(via_base != 0);
  EXPECT_TRUE(via_base->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(2, d.b);
  delete via_base;

  DerivedRefTarget *via_derived = cxx14::variadic::construct<
      DerivedRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(via_derived != 0);
  EXPECT_TRUE(via_derived->ptr == &d);
  EXPECT_EQ(3, d.d);
  delete via_derived;

  AlignedBuf<BaseRefTarget> storage;
  BaseRefTarget *placed = cxx14::variadic::construct<
      BaseRefTarget, cxx14::typelist<Base> >::in_place(&storage, d);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(3, d.b);
  placed->~BaseRefTarget();

  Multi m;
  A1RefTarget *via_a1 = cxx14::variadic::construct<
      A1RefTarget, cxx14::typelist<A1> >::apply(m);
  ASSERT_TRUE(via_a1 != 0);
  EXPECT_TRUE(via_a1->ptr == static_cast<A1 *>(&m));
  EXPECT_EQ(4, m.a);
  delete via_a1;

  VDerived vd;
  VBaseRefTarget *via_vbase = cxx14::variadic::construct<
      VBaseRefTarget, cxx14::typelist<VBase> >::apply(vd);
  ASSERT_TRUE(via_vbase != 0);
  EXPECT_TRUE(via_vbase->ptr == static_cast<VBase *>(&vd));
  EXPECT_EQ(6, vd.v);
  delete via_vbase;
}

TEST(VariadicConversion, DerivedLvalueValueAndConstRef)
{
  Derived d;
  BaseValTarget *by_value = cxx14::variadic::construct<
      BaseValTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(by_value != 0);
  EXPECT_EQ(1, by_value->v);
  delete by_value;

  BaseCRefTarget *by_cref = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(by_cref != 0);
  EXPECT_EQ(1, by_cref->v);
  delete by_cref;

  const Derived cd;
  BaseCRefTarget *const_derived = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(cd);
  ASSERT_TRUE(const_derived != 0);
  EXPECT_EQ(1, const_derived->v);
  delete const_derived;

  BaseValTarget *rvalue_value = cxx14::variadic::construct<
      BaseValTarget, cxx14::typelist<Base> >::apply(Derived());
  ASSERT_TRUE(rvalue_value != 0);
  EXPECT_EQ(1, rvalue_value->v);
  delete rvalue_value;

  BaseCRefTarget *rvalue_cref = cxx14::variadic::construct<
      BaseCRefTarget, cxx14::typelist<Base> >::apply(Derived());
  ASSERT_TRUE(rvalue_cref != 0);
  EXPECT_EQ(1, rvalue_cref->v);
  delete rvalue_cref;
}

TEST(VariadicConversion, VolatileAndCvLvalueConversions)
{
  volatile VolDerived vd;
  VolBaseRefTarget *vol_base = cxx14::variadic::construct<
      VolBaseRefTarget, cxx14::typelist<volatile VolBase> >::apply(vd);
  ASSERT_TRUE(vol_base != 0);
  EXPECT_TRUE(vol_base->ptr == static_cast<volatile VolBase *>(&vd));
  EXPECT_EQ(9, vd.v);
  delete vol_base;

  VolDerived nonvol_vd;
  VolBaseRefTarget *vol_added = cxx14::variadic::construct<
      VolBaseRefTarget, cxx14::typelist<volatile VolBase> >::apply(
          nonvol_vd);
  ASSERT_TRUE(vol_added != 0);
  EXPECT_TRUE(vol_added->ptr == static_cast<volatile VolBase *>(&nonvol_vd));
  delete vol_added;

  int x = 1;
  VolIntRefTarget *vol_int = cxx14::variadic::construct<
      VolIntRefTarget, cxx14::typelist<volatile int> >::apply(x);
  ASSERT_TRUE(vol_int != 0);
  EXPECT_TRUE(vol_int->ptr == &x);
  EXPECT_EQ(11, x);
  delete vol_int;

  volatile int vx = 12;
  ConstVolIntRefTarget *cv_int = cxx14::variadic::construct<
      ConstVolIntRefTarget, cxx14::typelist<const volatile int> >::apply(vx);
  ASSERT_TRUE(cv_int != 0);
  EXPECT_EQ(12, cv_int->v);
  delete cv_int;
}

TEST(VariadicConversion, UserDefinedConversionToLvalueReference)
{
  ConvObj o;
  IntRefTarget *via_conv = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_conv != 0);
  EXPECT_TRUE(via_conv->ptr == &o.value);
  EXPECT_EQ(8, o.value);
  delete via_conv;

  IntCRefTarget *via_cref = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_cref != 0);
  EXPECT_EQ(8, via_cref->v);
  delete via_cref;

  IntValTarget *via_val = cxx14::variadic::construct<
      IntValTarget, cxx14::typelist<int> >::apply(o);
  ASSERT_TRUE(via_val != 0);
  EXPECT_EQ(8, via_val->v);
  delete via_val;

  IntRefTarget *via_ref_elem = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<int &> >::apply(o);
  ASSERT_TRUE(via_ref_elem != 0);
  EXPECT_TRUE(via_ref_elem->ptr == &o.value);
  EXPECT_EQ(9, o.value);
  delete via_ref_elem;
}

TEST(VariadicConversion, CvQualifiedLvalueBoundaries)
{
  int x = 1;
  IntRefTarget *from_const_elem = cxx14::variadic::construct<
      IntRefTarget, cxx14::typelist<const int> >::apply(x);
  ASSERT_TRUE(from_const_elem != 0);
  EXPECT_TRUE(from_const_elem->ptr == &x);
  EXPECT_EQ(2, x);
  delete from_const_elem;

  const int cx = 5;
  IntCRefTarget *from_const_lv = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(cx);
  ASSERT_TRUE(from_const_lv != 0);
  EXPECT_EQ(5, from_const_lv->v);
  delete from_const_lv;

  IntCRefTarget *same_cv = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<const int> >::apply(cx);
  ASSERT_TRUE(same_cv != 0);
  EXPECT_EQ(5, same_cv->v);
  delete same_cv;

  volatile int vx = 6;
  ConstVolIntRefTarget *vol_lv = cxx14::variadic::construct<
      ConstVolIntRefTarget, cxx14::typelist<volatile int> >::apply(vx);
  ASSERT_TRUE(vol_lv != 0);
  EXPECT_EQ(6, vol_lv->v);
  delete vol_lv;

  VolIntRefTarget *vol_ref = cxx14::variadic::construct<
      VolIntRefTarget, cxx14::typelist<const volatile int> >::apply(vx);
  ASSERT_TRUE(vol_ref != 0);
  EXPECT_TRUE(vol_ref->ptr == &vx);
  EXPECT_EQ(11, vx);
  delete vol_ref;
}

TEST(VariadicConversion, TypelistElementTypeModelBoundary)
{
  short s = 3;
  IntValTarget *via_val = cxx14::variadic::construct<
      IntValTarget, cxx14::typelist<int> >::apply(s);
  ASSERT_TRUE(via_val != 0);
  EXPECT_EQ(3, via_val->v);
  delete via_val;

  IntCRefTarget *via_cref = cxx14::variadic::construct<
      IntCRefTarget, cxx14::typelist<int> >::apply(s);
  ASSERT_TRUE(via_cref != 0);
  EXPECT_EQ(3, via_cref->v);
  delete via_cref;

  ShortRefTarget *via_short = cxx14::variadic::construct<
      ShortRefTarget, cxx14::typelist<short> >::apply(s);
  ASSERT_TRUE(via_short != 0);
  EXPECT_TRUE(via_short->ptr == &s);
  EXPECT_EQ(4, s);
  delete via_short;
}

TEST(VariadicConversion, ExplicitTargetConstructorAndNoCopyTarget)
{
  Derived d;
  ExplicitBaseRefTarget *explicit_target = cxx14::variadic::construct<
      ExplicitBaseRefTarget, cxx14::typelist<Base> >::apply(d);
  ASSERT_TRUE(explicit_target != 0);
  EXPECT_TRUE(explicit_target->ptr == static_cast<Base *>(&d));
  EXPECT_EQ(2, d.b);
  delete explicit_target;

  NoCopyTarget *no_copy = cxx14::variadic::construct<
      NoCopyTarget, cxx14::typelist<int> >::apply(7);
  ASSERT_TRUE(no_copy != 0);
  EXPECT_EQ(7, no_copy->v);
  delete no_copy;

  AlignedBuf<NoCopyTarget> storage;
  NoCopyTarget *placed = cxx14::variadic::construct<
      NoCopyTarget, cxx14::typelist<int> >::in_place(&storage, 8);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed == reinterpret_cast<NoCopyTarget *>(&storage));
  EXPECT_EQ(8, placed->v);
  placed->~NoCopyTarget();
}

TEST(VariadicConversion, MoveOnlyElementAndTagCarrier)
{
  MoveOnly m(7);
  MoveOnlyRefTarget *ref = cxx14::variadic::construct<
      MoveOnlyRefTarget, cxx14::typelist<MoveOnly> >::apply(m);
  ASSERT_TRUE(ref != 0);
  EXPECT_TRUE(ref->ptr == &m);
  EXPECT_EQ(8, m.v);
  delete ref;

  MoveOnlyCRefTarget *cref = cxx14::variadic::construct<
      MoveOnlyCRefTarget, cxx14::typelist<MoveOnly> >::apply(m);
  ASSERT_TRUE(cref != 0);
  EXPECT_EQ(8, cref->v);
  delete cref;

  MoveOnly source(10);
  MoveOnlyTagTarget *tag_target = cxx14::variadic::construct<
      MoveOnlyTagTarget, cxx14::typelist<cxx14::tag<MoveOnly> > >::apply(
          cxx14::move(source));
  ASSERT_TRUE(tag_target != 0);
  EXPECT_EQ(10, tag_target->m.v);
  EXPECT_EQ(-1, source.v);
  delete tag_target;

  MoveOnly source2(11);
  MoveOnlyRValueTarget *rvalue_target = cxx14::variadic::construct<
      MoveOnlyRValueTarget, cxx14::typelist<cxx14::rvalue<MoveOnly> > >::apply(
          cxx14::move(source2));
  ASSERT_TRUE(rvalue_target != 0);
  EXPECT_EQ(11, rvalue_target->m.v);
  EXPECT_EQ(-1, source2.v);
  delete rvalue_target;

  typedef cxx14::typelist<MoveOnly, cxx14::typelist<int> > mo_list;
  EXPECT_EQ(2u, cxx14::tuple_size<mo_list>::value);
  EXPECT_TRUE((cxx14::contains<mo_list, MoveOnly>::value));
  EXPECT_EQ(0u, (cxx14::index_of<mo_list, MoveOnly>::value));
  EXPECT_EQ(1u, (cxx14::index_of<mo_list, int>::value));
}

TEST(VariadicConversion, PairDerivedAndLvalueConversion)
{
  Derived d;
  int x = 1;
  PairTarget *pair = cxx14::variadic::construct<
      PairTarget, cxx14::typelist<Base, cxx14::typelist<int> > >::apply(d,
                                                                          x);
  ASSERT_TRUE(pair != 0);
  EXPECT_TRUE(pair->px == static_cast<Base *>(&d));
  EXPECT_TRUE(pair->py == &x);
  EXPECT_EQ(2, d.b);
  EXPECT_EQ(2, x);
  delete pair;

  typedef cxx14::variadic::construct<
      PairTarget, cxx14::typelist<Base, cxx14::typelist<int> > > pair_construct;
  EXPECT_EQ(2, static_cast<int>(pair_construct::arity));
  EXPECT_TRUE((cxx14::is_same<pair_construct::value_type, PairTarget>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::param1, const Base &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::param2, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::lparam1, Base &>::value));
  EXPECT_TRUE((cxx14::is_same<pair_construct::lparam2, int &>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<pair_construct>::value));
  EXPECT_TRUE((cxx14::is_empty<pair_construct>::value));
}
