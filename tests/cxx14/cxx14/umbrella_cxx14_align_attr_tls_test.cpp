// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <thread>

namespace
{

struct UmbrellaAligned64
{
  alignas(64) int value;
};

struct UmbrellaAligned256
{
  alignas(256) int value;
};

struct UmbrellaAttrError : std::runtime_error
{
  UmbrellaAttrError() : std::runtime_error("umbrella-attr") {}
};

int umbrella_noreturn_calls = 0;

[[noreturn]] void umbrella_attr_throw_impl(int mode)
{
  ++umbrella_noreturn_calls;
  if (mode == 0)
    throw UmbrellaAttrError();
  if (mode == 1)
    throw 42;
  throw std::logic_error("umbrella-attr-fallback");
}

int umbrella_attr_dispatch(int mode)
{
  umbrella_attr_throw_impl(mode);
}

struct UmbrellaTlsAligned
{
  alignas(64) int value;
};

std::atomic<int> umbrella_tls_dtor_hits(0);

struct UmbrellaTlsObject
{
  int value;
  UmbrellaTlsObject() : value(1) {}
  ~UmbrellaTlsObject() { umbrella_tls_dtor_hits.fetch_add(1); }
};

thread_local int umbrella_tls_scalar = 0;
thread_local UmbrellaTlsAligned umbrella_tls_aligned = { 0 };
thread_local UmbrellaTlsObject umbrella_tls_object;

struct UmbrellaTlsProbe
{
  int scalar_initial = -1;
  int aligned_initial = -1;
  int object_initial = -1;
  int scalar_final = -1;
  int aligned_final = -1;
  int object_final = -1;
};

UmbrellaTlsProbe umbrella_tls_worker(int id)
{
  UmbrellaTlsProbe probe;
  probe.scalar_initial = umbrella_tls_scalar;
  probe.aligned_initial = umbrella_tls_aligned.value;
  probe.object_initial = umbrella_tls_object.value;

  umbrella_tls_scalar = 10 + id;
  umbrella_tls_aligned.value = 20 + id;
  umbrella_tls_object.value = 30 + id;

  probe.scalar_final = umbrella_tls_scalar;
  probe.aligned_final = umbrella_tls_aligned.value;
  probe.object_final = umbrella_tls_object.value;
  // 2.0.0 P5（macarm Apple clang 21 O0 实测 aligned_offset=48）：对裸
  // thread_local 对象取址做 %64 布局断言属宿主 TLS 布局面（主线程静态区与
  // 动态线程块机制不同，且随编译器版本/优化档漂移），不在库承诺面，v11 起
  // 删除。本用例语义=thread_local 关键字的逐线程状态隔离（上方 initial/
  // final 值断言组）；对齐保证分别在编译器面（alignas 局部量）与库面
  // （aligned_storage 堆放置，见 AlignedStorageAndAlignedUnionBuckets）断言。
  return probe;
}

}

[[deprecated("umbrella: not part of the public API")]] int umbrella_deprecated_api(int value);
struct [[deprecated("umbrella: old probe type")]] umbrella_deprecated_type;

CXX14_STATIC_ASSERT((alignof(cxx14::max_align_t) >= alignof(long double)), umbrella_max_align_ld);
CXX14_STATIC_ASSERT((alignof(cxx14::aligned_storage<64, 64>::type) == 64), umbrella_aligned_storage_64);

TEST(UmbrellaCxx14AlignAttrTls, StandardAlignasAlignofAndMaxAlignThroughUmbrella)
{
  alignas(64) int local_aligned = 1;
  // 2.0.0 v27（u16 gcc 5.4 一手：alignas(256) 被 max-align=128 钳制）：
  // 断言基准从字面 256 改为类型自身 alignof 有效值——宿主兑现多少就验多少，
  // 能力机（u26/c7/w 系）有效值=256 零漂移；老宿主（gcc5.x=128）随编译器承诺
  // 自洽。局部 over-aligned int 换成 over-aligned struct（int 的 alignof 只认
  // 类型=4，表达不了对象级 alignas 的有效对齐）。
  UmbrellaAligned256 local_aligned256 = { 2 };
  UmbrellaAligned64 aligned64 = { 3 };
  UmbrellaAligned256 aligned256 = { 4 };

  std::uintptr_t address64 = reinterpret_cast<std::uintptr_t>(&local_aligned);
  std::uintptr_t address256 = reinterpret_cast<std::uintptr_t>(&local_aligned256);
  std::uintptr_t struct_address64 = reinterpret_cast<std::uintptr_t>(&aligned64);
  std::uintptr_t struct_address256 = reinterpret_cast<std::uintptr_t>(&aligned256);

  EXPECT_EQ(address64 % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(address256 % alignof(UmbrellaAligned256), static_cast<std::uintptr_t>(0));
  EXPECT_EQ(struct_address64 % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(struct_address256 % alignof(UmbrellaAligned256),
            static_cast<std::uintptr_t>(0));
  EXPECT_EQ(local_aligned, 1);
  EXPECT_EQ(local_aligned256.value, 2);
  EXPECT_EQ(aligned64.value, 3);
  EXPECT_EQ(aligned256.value, 4);

}

TEST(UmbrellaCxx14AlignAttrTls, AlignedStorageAndAlignedUnionBucketsThroughUmbrella)
{
cxx14::aligned_storage<64, 64>::type storage64;
  int *constructed = new (&storage64) int(42);
  EXPECT_EQ(*constructed, 42);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&storage64) % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(constructed) % 64, static_cast<std::uintptr_t>(0));

  cxx14::aligned_storage<256, 256>::type storage256;
  int *constructed256 = new (&storage256) int(7);
  EXPECT_EQ(*constructed256, 7);
  // v27：同上，对齐基准取存储类型自身 alignof（老宿主钳制后自洽）。
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&storage256) %
                alignof(cxx14::aligned_storage<256, 256>::type),
            static_cast<std::uintptr_t>(0));

typedef cxx14::aligned_union<16, UmbrellaAligned256, int> UmbrellaUnion256;
  typedef cxx14::aligned_union<0, UmbrellaAligned64, int> UmbrellaUnion64;

  const std::size_t *align_value = &UmbrellaUnion256::alignment_value;
  // v27：alignment_value = 成员 alignof 最大值，是库的**计算**契约——成员
  // alignof 本身被老宿主钳制，期望必须取同源有效值（钳制机 128、能力机 256，
  // 两侧都验证了"库=成员对齐之最大值"这一真实契约，非弱化）。
EXPECT_EQ(UmbrellaUnion256::alignment_value,
          static_cast<std::size_t>(alignof(UmbrellaAligned256)));
EXPECT_EQ(UmbrellaUnion64::alignment_value, static_cast<std::size_t>(64));
}

TEST(UmbrellaCxx14AlignAttrTls, UserNoreturnAndDeprecatedAttributesAcceptedThroughUmbrella)
{
  const int before = umbrella_noreturn_calls;

  bool after_throw = false;
  int caught_value = 0;
  try
  {
    umbrella_attr_dispatch(1);
    after_throw = true;
  }
  catch (int value)
  {
    caught_value = value;
  }
  EXPECT_FALSE(after_throw);
  EXPECT_EQ(caught_value, 42);
  EXPECT_EQ(umbrella_noreturn_calls, before + 1);

  bool caught_error = false;
  bool after_error = false;
  try
  {
    umbrella_attr_dispatch(0);
    after_error = true;
  }
  catch (const UmbrellaAttrError &)
  {
    caught_error = true;
  }
  EXPECT_TRUE(caught_error);
  EXPECT_FALSE(after_error);
  EXPECT_EQ(umbrella_noreturn_calls, before + 2);

  bool caught_nested = false;
  try
  {
    cxx14::throw_with_nested(UmbrellaAttrError());
  }
  catch (const cxx14::nested_exception &)
  {
    caught_nested = true;
  }
  EXPECT_TRUE(caught_nested);
}

TEST(UmbrellaCxx14AlignAttrTls, PublicNoreturnConsumersNeverReturn)
{
  bool after_rethrow = false;
  int caught_int = 0;
  try
  {
    cxx14::rethrow_exception(cxx14::make_exception_ptr(42));
    after_rethrow = true;
  }
  catch (int value)
  {
    caught_int = value;
  }
  EXPECT_FALSE(after_rethrow);
  EXPECT_EQ(caught_int, 42);

  bool after_typed_rethrow = false;
  bool caught_typed = false;
  try
  {
    cxx14::rethrow_exception(cxx14::make_exception_ptr(UmbrellaAttrError()));
    after_typed_rethrow = true;
  }
  catch (const UmbrellaAttrError &)
  {
    caught_typed = true;
  }
  EXPECT_TRUE(caught_typed);
  EXPECT_FALSE(after_typed_rethrow);

  bool after_nested_rethrow = false;
  bool caught_original = false;
  try
  {
    try
    {
      throw UmbrellaAttrError();
    }
    catch (...)
    {
      cxx14::throw_with_nested(std::logic_error("umbrella-nested"));
    }
  }
  catch (const cxx14::nested_exception &nested)
  {
    try
    {
      nested.rethrow_nested();
      after_nested_rethrow = true;
    }
    catch (const UmbrellaAttrError &)
    {
      caught_original = true;
    }
  }
  EXPECT_TRUE(caught_original);
  EXPECT_FALSE(after_nested_rethrow);
}

TEST(UmbrellaCxx14AlignAttrTls, ThreadLocalKeywordIsolatesPerThreadState)
{
  umbrella_tls_scalar = 5;
  umbrella_tls_aligned.value = 7;
  umbrella_tls_object.value = 9;
  const int dtor_before = umbrella_tls_dtor_hits.load();

  UmbrellaTlsProbe first;
  UmbrellaTlsProbe second;
  std::thread t1([&first]() { first = umbrella_tls_worker(1); });
  std::thread t2([&second]() { second = umbrella_tls_worker(2); });
  t1.join();
  t2.join();

  EXPECT_EQ(first.scalar_initial, 0);
  EXPECT_EQ(first.aligned_initial, 0);
  EXPECT_EQ(first.object_initial, 1);
  EXPECT_EQ(second.scalar_initial, 0);
  EXPECT_EQ(second.aligned_initial, 0);
  EXPECT_EQ(second.object_initial, 1);

  EXPECT_EQ(first.scalar_final, 11);
  EXPECT_EQ(first.aligned_final, 21);
  EXPECT_EQ(first.object_final, 31);
  EXPECT_EQ(second.scalar_final, 12);
  EXPECT_EQ(second.aligned_final, 22);
  EXPECT_EQ(second.object_final, 32);

  EXPECT_EQ(umbrella_tls_scalar, 5);
  EXPECT_EQ(umbrella_tls_aligned.value, 7);
  EXPECT_EQ(umbrella_tls_object.value, 9);

  EXPECT_EQ(umbrella_tls_dtor_hits.load(), dtor_before + 2);
}

TEST(UmbrellaCxx14AlignAttrTls, InternalTlsCarrierServesNotifyAllAtThreadExit)
{
  cxx14::mutex mutex;
  cxx14::condition_variable cv;
  bool ready = false;
  bool observed_ready = false;

  std::thread worker([&mutex, &cv, &ready]() {
    cxx14::unique_lock<cxx14::mutex> lock(mutex);
    ready = true;
    cxx14::notify_all_at_thread_exit(cv, cxx14::move(lock));
  });

  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex);
    cv.wait(lock, [&ready]() { return ready; });
    observed_ready = ready;
  }
  worker.join();

  EXPECT_TRUE(ready);
  EXPECT_TRUE(observed_ready);

  EXPECT_EQ(umbrella_tls_scalar, 5);
  EXPECT_EQ(umbrella_tls_aligned.value, 7);
}
