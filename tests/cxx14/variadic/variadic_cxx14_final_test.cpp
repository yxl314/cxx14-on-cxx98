// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <type_traits>

namespace
{

struct FinalValue final
{
  FinalValue() : a(0), b(0) {}
  explicit FinalValue(int x) : a(x), b(0) {}
  FinalValue(int x, int y) : a(x), b(y) {}
  int a;
  int b;
};

struct FinalEight final
{
  FinalEight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8) {}
  int sum;
};

struct FinalArray final
{
  explicit FinalArray(const int (&xs)[3]) : sum(xs[0] + xs[1] + xs[2]) {}
  int sum;
};

struct FinalRef final
{
  explicit FinalRef(int& r) : ref(r) {}
  int& ref;
};

struct FinalPayload
{
  FinalPayload() : value(0) {}
  int value;
};

struct FinalTagTarget final
{
  explicit FinalTagTarget(const cxx14::tag<FinalPayload>& t)
    : value(t.get().value) {}
  int value;
};

struct PolyBase
{
  PolyBase() : id_(0) {}
  explicit PolyBase(int id) : id_(id) {}
  virtual ~PolyBase() { ++base_dtor_count; }
  virtual int kind() const { return 0; }
  virtual const char* label() const { return "base"; }
  int id_;
  static int base_dtor_count;
};

int PolyBase::base_dtor_count = 0;

struct PolyDerived final : public PolyBase
{
  explicit PolyDerived(int id = 0) : PolyBase(id) {}
  ~PolyDerived() override { ++derived_dtor_count; }
  int kind() const override { return 1; }
  const char* label() const override { return "derived"; }
  static int derived_dtor_count;
};

int PolyDerived::derived_dtor_count = 0;

typedef cxx14::typelist<int, cxx14::typelist<const char*,
                                             cxx14::typelist<volatile long,
                                                             cxx14::null_type> > >
  CvList;

typedef cxx14::variadic::construct<FinalValue,
                                   cxx14::typelist<int, cxx14::null_type> >
  Construct1;
typedef cxx14::variadic::construct<FinalValue,
                                   cxx14::typelist<int,
                                                   cxx14::typelist<int,
                                                                   cxx14::null_type> > >
  Construct2;

TEST(VariadicFinal, FinalAndPolymorphicTargets)
{
FinalValue* fv =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(3);
  ASSERT_TRUE(fv != 0);
  EXPECT_EQ(3, fv->a);
  EXPECT_EQ(0, fv->b);
  delete fv;

int base_before = PolyBase::base_dtor_count;
  int derived_before = PolyDerived::derived_dtor_count;
  PolyBase* b =
    cxx14::variadic::construct<PolyDerived,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(7);
  ASSERT_TRUE(b != 0);
  EXPECT_EQ(7, b->id_);
  EXPECT_EQ(1, b->kind());
  EXPECT_STREQ("derived", b->label());
  delete b;
  EXPECT_EQ(derived_before + 1, PolyDerived::derived_dtor_count);
  EXPECT_EQ(base_before + 1, PolyBase::base_dtor_count);

  base_before = PolyBase::base_dtor_count;
  derived_before = PolyDerived::derived_dtor_count;
  alignas(PolyDerived) unsigned char derived_storage[sizeof(PolyDerived)];
  PolyDerived* d =
    cxx14::variadic::construct<PolyDerived,
                               cxx14::typelist<int, cxx14::null_type> >::
      in_place(static_cast<void*>(derived_storage), 9);
  ASSERT_TRUE(d != 0);
  PolyBase* b2 = d;
  EXPECT_EQ(9, b2->id_);
  EXPECT_EQ(1, b2->kind());
  b2->~PolyBase();
  EXPECT_EQ(derived_before + 1, PolyDerived::derived_dtor_count);
  EXPECT_EQ(base_before + 1, PolyBase::base_dtor_count);
}

TEST(VariadicFinal, FinalTargetsArityMatrix)
{
FinalValue* f0 =
    cxx14::variadic::construct<FinalValue, cxx14::null_type>::apply();
  ASSERT_TRUE(f0 != 0);
  EXPECT_EQ(0, f0->a);
  delete f0;
  alignas(FinalValue) unsigned char s0[sizeof(FinalValue)];
  FinalValue* f0p =
    cxx14::variadic::construct<FinalValue, cxx14::null_type>::in_place(
      static_cast<void*>(s0));
  ASSERT_TRUE(f0p != 0);
  EXPECT_EQ(0, f0p->b);
  f0p->~FinalValue();

  FinalValue* f1r =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(5);
  ASSERT_TRUE(f1r != 0);
  EXPECT_EQ(5, f1r->a);
  delete f1r;
  int lv = 6;
  FinalValue* f1l =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(lv);
  ASSERT_TRUE(f1l != 0);
  EXPECT_EQ(6, f1l->a);
  delete f1l;

  FinalValue* f2 =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int,
                                               cxx14::typelist<int,
                                                               cxx14::null_type> > >::
      apply(4, 5);
  ASSERT_TRUE(f2 != 0);
  EXPECT_EQ(4, f2->a);
  EXPECT_EQ(5, f2->b);
  delete f2;

FinalEight* f8 =
    cxx14::variadic::construct<FinalEight,
                               CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                int)>::apply(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE(f8 != 0);
  EXPECT_EQ(36, f8->sum);
  delete f8;
  alignas(FinalEight) unsigned char s8[sizeof(FinalEight)];
  FinalEight* f8p =
    cxx14::variadic::construct<FinalEight,
                               CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                int)>::in_place(
      static_cast<void*>(s8), 8, 7, 6, 5, 4, 3, 2, 1);
  ASSERT_TRUE(f8p != 0);
  EXPECT_EQ(36, f8p->sum);
  f8p->~FinalEight();

int arr[3] = {2, 3, 4};
  FinalArray* fa =
    cxx14::variadic::construct<FinalArray,
                               cxx14::typelist<int[3]> >::apply(arr);
  ASSERT_TRUE(fa != 0);
  EXPECT_EQ(9, fa->sum);
  delete fa;

int r = 7;
  FinalRef* fr =
    cxx14::variadic::construct<FinalRef,
                               cxx14::typelist<int&> >::apply(r);
  ASSERT_TRUE(fr != 0);
  fr->ref = 12;
  EXPECT_EQ(12, r);
  ASSERT_EQ(&r, &fr->ref);
  delete fr;

FinalPayload payload;
  payload.value = 42;
  FinalTagTarget* ft =
    cxx14::variadic::construct<FinalTagTarget,
                               cxx14::typelist<cxx14::tag<FinalPayload> > >::
      apply(cxx14::move(payload));
  ASSERT_TRUE(ft != 0);
  EXPECT_EQ(42, ft->value);
  EXPECT_EQ(42, payload.value);
  delete ft;
}

TEST(VariadicFinal, TypelistCvForwardingNonPolymorphic)
{
  const std::size_t n = cxx14::tuple_size<const volatile CvList>::value;
  EXPECT_EQ(3u, n);
}

TEST(VariadicFinal, PublicAccessSurface)
{
  EXPECT_EQ(0, (cxx14::variadic::construct<FinalValue, cxx14::null_type>::arity));
  EXPECT_EQ(1, Construct1::arity);
  EXPECT_EQ(2, Construct2::arity);
int a = 21;
  int b = 22;
  FinalValue* p =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int,
                                               cxx14::typelist<int,
                                                               cxx14::null_type> > >::
      apply(a, b);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(21, p->a);
  EXPECT_EQ(22, p->b);
  delete p;

  typedef cxx14::push_back<CvList, double>::type Pushed;
  typedef cxx14::concat<CvList, cxx14::typelist<double> >::type Joined;
}

}
