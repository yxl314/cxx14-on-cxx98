// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>

namespace
{

void set_to(int *__p, int __v) { *__p = __v; }

int free_set(int *__p, int __v)
{
  *__p = __v;
  return __v * 2;
}

int g_free_called = 0;
void free_inc() { ++g_free_called; }

struct Functor
{
  int *out;
  explicit Functor(int *__p) : out(__p) { }
  void operator()() const { *out = 7; }
};

struct C
{
  int value;
  int data;
  C() : value(0), data(42) { }
  void mark() { value = 1; }
  void add(int __n) { value += __n; }
  int read() const { return value; }
};

struct MoveOnlyFunctor
{
  int value;
  int *sink;

  MoveOnlyFunctor(int __v, int *__s) : value(__v), sink(__s) { }

  MoveOnlyFunctor(const cxx14::tag<MoveOnlyFunctor> &__t)
    : value(__t.get().value), sink(__t.get().sink)
  { }

  int operator()()
  {
    *sink = value;
    return value;
  }

private:
  MoveOnlyFunctor(const MoveOnlyFunctor &);
  MoveOnlyFunctor &operator=(const MoveOnlyFunctor &);
};

struct MoveOnlySum
{
  int *sink;

  explicit MoveOnlySum(int *__s) : sink(__s) { }

  MoveOnlySum(const cxx14::tag<MoveOnlySum> &__t) : sink(__t.get().sink) { }

  void operator()(int __a) { *sink = __a; }
  void operator()(int __a, int __b) { *sink = __a + __b; }
  void operator()(int __a, int __b, int __c) { *sink = __a + __b + __c; }
  void operator()(int __a, int __b, int __c, int __d)
  { *sink = __a + __b + __c + __d; }
  void operator()(int __a, int __b, int __c, int __d, int __e)
  { *sink = __a + __b + __c + __d + __e; }
  void operator()(int __a, int __b, int __c, int __d, int __e, int __f)
  { *sink = __a + __b + __c + __d + __e + __f; }
  void operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                  int __g)
  { *sink = __a + __b + __c + __d + __e + __f + __g; }
  void operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                  int __g, int __h)
  { *sink = __a + __b + __c + __d + __e + __f + __g + __h; }

private:
  MoveOnlySum(const MoveOnlySum &);
  MoveOnlySum &operator=(const MoveOnlySum &);
};

struct IntResult0
{
  int *sink;
  explicit IntResult0(int *__p) : sink(__p) { }
  int operator()() const { return ++*sink; }
};

struct IntResult1
{
  int *sink;
  explicit IntResult1(int *__p) : sink(__p) { }
  int operator()(int __a) const { return *sink += __a; }
};

struct IntResult2
{
  int *sink;
  explicit IntResult2(int *__p) : sink(__p) { }
  int operator()(int __a, int __b) const { return *sink += __a + __b; }
};

struct IntResult3
{
  int *sink;
  explicit IntResult3(int *__p) : sink(__p) { }
  int operator()(int __a, int __b, int __c) const
  { return *sink += __a + __b + __c; }
};

struct IntResult7
{
  int *sink;
  explicit IntResult7(int *__p) : sink(__p) { }
  int operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                 int __g) const
  { return *sink += __a + __b + __c + __d + __e + __f + __g; }
};

}

TEST(ThreadInvoke, FreeFunctionPointerForms)
{
  int x = 0;
  cxx14::thread t(set_to, &x, 5);
  t.join();
  EXPECT_EQ(5, x);

  g_free_called = 0;
  cxx14::thread t2(free_inc);
  t2.join();
  EXPECT_EQ(1, g_free_called);
}

TEST(ThreadInvoke, FunctorForm)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(f);
  t.join();
  EXPECT_EQ(7, x);
}

TEST(ThreadInvoke, ReferenceWrapperForm)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(cxx14::ref(f));
  t.join();
  EXPECT_EQ(7, x);
}

TEST(ThreadInvoke, BindResultForm)
{
  C c;
  cxx14::thread t(cxx14::bind(&C::add, &c, 5));
  t.join();
  EXPECT_EQ(5, c.value);

  C c2;
  cxx14::thread t2(cxx14::bind(&C::add, &c2, cxx14::placeholders::_1), 11);
  t2.join();
  EXPECT_EQ(11, c2.value);
}

TEST(ThreadInvoke, MemberFunctionPointerForms)
{
  C c;
  cxx14::thread t(&C::mark, &c);
  t.join();
  EXPECT_EQ(1, c.value);

  C c2;
  cxx14::thread t2(&C::add, &c2, 3);
  t2.join();
  EXPECT_EQ(3, c2.value);

  C c3;
  cxx14::thread t3(&C::add, cxx14::ref(c3), 4);
  t3.join();
  EXPECT_EQ(4, c3.value);
}

TEST(ThreadInvoke, MemberDataPointerForms)
{
  C c;
  cxx14::thread t(&C::data, &c);
  t.join();
  EXPECT_EQ(42, c.data);

  C c2;
  cxx14::thread t2(&C::data, cxx14::ref(c2));
  t2.join();
  EXPECT_EQ(42, c2.data);
}

TEST(ThreadInvoke, MoveOnlyCallableZeroArg)
{
  int sink = 0;
  MoveOnlyFunctor fn(7, &sink);
  cxx14::thread t(cxx14::move(fn));
  t.join();
  EXPECT_EQ(7, sink);
}

TEST(ThreadInvoke, MoveOnlyCallableWithOneToEightArgs)
{
  int sink = 0;

  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1);
    t.join();
    EXPECT_EQ(1, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2);
    t.join();
    EXPECT_EQ(3, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3);
    t.join();
    EXPECT_EQ(6, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4);
    t.join();
    EXPECT_EQ(10, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5);
    t.join();
    EXPECT_EQ(15, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6);
    t.join();
    EXPECT_EQ(21, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7);
    t.join();
    EXPECT_EQ(28, sink);
  }
  {
    MoveOnlySum fn(&sink);
    cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7, 8);
    t.join();
    EXPECT_EQ(36, sink);
  }
}

TEST(ThreadDiscardResult, NonVoidFunctorsWithoutResultType)
{
  int sink = 0;

  IntResult0 f0(&sink);
  cxx14::thread t0(f0);
  t0.join();
  EXPECT_EQ(1, sink);

  IntResult1 f1(&sink);
  cxx14::thread t1(f1, 5);
  t1.join();
  EXPECT_EQ(6, sink);

  IntResult2 f2(&sink);
  cxx14::thread t2(f2, 2, 3);
  t2.join();
  EXPECT_EQ(11, sink);

  IntResult3 f3(&sink);
  cxx14::thread t3(f3, 1, 2, 3);
  t3.join();
  EXPECT_EQ(17, sink);

  IntResult7 f7(&sink);
  cxx14::thread t7(f7, 1, 2, 3, 4, 5, 6, 7);
  t7.join();
  EXPECT_EQ(45, sink);
}

TEST(ThreadDiscardResult, NonVoidFreeFunctionPointer)
{
  int out = 0;
  cxx14::thread t(free_set, &out, 6);
  t.join();
  EXPECT_EQ(6, out);
}

TEST(ThreadDiscardResult, NonVoidMemberFunctionPointer)
{
  C c;
  cxx14::thread t(&C::read, &c);
  t.join();
  EXPECT_EQ(0, c.value);
}
