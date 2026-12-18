// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// future 单元测试（值 / T& / void 三形态）：状态有效性、get 后失效、等待族
// （wait / wait_for / wait_until）、异常传播、share、tag 移动/交换、C++98 拷贝转移
// 边界，以及 future_status / launch 的公开值语义。
//
// 契约行：docs/test-contract/concurrency.md #15 / #21 / #22 / #26。
// 等待类断言只依赖契约承诺的可观察量（无超时立即返回/就绪即 ready），不用 sleep 计时。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <stdexcept>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

// 拷贝时抛异常的结果类型：set_value 拷贝失败保持状态未就绪。
struct ThrowOnCopy
{
  int v;
  ThrowOnCopy() : v(0) { }
  explicit ThrowOnCopy(int __x) : v(__x) { }
  ThrowOnCopy(const ThrowOnCopy &) { throw 99; }
};

// 在另一个线程中把 promise 置为就绪（由调用方闩锁放行）。
struct SetIntLater
{
  cxx14::promise<int> *p;
  int value;
  cxx14_test::Latch *go;
  void operator()() const
  {
    go->wait();
    p->set_value(value);
  }
};

} // namespace

// CONTRACT: concurrency:15
// 值形态：get 得到 set_value 的值，get 后 future 失效。
TEST(Future, ValueRoundTripAndInvalidAfterGet)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value(42);
  f.wait();
  EXPECT_EQ(42, f.get());
  EXPECT_FALSE(f.valid());
}

// CONTRACT: concurrency:15
// 默认构造的 future：无效；get/wait/wait_for/wait_until 抛 future_error(no_state)。
TEST(Future, DefaultConstructedOperationsThrowNoState)
{
  cxx14::future<int> f;
  EXPECT_FALSE(f.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  EXPECT_THROW(f.get(), cxx14::future_error);
  EXPECT_THROW(f.wait_for(cxx14::chrono::milliseconds(1)),
               cxx14::future_error);
  EXPECT_THROW(f.wait_until(cxx14::chrono::steady_clock::now()),
               cxx14::future_error);
  try
    {
      f.get();
      FAIL() << "无共享状态时 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

// CONTRACT: concurrency:15
// 第二次 get：抛 future_error(no_state)（get 已释放共享状态）。
TEST(Future, SecondGetThrowsNoState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  EXPECT_EQ(1, f.get());
  try
    {
      f.get();
      FAIL() << "第二次 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

// CONTRACT: concurrency:15
// CONTRACT: concurrency:21
// wait_for：未就绪返回 timeout；就绪后返回 ready。
TEST(Future, WaitForStatusTimeoutThenReady)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));
  p.set_value(7);
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(7, f.get());
}

// CONTRACT: concurrency:15
// wait_until 按传入 Clock：过去时刻 timeout；就绪后 ready（steady/system 两种时钟）。
TEST(Future, WaitUntilStatusTimeoutThenReady)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_until(cxx14::chrono::system_clock::now()));
  p.set_value(8);
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_EQ(8, f.get());
}

// 等待期间由其它线程置为就绪：投递方先等闩锁、再做局部自旋放宽窗口，然后 set_value。
struct CompleteLater
{
  cxx14::promise<int> *p;
  cxx14_test::Latch *go;
  void operator()() const
  {
    go->wait();
    for (volatile int i = 0; i < 30000; ++i) { }   // 本地延时，无共享状态
    p->set_value(7);
  }
};

// CONTRACT: concurrency:15
// wait_for / wait_until 在等待期间被置为就绪：返回 ready（而非 timeout）。
TEST(Future, WaitCompletesWhileWaiting)
{
  for (int round = 0; round < 200; ++round)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14_test::Latch go;
      CompleteLater setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      EXPECT_EQ(cxx14::future_status::ready,
                f.wait_for(cxx14::chrono::seconds(30)));
      EXPECT_EQ(7, f.get());
      t.join();
    }
  for (int round = 0; round < 100; ++round)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14_test::Latch go;
      CompleteLater setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      EXPECT_EQ(cxx14::future_status::ready,
                f.wait_until(cxx14::chrono::steady_clock::now()
                             + cxx14::chrono::seconds(30)));
      EXPECT_EQ(7, f.get());
      t.join();
    }
}

// CONTRACT: concurrency:15
// wait：阻塞到另一线程置为就绪（闩锁放行后 wait 才返回，get 得到值）。
TEST(Future, WaitReturnsAfterAnotherThreadSetsValue)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14_test::Latch go;
  SetIntLater setter = { &p, 11, &go };
  cxx14::thread t(setter);
  go.set();
  f.wait();
  EXPECT_EQ(11, f.get());
  t.join();
}

// CONTRACT: concurrency:15
// 异常传播：promise::set_exception 保存的异常由 future::get 原类型重抛。
TEST(Future, GetRethrowsStoredException)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  try
    {
      throw std::runtime_error("boom");
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  EXPECT_THROW(f.get(), std::runtime_error);
  EXPECT_FALSE(f.valid());
}

// CONTRACT: concurrency:15
// 引用形态 future<T&>：get 返回引用，指向 set_value 传入的对象。
TEST(Future, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  int value = 5;
  p.set_value(value);
  int &got = f.get();
  EXPECT_EQ(&value, &got);
  EXPECT_FALSE(f.valid());
}

// CONTRACT: concurrency:15
// void 形态：set_value()/get()/valid 语义。
TEST(Future, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value();
  f.get();
  EXPECT_FALSE(f.valid());
}

// CONTRACT: concurrency:15
// share()：future 转为 shared_future，源 future 失效，shared_future 可多次 get。
TEST(Future, ShareTransfersState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf = f.share();
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(sf.valid());
  p.set_value(5);
  EXPECT_EQ(5, sf.get());
  EXPECT_EQ(5, sf.get());
}

// CONTRACT: concurrency:15
// CONTRACT: concurrency:26
// CONTRACT: concurrency:30
// tag 移动构造 / 移动赋值 / 成员 swap / 自由 swap。
TEST(Future, TagMoveSwapForms)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> f2(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());

  cxx14::future<int> f3;
  f3 = cxx14::move(f2);
  EXPECT_FALSE(f2.valid());
  EXPECT_TRUE(f3.valid());

  p.set_value(9);
  EXPECT_EQ(9, f3.get());

  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> a = p1.get_future();
  cxx14::future<int> b = p2.get_future();
  a.swap(b);
  cxx14::swap(a, b);        // 自由 swap：交换回来
  p1.set_value(11);
  p2.set_value(22);
  EXPECT_EQ(11, a.get());
  EXPECT_EQ(22, b.get());
}

// CONTRACT: concurrency:15
// 1.1.3：future 的**所有对象拷贝路径**与 std 对齐为 move-only —— 拷贝构造
// （此前 auto_ptr 风格公开转移，B 类边界）与拷贝赋值均为 private 未定义封印；
// C++98 return-by-value / prvalue 初始化经 `_Future_ref` 载体完成，用户侧转移
// 只保留 `cxx14::move(f)` 的 tag 载体构造/赋值。
TEST(Future, CopyTransfersStateForCxx98Return)
{
  // return-by-value / prvalue 初始化：载体构造可用（不需要可访问拷贝构造）。
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());

  // 左值拷贝（含 auto_ptr 风格）在编译期被拒绝（与 std `= delete` 同向）。
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<cxx14::future<int>,
                                   cxx14::future<int> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<
                           cxx14::future<int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<
                           cxx14::future<int> >::value));

  // 转移语义由 tag 载体提供（C++11 future 移动构造/赋值等价物）。
  cxx14::future<int> g(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(19);
  EXPECT_EQ(19, g.get());

  cxx14::promise<int> p2;
  cxx14::future<int> f2 = p2.get_future();
  cxx14::future<int> g2;
  g2 = cxx14::move(f2);
  EXPECT_FALSE(f2.valid());
  EXPECT_TRUE(g2.valid());
  p2.set_value(23);
  EXPECT_EQ(23, g2.get());
}

// CONTRACT: concurrency:15
// 结果对象拷贝抛异常：set_value 原样传播异常，状态保持未就绪；
// promise 析构后 future::get 抛 broken_promise（与 std 一致）。
TEST(Future, ThrowingResultCopyKeepsStateUnready)
{
  cxx14::future<ThrowOnCopy> f;
  {
    cxx14::promise<ThrowOnCopy> p;
    cxx14::future<ThrowOnCopy> temp = p.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
    ThrowOnCopy value(5);
    EXPECT_THROW(p.set_value(value), int);
  }
  try
    {
      f.get();
      FAIL() << "状态未就绪且 promise 已析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

// CONTRACT: concurrency:21
// future_status：ready/timeout/deferred 三个互不相同的值。
TEST(FutureStatus, EnumeratorsDistinct)
{
  const cxx14::future_status ready = cxx14::future_status::ready;
  const cxx14::future_status timeout = cxx14::future_status::timeout;
  const cxx14::future_status deferred = cxx14::future_status::deferred;
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(timeout));
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(deferred));
  EXPECT_NE(static_cast<int>(timeout), static_cast<int>(deferred));
}

// CONTRACT: concurrency:22
// launch：async/deferred 可按位组合；组合值区别于两个单值。
TEST(LaunchPolicy, BitwiseComposition)
{
  const cxx14::launch both = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::async));
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::deferred));

  const cxx14::launch a = cxx14::launch::async;
  const cxx14::launch d = cxx14::launch::deferred;
  EXPECT_EQ(0, static_cast<int>(a & d));
  EXPECT_EQ(static_cast<int>(a), static_cast<int>(a & a));
  EXPECT_EQ(0, static_cast<int>(a ^ a));
  EXPECT_EQ(static_cast<int>(both), static_cast<int>(a | d));
}

// CONTRACT: concurrency:21（runtime.csv `concurrency-enum模拟` 23 行；契约
// #13/#20/#21/#22 模拟机制）—— C++14 的 enum class 在 C++98 用
// `struct X { enum _enum {...}; X(_enum); operator _enum(); }` 模拟：
// `X::enumerator` 的静态类型是 `X::_enum`（可隐式转 int），`X` 本身是 struct
// （不是枚举类型、无 scoped enum 的强类型约束）。该可观察边界在此锁定，
// 防止把模拟冒充为真 enum class。
TEST(FutureStatus, ScopedEnumSimulationBoundary)
{
  // 枚举值：future_status { ready=0, timeout=1, deferred=2 }
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status::ready));
  EXPECT_EQ(1, static_cast<int>(cxx14::future_status::timeout));
  EXPECT_EQ(2, static_cast<int>(cxx14::future_status::deferred));

  // launch { async=1, deferred=2, any=3 }（按位组合的位模式与 std 一致）
  EXPECT_EQ(1, static_cast<int>(cxx14::launch::async));
  EXPECT_EQ(2, static_cast<int>(cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::any));

  // 模拟类型可隐式接收 `_enum`（保住 `X::enumerator` 拼写）：
  cxx14::future_status status = cxx14::future_status::timeout;
  cxx14::launch policy = cxx14::launch::deferred;
  EXPECT_EQ(1, static_cast<int>(status));
  EXPECT_EQ(2, static_cast<int>(policy));

  // 边界：模拟进行位运算时须显式转 _enum（operator| 由库提供，语义等价）。
  const cxx14::launch combined =
      cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(combined));
}
