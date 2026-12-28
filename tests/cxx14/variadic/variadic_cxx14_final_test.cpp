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

static_assert(std::is_class<Construct1>::value,
              "construct<...> 是类类型（类模板特化）");
static_assert(!std::is_final<Construct1>::value,
              "construct 元数特化不加 final（允许库内/用户按需特化，GCC 6.4 同形）");
static_assert(!std::is_polymorphic<Construct1>::value,
              "construct 无虚函数/虚析构，不构成多态层次");
static_assert(!std::has_virtual_destructor<Construct1>::value,
              "construct 无虚析构");
static_assert(!std::is_polymorphic<cxx14::null_type>::value,
              "null_type 非多态");
static_assert(!std::has_virtual_destructor<cxx14::null_type>::value,
              "null_type 无虚析构");
static_assert(!std::is_final<cxx14::null_type>::value,
              "null_type 不加 final");
static_assert(!std::is_polymorphic<CvList>::value, "typelist 非多态");
static_assert(!std::has_virtual_destructor<CvList>::value,
              "typelist 无虚析构");
static_assert(!std::is_final<CvList>::value, "typelist 不加 final");
static_assert(!std::is_polymorphic<cxx14::tuple_size<CvList> >::value,
              "tuple_size 非多态");
static_assert(!std::has_virtual_destructor<cxx14::tuple_size<CvList> >::value,
              "tuple_size 无虚析构");
static_assert(!std::is_polymorphic<cxx14::contains<CvList, int> >::value,
              "contains 非多态");
static_assert(!std::is_polymorphic<cxx14::index_of<CvList, int> >::value,
              "index_of 非多态");
static_assert(!std::is_polymorphic<CvList>::value &&
                !std::is_polymorphic<cxx14::tuple_element<0, CvList> >::value,
              "tuple_element 非多态");

static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<const CvList> >::value,
              "tuple_size<const TL> 公开继承 tuple_size<TL>（cv 转发）");
static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<volatile CvList> >::value,
              "tuple_size<volatile TL> 公开继承 tuple_size<TL>");
static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<const volatile CvList> >::value,
              "tuple_size<const volatile TL> 公开继承 tuple_size<TL>");
static_assert(std::is_base_of<cxx14::contains<CvList, int>,
                              cxx14::contains<const CvList, int> >::value,
              "contains<const TL, T> 公开继承 contains<TL, T>");
static_assert(std::is_base_of<cxx14::contains<CvList, int>,
                              cxx14::contains<volatile CvList, int> >::value,
              "contains<volatile TL, T> 公开继承 contains<TL, T>");
static_assert(std::is_base_of<cxx14::index_of<CvList, int>,
                              cxx14::index_of<const CvList, int> >::value,
              "index_of<const TL, T> 公开继承 index_of<TL, T>");
static_assert(std::is_base_of<cxx14::index_of<CvList, int>,
                              cxx14::index_of<const volatile CvList, int> >::value,
              "index_of<const volatile TL, T> 公开继承 index_of<TL, T>");
static_assert(!std::is_final<cxx14::tuple_size<const CvList> >::value,
              "cv 转发特化不加 final（保持可派生性，GCC 6.4 std 特化同形）");
static_assert(!std::is_final<cxx14::contains<const CvList, int> >::value,
              "contains cv 特化不加 final");
static_assert(!std::is_final<cxx14::index_of<volatile CvList, int> >::value,
              "index_of cv 特化不加 final");

static_assert(cxx14::tuple_size<CvList>::value == 3,
              "tuple_size<CvList> == 3");
static_assert(cxx14::tuple_size<const CvList>::value == 3,
              "tuple_size<const CvList> == 3");
static_assert(cxx14::tuple_size<volatile CvList>::value == 3,
              "tuple_size<volatile CvList> == 3");
static_assert(cxx14::tuple_size<const volatile CvList>::value == 3,
              "tuple_size<const volatile CvList> == 3");
static_assert(cxx14::contains<const CvList, int>::value,
              "contains<const CvList, int> == true");
static_assert(!cxx14::contains<const CvList, double>::value,
              "contains<const CvList, double> == false");
static_assert(cxx14::index_of<volatile CvList, volatile long>::value == 2,
              "index_of<volatile CvList, volatile long> == 2");
static_assert(cxx14::index_of<const volatile CvList, const char*>::value == 1,
              "index_of<const volatile CvList, const char*> == 1");
static_assert(cxx14::index_of<const CvList, double>::value == 3,
              "index_of<const CvList, double> == 3（哨兵=表长）");
static_assert(
  std::is_same<cxx14::tuple_element<0, const CvList>::type, const int>::value,
  "tuple_element<0, const CvList> == const int");
static_assert(
  std::is_same<cxx14::tuple_element<1, const CvList>::type,
               const char* const>::value,
  "tuple_element<1, const CvList> == const char* const");
static_assert(
  std::is_same<cxx14::tuple_element<2, volatile CvList>::type,
               volatile long>::value,
  "tuple_element<2, volatile CvList> == volatile long（顶层 cv 幂等）");
static_assert(
  std::is_same<cxx14::tuple_element<1, const volatile CvList>::type,
               const char* const volatile>::value,
  "tuple_element<1, const volatile CvList> == const char* const volatile");

static_assert(Construct1::arity == 1, "construct 1 元特化 arity == 1");
static_assert(Construct2::arity == 2, "construct 2 元特化 arity == 2");
static_assert(cxx14::variadic::construct<FinalValue, cxx14::null_type>::arity == 0,
              "construct 0 元特化 arity == 0");
static_assert(std::is_same<Construct2::value_type, FinalValue>::value,
              "value_type == 目标类型");
static_assert(
  std::is_same<Construct2::typelist_type,
               cxx14::typelist<int, cxx14::typelist<int, cxx14::null_type> > >::value,
  "typelist_type == 实参类型表");
static_assert(std::is_same<Construct2::param1, const int&>::value,
              "值元素 param1 == const int&");
static_assert(std::is_same<Construct2::param2, const int&>::value,
              "值元素 param2 == const int&");
static_assert(std::is_same<Construct2::lparam1, int&>::value,
              "左值族 lparam1 == int&");
static_assert(std::is_same<Construct2::lparam2, int&>::value,
              "左值族 lparam2 == int&");

static_assert(std::is_same<cxx14::push_front<CvList, double>::type,
                           cxx14::typelist<double, CvList> >::value,
              "push_front 公开结果类型");
static_assert(std::is_same<cxx14::push_back<CvList, double>::type,
                           cxx14::typelist<int,
                                           cxx14::typelist<const char*,
                                                           cxx14::typelist<volatile long,
                                                                           cxx14::typelist<double,
                                                                                           cxx14::null_type> > > > >::value,
              "push_back 公开结果类型");
static_assert(std::is_same<cxx14::concat<CvList, cxx14::typelist<double> >::type,
                           cxx14::typelist<int,
                                           cxx14::typelist<const char*,
                                                           cxx14::typelist<volatile long,
                                                                           cxx14::typelist<double,
                                                                                           cxx14::null_type> > > > >::value,
              "concat 公开结果类型");

TEST(VariadicFinal, FinalAndPolymorphicTargets)
{
  static_assert(std::is_final<FinalValue>::value, "FinalValue 是 final 类");
  static_assert(!std::is_polymorphic<FinalValue>::value,
                "FinalValue 非多态（无虚函数）");
  static_assert(!std::has_virtual_destructor<FinalValue>::value,
                "FinalValue 无虚析构");
  FinalValue* fv =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(3);
  ASSERT_TRUE(fv != 0);
  EXPECT_EQ(3, fv->a);
  EXPECT_EQ(0, fv->b);
  delete fv;

  static_assert(!std::is_final<PolyBase>::value, "PolyBase 非 final（可派生）");
  static_assert(std::is_final<PolyDerived>::value, "PolyDerived 是 final 类");
  static_assert(std::is_polymorphic<PolyDerived>::value,
                "PolyDerived 经 PolyBase 多态");
  static_assert(std::has_virtual_destructor<PolyDerived>::value,
                "PolyDerived 继承虚析构");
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
  static_assert(std::is_final<FinalValue>::value, "FinalValue final");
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

  static_assert(std::is_final<FinalEight>::value, "FinalEight final");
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

  static_assert(std::is_final<FinalArray>::value, "FinalArray final");
  int arr[3] = {2, 3, 4};
  FinalArray* fa =
    cxx14::variadic::construct<FinalArray,
                               cxx14::typelist<int[3]> >::apply(arr);
  ASSERT_TRUE(fa != 0);
  EXPECT_EQ(9, fa->sum);
  delete fa;

  static_assert(std::is_final<FinalRef>::value, "FinalRef final");
  int r = 7;
  FinalRef* fr =
    cxx14::variadic::construct<FinalRef,
                               cxx14::typelist<int&> >::apply(r);
  ASSERT_TRUE(fr != 0);
  fr->ref = 12;
  EXPECT_EQ(12, r);
  ASSERT_EQ(&r, &fr->ref);
  delete fr;

  static_assert(std::is_final<FinalTagTarget>::value,
                "FinalTagTarget final");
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
  EXPECT_TRUE((cxx14::contains<const CvList, int>::value));
  EXPECT_FALSE((cxx14::contains<volatile CvList, double>::value));
  EXPECT_EQ(2u, (cxx14::index_of<volatile CvList, volatile long>::value));
  EXPECT_EQ(3u, (cxx14::index_of<const volatile CvList, double>::value));
  EXPECT_FALSE(std::is_polymorphic<cxx14::tuple_size<const CvList> >::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::tuple_size<const CvList> >::value);
  EXPECT_TRUE(
    (std::is_base_of<cxx14::tuple_size<CvList>,
                     cxx14::tuple_size<const CvList> >::value));
}

TEST(VariadicFinal, PublicAccessSurface)
{
  EXPECT_EQ(0, (cxx14::variadic::construct<FinalValue, cxx14::null_type>::arity));
  EXPECT_EQ(1, Construct1::arity);
  EXPECT_EQ(2, Construct2::arity);
  EXPECT_TRUE((std::is_same<Construct2::value_type, FinalValue>::value));
  EXPECT_TRUE((std::is_same<Construct2::param1, const int&>::value));
  EXPECT_TRUE((std::is_same<Construct2::lparam1, int&>::value));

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
  EXPECT_EQ(4u, cxx14::tuple_size<Pushed>::value);
  EXPECT_EQ(4u, cxx14::tuple_size<Joined>::value);
  EXPECT_TRUE((std::is_same<
               cxx14::tuple_element<3, Pushed>::type, double>::value));
  EXPECT_TRUE((std::is_same<
               cxx14::tuple_element<3, Joined>::type, double>::value));

  EXPECT_FALSE(std::is_polymorphic<Construct2>::value);
  EXPECT_FALSE(std::has_virtual_destructor<Construct2>::value);
  EXPECT_FALSE(std::is_final<Construct2>::value);
}

}
