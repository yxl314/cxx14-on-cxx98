// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

typedef cxx14::function<int()> nullary_function;

struct RuntimeValueNullary
{
  typedef int result_type;
  int value;

  explicit RuntimeValueNullary(int __cxx14_value) : value(__cxx14_value) {}
  int operator()() const { return this->value; }
};

struct RuntimeMutNullary
{
  typedef int result_type;
  int calls;

  RuntimeMutNullary() : calls(0) {}
  int operator()() { return ++this->calls; }
};

struct RuntimeThrower
{
  typedef int result_type;
  int operator()() const { throw 7; }
};

struct RuntimeLessable
{
  bool operator<(const RuntimeLessable&) const { throw 9; }
};

struct RuntimeThrowerMember
{
  int boom() const { throw 7; }
};

enum RuntimeEnum
{
  RuntimeE0 = 3
};

}

TEST(FunctionalNoexceptRuntime, FunctionOpsAndInvariants)
{
  nullary_function empty;

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  if (empty)
    {
      ADD_FAILURE() << "空 function 不应为真";
    }

  EXPECT_TRUE(empty.target_type() == typeid(void));
  EXPECT_TRUE(empty.target<functional_test::Nullary>() == 0);

  nullary_function full = functional_test::Nullary();
  EXPECT_TRUE(static_cast<bool>(full));
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_TRUE(full.target_type() == typeid(functional_test::Nullary));
  EXPECT_TRUE(full.target<functional_test::Nullary>() != 0);
  EXPECT_TRUE(full.target<functional_test::Unary>() == 0);
  EXPECT_EQ(7, full());

  nullary_function moved(cxx14::move(full));
  EXPECT_FALSE(full);
  EXPECT_TRUE(moved);
  EXPECT_TRUE(full.target_type() == typeid(void));
  EXPECT_EQ(7, moved());

  nullary_function assigned;
  assigned = cxx14::move(moved);
  EXPECT_FALSE(moved);
  EXPECT_TRUE(assigned);
  EXPECT_EQ(7, assigned());

  nullary_function a = RuntimeValueNullary(3);
  nullary_function b = RuntimeValueNullary(9);
  a.swap(b);
  EXPECT_EQ(9, a());
  EXPECT_EQ(3, b());
  cxx14::swap(a, b);
  EXPECT_EQ(3, a());
  EXPECT_EQ(9, b());
  nullary_function empty2;
  a.swap(empty2);
  EXPECT_FALSE(a);
  EXPECT_TRUE(empty2);
  EXPECT_EQ(3, empty2());
}

TEST(FunctionalNoexceptRuntime, FunctionRefWrapperAssignment)
{
  RuntimeValueNullary a(3);
  RuntimeValueNullary b(9);
  RuntimeMutNullary m;

  nullary_function f;
  f = cxx14::ref(a);
  EXPECT_TRUE(&(f = cxx14::ref(a)) == &f);
  EXPECT_EQ(3, f());

  f = cxx14::ref(b);
  EXPECT_EQ(9, f());

  f = cxx14::cref(a);
  EXPECT_EQ(3, f());

  f = cxx14::ref(m);
  EXPECT_EQ(1, f());
  EXPECT_EQ(2, f());
  EXPECT_EQ(2, m.calls);

  RuntimeThrower t;
  f = cxx14::ref(t);
  EXPECT_THROW(f(), int);

  RuntimeThrower t2;
  f = cxx14::ref(t2);
  EXPECT_TRUE(f.target_type() != typeid(void));
  EXPECT_THROW(f(), int);

  nullary_function g = RuntimeValueNullary(5);
  nullary_function h(g);
  g = RuntimeValueNullary(6);
  EXPECT_EQ(5, h());
  EXPECT_EQ(6, g());
}

TEST(FunctionalNoexceptRuntime, ReferenceWrapperOps)
{
  int x = 1;
  int y = 2;

  cxx14::reference_wrapper<int> rw = cxx14::ref(x);
  EXPECT_TRUE(&rw.get() == &x);
  EXPECT_TRUE(static_cast<int&>(rw) == x);

  cxx14::reference_wrapper<int> rwy = cxx14::ref(y);
  rwy = rw;
  EXPECT_TRUE(&rwy.get() == &x);
  rwy.get() = 20;
  EXPECT_EQ(20, x);

  cxx14::reference_wrapper<const int> rc = cxx14::ref(x);
  EXPECT_TRUE(&rc.get() == &x);
  EXPECT_EQ(20, rc.get());
  rc = cxx14::cref(y);
  EXPECT_TRUE(&rc.get() == &y);
  EXPECT_EQ(2, rc.get());

  EXPECT_TRUE(&cxx14::ref(rw).get() == &x);
  EXPECT_TRUE(&cxx14::cref(rw).get() == &x);

  RuntimeValueNullary v(11);
  cxx14::reference_wrapper<RuntimeValueNullary> rv = cxx14::ref(v);
  EXPECT_EQ(11, rv());
  RuntimeMutNullary m;
  cxx14::reference_wrapper<RuntimeMutNullary> rm = cxx14::ref(m);
  EXPECT_EQ(1, rm());
  EXPECT_EQ(2, rm());
  EXPECT_EQ(2, m.calls);

  RuntimeThrower t;
  cxx14::reference_wrapper<RuntimeThrower> rt = cxx14::ref(t);
  EXPECT_THROW(rt(), int);
}

TEST(FunctionalNoexceptRuntime, MemFnOps)
{
  functional_test::Widget w(5);

  cxx14::_Mem_fn<int (functional_test::Widget::*)() const> read =
      cxx14::mem_fn(&functional_test::Widget::read_const);
  EXPECT_EQ(5, read(w));

  cxx14::_Mem_fn<int functional_test::Widget::*> data =
      cxx14::mem_fn(&functional_test::Widget::value);
  EXPECT_EQ(5, data(w));
  data(w) = 8;
  EXPECT_EQ(8, w.value);

  cxx14::_Mem_fn<int (functional_test::Widget::*)(int)> add =
      cxx14::mem_fn(&functional_test::Widget::add);
  EXPECT_EQ(13, add(w, 5));

  EXPECT_EQ(13, cxx14::invoke(&functional_test::Widget::read_const, w));

  RuntimeThrowerMember lt;
  cxx14::_Mem_fn<int (RuntimeThrowerMember::*)() const> boom =
      cxx14::mem_fn(&RuntimeThrowerMember::boom);
  EXPECT_THROW(boom(lt), int);
}

TEST(FunctionalNoexceptRuntime, HashOps)
{
  int x = 1;
  int* p = &x;
  int* same_p = p;
  const void* cp = &x;
  const void* same_cp = cp;

  int int_left = 42;
  int int_right = 42;
  EXPECT_EQ(cxx14::hash<int>()(int_left), cxx14::hash<int>()(int_right));
  unsigned long ulong_left = 42UL;
  unsigned long ulong_right = 42UL;
  EXPECT_EQ(cxx14::hash<unsigned long>()(ulong_left),
            cxx14::hash<unsigned long>()(ulong_right));
  bool bool_left = true;
  bool bool_right = true;
  EXPECT_EQ(cxx14::hash<bool>()(bool_left), cxx14::hash<bool>()(bool_right));
  char char_left = 'a';
  char char_right = 'a';
  EXPECT_EQ(cxx14::hash<char>()(char_left), cxx14::hash<char>()(char_right));
  wchar_t wide_left = L'a';
  wchar_t wide_right = L'a';
  EXPECT_EQ(cxx14::hash<wchar_t>()(wide_left),
            cxx14::hash<wchar_t>()(wide_right));
  float float_left = 1.5f;
  float float_right = 1.5f;
  EXPECT_EQ(cxx14::hash<float>()(float_left),
            cxx14::hash<float>()(float_right));
  double double_left = 1.5;
  double double_right = 1.5;
  EXPECT_EQ(cxx14::hash<double>()(double_left),
            cxx14::hash<double>()(double_right));
  long double long_double_left = 1.5L;
  long double long_double_right = 1.5L;
  EXPECT_EQ(cxx14::hash<long double>()(long_double_left),
            cxx14::hash<long double>()(long_double_right));
  EXPECT_EQ(cxx14::hash<int*>()(p), cxx14::hash<int*>()(same_p));
  EXPECT_EQ(cxx14::hash<const void*>()(cp),
            cxx14::hash<const void*>()(same_cp));
  RuntimeEnum enum_left = RuntimeE0;
  RuntimeEnum enum_right = RuntimeE0;
  EXPECT_EQ(cxx14::hash<RuntimeEnum>()(enum_left),
            cxx14::hash<RuntimeEnum>()(enum_right));
}

TEST(FunctionalNoexceptRuntime, UserCallExceptionPropagation)
{
  nullary_function f = RuntimeThrower();
  EXPECT_THROW(f(), int);

  EXPECT_THROW(cxx14::invoke(RuntimeThrower()), int);

  EXPECT_THROW(cxx14::bind(RuntimeThrower())(), int);

  RuntimeLessable a;
  RuntimeLessable b;
  EXPECT_THROW(cxx14::less<RuntimeLessable>()(a, b), int);
  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_FALSE(cxx14::less<int>()(2, 1));
  EXPECT_EQ(3, cxx14::plus<int>()(1, 2));
}
