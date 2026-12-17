// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// once_flag / call_once 单元测试：单线程只执行一次、0~7 元实参（左值/右值重载）、
// 异常回滚后可重试、并发只执行一次、INVOKE 语义（成员函数/成员数据指针）。
//
// 契约行：docs/test-contract/concurrency.md #10。
// 并发握手一律 mutex + condition_variable（Latch/Barrier），无 sleep 计时；
// 断言只依赖 call_once 的执行次数不变量，不依赖线程调度顺序。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <stdexcept>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

// 累计求和到 *out 的可调用体（0~7 元）。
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

// 异常回滚场景：首次执行抛异常，之后正常。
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

// 并发调用者：先在起跑闩锁同步，再调用 call_once。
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

// 阻塞执行体 + 使等待者进入 call_once 等待分支（仅影响覆盖率，不影响断言）。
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

// 并发调用成员函数指针的线程体。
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

} // namespace

// CONTRACT: concurrency:10
// 单线程多次调用：只执行一次。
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

// CONTRACT: concurrency:10
// 0~7 元实参的左值实参重载（非 const 引用形参优先，保持引用语义）。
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

// CONTRACT: concurrency:10
// 右值/字面量实参（const 引用重载）：C++14 完美转发下的合法调用形态。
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

// CONTRACT: concurrency:10
// 异常回滚：抛异常的那次不标记完成，异常传播给调用者，后续调用可重试成功。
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

  // 成功之后不再执行。
  cxx14::call_once(flag, body);
  EXPECT_EQ(2, attempts);
}

// CONTRACT: concurrency:10
// 并发调用：任意执行顺序下可观察的执行次数恒为 1。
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

// CONTRACT: concurrency:10
// 并发等待分支：一个调用者执行中、其余调用者等待；唤醒后仍只执行一次。
// 断言（执行次数）与调度无关；收尾的 yield 只用于让等待者尽可能进入等待态。
TEST(CallOnce, ConcurrentWaitersStillRunOnce)
{
  // 执行中 + 等待者：主线程观察 entered 后启动等待者，再放行执行体。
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
      entered.wait();            // 执行体已进入：once 状态为“执行中”
      cxx14::thread waiter(round_caller);
      round_started.set();       // 等待者放行：它只能等待或看到已完成
      // 让等待者有时间进入条件变量等待（不参与任何断言）。
      for (int spin = 0; spin < 3000; ++spin)
        cxx14::this_thread::yield();
      finish.set();
      runner.join();
      waiter.join();
      EXPECT_EQ(1, round_calls);
    }
}

// CONTRACT: concurrency:10
// INVOKE 语义：成员函数指针 + 对象指针（含带实参形态）。
TEST(CallOnceInvoke, MemberFunctionPointerForms)
{
  Counter c;
  cxx14::once_flag f1;
  cxx14::call_once(f1, &Counter::bump, &c);
  EXPECT_EQ(1, c.value);
  cxx14::call_once(f1, &Counter::bump, &c);   // 已执行，不再调用
  EXPECT_EQ(1, c.value);

  cxx14::once_flag f2;
  cxx14::call_once(f2, &Counter::add, &c, 5);
  EXPECT_EQ(6, c.value);
}

// CONTRACT: concurrency:10
// INVOKE 语义：成员函数指针 + 对象引用 / const 成员函数。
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

// CONTRACT: concurrency:10
// INVOKE 语义：成员数据指针（读取成员值），经 call_once 调用不非法。
TEST(CallOnceInvoke, MemberDataPointerForm)
{
  Counter c;
  cxx14::once_flag flag;
  cxx14::call_once(flag, &Counter::data, &c);
  EXPECT_EQ(7, c.data);
}

// CONTRACT: concurrency:10
// INVOKE 语义：同一 flag 上的成员指针调用在并发下仍只执行一次。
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

// Hunt-R2 F1：按值拷贝语义的可观测体——内部计数 + 可选外部副作用指针。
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

// Hunt-R2 F1：异常路径——抛异常次数由外部指针控制（拷贝间共享）。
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
	throw std::runtime_error("call_once f1 throw");
      }
  }
};

} // namespace

// CONTRACT: concurrency:10（Hunt-R2 F1 B 边界锁定）
// call_once 的 callable 按值拷贝：左值 callable 的内部状态修改对调用方不可见；
// 副作用只能通过外部指针/引用观察到（证明拷贝确实被调用了一次）。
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

// CONTRACT: concurrency:10（Hunt-R2 F1 B 边界 workaround）
// 需要左值状态可见时用 cxx14::ref 包装：reference_wrapper 按值拷贝但调用作用于原对象。
TEST(CallOnce, RefWrappedCallableStateVisible)
{
  F1Stateful body;
  cxx14::once_flag flag;

  cxx14::call_once(flag, cxx14::ref(body));
  EXPECT_EQ(1, body.calls);

  cxx14::call_once(flag, cxx14::ref(body));
  EXPECT_EQ(1, body.calls);
}

// CONTRACT: concurrency:10（Hunt-R2 F1 异常路径锁定）
// 抛异常后 once_flag 保持未完成状态：同一 flag 可重试，成功后不再执行。
TEST(CallOnce, ExceptionLeavesFlagUnsetAndRetrySucceeds)
{
  int calls = 0;
  int fail_left = 1;
  F1ThrowBody body(&calls, &fail_left);
  cxx14::once_flag flag;

  EXPECT_THROW(cxx14::call_once(flag, body), std::runtime_error);
  EXPECT_EQ(1, calls);
  EXPECT_EQ(0, fail_left);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, calls);

  cxx14::call_once(flag, body);
  EXPECT_EQ(2, calls);
}
