// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <condition_variable>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <type_traits>

namespace
{

typedef cxx14::mutex mutex_type;
typedef cxx14::shared_timed_mutex stm_type;
typedef cxx14::future<int> fut;
typedef cxx14::shared_future<int> sfut;

struct CallableOne
{
  typedef int result_type;
  int operator()() const { return 1; }
};

template <typename T, typename S>
void expect_move_only_both()
{
  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<T>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_assignable<T>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<T, T &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<T, const T &>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<T>::value),
            (bool)(::std::is_copy_constructible<S>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_assignable<T>::value),
            (bool)(::std::is_copy_assignable<S>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<T, T &>::value),
            (bool)(::std::is_constructible<S, S &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<T, const T &>::value),
            (bool)(::std::is_constructible<S, const S &>::value));
}

template <typename T, typename S>
void expect_default_constructible_both()
{
  EXPECT_TRUE((bool)(cxx14::is_default_constructible<T>::value));
  EXPECT_EQ((bool)(cxx14::is_default_constructible<T>::value),
            (bool)(::std::is_default_constructible<S>::value));
}

}

TEST(ConcurrencyTraitsCxx14, MoveOnlyTypesAreNotCopyable)
{
  expect_move_only_both<cxx14::thread, ::std::thread>();
  expect_move_only_both<cxx14::mutex, ::std::mutex>();
  expect_move_only_both<cxx14::recursive_mutex, ::std::recursive_mutex>();
  expect_move_only_both<cxx14::timed_mutex, ::std::timed_mutex>();
  expect_move_only_both<cxx14::recursive_timed_mutex,
                        ::std::recursive_timed_mutex>();
  expect_move_only_both<cxx14::shared_timed_mutex,
                        ::std::shared_timed_mutex>();
  expect_move_only_both<cxx14::condition_variable,
                        ::std::condition_variable>();
  expect_move_only_both<cxx14::condition_variable_any,
                        ::std::condition_variable_any>();
  expect_move_only_both<cxx14::once_flag, ::std::once_flag>();
  expect_move_only_both<cxx14::unique_lock<mutex_type>,
                        ::std::unique_lock<::std::mutex> >();
  expect_move_only_both<cxx14::shared_lock<stm_type>,
                        ::std::shared_lock<::std::shared_timed_mutex> >();
  expect_move_only_both<cxx14::promise<int>, ::std::promise<int> >();
  expect_move_only_both<cxx14::promise<int &>, ::std::promise<int &> >();
  expect_move_only_both<cxx14::promise<void>, ::std::promise<void> >();
  expect_move_only_both<cxx14::packaged_task<int()>,
                        ::std::packaged_task<int()> >();
  expect_move_only_both<cxx14::packaged_task<int(int)>,
                        ::std::packaged_task<int(int)> >();
  expect_move_only_both<cxx14::future<int>, ::std::future<int> >();
  expect_move_only_both<cxx14::future<int &>, ::std::future<int &> >();
  expect_move_only_both<cxx14::future<void>, ::std::future<void> >();
  expect_move_only_both<cxx14::lock_guard<mutex_type>,
                        ::std::lock_guard<::std::mutex> >();
}

TEST(ConcurrencyTraitsCxx14, CopyableControlsAndValueTypes)
{
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<sfut>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<sfut>::value));
  EXPECT_TRUE(
      (bool)(cxx14::is_copy_constructible<cxx14::shared_future<int &> >::value));
  EXPECT_TRUE(
      (bool)(cxx14::is_copy_constructible<cxx14::shared_future<void> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<cxx14::shared_future<int> >::value));

  EXPECT_EQ((bool)(cxx14::is_copy_constructible<sfut>::value),
            (bool)(::std::is_copy_constructible<::std::shared_future<int> >::value));
  EXPECT_EQ((bool)(cxx14::is_copy_assignable<sfut>::value),
            (bool)(::std::is_copy_assignable<::std::shared_future<int> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_copy_constructible<cxx14::shared_future<int &> >::value),
      (bool)(::std::is_copy_constructible<::std::shared_future<int &> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_copy_constructible<cxx14::shared_future<void> >::value),
      (bool)(::std::is_copy_constructible<::std::shared_future<void> >::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_error>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::future_error>::value),
            (bool)(::std::is_copy_constructible<::std::future_error>::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::thread::id>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::thread::id>::value),
            (bool)(::std::is_copy_constructible<::std::thread::id>::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::defer_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::try_to_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::adopt_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::launch>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::cv_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_errc>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::defer_lock_t>::value),
            (bool)(::std::is_copy_constructible<::std::defer_lock_t>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::try_to_lock_t>::value),
            (bool)(::std::is_copy_constructible<::std::try_to_lock_t>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::adopt_lock_t>::value),
            (bool)(::std::is_copy_constructible<::std::adopt_lock_t>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::launch>::value),
            (bool)(::std::is_copy_constructible<::std::launch>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::cv_status>::value),
            (bool)(::std::is_copy_constructible<::std::cv_status>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::future_status>::value),
            (bool)(::std::is_copy_constructible<::std::future_status>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<cxx14::future_errc>::value),
            (bool)(::std::is_copy_constructible<::std::future_errc>::value));

  EXPECT_FALSE((bool)(cxx14::is_default_constructible<
                  cxx14::lock_guard<mutex_type> >::value));
  EXPECT_FALSE(
      (bool)(cxx14::is_copy_constructible<cxx14::lock_guard<mutex_type> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_default_constructible<cxx14::lock_guard<mutex_type> >::value),
      (bool)(::std::is_default_constructible<::std::lock_guard<::std::mutex> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_copy_constructible<cxx14::lock_guard<mutex_type> >::value),
      (bool)(::std::is_copy_constructible<::std::lock_guard<::std::mutex> >::value));
}

TEST(ConcurrencyTraitsCxx14, DefaultConstructibilityMatrix)
{
  expect_default_constructible_both<cxx14::thread, ::std::thread>();
  expect_default_constructible_both<cxx14::mutex, ::std::mutex>();
  expect_default_constructible_both<cxx14::recursive_mutex,
                                    ::std::recursive_mutex>();
  expect_default_constructible_both<cxx14::timed_mutex, ::std::timed_mutex>();
  expect_default_constructible_both<cxx14::recursive_timed_mutex,
                                    ::std::recursive_timed_mutex>();
  expect_default_constructible_both<cxx14::shared_timed_mutex,
                                    ::std::shared_timed_mutex>();
  expect_default_constructible_both<cxx14::condition_variable,
                                    ::std::condition_variable>();
  expect_default_constructible_both<cxx14::condition_variable_any,
                                    ::std::condition_variable_any>();
  expect_default_constructible_both<cxx14::once_flag, ::std::once_flag>();
  expect_default_constructible_both<cxx14::unique_lock<mutex_type>,
                                    ::std::unique_lock<::std::mutex> >();
  expect_default_constructible_both<
      cxx14::shared_lock<stm_type>,
      ::std::shared_lock<::std::shared_timed_mutex> >();
  expect_default_constructible_both<cxx14::future<int>, ::std::future<int> >();
  expect_default_constructible_both<cxx14::shared_future<int>,
                                    ::std::shared_future<int> >();
  expect_default_constructible_both<cxx14::promise<int>, ::std::promise<int> >();
  expect_default_constructible_both<cxx14::packaged_task<int()>,
                                    ::std::packaged_task<int()> >();
}

TEST(ConcurrencyTraitsCxx14, FutureCopyPathsAreAllSealed)
{
  typedef cxx14::future<int> f;
  typedef ::std::future<int> sf;

  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<f>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_assignable<f>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<f, f &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<f, const f &>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<f &, f>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<f &, f &>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<f &, const f &>::value));

  EXPECT_EQ((bool)(cxx14::is_copy_constructible<f>::value),
            (bool)(::std::is_copy_constructible<sf>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_assignable<f>::value),
            (bool)(::std::is_copy_assignable<sf>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<f, f &>::value),
            (bool)(::std::is_constructible<sf, sf &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<f, const f &>::value),
            (bool)(::std::is_constructible<sf, const sf &>::value));
  EXPECT_EQ((bool)(cxx14::is_convertible<f &, f>::value),
            (bool)(::std::is_convertible<sf &, sf>::value));
  EXPECT_EQ((bool)(cxx14::is_assignable<f &, f &>::value),
            (bool)(::std::is_assignable<sf &, sf &>::value));
  EXPECT_EQ((bool)(cxx14::is_assignable<f &, const f &>::value),
            (bool)(::std::is_assignable<sf &, const sf &>::value));

  EXPECT_TRUE((bool)(cxx14::is_constructible<f, const cxx14::tag<f> &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<f &, const cxx14::tag<f> &>::value));
}

TEST(ConcurrencyTraitsCxx14, ConstFutureTransferIsRejected)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<fut, const fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           const ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<fut>::value),
            (bool)(::std::is_copy_constructible<::std::future<int> >::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<fut, fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           ::std::future<int> &>::value));
}

TEST(ConcurrencyTraitsCxx14, ExplicitSingleArgumentConstructorsAndConversions)
{
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::unique_lock<mutex_type>,
                                             mutex_type &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::lock_guard<mutex_type>,
                                             mutex_type &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::shared_lock<stm_type>,
                                             stm_type &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::thread, CallableOne>::value));
  EXPECT_TRUE(
      (bool)(cxx14::is_constructible<cxx14::packaged_task<int()>,
                                     CallableOne>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::future_error,
                                             cxx14::error_code>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<cxx14::unique_lock<mutex_type>,
                                           mutex_type &>::value),
            (bool)(::std::is_constructible<::std::unique_lock<::std::mutex>,
                                           ::std::mutex &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<cxx14::lock_guard<mutex_type>,
                                           mutex_type &>::value),
            (bool)(::std::is_constructible<::std::lock_guard<::std::mutex>,
                                           ::std::mutex &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<cxx14::shared_lock<stm_type>,
                                           stm_type &>::value),
            (bool)(::std::is_constructible<
                   ::std::shared_lock<::std::shared_timed_mutex>,
                   ::std::shared_timed_mutex &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<cxx14::thread, CallableOne>::value),
            (bool)(::std::is_constructible<::std::thread, CallableOne>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<cxx14::packaged_task<int()>,
                                     CallableOne>::value),
      (bool)(::std::is_constructible<::std::packaged_task<int()>,
                                     CallableOne>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::error_code,
                                            cxx14::future_error>::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::thread &, cxx14::thread>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<const cxx14::thread &,
                                            cxx14::thread>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::unique_lock<mutex_type> &,
                          cxx14::unique_lock<mutex_type> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::shared_lock<stm_type> &,
                          cxx14::shared_lock<stm_type> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int> &,
                                            cxx14::future<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<const cxx14::future<int> &,
                                            cxx14::future<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::promise<int> &,
                                            cxx14::promise<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::packaged_task<int()> &,
                          cxx14::packaged_task<int()> >::value));

  EXPECT_EQ((bool)(cxx14::is_convertible<cxx14::thread &, cxx14::thread>::value),
            (bool)(::std::is_convertible<::std::thread &, ::std::thread>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<const cxx14::thread &, cxx14::thread>::value),
      (bool)(::std::is_convertible<const ::std::thread &,
                                   ::std::thread>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<cxx14::unique_lock<mutex_type> &,
                                   cxx14::unique_lock<mutex_type> >::value),
      (bool)(::std::is_convertible<::std::unique_lock<::std::mutex> &,
                                   ::std::unique_lock<::std::mutex> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<cxx14::shared_lock<stm_type> &,
                                   cxx14::shared_lock<stm_type> >::value),
      (bool)(::std::is_convertible<
             ::std::shared_lock<::std::shared_timed_mutex> &,
             ::std::shared_lock<::std::shared_timed_mutex> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<cxx14::future<int> &,
                                   cxx14::future<int> >::value),
      (bool)(::std::is_convertible<::std::future<int> &,
                                   ::std::future<int> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<const cxx14::future<int> &,
                                   cxx14::future<int> >::value),
      (bool)(::std::is_convertible<const ::std::future<int> &,
                                   ::std::future<int> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<cxx14::promise<int> &,
                                   cxx14::promise<int> >::value),
      (bool)(::std::is_convertible<::std::promise<int> &,
                                   ::std::promise<int> >::value));
  EXPECT_EQ(
      (bool)(cxx14::is_convertible<cxx14::packaged_task<int()> &,
                                   cxx14::packaged_task<int()> >::value),
      (bool)(::std::is_convertible<::std::packaged_task<int()> &,
                                   ::std::packaged_task<int()> >::value));
}

TEST(ConcurrencyTraitsCxx14, FutureConstBoundaryTraits)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<fut &, fut>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<fut, const fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           const ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<fut>::value),
            (bool)(::std::is_copy_constructible<::std::future<int> >::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<fut, fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_convertible<fut &, fut>::value),
            (bool)(::std::is_convertible<::std::future<int> &,
                                         ::std::future<int> >::value));
}

TEST(ConcurrencyTraitsCxx14, FutureLvalueCopyIsSealed)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, const fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<fut, fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_constructible<fut, const fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           const ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<fut>::value),
            (bool)(::std::is_copy_constructible<::std::future<int> >::value));
}

TEST(ConcurrencyTraitsCxx14, MoveOnlyTypesConstBoundaryAndCarrierForms)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::thread,
                                              const cxx14::thread &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<
                          cxx14::unique_lock<cxx14::mutex>,
                          const cxx14::unique_lock<cxx14::mutex> &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<
                          cxx14::shared_lock<cxx14::shared_timed_mutex>,
                          const cxx14::shared_lock<cxx14::shared_timed_mutex> &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::promise<int>,
                                              const cxx14::promise<int> &>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<
                          cxx14::packaged_task<int()>,
                          const cxx14::packaged_task<int()> &>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<cxx14::thread,
                                           const cxx14::thread &>::value),
            (bool)(::std::is_constructible<::std::thread,
                                           const ::std::thread &>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<
             cxx14::unique_lock<cxx14::mutex>,
             const cxx14::unique_lock<cxx14::mutex> &>::value),
      (bool)(::std::is_constructible<
             ::std::unique_lock<::std::mutex>,
             const ::std::unique_lock<::std::mutex> &>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<
             cxx14::shared_lock<cxx14::shared_timed_mutex>,
             const cxx14::shared_lock<cxx14::shared_timed_mutex> &>::value),
      (bool)(::std::is_constructible<
             ::std::shared_lock<::std::shared_timed_mutex>,
             const ::std::shared_lock<::std::shared_timed_mutex> &>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<cxx14::promise<int>,
                                     const cxx14::promise<int> &>::value),
      (bool)(::std::is_constructible<::std::promise<int>,
                                     const ::std::promise<int> &>::value));
  EXPECT_EQ(
      (bool)(cxx14::is_constructible<cxx14::packaged_task<int()>,
                                     const cxx14::packaged_task<int()> &>::value),
      (bool)(::std::is_constructible<::std::packaged_task<int()>,
                                     const ::std::packaged_task<int()> &>::value));
}

TEST(ConcurrencyTraitsCxx14, LvalueFutureTransferIsSealed)
{
  EXPECT_FALSE((bool)(cxx14::is_constructible<fut, fut &>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_constructible<fut>::value));
  EXPECT_FALSE((bool)(cxx14::is_copy_assignable<fut>::value));

  EXPECT_EQ((bool)(cxx14::is_constructible<fut, fut &>::value),
            (bool)(::std::is_constructible<::std::future<int>,
                                           ::std::future<int> &>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<fut>::value),
            (bool)(::std::is_copy_constructible<::std::future<int> >::value));
  EXPECT_EQ((bool)(cxx14::is_copy_assignable<fut>::value),
            (bool)(::std::is_copy_assignable<::std::future<int> >::value));
}
