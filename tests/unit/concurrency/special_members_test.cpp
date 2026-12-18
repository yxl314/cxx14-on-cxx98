// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// concurrency 模块 1.1.3「特殊成员 / delete-default / 析构 / 访问控制」回归测试。
//
// 覆盖：
//   1. move-only 类型（thread、四族 mutex、shared_timed_mutex、condition_variable(_any)、
//      once_flag、unique_lock/shared_lock、promise/packaged_task、future）的拷贝
//      构造/拷贝赋值一律不可用（C++14 `= delete` → C++98 private 未定义）；
//      1.1.3 起 future 的非 const 左值拷贝（原 auto_ptr 风格公开转移 B 边界）也封印，
//      与 std 的 move-only 语义一致；
//   2. 可拷贝对照项：shared_future、future_error、thread::id、锁标签/枚举包装；
//   3. 默认构造 / 析构可用性（运行期构造-销毁 + trait）；
//   4. 访问控制：future 的共享状态构造（std 为 private）不可从用户侧构造；
//      once_flag 内部状态（std 为 private）由 1.1.3 从公开区移入 private；
//   5. 封印后 future 的 prvalue / return-by-value 初始化与 tag 载体移动仍可用。
//
// 契约行：concurrency #1/#7/#11/#12/#15/#16/#17/#18/#25/#26。只包含公开聚合头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

// 断言：T 不是可拷贝的（拷贝构造/拷贝赋值，以及来自非 const/const 左值的构造均不可用）。
template <typename T>
void expect_move_only()
{
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<T>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<T>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<T, T &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<T, const T &>::value));
}

struct Three
{
  typedef int result_type;
  int operator()() const { return 3; }
};

struct OnceCallable
{
  typedef void result_type;
  int *hits;
  explicit OnceCallable(int *__h) : hits(__h) { }
  void operator()() const { *hits += 1; }
};

} // namespace

// CONTRACT: concurrency:1
TEST(ConcurrencySpecialMembers, MoveOnlyTypesAreNotCopyable)
{
  typedef cxx14::mutex M;
  typedef cxx14::shared_timed_mutex STM;

  expect_move_only<cxx14::thread>();
  expect_move_only<cxx14::mutex>();
  expect_move_only<cxx14::recursive_mutex>();
  expect_move_only<cxx14::timed_mutex>();
  expect_move_only<cxx14::recursive_timed_mutex>();
  expect_move_only<cxx14::shared_timed_mutex>();
  expect_move_only<cxx14::condition_variable>();
  expect_move_only<cxx14::condition_variable_any>();
  expect_move_only<cxx14::once_flag>();
  expect_move_only<cxx14::unique_lock<M> >();
  expect_move_only<cxx14::shared_lock<STM> >();
  expect_move_only<cxx14::promise<int> >();
  expect_move_only<cxx14::promise<int &> >();
  expect_move_only<cxx14::promise<void> >();
  expect_move_only<cxx14::packaged_task<int()> >();
  expect_move_only<cxx14::packaged_task<int(int)> >();
  /* 1.1.3 P0：future 的继承自非 const 左值的自动转移（原 B 边界）也封印。 */
  expect_move_only<cxx14::future<int> >();
  expect_move_only<cxx14::future<int &> >();
  expect_move_only<cxx14::future<void> >();
}

// CONTRACT: concurrency:16 / #20
TEST(ConcurrencySpecialMembers, CopyableControlsAndValueTypes)
{
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<int &> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<void> >::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_error>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::thread::id>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::defer_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::try_to_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::adopt_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::launch>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::cv_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_errc>::value));
  /* lock_guard 既不可默认构造也不可拷贝（引用成员 + private 拷贝）。 */
  EXPECT_FALSE((bool)(cxx14::is_default_constructible<cxx14::lock_guard<cxx14::mutex> >::value));
  expect_move_only<cxx14::lock_guard<cxx14::mutex> >();
}

// CONTRACT: concurrency:1 / #7 / #11 / #15 / #17
// 默认构造与析构：可默认构造的类型逐个运行期构造-销毁；默认构造矩阵与 C++14 一致。
TEST(ConcurrencySpecialMembers, DefaultConstructibilityAndDestructors)
{
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::thread>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::mutex>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::recursive_mutex>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::timed_mutex>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::recursive_timed_mutex>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::shared_timed_mutex>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::condition_variable>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::condition_variable_any>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::once_flag>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::unique_lock<cxx14::mutex> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::shared_lock<cxx14::shared_timed_mutex> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::future<int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::shared_future<int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::promise<int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::packaged_task<int()> >::value));

  /* 运行期构造/析构全家族（作用域退出即析构；无泄漏/崩溃即可）。 */
  {
    cxx14::thread t;
    cxx14::mutex m;
    cxx14::recursive_mutex rm;
    cxx14::timed_mutex tm;
    cxx14::recursive_timed_mutex rtm;
    cxx14::shared_timed_mutex stm;
    cxx14::condition_variable cv;
    cxx14::condition_variable_any cva;
    cxx14::once_flag of;
    cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
    cxx14::shared_lock<cxx14::shared_timed_mutex> sl(stm, cxx14::defer_lock);
    cxx14::future<int> f;
    cxx14::shared_future<int> sf;
    cxx14::promise<int> p;
    cxx14::packaged_task<int()> pt;
    /* 默认构造后的可观察状态（与 C++14 默认构造语义一致）。 */
    EXPECT_FALSE(t.joinable());
    EXPECT_FALSE(lk.owns_lock());
    EXPECT_FALSE(sl.owns_lock());
    EXPECT_FALSE(f.valid());
    EXPECT_FALSE(sf.valid());
    EXPECT_FALSE(pt.valid());
    EXPECT_TRUE(p.get_future().valid());
    (void)rm; (void)tm; (void)rtm; (void)cv; (void)cva; (void)of;
  }
}

// CONTRACT: concurrency:15
// 1.1.3 封印后的 future：prvalue/return-by-value 经载体仍可用；移动只经 tag 载体。
TEST(ConcurrencySpecialMembers, FutureReturnByValueAndTagMoveStillWork)
{
  cxx14::promise<int> p;
  cxx14::future<int> a = p.get_future(); /* copy-init from prvalue */
  EXPECT_TRUE(a.valid());
  cxx14::future<int> b(cxx14::move(a));  /* tag 移动构造 */
  EXPECT_FALSE(a.valid());
  EXPECT_TRUE(b.valid());
  p.set_value(11);
  EXPECT_EQ(11, b.get());

  cxx14::promise<int> q;
  cxx14::future<int> c = q.get_future();
  cxx14::future<int> d;
  d = cxx14::move(c);                    /* tag 移动赋值 */
  EXPECT_FALSE(c.valid());
  q.set_value(12);
  EXPECT_EQ(12, d.get());

  /* 载体构造（direct-init from prvalue）与 return-by-value 均可用。 */
  cxx14::future<int> e((cxx14::promise<int>().get_future()));
  (void)e;
}

// CONTRACT: concurrency:15 / #11
// 1.1.3 访问控制：future 的共享状态构造（std private）不可从用户侧调用；
// once_flag 内部状态已移入 private（仅 call_once 朋友可访问），公开 API 正常。
TEST(ConcurrencySpecialMembers, AccessControlOfInternalState)
{
  typedef cxx14::shared_ptr<cxx14::__future_base::_State_base> state_ptr;
  /* std：`explicit future(shared_ptr<__state_type>&&)` 为 private。
     1.1.3 前 cxx14 为 public 扩展入口；现 private → 用户侧不可构造。 */
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::future<int>,
                                              state_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::future<int>,
                                              const state_ptr &>::value));

  /* once_flag 内部状态私有化后，公开入口 call_once 仍正常工作（异常回滚语义
     由既有 CallOnce.* 用例覆盖）。 */
  cxx14::once_flag flag;
  int hits = 0;
  cxx14::call_once(flag, OnceCallable(&hits));
  cxx14::call_once(flag, OnceCallable(&hits));
  EXPECT_EQ(1, hits);
}

// CONTRACT: concurrency:15
// 封印后 future 的 std 对齐检查：拷贝、赋值、左值构造、左值转换全部不可用；
// 唯一构造入口是默认/tag 载体/状态内部工厂（用户不可达）。
TEST(ConcurrencySpecialMembers, FutureCopyPathsAreAllSealed)
{
  typedef cxx14::future<int> fut;
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<fut>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<fut &, fut>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<fut &, fut &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<fut &, const fut &>::value));
  /* tag 载体是唯一公开移动入口。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<fut,
                                   const cxx14::tag<fut> &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<fut &,
                                   const cxx14::tag<fut> &>::value));
}
