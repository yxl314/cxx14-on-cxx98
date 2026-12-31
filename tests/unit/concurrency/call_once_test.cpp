// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>


#include "unit/concurrency/support_concurrency.hpp"

namespace
{

struct AddInto
{
  int *out;
  explicit AddInto(int *__p) : out(__p) { }
  void operator()() const { *out = 0; }
  void operator()(int __a1) const { *out = __a1; }
  void operator()(int __a1, int __a2) const { *out = __a1 + __a2; }
  void operator()(int __a1, int __a2, int __a3) const
  { *out = __a1 + __a2 + __a3; }
  void operator()(int __a1, int __a2, int __a3, int __a4) const
  { *out = __a1 + __a2 + __a3 + __a4; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6; }
  void operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                  int __a6, int __a7) const
  { *out = __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7; }
};

struct Increment
{
  int *calls;
  void operator()() const { ++*calls; }
};

struct ThrowOnceBody
{
  int *attempts;
  int *successes;

  void operator()() const
  {
    ++*attempts;
    if (*attempts == 1)
      throw 7;
    ++*successes;
  }
};

struct OnceCaller
{
  cxx14::once_flag *flag;
  Increment *body;
  cxx14_test::Latch *start;

  void operator()() const
  {
    start->wait();
    cxx14::call_once(*flag, *body);
  }
};

struct BlockingOnceBody
{
  int *calls;
  cxx14_test::Latch *entered;
  cxx14_test::Latch *release;

  void operator()() const
  {
    ++*calls;
    entered->set();
    release->wait();
  }
};

struct BlockingOnceCaller
{
  cxx14::once_flag *flag;
  BlockingOnceBody *body;
  cxx14_test::Latch *start;

  void operator()() const
  {
    start->wait();
    cxx14::call_once(*flag, *body);
  }
};

struct Counter
{
  int value;
  int data;

  Counter() : value(0), data(7) { }

  void bump() { ++value; }
  void add(int __n) { value += __n; }
  int read() const { return value; }
};

struct BumpCaller
{
  cxx14::once_flag *flag;
  Counter *counter;
  cxx14_test::Latch *start;

  void operator()() const
  {
    start->wait();
    cxx14::call_once(*flag, &Counter::bump, counter);
  }
};

}

TEST(CallOnce, SingleThreadRunsExactlyOnce)
{
  cxx14::once_flag flag;
  int calls = 0;
  Increment body = { &calls };
  cxx14::call_once(flag, body);
  EXPECT_EQ(1, calls);
  cxx14::call_once(flag, body);
  cxx14::call_once(flag, body);
  EXPECT_EQ(1, calls);
}

TEST(CallOnce, AcceptsZeroToSevenLvalueArguments)
{
  int out = -1;
  AddInto add(&out);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  cxx14::once_flag f0;
  cxx14::call_once(f0, add);
  EXPECT_EQ(0, out);

  cxx14::once_flag f1;
  cxx14::call_once(f1, add, a1);
  EXPECT_EQ(1, out);

  cxx14::once_flag f2;
  cxx14::call_once(f2, add, a1, a2);
  EXPECT_EQ(3, out);

  cxx14::once_flag f3;
  cxx14::call_once(f3, add, a1, a2, a3);
  EXPECT_EQ(6, out);

  cxx14::once_flag f4;
  cxx14::call_once(f4, add, a1, a2, a3, a4);
  EXPECT_EQ(10, out);

  cxx14::once_flag f5;
  cxx14::call_once(f5, add, a1, a2, a3, a4, a5);
  EXPECT_EQ(15, out);

  cxx14::once_flag f6;
  cxx14::call_once(f6, add, a1, a2, a3, a4, a5, a6);
  EXPECT_EQ(21, out);

  cxx14::once_flag f7;
  cxx14::call_once(f7, add, a1, a2, a3, a4, a5, a6, a7);
  EXPECT_EQ(28, out);
}

TEST(CallOnce, AcceptsRvalueArguments)
{
  int out = -1;
  AddInto add(&out);

  cxx14::once_flag f1;
  cxx14::call_once(f1, add, 1);
  EXPECT_EQ(1, out);

  cxx14::once_flag f2;
  cxx14::call_once(f2, add, 2, 3);
  EXPECT_EQ(5, out);

  cxx14::once_flag f3;
  cxx14::call_once(f3, add, 1, 2, 3);
  EXPECT_EQ(6, out);

  cxx14::once_flag f4;
  cxx14::call_once(f4, add, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, out);
}

TEST(CallOnce, ExceptionRollsBackAndAllowsRetry)
{
  cxx14::once_flag flag;
  int attempts = 0;
  int successes = 0;
  ThrowOnceBody body = { &attempts, &successes };

  EXPECT_THROW(cxx14::call_once(flag, body), int);
  EXPECT_EQ(1, attempts);
  EXPECT_EQ(0, successes);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, attempts);
  EXPECT_EQ(1, successes);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, attempts);
}

TEST(CallOnce, ConcurrentCallsRunExactlyOnce)
{
  cxx14::once_flag flag;
  int calls = 0;
  Increment body = { &calls };
  cxx14_test::Latch start;
  OnceCaller caller = { &flag, &body, &start };

  cxx14::thread t1(caller);
  cxx14::thread t2(caller);
  cxx14::thread t3(caller);
  cxx14::thread t4(caller);
  start.set();
  t1.join();
  t2.join();
  t3.join();
  t4.join();
  EXPECT_EQ(1, calls);
}

TEST(CallOnce, ConcurrentWaitersStillRunOnce)
{
  for (int round = 0; round < 20; ++round)
    {
      cxx14::once_flag round_flag;
      int round_calls = 0;
      cxx14_test::Latch round_started;
      cxx14_test::Latch entered;
      cxx14_test::Latch finish;
      BlockingOnceBody round_body;
      round_body.calls = &round_calls;
      round_body.entered = &entered;
      round_body.release = &finish;
      BlockingOnceCaller round_caller;
      round_caller.flag = &round_flag;
      round_caller.body = &round_body;
      round_caller.start = &round_started;

      cxx14::thread runner(round_caller);
      round_started.set();
      entered.wait();
      cxx14::thread waiter(round_caller);
      round_started.set();
      for (int spin = 0; spin < 3000; ++spin)
        cxx14::this_thread::yield();
      finish.set();
      runner.join();
      waiter.join();
      EXPECT_EQ(1, round_calls);
    }
}

TEST(CallOnceInvoke, MemberFunctionPointerForms)
{
  Counter c;
  cxx14::once_flag f1;
  cxx14::call_once(f1, &Counter::bump, &c);
  EXPECT_EQ(1, c.value);
  cxx14::call_once(f1, &Counter::bump, &c);
  EXPECT_EQ(1, c.value);

  cxx14::once_flag f2;
  cxx14::call_once(f2, &Counter::add, &c, 5);
  EXPECT_EQ(6, c.value);
}

TEST(CallOnceInvoke, MemberFunctionPointerWithObjectReference)
{
  Counter c;
  cxx14::once_flag f1;
  cxx14::call_once(f1, &Counter::bump, c);
  EXPECT_EQ(1, c.value);

  cxx14::once_flag f2;
  cxx14::call_once(f2, &Counter::read, c);
  EXPECT_EQ(1, c.value);
}

TEST(CallOnceInvoke, MemberDataPointerForm)
{
  Counter c;
  cxx14::once_flag flag;
  cxx14::call_once(flag, &Counter::data, &c);
  EXPECT_EQ(7, c.data);
}

TEST(CallOnceInvoke, ConcurrentMemberPointerCallsOnce)
{
  Counter c;
  cxx14::once_flag flag;
  cxx14_test::Latch start;

  BumpCaller caller = { &flag, &c, &start };

  cxx14::thread t1(caller);
  cxx14::thread t2(caller);
  cxx14::thread t3(caller);
  start.set();
  t1.join();
  t2.join();
  t3.join();
  EXPECT_EQ(1, c.value);
}

namespace
{

struct F1Stateful
{
  int calls;
  int *external;

  F1Stateful() : calls(0), external(0) { }
  explicit F1Stateful(int *__e) : calls(0), external(__e) { }

  void operator()()
  {
    ++calls;
    if (external)
      ++*external;
  }
};

struct F1ThrowBody
{
  int *calls;
  int *fail_left;

  F1ThrowBody(int *__c, int *__f) : calls(__c), fail_left(__f) { }

  void operator()()
  {
    ++*calls;
    if (*fail_left > 0)
      {
	--*fail_left;
	throw 1;
      }
  }
};

}

TEST(CallOnce, CallableCopiedByValueStateNotVisible)
{
  int external = 0;
  F1Stateful body(&external);
  cxx14::once_flag flag;

  cxx14::call_once(flag, body);
  EXPECT_EQ(1, external);
  EXPECT_EQ(0, body.calls);

  cxx14::call_once(flag, body);
  EXPECT_EQ(1, external);
  EXPECT_EQ(0, body.calls);
}

TEST(CallOnce, RefWrappedCallableStateVisible)
{
  F1Stateful body;
  cxx14::once_flag flag;

  cxx14::call_once(flag, cxx14::ref(body));
  EXPECT_EQ(1, body.calls);

  cxx14::call_once(flag, cxx14::ref(body));
  EXPECT_EQ(1, body.calls);
}

TEST(CallOnce, ExceptionLeavesFlagUnsetAndRetrySucceeds)
{
  int calls = 0;
  int fail_left = 1;
  F1ThrowBody body(&calls, &fail_left);
  cxx14::once_flag flag;

  EXPECT_THROW(cxx14::call_once(flag, body), int);
  EXPECT_EQ(1, calls);
  EXPECT_EQ(0, fail_left);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, calls);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, calls);
}
