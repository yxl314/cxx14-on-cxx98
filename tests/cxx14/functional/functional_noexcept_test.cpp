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
#include <string>
#include <type_traits>
#include <utility>

namespace
{

struct C
{
  int v;
  int data;

  explicit C(int __v = 0) : v(__v), data(__v) {}
  int f() const { return this->v; }
  int boom() const { throw 42; }
};

struct Nullary
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct ValueNullary
{
  typedef int result_type;
  int value;

  explicit ValueNullary(int __v) : value(__v) {}
  int operator()() const { return this->value; }
};

struct MutNullary
{
  typedef int result_type;
  int calls;

  MutNullary() : calls(0) {}
  int operator()() { return ++this->calls; }
};

struct Thrower
{
  typedef int result_type;
  int operator()() const { throw 7; }
};

struct Boom
{
  bool operator<(const Boom&) const { throw 7; }
};

int gfun() { return 11; }

enum E
{
  E0 = 3
};

typedef cxx14::function<int()> nullary_function;

}

TEST(FunctionalNoexcept, FunctionNonNoexceptControls)
{
  nullary_function f;
  nullary_function g;
  Nullary n;
  (void)n;

  nullary_function from_function_pointer(gfun);
  EXPECT_EQ(11, from_function_pointer());

}

TEST(FunctionalNoexcept, FunctionRefWrapperAssignment)
{
  ValueNullary a(3);
  ValueNullary b(9);
  MutNullary m;
  Thrower t;

nullary_function f;
  f = cxx14::ref(a);
  EXPECT_EQ(3, f());
  EXPECT_TRUE(&(f = cxx14::ref(a)) == &f);

  f = cxx14::ref(b);
  EXPECT_EQ(9, f());

  f = cxx14::cref(a);
  EXPECT_EQ(3, f());

  f = cxx14::ref(m);
  EXPECT_EQ(1, f());
  EXPECT_EQ(2, f());
  EXPECT_EQ(2, m.calls);

  f = cxx14::ref(t);
  EXPECT_THROW(f(), int);
}

TEST(FunctionalNoexcept, ReferenceWrapperNoexcept)
{
  int x = 1;
  int y = 2;
  cxx14::reference_wrapper<int> rw(x);
  cxx14::reference_wrapper<int> rwy(y);
  const cxx14::reference_wrapper<int>& crw = rw;
  Nullary n;
  cxx14::reference_wrapper<Nullary> rwn(n);
  Thrower t;
  cxx14::reference_wrapper<Thrower> rwt(t);

EXPECT_TRUE(&rw.get() == &x);
  EXPECT_TRUE(static_cast<int&>(rw) == x);
  rwy = rw;
  EXPECT_TRUE(&rwy.get() == &x);
  EXPECT_EQ(7, rwn());
  EXPECT_THROW(rwt(), int);
}

TEST(FunctionalNoexcept, MemFnNoexcept)
{
  C c(5);

typedef decltype(cxx14::mem_fn(&C::f)) mem_fn_const;
  typedef decltype(cxx14::mem_fn(&C::data)) mem_fn_data;
  typedef cxx14::_Mem_fn<int (C::*)()> mem_fn_mut;
mem_fn_const mf = cxx14::mem_fn(&C::f);
EXPECT_EQ(5, mf(c));
  EXPECT_EQ(5, cxx14::mem_fn(&C::data)(c));
  EXPECT_THROW(cxx14::mem_fn(&C::boom)(c), int);
}

TEST(FunctionalNoexcept, HashRuntimeSemantics)
{
  int x = 1;
  int* p = &x;
  int* same_p = p;
  const void* cp = &x;
  const void* same_cp = cp;

  const ::std::string s("hello");
  const ::std::string same_s("hello");
  const ::std::wstring ws(L"hello");
  const ::std::wstring same_ws(L"hello");
  const cxx14::hash< ::std::string> string_hash;
  const cxx14::hash< ::std::wstring> wide_hash;
  EXPECT_EQ(string_hash(s), string_hash(same_s));
  EXPECT_EQ(wide_hash(ws), wide_hash(same_ws));

  int left = 42;
  int right = 42;
  EXPECT_EQ(cxx14::hash<int>()(left), cxx14::hash<int>()(right));
  long long long_left = 42LL;
  long long long_right = 42LL;
  EXPECT_EQ(cxx14::hash<long long>()(long_left),
            cxx14::hash<long long>()(long_right));
  unsigned long long ulong_left = 42ULL;
  unsigned long long ulong_right = 42ULL;
  EXPECT_EQ(cxx14::hash<unsigned long long>()(ulong_left),
            cxx14::hash<unsigned long long>()(ulong_right));
  E enum_left = E0;
  E enum_right = E0;
  EXPECT_EQ(cxx14::hash<E>()(enum_left), cxx14::hash<E>()(enum_right));
  float float_left = 1.0f;
  float float_right = 1.0f;
  EXPECT_EQ(cxx14::hash<float>()(float_left),
            cxx14::hash<float>()(float_right));
  EXPECT_EQ(cxx14::hash<int*>()(p), cxx14::hash<int*>()(same_p));
  EXPECT_EQ(cxx14::hash<const void*>()(cp),
            cxx14::hash<const void*>()(same_cp));
}

TEST(FunctionalNoexcept, FunctionObjectsNoexceptControls)
{
Boom b1;
  Boom b2;
EXPECT_THROW(cxx14::less<void>()(b1, b2), int);
}

TEST(FunctionalNoexcept, ThrowingCallablesPropagate)
{
  Thrower t;
  C c(5);

  nullary_function f = t;
  EXPECT_THROW(f(), int);

  EXPECT_THROW(cxx14::invoke(t), int);

  cxx14::reference_wrapper<Thrower> rw(t);
  EXPECT_THROW(rw(), int);

  EXPECT_THROW(cxx14::mem_fn(&C::boom)(c), int);

  EXPECT_THROW(cxx14::bind(&Thrower::operator(), Thrower())(), int);

  Boom b1;
  Boom b2;
  EXPECT_THROW(cxx14::less<void>()(b1, b2), int);
}
