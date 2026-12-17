// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// thread 可调用体 INVOKE 全形态测试：函数指针、函数对象、bind 结果、
// reference_wrapper、成员函数指针（PMF）、成员数据指针（PMD）、move-only 可调用体
// （tag 载体，0~8 元）以及“丢弃返回值、不要求 result_type”语义。
//
// 契约行：docs/test-contract/concurrency.md #1。
// 所有副作用在 join 之后断言（join 建立 happens-before，无数据竞争）。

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
  return __v * 2;   // 非 void：thread 只丢弃返回值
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

// move-only 可调用体：仅提供 tag 移动构造（拷贝私有）。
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

// move-only 可调用体（1~8 元）：tag 构造就地移入线程存储，实参按值转发。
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

// 非 void 返回、**不提供 result_type** 的普通函数对象（0~7 元）。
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

} // namespace

// CONTRACT: concurrency:1
// 自由函数指针形态（0 元 / 带实参）。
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

// CONTRACT: concurrency:1
// 函数对象形态（按值拷贝进线程状态）。
TEST(ThreadInvoke, FunctorForm)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(f);
  t.join();
  EXPECT_EQ(7, x);
}

// CONTRACT: concurrency:1
// reference_wrapper 形态：保留引用语义（不拷贝被包装对象）。
TEST(ThreadInvoke, ReferenceWrapperForm)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(cxx14::ref(f));
  t.join();
  EXPECT_EQ(7, x);
}

// CONTRACT: concurrency:1
// bind 结果形态（含 placeholders 实参）。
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

// CONTRACT: concurrency:1
// 成员函数指针形态：对象指针 / 对象引用（reference_wrapper）/ 带实参。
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

// CONTRACT: concurrency:1
// 成员数据指针形态（INVOKE(PMD, obj) 的结果被 thread 丢弃，只读取不修改）。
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

// CONTRACT: concurrency:1
// move-only 可调用体（0 元）：tag 载体就地移动进线程存储，不经过拷贝。
TEST(ThreadInvoke, MoveOnlyCallableZeroArg)
{
  int sink = 0;
  MoveOnlyFunctor fn(7, &sink);
  cxx14::thread t(cxx14::move(fn));
  t.join();
  EXPECT_EQ(7, sink);
}

// CONTRACT: concurrency:1
// move-only 可调用体（1~8 元 tag 构造）：实参按值保存并转发。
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

// CONTRACT: concurrency:1
// 丢弃返回值：非 void 且无 result_type 的函数对象各元数都可直接构造执行。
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

// CONTRACT: concurrency:1
// 丢弃返回值：非 void 自由函数指针形态。
TEST(ThreadDiscardResult, NonVoidFreeFunctionPointer)
{
  int out = 0;
  cxx14::thread t(free_set, &out, 6);
  t.join();
  EXPECT_EQ(6, out);
}

// CONTRACT: concurrency:1
// 丢弃返回值：非 void 成员函数指针形态。
TEST(ThreadDiscardResult, NonVoidMemberFunctionPointer)
{
  C c;
  cxx14::thread t(&C::read, &c);
  t.join();
  EXPECT_EQ(0, c.value);
}
