// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

typedef cxx14::function<int()> nullary_function;
typedef cxx14::function<int(int)> unary_function;
typedef cxx14::_Bind<functional_test::Nullary()> nullary_bind;
typedef cxx14::_Bind<functional_test::Unary(int)> unary_bind;
typedef cxx14::_Bind_result<long, functional_test::Nullary()> nullary_bind_result;
typedef cxx14::_Mem_fn<int (functional_test::Widget::*)() const> const_read_mem_fn;
typedef cxx14::_Mem_fn<int functional_test::Widget::*> data_mem_fn;

struct DerivedWidget : functional_test::Widget
{
  DerivedWidget() : functional_test::Widget(5) {}
};

struct MoveOnlyCallable
{
  typedef int result_type;

  int value;

  explicit MoveOnlyCallable(int __v) : value(__v) {}

  explicit MoveOnlyCallable(const cxx14::tag<MoveOnlyCallable> &__o)
      : value(__o.get().value)
  {
    __o.get().value = -1;
  }

  int operator()() const { return value; }

 private:
  MoveOnlyCallable(const MoveOnlyCallable &);
  MoveOnlyCallable &operator=(const MoveOnlyCallable &);
};

}

TEST(FunctionalExplicitSafeBool, FunctionSafeBoolContexts)
{
  nullary_function empty;
  nullary_function full = functional_test::Nullary();

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(full));

  if (empty)
    FAIL() << "空 function 的 if 判空应为假";
  if (!full)
    FAIL() << "非空 function 的 !f 应为假";

  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(full == NULL);
  EXPECT_TRUE(full != NULL);

  EXPECT_EQ(0, empty ? 1 : 0);
  EXPECT_EQ(1, full ? 1 : 0);
  const bool flag = true;
  EXPECT_FALSE(empty && flag);
  EXPECT_TRUE(full && flag);
  EXPECT_TRUE(empty || flag);
  const bool false_flag = false;
  EXPECT_FALSE(empty || false_flag);
  EXPECT_TRUE(full || false_flag);

  bool b_empty = empty;
  bool b_full = full;
  EXPECT_FALSE(b_empty);
  EXPECT_TRUE(b_full);

  EXPECT_EQ(7, full());
}

TEST(FunctionalExplicitSafeBool, FunctionSafeBoolTraitBoundaries)
{
  EXPECT_TRUE((cxx14::is_convertible<nullary_function, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, char>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, double>::value));
  EXPECT_FALSE((cxx14::is_convertible<nullary_function, void *>::value));
  EXPECT_FALSE((cxx14::is_convertible<unary_function, int>::value));
}

TEST(FunctionalExplicitSafeBool, BindConstructorExplicit)
{
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      nullary_bind>::value));
  nullary_bind direct((functional_test::Nullary()));
  EXPECT_EQ(7, direct());

  EXPECT_FALSE((cxx14::is_convertible<cxx14::tag<functional_test::Nullary>,
                                      nullary_bind>::value));
  functional_test::Nullary moved_source;
  nullary_bind tag_moved((cxx14::tag<functional_test::Nullary>(moved_source)));
  EXPECT_EQ(7, tag_moved());

  EXPECT_TRUE((cxx14::is_convertible<nullary_bind, nullary_bind>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tag<nullary_bind>,
                                     nullary_bind>::value));

  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      nullary_bind_result>::value));
  nullary_bind_result result_direct((functional_test::Nullary()));
  EXPECT_EQ(7L, result_direct());
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tag<nullary_bind_result>,
                                     nullary_bind_result>::value));

  EXPECT_FALSE((cxx14::is_convertible<functional_test::Unary,
                                      unary_bind>::value));
  unary_bind unary_direct(functional_test::Unary(), 4);
  EXPECT_EQ(5, unary_direct());
}

TEST(FunctionalExplicitSafeBool, BindCopyInitAndMoveStillWork)
{
  nullary_bind b = cxx14::bind(functional_test::Nullary());
  EXPECT_EQ(7, b());

  nullary_bind moved = cxx14::tag<nullary_bind>(b);
  EXPECT_EQ(7, moved());

  unary_bind u = cxx14::bind(functional_test::Unary(), 4);
  EXPECT_EQ(5, u());

  nullary_bind_result r = cxx14::bind<long>(functional_test::Nullary());
  EXPECT_EQ(7L, r());
}

TEST(FunctionalExplicitSafeBool, MemFnConstructorExplicit)
{
  typedef int (functional_test::Widget::*const_pmf)() const;
  typedef int functional_test::Widget::*pmd;

  EXPECT_FALSE((cxx14::is_convertible<const_pmf, const_read_mem_fn>::value));
  const_read_mem_fn direct_fn(&functional_test::Widget::read_const);
  EXPECT_EQ(5, direct_fn(functional_test::Widget(5)));
  EXPECT_FALSE((cxx14::is_convertible<pmd, data_mem_fn>::value));
  data_mem_fn direct_data(&functional_test::Widget::value);
  functional_test::Widget direct_object(8);
  EXPECT_EQ(8, direct_data(direct_object));

  const_read_mem_fn m = cxx14::mem_fn(&functional_test::Widget::read_const);
  const_read_mem_fn copy(m);
  EXPECT_EQ(3, copy(functional_test::Widget(3)));

  data_mem_fn dm = cxx14::mem_fn(&functional_test::Widget::value);
  functional_test::Widget w(9);
  EXPECT_EQ(9, dm(w));
  dm(w) = 11;
  EXPECT_EQ(11, w.value);
}

TEST(FunctionalExplicitSafeBool, ReferenceWrapperConvertingConstructor)
{
  int x = 1;
  cxx14::reference_wrapper<const int> rc = cxx14::ref(x);
  EXPECT_TRUE(&rc.get() == &x);
  x = 9;
  EXPECT_EQ(9, rc.get());

  DerivedWidget d;
  cxx14::reference_wrapper<functional_test::Widget> rb = cxx14::ref(d);
  cxx14::reference_wrapper<const functional_test::Widget> rcb =
      cxx14::ref(d);
  EXPECT_TRUE(&rb.get() == &d);
  EXPECT_TRUE(&rcb.get() == &d);
  rb.get().value = 12;
  EXPECT_EQ(12, d.value);
  EXPECT_EQ(12, rcb.get().value);

  int y = 2;
  rc = cxx14::ref(y);
  EXPECT_TRUE(&rc.get() == &y);
  rc = x;
  EXPECT_TRUE(&rc.get() == &x);

  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<int>,
               cxx14::reference_wrapper<const int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<const int>,
                cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<DerivedWidget>,
               cxx14::reference_wrapper<functional_test::Widget> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<functional_test::Widget>,
                cxx14::reference_wrapper<DerivedWidget> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<volatile int>,
               cxx14::reference_wrapper<const volatile int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<
                cxx14::reference_wrapper<volatile int>,
                cxx14::reference_wrapper<const int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<
               cxx14::reference_wrapper<int>,
               cxx14::reference_wrapper<int> >::value));
}

TEST(FunctionalExplicitSafeBool, FunctionImplicitConversions)
{
  unary_function from_functor = functional_test::Unary();
  EXPECT_EQ(5, from_functor(4));

  unary_function from_bind = cxx14::bind(functional_test::Unary(),
                                         cxx14::placeholders::_1);
  EXPECT_EQ(6, from_bind(5));

  unary_function from_ref = cxx14::ref(from_functor);
  EXPECT_EQ(6, from_ref(5));

  cxx14::function<int(functional_test::Widget *, int)> from_memfn =
      cxx14::mem_fn(&functional_test::Widget::add_const);
  functional_test::Widget w(10);
  EXPECT_EQ(13, from_memfn(&w, 3));

  unary_function assigned;
  assigned = functional_test::Unary();
  EXPECT_EQ(4, assigned(3));
  assigned = cxx14::bind(functional_test::Unary(),
                         cxx14::placeholders::_1);
  EXPECT_EQ(4, assigned(3));

  EXPECT_TRUE((cxx14::is_convertible<functional_test::Unary,
                                     unary_function>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, unary_function>::value));
  EXPECT_FALSE((cxx14::is_constructible<unary_function, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<functional_test::Nullary,
                                      unary_function>::value));
}

TEST(FunctionalExplicitSafeBool, MoveOnlyCarrierBoundaries)
{
  MoveOnlyCallable source(7);
  cxx14::_Bind<MoveOnlyCallable()> moved(
      cxx14::bind(cxx14::tag<MoveOnlyCallable>(source)));
  EXPECT_EQ(-1, source.value);
  EXPECT_EQ(7, moved());
  EXPECT_EQ(7, moved());

  MoveOnlyCallable target(8);
  cxx14::reference_wrapper<MoveOnlyCallable> rw = cxx14::ref(target);
  cxx14::reference_wrapper<const MoveOnlyCallable> crw = cxx14::cref(target);
  EXPECT_TRUE(&rw.get() == &target);
  EXPECT_TRUE(&crw.get() == &target);
  EXPECT_EQ(8, crw.get().value);
  EXPECT_EQ(8, target.value);

  EXPECT_TRUE((cxx14::is_convertible<functional_test::Nullary,
                                     nullary_function>::value));
}
