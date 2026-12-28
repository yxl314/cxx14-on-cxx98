// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::typelist<int, cxx14::typelist<const char*, cxx14::null_type> >
  list_ic;
typedef cxx14::typelist<int, cxx14::typelist<const double,
                                             cxx14::typelist<volatile char> > >
  cv_list;

const std::size_t k_size = cxx14::tuple_size<list_ic>::value;
const bool k_has_int = cxx14::contains<list_ic, int>::value;
const std::size_t k_hit = cxx14::index_of<list_ic, const char*>::value;
const std::size_t k_miss = cxx14::index_of<list_ic, double>::value;
const std::size_t k_npos = cxx14::index_of<list_ic, double>::npos;
const std::size_t k_empty_size = cxx14::tuple_size<cxx14::null_type>::value;
struct MatrixTarget
{
  int value;
  MatrixTarget() : value(0) {}
  MatrixTarget(int a) : value(a) {}
  MatrixTarget(int a, int b) : value(a + b) {}
  MatrixTarget(int a, int b, int c) : value(a + b + c) {}
  MatrixTarget(int a, int b, int c, int d) : value(a + b + c + d) {}
  MatrixTarget(int a, int b, int c, int d, int e) : value(a + b + c + d + e) {}
  MatrixTarget(int a, int b, int c, int d, int e, int f)
    : value(a + b + c + d + e + f)
  {
  }
  MatrixTarget(int a, int b, int c, int d, int e, int f, int g)
    : value(a + b + c + d + e + f + g)
  {
  }
  MatrixTarget(int a, int b, int c, int d, int e, int f, int g, int h)
    : value(a + b + c + d + e + f + g + h)
  {
  }
};

struct Base
{
  Base() {}
};
struct Derived : Base
{
};
struct BaseRefTarget
{
  explicit BaseRefTarget(Base&) : bound(true) {}
  bool bound;
};

typedef cxx14::variadic::construct<MatrixTarget, cxx14::null_type> vrt_ctor_0;
typedef cxx14::variadic::construct<MatrixTarget, CXX14_TYPELIST_1(int)>
  vrt_ctor_1;

typedef cxx14::variadic::construct<MatrixTarget, CXX14_TYPELIST_2(int, int)>
  vrt_ctor_2;

typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_3(int, int, int)>
  vrt_ctor_3;

typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_4(int, int, int, int)>
  vrt_ctor_4;

typedef cxx14::variadic::construct<MatrixTarget,
                                   CXX14_TYPELIST_5(int, int, int, int, int)>
  vrt_ctor_5;

typedef cxx14::variadic::construct<
  MatrixTarget, CXX14_TYPELIST_6(int, int, int, int, int, int)>
  vrt_ctor_6;

typedef cxx14::variadic::construct<
  MatrixTarget, CXX14_TYPELIST_7(int, int, int, int, int, int, int)>
  vrt_ctor_7;

typedef cxx14::variadic::construct<
  MatrixTarget,
  CXX14_TYPELIST_8(int, int, int, int, int, int, int, int)>
  vrt_ctor_8;

typedef cxx14::variadic::construct<BaseRefTarget, CXX14_TYPELIST_1(Base)>
  vrt_base_ctor;
}

TEST(VariadicCxx14ConstexprAuto, MetaConstantsAreUsableInConstantExpressions)
{
  const std::size_t size = cxx14::tuple_size<list_ic>::value;
  const bool has_int = cxx14::contains<list_ic, int>::value;
  const std::size_t hit = cxx14::index_of<list_ic, const char*>::value;
  const std::size_t miss = cxx14::index_of<list_ic, double>::value;
  const std::size_t npos = cxx14::index_of<list_ic, double>::npos;

EXPECT_EQ(2u, size);
EXPECT_TRUE(has_int);
EXPECT_EQ(1u, hit);
  EXPECT_EQ(2u, miss);
  EXPECT_EQ(2u, npos);
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::npos));
  EXPECT_EQ(2u, (cxx14::index_of<list_ic, int>::npos));
  EXPECT_EQ(2u, (cxx14::index_of<const list_ic, double>::npos));

}

TEST(VariadicCxx14ConstexprAuto, ConstructReturnTypesAreTargetPointer)
{
  MatrixTarget* p0 = vrt_ctor_0::apply();
  ASSERT_TRUE(p0 != 0);
  EXPECT_EQ(0, p0->value);
  delete p0;

  int a = 7;
  MatrixTarget* p1 = vrt_ctor_1::apply(a);
  ASSERT_TRUE(p1 != 0);
  EXPECT_EQ(7, p1->value);
  delete p1;

  MatrixTarget* p3 = vrt_ctor_3::apply(1, 2, 3);
  ASSERT_TRUE(p3 != 0);
  EXPECT_EQ(6, p3->value);
  delete p3;

  MatrixTarget* p8 = vrt_ctor_8::apply(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE(p8 != 0);
  EXPECT_EQ(36, p8->value);
  delete p8;

  alignas(MatrixTarget) unsigned char storage[sizeof(MatrixTarget)];
  MatrixTarget* q0 = vrt_ctor_0::in_place(storage);
  EXPECT_EQ(static_cast<void*>(q0), static_cast<void*>(storage));
  EXPECT_EQ(0, q0->value);
  q0->~MatrixTarget();

  MatrixTarget* q8 = vrt_ctor_8::in_place(storage, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<void*>(q8), static_cast<void*>(storage));
  EXPECT_EQ(36, q8->value);
  q8->~MatrixTarget();

  Derived d;
  BaseRefTarget* pb = vrt_base_ctor::apply(d);
  ASSERT_TRUE(pb != 0);
  EXPECT_TRUE(pb->bound);
  delete pb;
}

TEST(VariadicCxx14ConstexprAuto, AutoAndDecltypeAutoDeduceTargetPointer)
{
  auto p0 = vrt_ctor_0::apply();
decltype(auto) p0d = vrt_ctor_0::apply();
ASSERT_TRUE(p0 != 0);
  ASSERT_TRUE(p0d != 0);
  EXPECT_EQ(0, p0->value);
  EXPECT_EQ(0, p0d->value);
  delete p0;
  delete p0d;

  int x = 21;
  auto p1 = vrt_ctor_1::apply(x);
decltype(auto) p1d = vrt_ctor_1::apply(x);
ASSERT_TRUE(p1 != 0);
  ASSERT_TRUE(p1d != 0);
  EXPECT_EQ(21, p1->value);
  EXPECT_EQ(21, p1d->value);
  delete p1;
  delete p1d;

  alignas(MatrixTarget) unsigned char storage[sizeof(MatrixTarget)];
  auto q1 = vrt_ctor_1::in_place(storage, 21);
decltype(auto) q1d = vrt_ctor_1::in_place(storage, 21);
EXPECT_EQ(static_cast<void*>(q1), static_cast<void*>(storage));
  EXPECT_EQ(21, q1->value);
  q1->~MatrixTarget();

  auto q8 = vrt_ctor_8::in_place(storage, 1, 2, 3, 4, 5, 6, 7, 8);
EXPECT_EQ(static_cast<void*>(q8), static_cast<void*>(storage));
  EXPECT_EQ(36, q8->value);
  q8->~MatrixTarget();

  Derived d;
  auto pb = vrt_base_ctor::apply(d);
ASSERT_TRUE(pb != 0);
  EXPECT_TRUE(pb->bound);
  delete pb;
}
