// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// concurrency 模块 1.1.2「ref 限定 / 左右值调用」回归测试。
//
// C++14 std 并发套件没有 & / && ref-qualified 成员函数（[thread]/[futures] 均无），
// 因此本测试覆盖的是 C++98 载体（tag/rvalue）映射下的左右值调用边界：
//   1. 工厂返回值（prvalue）初始化：copy-init / direct-init / return-by-value；
//   2. move-only 类型的 tag 载体消费：direct-init 与 tag 赋值（B：= move(x) 形式
//      受 C++98 私有拷贝构造 + 非显式转换限制，见 docs/验证/1.1.2/concurrency.md）；
//   3. const 左值 / const 右值边界：future 的 const 转移被拒绝（1.1.2 P0 修复，
//      与 C++14 `future(const future&) = delete` 一致），shared_future 可拷贝；
//      其余 move-only 类型（thread/锁/promise/packaged_task）const 源均不可构造；
//   4. const&& 只读调用：const 对象的 const 成员在“右值语境”下仍可用；
//   5. 临时量（rvalue）对象上的非 ref-qualified 成员调用。
//
// 契约行：concurrency #1 / #7 / #15 / #16 / #17 / #18。
// 只包含公开聚合头 <cxx14/concurrency/concurrency.hpp>；type_traits 仅用于
// 编译期边界断言（公开模块头）。纯 C++98：无标准版本分支。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct Three
{
  typedef int result_type;
  int operator()() const { return 3; }
};

cxx14::future<int> make_future(cxx14::promise<int> &__p)
{
  return __p.get_future(); /* return-by-value：经 _Future_ref 载体构造 */
}

} // namespace

// CONTRACT: concurrency:15
// 工厂返回的 future 临时量（prvalue）可用于 copy-init / direct-init / 按值返回；
// const future 的只读 API（valid/wait/wait_for）仍然可用。
TEST(ConcurrencyRef, FuturePrvalueInitializationAndConstReads)
{
  cxx14::promise<int> p1;
  cxx14::future<int> a = p1.get_future(); /* copy-init from prvalue */
  EXPECT_TRUE(a.valid());

  cxx14::promise<int> p2;
  cxx14::future<int> b(p2.get_future()); /* direct-init from prvalue */
  EXPECT_TRUE(b.valid());

  cxx14::promise<int> p3;
  cxx14::future<int> c = make_future(p3); /* return-by-value */
  EXPECT_TRUE(c.valid());

  p3.set_value(42);
  const cxx14::future<int> &cc = c;
  cc.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            cc.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(42, c.get());
}

// CONTRACT: concurrency:15
// future 的 const 左值 / const 右值（cxx14::move 的 const 降级入口）都不能转移；
// 非 const 左值的 auto_ptr 风格转移保留（B 边界）。
TEST(ConcurrencyRef, FutureConstBoundaryTraits)
{
  typedef cxx14::future<int> fut;

  /* C++14：future 不可拷贝 ⇒ const 左值/const 右值都不可构造（1.1.2 起一致）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));

  /* 1.1.3：非 const 左值拷贝/转换也封印，与 C++14 std 一致（move-only）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<fut &, fut>::value));

  /* 载体入口：tag move 构造（direct-init 形态）可用。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<fut,
                                   const cxx14::tag<fut> &>::value));
}

// CONTRACT: concurrency:15
// 1.1.3：非 const 左值拷贝封印（std move-only 对齐）；转移只经 tag 载体，
// 源变 invalid、目标可 get，转移后源等待族抛 future_error(no_state)。
TEST(ConcurrencyRef, FutureLvalueCopyIsSealed)
{
  typedef cxx14::future<int> fut;
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));

  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g(cxx14::move(f)); /* tag 载体转移 */
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  p.set_value(9);
  EXPECT_EQ(9, g.get());
}

// CONTRACT: concurrency:16
// shared_future 可拷贝：const 左值/const 右值都走拷贝构造（C++14 语义一致）。
TEST(ConcurrencyRef, SharedFutureCopyAndConstBoundary)
{
  typedef cxx14::shared_future<int> sfut;
  EXPECT_TRUE((bool)(cxx14::is_constructible<sfut, const sfut &>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<sfut>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<sfut>::value));

  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  p.set_value(7);
  const cxx14::shared_future<int> &csf = sf;
  EXPECT_EQ(7, csf.get());
  EXPECT_EQ(7, csf.get());
  cxx14::shared_future<int> copy(csf);
  EXPECT_EQ(7, copy.get());
}

// CONTRACT: concurrency:1 / #7 / #17 / #18
// move-only 类型（thread/unique_lock/shared_lock/promise/packaged_task）：
// const 源不可构造（C++14 语义），tag 载体 direct-init 可用、tag 赋值可用。
TEST(ConcurrencyRef, MoveOnlyTypesConstBoundaryAndCarrierForms)
{
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<cxx14::thread,
                                   const cxx14::thread &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<
                          cxx14::unique_lock<cxx14::mutex>,
                          const cxx14::unique_lock<cxx14::mutex> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<
                          cxx14::shared_lock<cxx14::shared_timed_mutex>,
                          const cxx14::shared_lock<cxx14::shared_timed_mutex> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<cxx14::promise<int>,
                                   const cxx14::promise<int> &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<cxx14::packaged_task<int()>,
                                   const cxx14::packaged_task<int()> &>::value));

  cxx14::thread t1((Three()));
  cxx14::thread t2(cxx14::move(t1)); /* direct-init from carrier */
  EXPECT_FALSE(t1.joinable());
  EXPECT_TRUE(t2.joinable());
  cxx14::thread t3;
  t3 = cxx14::move(t2); /* tag 赋值 */
  EXPECT_FALSE(t2.joinable());
  t3.join();

  cxx14::promise<int> p;
  cxx14::promise<int> p2(cxx14::move(p));
  cxx14::future<int> pf = p2.get_future();
  p2.set_value(11);
  EXPECT_EQ(11, pf.get());

  cxx14::packaged_task<int()> pt((Three()));
  cxx14::packaged_task<int()> pt2(cxx14::move(pt));
  cxx14::future<int> ptf = pt2.get_future();
  pt2();
  EXPECT_EQ(3, ptf.get());

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
  cxx14::unique_lock<cxx14::mutex> lk2(cxx14::move(lk));
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_FALSE(lk2.owns_lock());
  lk2.lock();
  lk2.unlock();
}

// CONTRACT: concurrency:15 / #16
// const 对象的 const 成员在“右值语境”（cxx14::move(const&) 的降级结果）下
// 仍可调用；临时 future 对象的非 ref-qualified 成员（valid/wait_for）可调用。
TEST(ConcurrencyRef, ConstRvalueAndTemporaryMemberCalls)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  const cxx14::future<int> cf(cxx14::move(f));
  /* const&& 语境：只读成员可用（不触发转移）。 */
  EXPECT_TRUE(cxx14::move(cf).valid());
  cxx14::move(cf).wait();

  cxx14::promise<int> q;
  cxx14::future<int> sf_src = q.get_future();
  cxx14::shared_future<int> sf(cxx14::move(sf_src));
  q.set_value(2);
  const cxx14::shared_future<int> &csf = sf;
  EXPECT_EQ(2, cxx14::move(csf).get()); /* const&& 语境 get() */

  cxx14::promise<int> r;
  EXPECT_EQ(cxx14::future_status::timeout,
            r.get_future().wait_for(cxx14::chrono::milliseconds(0)));
}
