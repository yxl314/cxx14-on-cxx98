// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

struct IntRefTarget
{
  explicit IntRefTarget(int &r) : pointer(&r) { ++r; }
  int *pointer;
};

struct EightRefTarget
{
  EightRefTarget(int &a1, int &a2, int &a3, int &a4, int &a5, int &a6,
                 int &a7, int &a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
  int sum;
};

struct ArrayRefTarget
{
  explicit ArrayRefTarget(int (&a)[3]) : first(0)
  {
    a[0] = 9;
    first = a[0];
  }
  int first;
};

struct VolatileRefTarget
{
  explicit VolatileRefTarget(volatile int &v) : read(0)
  {
    v = 7;
    read = v;
  }
  int read;
};

struct C
{
  int member;
};

struct MemberPtrRefTarget
{
  explicit MemberPtrRefTarget(int C::*&pm) : pointer(pm) {}
  int C::*pointer;
};

struct Widget
{
  int value;
  Widget() : value(0) {}
};

struct WidgetRefTarget
{
  explicit WidgetRefTarget(Widget &w) : pointer(&w) { w.value = 5; }
  Widget *pointer;
};

struct ConstRefTarget
{
  explicit ConstRefTarget(const int &v) : value(v) {}
  int value;
};

struct CopySink
{
  explicit CopySink(vtest::CopyCounter c) : copies(vtest::copy_ctor_count()),
                                            value(c.value) {}
  int copies;
  int value;
};

struct TwoInts
{
  explicit TwoInts(int a, int b) : first(a), second(b) {}
  int first;
  int second;
};

}

TEST(VariadicLValueForward, ValueLvalueToNonConstReference)
{
  int value = 1;
  IntRefTarget *p =
      cxx14::variadic::construct<IntRefTarget,
                                 cxx14::typelist<int> >::apply(value);
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(2, value);
  delete p;

}

TEST(VariadicLValueForward, EightLvalueReferences)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;
  typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
      cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
      cxx14::typelist<int, cxx14::typelist<int> > > > > > > > eight_ints;
  EightRefTarget *p =
      cxx14::variadic::construct<EightRefTarget, eight_ints>::apply(
          a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(36, p->sum);
  delete p;
}

TEST(VariadicLValueForward, ArrayLvalueNonConstReference)
{
  int array[3] = {1, 2, 3};
  ArrayRefTarget *p =
      cxx14::variadic::construct<ArrayRefTarget,
                                 cxx14::typelist<int[3]> >::apply(array);
  EXPECT_EQ(9, p->first);
  EXPECT_EQ(9, array[0]);
  delete p;
}

TEST(VariadicLValueForward, VolatileLvalueNonConstReference)
{
  volatile int value = 1;
  VolatileRefTarget *p =
      cxx14::variadic::construct<VolatileRefTarget,
                                 cxx14::typelist<volatile int> >::apply(value);
  EXPECT_EQ(7, p->read);
  EXPECT_EQ(7, value);
  delete p;
}

TEST(VariadicLValueForward, MemberPointerLvalueReference)
{
  int C::*pointer = &C::member;
  MemberPtrRefTarget *p =
      cxx14::variadic::construct<MemberPtrRefTarget,
                                 cxx14::typelist<int C::*> >::apply(pointer);
  EXPECT_TRUE(p->pointer == &C::member);
  delete p;
}

TEST(VariadicLValueForward, ClassLvalueReference)
{
  Widget widget;
  WidgetRefTarget *p =
      cxx14::variadic::construct<WidgetRefTarget,
                                 cxx14::typelist<Widget> >::apply(widget);
  EXPECT_TRUE(p->pointer == &widget);
  EXPECT_EQ(5, widget.value);
  delete p;
}

TEST(VariadicLValueForward, RvalueAndConstLvalueStayConstReference)
{
  ConstRefTarget *from_rvalue =
      cxx14::variadic::construct<ConstRefTarget,
                                 cxx14::typelist<int> >::apply(42);
  EXPECT_EQ(42, from_rvalue->value);
  delete from_rvalue;

  const int const_value = 7;
  ConstRefTarget *from_const_lvalue =
      cxx14::variadic::construct<ConstRefTarget,
                                 cxx14::typelist<int> >::apply(const_value);
  EXPECT_EQ(7, from_const_lvalue->value);
  delete from_const_lvalue;
}

TEST(VariadicLValueForward, LvalueByValueOneCopy)
{
  vtest::CopyCounter source(42);
  vtest::reset_copy_ctor_count();
  CopySink *p =
      cxx14::variadic::construct<CopySink,
                                 cxx14::typelist<vtest::CopyCounter> >::apply(
          source);
  EXPECT_EQ(1, vtest::copy_ctor_count());
  EXPECT_EQ(42, p->value);
  delete p;
}

TEST(VariadicLValueForward, InPlaceLvalueReference)
{
  int value = 10;
  vtest::storage<IntRefTarget> storage;
  IntRefTarget *p =
      cxx14::variadic::construct<IntRefTarget, cxx14::typelist<int> >::in_place(
          storage.address(), value);
  EXPECT_EQ(storage.address(), static_cast<void *>(p));
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(11, value);
  p->~IntRefTarget();
}

TEST(VariadicLValueForward, ParamTypedefs)
{
  typedef cxx14::variadic::construct<IntRefTarget,
                                     cxx14::typelist<int> > target_construct;
  EXPECT_TRUE((cxx14::is_same<target_construct::param1, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<target_construct::lparam1, int &>::value));

  typedef cxx14::variadic::construct<ConstRefTarget,
                                     cxx14::typelist<const int> > const_element;
  EXPECT_TRUE((cxx14::is_same<const_element::param1, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<const_element::lparam1, const int &>::value));
}

TEST(VariadicLValueForward, MixedLvalueRvalueFallback)
{
  int left = 3;
  typedef cxx14::typelist<int, cxx14::typelist<int> > two_ints;
  TwoInts *p =
      cxx14::variadic::construct<TwoInts, two_ints>::apply(left, 4);
  EXPECT_EQ(3, p->first);
  EXPECT_EQ(4, p->second);
  delete p;
}
