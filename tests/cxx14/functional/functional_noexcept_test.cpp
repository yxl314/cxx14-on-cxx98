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

TEST(FunctionalNoexcept, FunctionUnconditionalNoexcept)
{
  nullary_function f;
  nullary_function g;
  const nullary_function& cf = f;

  EXPECT_TRUE(noexcept(nullary_function()));
  EXPECT_TRUE(noexcept(nullary_function(std::declval<cxx14::tag<nullary_function> >())));
  EXPECT_TRUE(noexcept(f = std::declval<cxx14::tag<nullary_function> >()));
  EXPECT_TRUE(noexcept(nullary_function(cxx14::move(f))));
  EXPECT_TRUE(noexcept(f = cxx14::move(g)));
  EXPECT_TRUE(noexcept(f.swap(g)));
  EXPECT_TRUE(noexcept(cxx14::swap(f, g)));

  EXPECT_TRUE(noexcept(static_cast<bool>(f)));
  EXPECT_TRUE(noexcept(f == 0));
  EXPECT_TRUE(noexcept(0 == f));
  EXPECT_TRUE(noexcept(f != 0));
  EXPECT_TRUE(noexcept(f == nullptr));
  EXPECT_TRUE(noexcept(nullptr == f));
  EXPECT_TRUE(noexcept(f != nullptr));

  EXPECT_TRUE(noexcept(f.target_type()));
  EXPECT_TRUE(noexcept(f.target<int (*)()>()));
  EXPECT_TRUE(noexcept(cf.target_type()));
  EXPECT_TRUE(noexcept(cf.target<int (*)()>()));

  EXPECT_TRUE(std::is_nothrow_default_constructible<nullary_function>::value);
  EXPECT_TRUE((std::is_nothrow_constructible<
               nullary_function, cxx14::tag<nullary_function> >::value));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::tag<nullary_function> >::value));
  EXPECT_TRUE(std::is_nothrow_destructible<nullary_function>::value);
  EXPECT_TRUE(std::is_nothrow_destructible<cxx14::bad_function_call>::value);
}

TEST(FunctionalNoexcept, FunctionNonNoexceptControls)
{
  nullary_function f;
  nullary_function g;
  Nullary n;

  nullary_function from_function_pointer(gfun);
  EXPECT_EQ(11, from_function_pointer());

  EXPECT_FALSE(noexcept(nullary_function(g)));
  EXPECT_FALSE(noexcept(f = g));
  EXPECT_FALSE(noexcept(nullary_function(Nullary())));
  EXPECT_FALSE(noexcept(nullary_function(cxx14::ref(n))));
  EXPECT_FALSE(noexcept(f()));
  EXPECT_FALSE(noexcept(nullary_function()()));

  EXPECT_FALSE(noexcept(nullary_function(gfun)));
  EXPECT_FALSE(noexcept(cxx14::function<int (C&)> (&C::f)));

  EXPECT_FALSE(noexcept(nullary_function(std::move(f))));
  EXPECT_FALSE(noexcept(f = std::move(g)));
}

TEST(FunctionalNoexcept, FunctionRefWrapperAssignment)
{
  ValueNullary a(3);
  ValueNullary b(9);
  MutNullary m;
  Thrower t;

  EXPECT_TRUE(noexcept(std::declval<nullary_function&>() =
                       cxx14::ref(a)));
  EXPECT_TRUE(noexcept(std::declval<nullary_function&>() =
                       cxx14::cref(a)));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<ValueNullary> >::value));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<const ValueNullary> >::value));
  EXPECT_TRUE((std::is_nothrow_assignable<
               nullary_function&, cxx14::reference_wrapper<Thrower> >::value));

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

  EXPECT_TRUE(noexcept(cxx14::ref(x)));
  EXPECT_TRUE(noexcept(cxx14::cref(x)));
  EXPECT_TRUE(noexcept(cxx14::ref(rw)));
  EXPECT_TRUE(noexcept(cxx14::cref(rw)));
  EXPECT_TRUE(noexcept(cxx14::ref(crw)));
  EXPECT_TRUE(noexcept(cxx14::cref(crw)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<int>(x)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<const int>(x)));
  EXPECT_TRUE(noexcept(cxx14::reference_wrapper<const int>(rw)));
  EXPECT_TRUE(noexcept(rw.get()));
  EXPECT_TRUE(noexcept(crw.get()));
  EXPECT_TRUE(noexcept(static_cast<int&>(rw)));
  EXPECT_TRUE(noexcept(static_cast<int&>(crw)));

  EXPECT_TRUE((std::is_nothrow_constructible<cxx14::reference_wrapper<int>,
                                             int&>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<
               cxx14::reference_wrapper<const int>,
               cxx14::reference_wrapper<int>&>::value));
  EXPECT_TRUE(std::is_nothrow_copy_constructible<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_assignable<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<
              cxx14::reference_wrapper<int> >::value);

  EXPECT_FALSE(noexcept(rwn()));
  EXPECT_FALSE(noexcept(rwt()));
  EXPECT_FALSE(noexcept(cxx14::ref(t)()));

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

  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::f)));
  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::data)));
  EXPECT_TRUE(noexcept(cxx14::mem_fn(&C::boom)));

  typedef decltype(cxx14::mem_fn(&C::f)) mem_fn_const;
  typedef decltype(cxx14::mem_fn(&C::data)) mem_fn_data;
  typedef cxx14::_Mem_fn<int (C::*)()> mem_fn_mut;
  EXPECT_TRUE((std::is_nothrow_constructible<
               mem_fn_const, int (C::*)() const>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<mem_fn_data, int C::*>::value));
  EXPECT_TRUE((std::is_nothrow_constructible<
               mem_fn_mut, int (C::*)()>::value));
  EXPECT_TRUE(std::is_nothrow_copy_constructible<mem_fn_const>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<mem_fn_const>::value);

  mem_fn_const mf = cxx14::mem_fn(&C::f);
  EXPECT_FALSE(noexcept(mf(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::f)(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::data)(c)));
  EXPECT_FALSE(noexcept(cxx14::mem_fn(&C::boom)(c)));

  EXPECT_EQ(5, mf(c));
  EXPECT_EQ(5, cxx14::mem_fn(&C::data)(c));
  EXPECT_THROW(cxx14::mem_fn(&C::boom)(c), int);
}

TEST(FunctionalNoexcept, HashNoexcept)
{
  int x = 1;
  int* p = &x;
  const void* cp = &x;

  EXPECT_TRUE(noexcept(cxx14::hash<bool>()(true)));
  EXPECT_TRUE(noexcept(cxx14::hash<char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<signed char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned char>()('a')));
  EXPECT_TRUE(noexcept(cxx14::hash<wchar_t>()(L'a')));
  EXPECT_TRUE(noexcept(cxx14::hash<short>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned short>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<int>()(1)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned int>()(1U)));
  EXPECT_TRUE(noexcept(cxx14::hash<long>()(1L)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned long>()(1UL)));
  EXPECT_TRUE(noexcept(cxx14::hash<long long>()(1LL)));
  EXPECT_TRUE(noexcept(cxx14::hash<unsigned long long>()(1ULL)));
  EXPECT_TRUE(noexcept(cxx14::hash<int*>()(p)));
  EXPECT_TRUE(noexcept(cxx14::hash<const void*>()(cp)));
  EXPECT_TRUE(noexcept(cxx14::hash<float>()(1.0f)));
  EXPECT_TRUE(noexcept(cxx14::hash<double>()(1.0)));
  EXPECT_TRUE(noexcept(cxx14::hash<long double>()(1.0L)));
  EXPECT_TRUE(noexcept(cxx14::hash<E>()(E0)));
  const ::std::string s("hello");
  const ::std::wstring ws(L"hello");
  EXPECT_TRUE(noexcept(cxx14::hash< ::std::string>()(s)));
  EXPECT_TRUE(noexcept(cxx14::hash< ::std::wstring>()(ws)));
  EXPECT_EQ(cxx14::hash< ::std::string>()(s), cxx14::hash< ::std::string>()(s));

  EXPECT_TRUE(std::is_nothrow_default_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<cxx14::hash<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<cxx14::hash<double> >::value);

  EXPECT_EQ(cxx14::hash<int>()(42), cxx14::hash<int>()(42));
  EXPECT_EQ(cxx14::hash<long long>()(42LL), cxx14::hash<long long>()(42LL));
  EXPECT_EQ(cxx14::hash<unsigned long long>()(42ULL),
            cxx14::hash<unsigned long long>()(42ULL));
  EXPECT_EQ(cxx14::hash<E>()(E0), cxx14::hash<E>()(E0));
  EXPECT_EQ(cxx14::hash<float>()(1.0f), cxx14::hash<float>()(1.0f));
  EXPECT_EQ(cxx14::hash<int*>()(p), cxx14::hash<int*>()(p));
}

TEST(FunctionalNoexcept, FunctionObjectsNoexceptControls)
{
  EXPECT_FALSE(noexcept(cxx14::less<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::greater<int>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::plus<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::minus<int>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::equal_to<int>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::less<void>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::greater<void>()(2, 1)));
  EXPECT_FALSE(noexcept(cxx14::less_equal<void>()(1, 2)));
  EXPECT_FALSE(noexcept(cxx14::equal_to<void>()(1, 2)));

  Boom b1;
  Boom b2;
  EXPECT_FALSE(noexcept(cxx14::less<void>()(b1, b2)));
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
