// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// concurrency 模块 1.1.4「explicit / safe-bool / 隐式转换 / move-only」回归测试。
//
// 覆盖：
//   1. 显式单参构造：unique_lock/lock_guard/shared_lock/thread/packaged_task/
//      future_error/thread::id 均不可隐式转换（is_convertible=0、is_constructible=1）；
//      future/promise/packaged_task 等 move-only 左值不可隐式转换；
//   2. safe-bool（unique_lock/shared_lock）：if/!/&&/||/三目/static_cast<bool>/
//      直接初始化 bool 全部可用；非 bool 目标（int/void*/double）拒绝；
//      C++98 safe-bool 近似导致 is_convertible<lock,bool> 为真（std 为 explicit
//      operator bool → false）与 `bool b = lk`、`lk == 0`、`lk1 == lk2` 可编译，
//      属已登记 B 边界（C++98 无 contextual conversion），本测试固化可用面与拒绝面；
//   3. launch 位运算：1.1.4 P0 修复回归 —— 枚举值/包装/const 包装全部组合的
//      & | ^ ~、复合赋值、比较与 async 策略实参（此前 `~launch::async`、
//      `launch::async ^ launch::deferred` 赋值、`const launch ^ enum`、
//      `enum | launch` 等因缺重载/二义而编译失败）；
//   4. move-only 载体与隐式转换：直接初始化 tag 载体、prvalue 初始化可用；
//      `future→shared_future` 的隐式转换与 move-only 拷贝初始化（std 非 explicit
//      移动构造）在 C++98 载体协议下不可用 → 已登记 B（不可用，但不会过松）；
//   5. 作用域枚举模拟边界：launch/cv_status/future_status/future_errc 为
//      struct+未命名 enum 包装，枚举值/包装可隐式转 int/bool（std enum class
//      禁止）→ 已登记 B；int→包装不可隐式转换。
//
// 契约行：concurrency #7/#11/#15/#18/#20/#21/#22/#25/#26。只包含公开聚合头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct CallableOne
{
  typedef int result_type;
  int operator()() const { return 1; }
};

struct DeferredFive
{
  typedef int result_type;
  int operator()() const { return 5; }
};

} // namespace

// CONTRACT: concurrency:7 / #11 / #18 / #25 / #26
TEST(ConcurrencyExplicit, ExplicitSingleArgumentConstructorsAndConversions)
{
  typedef cxx14::mutex mutex_type;
  typedef cxx14::shared_timed_mutex stm_type;

  /* 单参锁构造 explicit：`unique_lock lk = m;` 等必须拒绝。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<mutex_type &,
                                            cxx14::unique_lock<mutex_type> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<cxx14::unique_lock<mutex_type>,
                                             mutex_type &>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<mutex_type &,
                                            cxx14::lock_guard<mutex_type> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<cxx14::lock_guard<mutex_type>,
                                             mutex_type &>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          stm_type &,
                          cxx14::shared_lock<stm_type> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<cxx14::shared_lock<stm_type>,
                                             stm_type &>::value));

  /* thread / packaged_task 单参可调用体构造 explicit。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<CallableOne, cxx14::thread>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<cxx14::thread, CallableOne>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          CallableOne, cxx14::packaged_task<int()> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::packaged_task<int()>, CallableOne>::value));

  /* future_error 显式：error_code / future_errc 均不可隐式转。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::error_code,
                                            cxx14::future_error>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_constructible<cxx14::future_error,
                                             cxx14::error_code>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future_errc,
                                            cxx14::future_error>::value));

  /* thread::id 单参 native_handle 构造 explicit。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::thread::id>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::thread::native_handle_type,
                          cxx14::thread::id>::value));

  /* move-only 左值不可隐式转换（拷贝路径 1.1.2/1.1.3 已封印）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<cxx14::thread &,
                                            cxx14::thread>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<const cxx14::thread &,
                                            cxx14::thread>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::unique_lock<mutex_type> &,
                          cxx14::unique_lock<mutex_type> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::shared_lock<stm_type> &,
                          cxx14::shared_lock<stm_type> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int> &,
                                            cxx14::future<int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<const cxx14::future<int> &,
                                            cxx14::future<int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<cxx14::promise<int> &,
                                            cxx14::promise<int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::packaged_task<int()> &,
                          cxx14::packaged_task<int()> >::value));

  /* shared_future 可拷贝（C++14 同）：左值/const 左值可隐式转换。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::shared_future<int> &,
                                           cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<const cxx14::shared_future<int> &,
                                           cxx14::shared_future<int> >::value));

  /* B（C++14 有、cxx14 不可用）：future→shared_future 的隐式移动转换。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int>,
                                            cxx14::shared_future<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int> &,
                                            cxx14::shared_future<int> >::value));
}

// CONTRACT: concurrency:7 / #25
// safe-bool 可用面（所有 bool 语境）与拒绝面（非 bool 目标）。
TEST(ConcurrencyExplicit, SafeBoolContexts)
{
  cxx14::mutex m;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(static_cast<bool>(lk));
    bool entered = false;
    if (lk)
      {
        entered = true;
      }
    EXPECT_TRUE(entered);
    EXPECT_FALSE(!lk);
    bool direct(lk); /* 直接初始化 bool（std explicit operator bool 同） */
    EXPECT_TRUE(direct);
    EXPECT_TRUE(lk && lk);
    EXPECT_FALSE(lk && !lk);
    int ternary = lk ? 1 : 0;
    EXPECT_EQ(1, ternary);

    lk.unlock();
    EXPECT_FALSE(static_cast<bool>(lk));
    EXPECT_TRUE(!lk);
    EXPECT_FALSE(lk && lk);
    EXPECT_FALSE(lk || lk);
  }

  /* 默认构造（未持锁）为假。 */
  {
    cxx14::unique_lock<cxx14::mutex> empty;
    EXPECT_FALSE(static_cast<bool>(empty));
    EXPECT_TRUE(!empty);
  }

  /* const 锁对象：operator bool 为 const（std 同）。 */
  {
    cxx14::mutex m2;
    const cxx14::unique_lock<cxx14::mutex> clk(m2);
    EXPECT_TRUE(static_cast<bool>(clk));
    EXPECT_FALSE(!clk);
  }

  /* shared_lock 同 safe-bool。 */
  {
    cxx14::shared_timed_mutex stm;
    cxx14::shared_lock<cxx14::shared_timed_mutex> sl(stm);
    EXPECT_TRUE(static_cast<bool>(sl));
    EXPECT_FALSE(!sl);
    bool direct(sl);
    EXPECT_TRUE(direct);
    sl.unlock();
    EXPECT_FALSE(static_cast<bool>(sl));
    EXPECT_TRUE(!sl);
  }

  /* 非 bool 目标拒绝（与 std 一致）；bool 目标仅 contextual 语义。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            void *>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            double>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::shared_lock<cxx14::shared_timed_mutex>,
                          int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<bool,
                                             cxx14::unique_lock<cxx14::mutex> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         bool, cxx14::shared_lock<cxx14::shared_timed_mutex> >::value));
  /* B（C++98 safe-bool 近似）：std explicit operator bool 下 is_convertible 为 0，
     cxx14 成员指针 safe-bool 可隐式转 bool（`bool b = lk` 可编译）。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                           bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::shared_lock<cxx14::shared_timed_mutex>,
                         bool>::value));

  /* 其它类型不提供 safe-bool 转换。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::thread, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::shared_future<int>,
                                            bool>::value));
}

// CONTRACT: concurrency:20 / #21 / #22
// 1.1.4 P0 回归：launch 位运算的枚举值/包装/const 包装全组合可用。
TEST(ConcurrencyExplicit, LaunchBitwiseOperatorsComplete)
{
  /* 枚举值运算（C++14 `std::launch::async ^ std::launch::deferred`、`~launch::async`
     等价拼写；1.1.4 前 `^`/`~` 在枚举实参上缺重载/二义而失败）。 */
  cxx14::launch a = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(a));
  cxx14::launch b = cxx14::launch::async & cxx14::launch::deferred;
  EXPECT_EQ(0, static_cast<int>(b));
  cxx14::launch c = cxx14::launch::async ^ cxx14::launch::async;
  EXPECT_EQ(0, static_cast<int>(c));
  cxx14::launch d = cxx14::launch::async ^ cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(d));
  cxx14::launch e = ~cxx14::launch::async;
  EXPECT_EQ(~1, static_cast<int>(e));

  /* 包装值 / const 包装 / 枚举值 全组合（& | ^ ~）。 */
  cxx14::launch w = cxx14::launch::async;
  const cxx14::launch cw = cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(w | cw));
  EXPECT_EQ(3, static_cast<int>(cw | w));
  EXPECT_EQ(0, static_cast<int>(w & cw));
  EXPECT_EQ(0, static_cast<int>(cw & w));
  EXPECT_EQ(3, static_cast<int>(w ^ cw));
  EXPECT_EQ(3, static_cast<int>(cw ^ w));
  EXPECT_EQ(3, static_cast<int>(w | cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::deferred | w));
  EXPECT_EQ(0, static_cast<int>(w & cxx14::launch::deferred));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch::deferred & w));
  EXPECT_EQ(3, static_cast<int>(w ^ cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::deferred ^ w));
  EXPECT_EQ(3, static_cast<int>(cw ^ cxx14::launch::async));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async ^ cw));
  EXPECT_EQ(0, static_cast<int>(cw & cxx14::launch::async));
  EXPECT_EQ(3, static_cast<int>(cw | cxx14::launch::async));
  EXPECT_EQ(~1, static_cast<int>(~w));  /* w == launch::async (1) */
  EXPECT_EQ(~2, static_cast<int>(~cw)); /* cw == launch::deferred (2) */

  /* 复合赋值与比较。 */
  cxx14::launch acc = cxx14::launch::async;
  acc |= cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(acc));
  acc &= cxx14::launch::async;
  EXPECT_EQ(1, static_cast<int>(acc));
  acc ^= cxx14::launch::async;
  EXPECT_EQ(0, static_cast<int>(acc));
  EXPECT_TRUE(cxx14::launch::async != cxx14::launch::deferred);
  EXPECT_TRUE(cxx14::launch::async == cxx14::launch::async);

  /* async 策略实参：枚举值 / 包装 / const 包装 均可用（既有 async_test 覆盖枚举值，
     此处补包装与 const 包装 + 组合策略）。 */
  cxx14::future<int> f1 = cxx14::async(cxx14::launch(cxx14::launch::deferred),
                                       DeferredFive());
  EXPECT_EQ(5, f1.get());
  const cxx14::launch pl = cxx14::launch::deferred;
  cxx14::future<int> f2 = cxx14::async(pl, DeferredFive());
  EXPECT_EQ(5, f2.get());
  cxx14::future<int> f3 = cxx14::async(
      cxx14::launch::async | cxx14::launch::deferred, DeferredFive());
  EXPECT_EQ(5, f3.get());
}

// CONTRACT: concurrency:15 / #16
// move-only 载体协议：直接初始化可用；隐式/拷贝初始化边界按 1.1.4 登记为 B。
TEST(ConcurrencyExplicit, MoveOnlyCarrierAndImplicitBoundaries)
{
  /* 直接初始化 tag 载体与 prvalue 初始化：可用。 */
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();       /* prvalue 初始化 */
  cxx14::future<int> g(cxx14::move(f));        /* tag 载体直接初始化 */
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(11);
  EXPECT_EQ(11, g.get());

  /* shared_future 从 tag 载体拷贝初始化（拷贝构造公开）可用。 */
  cxx14::promise<int> q;
  cxx14::future<int> qf = q.get_future();
  cxx14::shared_future<int> sf = cxx14::move(qf);
  cxx14::shared_future<int> sf2 = sf;          /* 可拷贝（std 同） */
  q.set_value(12);
  EXPECT_EQ(12, sf.get());
  EXPECT_EQ(12, sf2.get());

  /* 其它 move-only 类型的 tag 载体直接初始化。 */
  cxx14::unique_lock<cxx14::mutex> lk_empty;
  cxx14::unique_lock<cxx14::mutex> lk2(cxx14::move(lk_empty));
  EXPECT_FALSE(static_cast<bool>(lk2));

  cxx14::promise<int> p2(cxx14::move(p));
  (void)p2;

  cxx14::packaged_task<int()> pt;
  cxx14::packaged_task<int()> pt2(cxx14::move(pt));
  EXPECT_FALSE(pt2.valid());

  /* B（C++14 有、cxx14 不可用；C++98 无右值引用/载体限制）：
     - 非 explicit 移动构造允许 `T x = std::move(y)` / `T x = T()` 拷贝初始化；
     - `shared_future<int> sf = p.get_future();`（future→shared_future 隐式转换）；
     cxx14 均需显式载体初始化或 `share()`。此处只固化“直接初始化可用、左值不可
     隐式转换”（上一用例），不改变 B 行为。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::future<int>, const cxx14::tag<cxx14::future<int> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::promise<int>, const cxx14::tag<cxx14::promise<int> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::packaged_task<int()>,
                         const cxx14::tag<cxx14::packaged_task<int()> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::unique_lock<cxx14::mutex>,
                         const cxx14::tag<cxx14::unique_lock<cxx14::mutex> > &>::value));
}

// CONTRACT: concurrency:20 / #21 / #22
// 作用域枚举模拟边界（B）：包装/枚举值可隐式转 int/bool（std enum class 禁止），
// int→包装不可隐式转换；switch/比较/赋值等 C++14 合法用法均可用。
TEST(ConcurrencyExplicit, ScopedEnumWrapperBoundaries)
{
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::launch>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::cv_status>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::future_status>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::future_errc>::value));
  /* B：C++98 无作用域枚举，未命名 enum + 转换运算符导致向 int/bool 的泄漏。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::cv_status, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::future_status, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::future_errc, int>::value));
  /* 枚举值→包装（用于 `launch l = launch::async` 等 C++14 等价写法）可用。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch::_enum,
                                           cxx14::launch>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::cv_status::_enum,
                                           cxx14::cv_status>::value));

  /* C++14 合法用法：switch / 比较 / 赋值 / error_code 互操作。 */
  cxx14::cv_status cs = cxx14::cv_status::timeout;
  int seen = 0;
  switch (cs)
    {
    case cxx14::cv_status::timeout:
      seen = 1;
      break;
    default:
      break;
    }
  EXPECT_EQ(1, seen);
  EXPECT_TRUE(cs == cxx14::cv_status::timeout);
  EXPECT_TRUE(cxx14::cv_status::timeout == cs);
  EXPECT_TRUE(cs != cxx14::cv_status::no_timeout);

  cxx14::future_status fs = cxx14::future_status::ready;
  EXPECT_TRUE(fs == cxx14::future_status::ready);
  fs = cxx14::future_status::deferred;
  EXPECT_TRUE(fs == cxx14::future_status::deferred);

  cxx14::error_code ec = cxx14::future_errc::no_state;
  EXPECT_TRUE(ec == cxx14::make_error_code(cxx14::future_errc::no_state));
  EXPECT_TRUE(ec == cxx14::future_errc::no_state);
}
