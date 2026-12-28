// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <condition_variable>
#include <cstddef>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::mutex mutex_type;
typedef cxx14::shared_timed_mutex shared_timed_mutex_type;

static_assert(::std::is_trivially_default_constructible<cxx14::defer_lock_t>::value,
              "defer_lock_t 默认构造应为平凡（GCC 6.4 `= default`）");
static_assert(::std::is_trivially_default_constructible<cxx14::try_to_lock_t>::value,
              "try_to_lock_t 默认构造应为平凡（GCC 6.4 `= default`）");
static_assert(::std::is_trivially_default_constructible<cxx14::adopt_lock_t>::value,
              "adopt_lock_t 默认构造应为平凡（GCC 6.4 `= default`）");
static_assert(::std::is_trivial<cxx14::defer_lock_t>::value
                == ::std::is_trivial<::std::defer_lock_t>::value,
              "defer_lock_t is_trivial 与 GCC 6.4/::std 对拍");
static_assert(::std::is_trivial<cxx14::try_to_lock_t>::value
                == ::std::is_trivial<::std::try_to_lock_t>::value,
              "try_to_lock_t is_trivial 与 GCC 6.4/::std 对拍");
static_assert(::std::is_trivial<cxx14::adopt_lock_t>::value
                == ::std::is_trivial<::std::adopt_lock_t>::value,
              "adopt_lock_t is_trivial 与 GCC 6.4/::std 对拍");
static_assert(::std::is_trivially_copyable<cxx14::defer_lock_t>::value
                == ::std::is_trivially_copyable<::std::defer_lock_t>::value,
              "defer_lock_t is_trivially_copyable 与 ::std 对拍");
static_assert(::std::is_trivially_copyable<cxx14::try_to_lock_t>::value
                == ::std::is_trivially_copyable<::std::try_to_lock_t>::value,
              "try_to_lock_t is_trivially_copyable 与 ::std 对拍");
static_assert(::std::is_trivially_copyable<cxx14::adopt_lock_t>::value
                == ::std::is_trivially_copyable<::std::adopt_lock_t>::value,
              "adopt_lock_t is_trivially_copyable 与 ::std 对拍");
static_assert(::std::is_pod<cxx14::defer_lock_t>::value
                == ::std::is_pod<::std::defer_lock_t>::value,
              "defer_lock_t is_pod 与 GCC 6.4/::std 对拍");
static_assert(::std::is_pod<cxx14::try_to_lock_t>::value
                == ::std::is_pod<::std::try_to_lock_t>::value,
              "try_to_lock_t is_pod 与 GCC 6.4/::std 对拍");
static_assert(::std::is_pod<cxx14::adopt_lock_t>::value
                == ::std::is_pod<::std::adopt_lock_t>::value,
              "adopt_lock_t is_pod 与 GCC 6.4/::std 对拍");
static_assert(::std::is_nothrow_default_constructible<cxx14::defer_lock_t>::value,
              "defer_lock_t 默认构造应 noexcept（GCC 6.4 = default）");
static_assert(::std::is_nothrow_default_constructible<cxx14::try_to_lock_t>::value,
              "try_to_lock_t 默认构造应 noexcept（GCC 6.4 = default）");
static_assert(::std::is_nothrow_default_constructible<cxx14::adopt_lock_t>::value,
              "adopt_lock_t 默认构造应 noexcept（GCC 6.4 = default）");
static_assert(::std::is_standard_layout<cxx14::defer_lock_t>::value
                && ::std::is_standard_layout<cxx14::try_to_lock_t>::value
                && ::std::is_standard_layout<cxx14::adopt_lock_t>::value,
              "锁标签应 standard layout");
static_assert(::std::is_literal_type<cxx14::defer_lock_t>::value
                && ::std::is_literal_type<cxx14::try_to_lock_t>::value
                && ::std::is_literal_type<cxx14::adopt_lock_t>::value,
              "锁标签应为字面类型");
static_assert(::std::is_empty<cxx14::defer_lock_t>::value
                && ::std::is_empty<cxx14::try_to_lock_t>::value
                && ::std::is_empty<cxx14::adopt_lock_t>::value,
              "锁标签应为空类型");
static_assert(sizeof(cxx14::defer_lock_t) == sizeof(::std::defer_lock_t)
                && sizeof(cxx14::try_to_lock_t) == sizeof(::std::try_to_lock_t)
                && sizeof(cxx14::adopt_lock_t) == sizeof(::std::adopt_lock_t),
              "锁标签 sizeof 与 ::std 对拍");
static_assert(alignof(cxx14::defer_lock_t) == alignof(::std::defer_lock_t)
                && alignof(cxx14::try_to_lock_t) == alignof(::std::try_to_lock_t)
                && alignof(cxx14::adopt_lock_t) == alignof(::std::adopt_lock_t),
              "锁标签 alignof 与 ::std 对拍");
constexpr cxx14::defer_lock_t const_defer_lock = cxx14::defer_lock_t();
constexpr cxx14::try_to_lock_t const_try_to_lock = cxx14::try_to_lock_t();
constexpr cxx14::adopt_lock_t const_adopt_lock = cxx14::adopt_lock_t();
static_assert(::std::is_same<decltype(&cxx14::defer_lock),
                             const cxx14::defer_lock_t *>::value,
              "defer_lock 常量类型应为 const defer_lock_t");
static_assert(::std::is_same<decltype(&cxx14::try_to_lock),
                             const cxx14::try_to_lock_t *>::value,
              "try_to_lock 常量类型应为 const try_to_lock_t");
static_assert(::std::is_same<decltype(&cxx14::adopt_lock),
                             const cxx14::adopt_lock_t *>::value,
              "adopt_lock 常量类型应为 const adopt_lock_t");

TEST(ConcurrencyTypeMemberAttr, LockTagTraitsAndConstantsMatchGcc64)
{
  cxx14::defer_lock_t d;
  cxx14::try_to_lock_t t;
  cxx14::adopt_lock_t a;
  (void)d;
  (void)t;
  (void)a;
  EXPECT_EQ(&cxx14::defer_lock, &cxx14::defer_lock);
  EXPECT_EQ(&cxx14::try_to_lock, &cxx14::try_to_lock);
  EXPECT_EQ(&cxx14::adopt_lock, &cxx14::adopt_lock);
  EXPECT_NE(static_cast<const void *>(&cxx14::defer_lock),
            static_cast<const void *>(&cxx14::try_to_lock));
  EXPECT_NE(static_cast<const void *>(&cxx14::try_to_lock),
            static_cast<const void *>(&cxx14::adopt_lock));
  (void)const_defer_lock;
  (void)const_try_to_lock;
  (void)const_adopt_lock;
}

static_assert(::std::is_trivially_copyable<cxx14::mutex>::value
                  || !::std::is_trivially_copyable<::std::mutex>::value,
              "mutex trivially copyable when host std::mutex is (GCC 6.4 baseline)");
static_assert(::std::is_trivially_copyable<cxx14::once_flag>::value
                  || !::std::is_trivially_copyable<::std::once_flag>::value,
              "once_flag trivially copyable when host std::once_flag is (GCC 6.4 baseline)");
static_assert(::std::is_trivially_destructible<cxx14::mutex>::value,
              "mutex 平凡析构（GCC 6.4 ~mutex() = default）");
static_assert(::std::is_trivially_destructible<cxx14::once_flag>::value,
              "once_flag 平凡析构（GCC 6.4 默认化析构）");
static_assert(::std::is_literal_type<cxx14::mutex>::value,
              "mutex 为 literal 类型（GCC 6.4 静态初始化路径）");
static_assert(::std::is_literal_type<cxx14::once_flag>::value,
              "once_flag 为 literal 类型（GCC 6.4 静态初始化路径）");
static_assert(::std::is_standard_layout<cxx14::mutex>::value
                && ::std::is_standard_layout<cxx14::once_flag>::value,
              "mutex/once_flag 应 standard layout（GCC 6.4）");
static_assert(!::std::is_copy_constructible<cxx14::mutex>::value
                && !::std::is_copy_assignable<cxx14::mutex>::value,
              "mutex 不可拷贝（= delete）");
static_assert(!::std::is_copy_constructible<cxx14::once_flag>::value
                && !::std::is_copy_assignable<cxx14::once_flag>::value,
              "once_flag 不可拷贝（= delete）");
static_assert(::std::is_nothrow_default_constructible<cxx14::mutex>::value
                && ::std::is_nothrow_default_constructible<cxx14::once_flag>::value,
              "mutex/once_flag 默认构造应 noexcept");
static_assert(::std::is_nothrow_destructible<cxx14::mutex>::value
                && ::std::is_nothrow_destructible<cxx14::once_flag>::value,
              "mutex/once_flag 析构应 noexcept");
static_assert(sizeof(cxx14::once_flag)
                >= sizeof(cxx14::mutex) + sizeof(cxx14::condition_variable)
                   + sizeof(int),
              "B 边界：once_flag 含 mutex+condition_variable+int 三成员载体");

TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)
{
  mutex_type m;
  m.lock();
  m.unlock();
  {
    cxx14::unique_lock<mutex_type> lk(m);
    EXPECT_TRUE(lk.owns_lock());
  }
  cxx14::once_flag flag;
  int calls = 0;
  cxx14::call_once(flag, [&calls]() { ++calls; });
  cxx14::call_once(flag, [&calls]() { ++calls; });
  EXPECT_EQ(1, calls);
}

static_assert(!::std::is_copy_constructible<cxx14::recursive_mutex>::value
                && !::std::is_copy_assignable<cxx14::recursive_mutex>::value,
              "recursive_mutex 不可拷贝");
static_assert(!::std::is_copy_constructible<cxx14::timed_mutex>::value
                && !::std::is_copy_assignable<cxx14::timed_mutex>::value,
              "timed_mutex 不可拷贝");
static_assert(!::std::is_copy_constructible<cxx14::recursive_timed_mutex>::value
                && !::std::is_copy_assignable<cxx14::recursive_timed_mutex>::value,
              "recursive_timed_mutex 不可拷贝");
static_assert(!::std::is_copy_constructible<shared_timed_mutex_type>::value
                && !::std::is_copy_assignable<shared_timed_mutex_type>::value,
              "shared_timed_mutex 不可拷贝");
static_assert(::std::is_nothrow_default_constructible<cxx14::recursive_mutex>::value
                && ::std::is_nothrow_default_constructible<cxx14::timed_mutex>::value
                && ::std::is_nothrow_default_constructible<cxx14::recursive_timed_mutex>::value
                && ::std::is_nothrow_default_constructible<shared_timed_mutex_type>::value,
              "互斥量族默认构造应 noexcept");
static_assert(::std::is_standard_layout<cxx14::recursive_mutex>::value
                && ::std::is_standard_layout<cxx14::timed_mutex>::value
                && ::std::is_standard_layout<cxx14::recursive_timed_mutex>::value
                && ::std::is_standard_layout<shared_timed_mutex_type>::value,
              "互斥量族应 standard layout（与 GCC 6.4/::std 一致）");
static_assert(!::std::is_literal_type<cxx14::recursive_mutex>::value
                && !::std::is_literal_type<cxx14::timed_mutex>::value
                && !::std::is_literal_type<cxx14::recursive_timed_mutex>::value
                && !::std::is_literal_type<shared_timed_mutex_type>::value,
              "B 边界：recursive/timed/shared_timed 非 literal（GCC 6.4 为 literal）");
static_assert(!::std::is_trivially_destructible<cxx14::recursive_mutex>::value
                && !::std::is_trivially_destructible<cxx14::timed_mutex>::value
                && !::std::is_trivially_destructible<cxx14::recursive_timed_mutex>::value
                && !::std::is_trivially_destructible<shared_timed_mutex_type>::value,
              "B 边界：recursive/timed/shared_timed 析构非平凡（GCC 6.4 平凡）");

TEST(ConcurrencyTypeMemberAttr, MutexFamilyStandardBehavior)
{
  cxx14::recursive_mutex rm;
  rm.lock();
  rm.lock();
  rm.unlock();
  rm.unlock();

  cxx14::timed_mutex tm;
  EXPECT_TRUE(tm.try_lock_for(cxx14::chrono::milliseconds(0)));
  tm.unlock();

  shared_timed_mutex_type sm;
  {
    cxx14::shared_lock<shared_timed_mutex_type> r1(sm);
    cxx14::shared_lock<shared_timed_mutex_type> r2(sm);
    EXPECT_TRUE(r1.owns_lock());
    EXPECT_TRUE(r2.owns_lock());
  }
  {
    cxx14::unique_lock<shared_timed_mutex_type> w(sm,
        cxx14::try_to_lock);
    EXPECT_TRUE(w.owns_lock());
  }
  struct derived_mutex : cxx14::mutex { };
  derived_mutex dm;
  dm.lock();
  dm.unlock();
  EXPECT_FALSE(::std::is_final<derived_mutex>::value);
}

static_assert(::std::is_same<decltype(~::std::declval<cxx14::launch const &>()),
                             cxx14::launch>::value,
              "launch operator~ 返回类型应为 launch（GCC 6.4 future:151-152）");
static_assert(::std::is_same<decltype(~cxx14::launch::async),
                             cxx14::launch>::value,
              "launch::_enum 操作数经混合重载也应返回 launch");
static_assert(static_cast<int>(~cxx14::launch::async) == -2
                && static_cast<int>(~cxx14::launch::deferred) == -3
                && static_cast<int>(~cxx14::launch::any) == -4,
              "~ 值应与 GCC 6.4（int 按位取反）一致：-2/-3/-4");
static_assert(static_cast<int>(cxx14::launch::async & cxx14::launch::deferred) == 0
                && static_cast<int>(cxx14::launch::async | cxx14::launch::deferred) == 3,
              "launch 位运算值与 GCC 6.4/本库 any 扩展口径一致");
static_assert(::std::is_same<decltype(cxx14::launch::async & cxx14::launch::deferred),
                             cxx14::launch>::value,
              "launch operator& 返回 launch");
static_assert(!::std::is_enum<cxx14::future_errc>::value
                && ::std::is_enum<::std::future_errc>::value
                && !::std::is_trivial<cxx14::future_errc>::value
                && ::std::is_trivial<::std::future_errc>::value,
              "B 边界：future_errc 为 struct 模拟（GCC 6.4 为 enum class）");
static_assert(!::std::is_enum<cxx14::launch>::value
                && ::std::is_enum<::std::launch>::value
                && !::std::is_pod<cxx14::launch>::value
                && ::std::is_pod<::std::launch>::value,
              "B 边界：launch 为 struct 模拟（GCC 6.4 为 enum class）");
static_assert(!::std::is_enum<cxx14::future_status>::value
                && ::std::is_enum<::std::future_status>::value
                && !::std::is_trivially_default_constructible<cxx14::future_status>::value
                && ::std::is_trivially_default_constructible<::std::future_status>::value,
              "B 边界：future_status 为 struct 模拟（GCC 6.4 为 enum class）");
static_assert(!::std::is_enum<cxx14::cv_status>::value
                && ::std::is_enum<::std::cv_status>::value
                && ::std::is_literal_type<cxx14::cv_status>::value
                && ::std::is_trivially_copyable<cxx14::cv_status>::value
                && !::std::is_trivial<cxx14::cv_status>::value
                && ::std::is_trivial<::std::cv_status>::value
                && !::std::is_trivially_default_constructible<cxx14::cv_status>::value,
              "B 边界：cv_status 为 struct 模拟但保持 literal/trivially copyable");
static_assert(::std::is_literal_type<cxx14::future_errc>::value
                && ::std::is_trivially_copyable<cxx14::future_errc>::value
                && ::std::is_literal_type<cxx14::launch>::value
                && ::std::is_trivially_copyable<cxx14::launch>::value
                && ::std::is_literal_type<cxx14::future_status>::value
                && ::std::is_trivially_copyable<cxx14::future_status>::value
                && ::std::is_literal_type<::std::future_errc>::value
                && ::std::is_literal_type<::std::launch>::value
                && ::std::is_literal_type<::std::future_status>::value,
              "四载体与 GCC 6.4/::std 同为 literal/trivially copyable");
static_assert(sizeof(cxx14::future_errc) == sizeof(::std::future_errc)
                && sizeof(cxx14::launch) == sizeof(::std::launch)
                && sizeof(cxx14::future_status) == sizeof(::std::future_status)
                && sizeof(cxx14::cv_status) == sizeof(::std::cv_status)
                && alignof(cxx14::future_errc) == alignof(::std::future_errc)
                && alignof(cxx14::launch) == alignof(::std::launch)
                && alignof(cxx14::future_status) == alignof(::std::future_status)
                && alignof(cxx14::cv_status) == alignof(::std::cv_status),
              "四枚举载体 sizeof/alignof 与 GCC 6.4/::std 对拍");

TEST(ConcurrencyTypeMemberAttr, LaunchTildeAndCarrierBoundary)
{
  cxx14::launch a = ~cxx14::launch(cxx14::launch::async);
  cxx14::launch d = ~cxx14::launch::deferred;
  EXPECT_EQ(-2, static_cast<int>(a));
  EXPECT_EQ(-3, static_cast<int>(d));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async | cxx14::launch::deferred));
}

typedef cxx14::unique_lock<cxx14::mutex> unique_lock_type;
typedef cxx14::shared_lock<shared_timed_mutex_type> shared_lock_type;
static_assert(!::std::is_move_constructible<cxx14::thread>::value
                && !::std::is_move_assignable<cxx14::thread>::value
                && ::std::is_move_constructible<::std::thread>::value
                && ::std::is_move_assignable<::std::thread>::value,
              "B 边界：thread 用 tag<thread> 载体移动（::std 为 move ctor/assign）");
static_assert(!::std::is_move_constructible<cxx14::promise<int> >::value
                && !::std::is_move_assignable<cxx14::promise<int> >::value
                && ::std::is_move_constructible<::std::promise<int> >::value
                && ::std::is_move_assignable<::std::promise<int> >::value,
              "B 边界：promise 用 tag<promise> 载体移动");
static_assert(!::std::is_move_assignable<cxx14::future<int> >::value
                && ::std::is_move_assignable<::std::future<int> >::value,
              "B 边界：future 移动赋值经 tag<future>（无 move assignment）");
static_assert(!::std::is_move_constructible<cxx14::packaged_task<int()> >::value
                && !::std::is_move_assignable<cxx14::packaged_task<int()> >::value
                && ::std::is_move_constructible<::std::packaged_task<int()> >::value
                && ::std::is_move_assignable<::std::packaged_task<int()> >::value,
              "B 边界：packaged_task 用 tag<packaged_task> 载体移动");
static_assert(!::std::is_move_constructible<unique_lock_type>::value
                && !::std::is_move_assignable<unique_lock_type>::value
                && ::std::is_move_constructible<::std::unique_lock<::std::mutex> >::value
                && ::std::is_move_assignable<::std::unique_lock<::std::mutex> >::value,
              "B 边界：unique_lock 用 tag<unique_lock> 载体移动");
static_assert(!::std::is_move_constructible<shared_lock_type>::value
                && !::std::is_move_assignable<shared_lock_type>::value
                && ::std::is_move_constructible<
                     ::std::shared_lock<::std::shared_timed_mutex> >::value
                && ::std::is_move_assignable<
                     ::std::shared_lock<::std::shared_timed_mutex> >::value,
              "B 边界：shared_lock 用 tag<shared_lock> 载体移动");
static_assert(::std::is_same<decltype(cxx14::move(::std::declval<cxx14::thread&>())),
                             cxx14::tag<cxx14::thread> >::value
                && ::std::is_same<
                     decltype(cxx14::move(::std::declval<cxx14::promise<int>&>())),
                     cxx14::tag<cxx14::promise<int> > >::value
                && ::std::is_same<
                     decltype(cxx14::move(::std::declval<cxx14::future<int>&>())),
                     cxx14::tag<cxx14::future<int> > >::value
                && ::std::is_same<
                     decltype(cxx14::move(::std::declval<unique_lock_type&>())),
                     cxx14::tag<unique_lock_type> >::value,
              "cxx14::move(左值) 返回 tag<X> 载体（非 T&&）");

TEST(ConcurrencyTypeMemberAttr, TagMoveDerivedTraitsAreBoundary)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::promise<int> p2(cxx14::move(p));
  p2.set_value(7);
  cxx14::future<int> f2;
  f2 = cxx14::move(f);
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());
  EXPECT_EQ(7, f2.get());
}

}
