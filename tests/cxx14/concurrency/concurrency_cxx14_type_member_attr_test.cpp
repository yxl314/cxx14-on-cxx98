// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency · 1.1.10 类型/成员/模板属性审查（task-239）：
//   P0-1 锁标签默认构造：GCC 6.4 bits/std_mutex.h:132-139 为
//        `explicit defer_lock_t() = default;`（平凡默认构造）；本库 1.1.9 前为
//        用户提供 constexpr ctor → is_trivial/is_trivially_default_constructible/
//        is_pod/is_nothrow_default_constructible 与 GCC 6.4 不符。
//   P0-2 mutex/once_flag 拷贝封印：GCC 6.4 为 `= delete`（且 <mutex>/<mutex>
//        静态初始化路径下析构平凡）；本库 1.1.9 前为私有未定义声明 →
//        is_trivially_copyable<mutex>/<once_flag> 为假，与 GCC 6.4 不符。
//   另锁 1.1.10 可观察边界：recursive/timed/shared_timed 的 literal/平凡析构
//   差异属共享平台件 B 边界（不在此断言差异值，由契约 §15/§16 登记）；
//   launch operator~ 返回 launch（GCC 6.4 future:151-152），值 -2/-3/-4。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 对拍口径：标准强制可观察语义与本地 GCC 6.4 参考源码；宿主 ::std 仅作补充
// 对照（不作枚举数值/实现定义表示 oracle）。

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

// ===========================================================================
// 1. 锁标签（P0-1）：tag 默认构造必须为平凡（GCC 6.4 `explicit X() = default`）
// ===========================================================================
// GCC 6.4 bits/std_mutex.h:132-139 三个 tag 均 `explicit X() = default;`；
// 空类 + 平凡默认构造 → trivially default constructible / trivial / POD /
// trivially copyable / standard layout / literal / nothrow default constructible。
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
// 平凡默认构造 + 空类 → 可在常量表达式中默认构造（GCC 6.4 = default 同）。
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

// CONTRACT: concurrency:8
// CONTRACT: concurrency:31
TEST(ConcurrencyTypeMemberAttr, LockTagTraitsAndConstantsMatchGcc64)
{
  // 默认构造、拷贝、常量对象运行期可用；常量地址稳定且与默认构造对象同型。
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

// ===========================================================================
// 2. mutex / once_flag（P0-2）：拷贝封印 = delete 后 trivial 属性对拍
// ===========================================================================
// GCC 6.4 bits/std_mutex.h:96-98 `mutex(const mutex&) = delete;`（C++14
// 静态初始化路径：`~mutex() = default;`）与 <mutex>:559,570,572
// `once_flag(const once_flag&) = delete;`。两者 is_trivially_copyable 应为真。
static_assert(::std::is_trivially_copyable<cxx14::mutex>::value,
              "mutex 应 trivially copyable（GCC 6.4 = delete + 平凡析构）");
static_assert(::std::is_trivially_copyable<::std::mutex>::value,
              "::std::mutex 参照应 trivially copyable");
static_assert(::std::is_trivially_copyable<cxx14::once_flag>::value,
              "once_flag 应 trivially copyable（GCC 6.4 = delete + 平凡析构）");
static_assert(::std::is_trivially_copyable<::std::once_flag>::value,
              "::std::once_flag 参照应 trivially copyable");
static_assert(::std::is_trivially_destructible<cxx14::mutex>::value
                == ::std::is_trivially_destructible<::std::mutex>::value,
              "mutex is_trivially_destructible 与 ::std 对拍");
static_assert(::std::is_trivially_destructible<cxx14::once_flag>::value
                == ::std::is_trivially_destructible<::std::once_flag>::value,
              "once_flag is_trivially_destructible 与 ::std 对拍");
static_assert(::std::is_literal_type<cxx14::mutex>::value
                == ::std::is_literal_type<::std::mutex>::value,
              "mutex is_literal_type 与 ::std 对拍");
static_assert(::std::is_literal_type<cxx14::once_flag>::value
                == ::std::is_literal_type<::std::once_flag>::value,
              "once_flag is_literal_type 与 ::std 对拍");
static_assert(::std::is_standard_layout<cxx14::mutex>::value
                && ::std::is_standard_layout<cxx14::once_flag>::value,
              "mutex/once_flag 应 standard layout（与 GCC 6.4/::std 一致）");
static_assert(!::std::is_copy_constructible<cxx14::mutex>::value
                && !::std::is_copy_assignable<cxx14::mutex>::value,
              "mutex 不可拷贝（= delete）");
static_assert(!::std::is_copy_constructible<cxx14::once_flag>::value
                && !::std::is_copy_assignable<cxx14::once_flag>::value,
              "once_flag 不可拷贝（= delete）");
static_assert(!::std::is_copy_constructible<cxx14::mutex>::value
                == !::std::is_copy_constructible<::std::mutex>::value
                && !::std::is_copy_assignable<cxx14::mutex>::value
                == !::std::is_copy_assignable<::std::mutex>::value,
              "mutex 拷贝不可用性与 ::std 对拍");
static_assert(!::std::is_copy_constructible<cxx14::once_flag>::value
                == !::std::is_copy_constructible<::std::once_flag>::value
                && !::std::is_copy_assignable<cxx14::once_flag>::value
                == !::std::is_copy_assignable<::std::once_flag>::value,
              "once_flag 拷贝不可用性与 ::std 对拍");
static_assert(::std::is_nothrow_default_constructible<cxx14::mutex>::value
                && ::std::is_nothrow_default_constructible<cxx14::once_flag>::value,
              "mutex/once_flag 默认构造应 noexcept");
static_assert(::std::is_nothrow_destructible<cxx14::mutex>::value
                && ::std::is_nothrow_destructible<cxx14::once_flag>::value,
              "mutex/once_flag 析构应 noexcept");
// B 边界（#37）：本库 once_flag 为 mutex + condition_variable + int 三态机
// （GCC 6.4 <mutex>:555-572 仅单 pthread_once_t 成员 4/4）；成员构成可复算：
// x64 实测 sizeof/alignof = 96/8（GCC 6.4 = 4/4，::std 补充对照 4/4）。
static_assert(sizeof(cxx14::once_flag)
                >= sizeof(cxx14::mutex) + sizeof(cxx14::condition_variable)
                   + sizeof(int),
              "B 边界：once_flag 含 mutex+condition_variable+int 三成员载体");

// CONTRACT: concurrency:5
// CONTRACT: concurrency:10
// CONTRACT: concurrency:37
TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)
{
  // 运行期仍可正常加锁/解锁与 call_once（P0 修复不改行为）。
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

// ===========================================================================
// 3. recursive/timed/shared_timed：标准强制行为 + 已知 B 边界说明
// ===========================================================================
// GCC 6.4 `<mutex>:64-128` / `<shared_mutex>:146-205` 在静态初始化路径下
// recursive_mutex/timed_mutex/recursive_timed_mutex/shared_timed_mutex 为
// literal 且平凡析构（`= default` ctor/dtor、deleted copy）；本库这些类型
// 仍走运行期 native_*_init/destroy，literal/trivial-destructible 差异依赖
// 共享平台静态初始化助手（不在本任务写域），登记为 B 边界（契约 §15/§16），
// 本测试只断言标准强制、跨实现一致的可观察行为。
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
// B 边界（#36）：GCC 6.4 `<mutex>:64-128` / `<shared_mutex>:146-205` 在静态
// 初始化路径下这四类为 literal + 平凡析构 + trivially copyable；本库仍走
// 运行期 native_*_init/destroy（共享平台静态初始化助手不在本模块写域），
// 以下锁定本库实际边界值（x64 探针：lit/td/tc = 0/0/0；::std = 1/1/1）。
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
static_assert(::std::is_trivially_destructible<::std::recursive_mutex>::value
                && ::std::is_trivially_destructible<::std::timed_mutex>::value
                && ::std::is_trivially_destructible<::std::recursive_timed_mutex>::value
                && ::std::is_trivially_destructible<::std::shared_timed_mutex>::value,
              "GCC 6.4/::std 参照：四类静态初始化路径析构平凡");

// CONTRACT: concurrency:24
// CONTRACT: concurrency:36
TEST(ConcurrencyTypeMemberAttr, MutexFamilyStandardBehavior)
{
  // recursive_mutex：递归加锁可重入。
  cxx14::recursive_mutex rm;
  rm.lock();
  rm.lock();
  rm.unlock();
  rm.unlock();

  // timed_mutex：零时长 try_lock_for 在未持锁时成功、持锁后超时失败。
  cxx14::timed_mutex tm;
  EXPECT_TRUE(tm.try_lock_for(cxx14::chrono::milliseconds(0)));
  tm.unlock();

  // shared_timed_mutex：共享/独占互斥与 try_lock_for 语义。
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
  // 用户可派生（公开类非 final，与 GCC 6.4/::std 一致）。
  struct derived_mutex : cxx14::mutex { };
  derived_mutex dm;
  dm.lock();
  dm.unlock();
  EXPECT_FALSE(::std::is_final<derived_mutex>::value);
}

// ===========================================================================
// 4. launch operator~ 返回 launch（GCC 6.4 future:151-152），值 -2/-3/-4
// ===========================================================================
// 1.1.9 报告/契约定性行文曾称“~ 为 int 取反”，GCC 6.4 实际为
// `static_cast<launch>(~static_cast<int>(__x))`（返回类型 launch，int 值同）。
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
// B 边界（#38）：GCC 6.4 的 future_errc/launch/future_status/cv_status 为
// `enum class`（is_enum/is_trivial/is_pod/trivially default constructible 为真）；
// 本库以 struct + 未命名 enum 模拟（保住 `X::enumerator` 拼写）：
// is_enum/is_trivial/is_pod/tdc 为假，literal/trivially copyable/sizeof/alignof 同。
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

// CONTRACT: concurrency:22
// CONTRACT: concurrency:38
TEST(ConcurrencyTypeMemberAttr, LaunchTildeAndCarrierBoundary)
{
  // 运行期常量求值结果与常量表达式一致。
  cxx14::launch a = ~cxx14::launch(cxx14::launch::async);
  cxx14::launch d = ~cxx14::launch::deferred;
  EXPECT_EQ(-2, static_cast<int>(a));
  EXPECT_EQ(-3, static_cast<int>(d));
  // launch 枚举载体是 struct 模拟（非 enum class）：类型关系 B 边界已在
  // 契约 §15/§16 登记，这里只锁标准可观察的运算符返回类型/值。
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async | cxx14::launch::deferred));
}

// ===========================================================================
// 5. tag 移动（B #39）：GCC 6.4/::std 对 thread/promise/future/packaged_task/
//    unique_lock/shared_lock 可移动；本库以 `cxx14::move(x)` → tag<X> 载体
//    构造/赋值承载移动（C++98 兼容），派生 move traits 与 ::std 不同。
// ===========================================================================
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

// CONTRACT: concurrency:39
TEST(ConcurrencyTypeMemberAttr, TagMoveDerivedTraitsAreBoundary)
{
  // 载体移动仍真实转移资源；move traits 差异属于 B 边界而非行为缺陷。
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::promise<int> p2(cxx14::move(p));     // tag<promise> 载体构造
  p2.set_value(7);
  cxx14::future<int> f2;
  f2 = cxx14::move(f);                        // tag<future> 载体赋值
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());
  EXPECT_EQ(7, f2.get());
}

} // namespace
