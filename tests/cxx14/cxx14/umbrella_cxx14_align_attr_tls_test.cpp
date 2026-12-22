// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// umbrella/version · C++14 标准模式 标准属性 / 对齐 / TLS 审查对拍测试（1.1.8 task-203）。
//
// 审计范围与结论（P0 = 0；B 类边界见契约 §1 #23/§7 B-9，C 类见 #24/#25）：
//   * 标准属性：include 伞头后 C++14 标准属性关键字原样可用——用户 `[[noreturn]]`
//     函数、`[[deprecated]]` 声明（仅声明、不引用，避免 -Werror 下按标准语义触发
//     -Wdeprecated-declarations）可编译；库公开 `[[noreturn]]` 消费点（经平台层
//     CXX14_NORETURN 在 C++14 档展开为 `[[noreturn]]`）：`rethrow_exception`、
//     `nested_exception::rethrow_nested`、`throw_with_nested` 调用/捕获后不返回；
//     全库 `[[deprecated]]`/`[[carries_dependency]]` 零消费（不提供 deprecated API
//     或 dependency-carrying API）；`[[carries_dependency]]` 是否可用取决于宿主
//     （g++ 15 报 "attribute ignored"），不作为正向断言（B 类登记）。
//   * 对齐：include 伞头后 `alignas`/`alignof` 标准语义可用——64/256 过对齐结构体
//     与局部变量、`cxx14::aligned_storage<Len, Align>`（1..256 桶的 sizeof/alignof
//     与 placement new 构造）、`cxx14::aligned_union<Len, T...>`（尺寸/对齐/`alignment_value`
//     类外定义经伞头可 ODR 使用）、`cxx14::max_align_t` 对齐不小于标量；实现定义
//     项（单元素过对齐结构体 sizeof、max_align_t 具体对齐值）不作跨平台硬断言。
//   * TLS：伞头不新增公开 TLS API；用户 `thread_local` 标量/过对齐对象/非平凡析构
//     对象经伞头按线程隔离（初始值/写入/析构计数均按线程独立）；库内部 TLS 载体
//     （平台 os 层 pthread_key_*/FlsAlloc，经 `native_*` 垫片）在
//     `notify_all_at_thread_exit` 的线程退出回调路径上正确唤醒等待方（不直接引用
//     detail 名，只经公开面观察）。
//   * 边界：`cxx14::aligned_storage_t`/`aligned_union_t` 为 C 类（不提供）由
//     `tests/negative/cxx14/neg_cxx14_aligned_storage_alias_not_provided.cpp` 锁定；
//     >256 对齐桶由 type_traits/container 的 C++14 负向用例锁定；MSVC 本机未跑
//     （平台边界见契约 #17）。
//
// 口径说明：GCC 6.4 为唯一标准参照；实现定义项按本地 libstdc++ 与宿主对拍；
// 编译标准 -std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头，
// 不含条件编译/平台探测/实现宏。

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

// ---- 对齐探针类型 ----

struct alignas(64) UmbrellaAligned64
{
  int value;
};

struct alignas(256) UmbrellaAligned256
{
  int value;
};

// ---- 标准属性探针：用户 [[noreturn]] 与 [[deprecated]] ----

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

// ---- TLS 探针：标量 / 过对齐 / 非平凡析构（均按线程独立） ----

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
  std::uintptr_t aligned_offset = 1;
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
  probe.aligned_offset = reinterpret_cast<std::uintptr_t>(&umbrella_tls_aligned) % 64;
  return probe;
}

} // namespace

// 用户 [[deprecated]] 声明只做编译期存在性检查：-Werror 档下引用被弃用名字会按
// 标准语义触发 -Wdeprecated-declarations，故本 TU 不引用它们（契约 #22/#23）。
[[deprecated("umbrella: not part of the public API")]] int umbrella_deprecated_api(int value);
struct [[deprecated("umbrella: old probe type")]] umbrella_deprecated_type;

// 标准属性/对齐关键字可用性：静态断言在命名空间作用域即证明关键字未被宏化削弱。
static_assert(alignof(UmbrellaAligned64) == 64, "alignas/alignof 64 through umbrella");
static_assert(alignof(UmbrellaAligned256) == 256, "alignas/alignof 256 through umbrella");
static_assert(sizeof(UmbrellaAligned64) == 64, "aligned struct size is multiple of alignment");
static_assert(sizeof(UmbrellaAligned256) == 256, "aligned struct size is multiple of alignment");
static_assert(alignof(cxx14::max_align_t) >= alignof(long double),
              "max_align_t covers long double");
static_assert(alignof(cxx14::max_align_t) >= alignof(double),
              "max_align_t covers double");
static_assert(alignof(cxx14::max_align_t) >= alignof(void *),
              "max_align_t covers pointers");
// 公开静态断言便利宏在 C++14 档可用于对齐表达式（契约 #7 公开宏 + #22 对齐）。
CXX14_STATIC_ASSERT((alignof(cxx14::max_align_t) >= alignof(long double)), umbrella_max_align_ld);
CXX14_STATIC_ASSERT((alignof(cxx14::aligned_storage<64, 64>::type) == 64), umbrella_aligned_storage_64);

// CONTRACT: cxx14:22
TEST(UmbrellaCxx14AlignAttrTls, StandardAlignasAlignofAndMaxAlignThroughUmbrella)
{
  alignas(64) int local_aligned = 1;
  alignas(256) int local_aligned256 = 2;
  UmbrellaAligned64 aligned64 = { 3 };
  UmbrellaAligned256 aligned256 = { 4 };

  std::uintptr_t address64 = reinterpret_cast<std::uintptr_t>(&local_aligned);
  std::uintptr_t address256 = reinterpret_cast<std::uintptr_t>(&local_aligned256);
  std::uintptr_t struct_address64 = reinterpret_cast<std::uintptr_t>(&aligned64);
  std::uintptr_t struct_address256 = reinterpret_cast<std::uintptr_t>(&aligned256);

  EXPECT_EQ(address64 % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(address256 % 256, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(struct_address64 % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(struct_address256 % 256, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(local_aligned, 1);
  EXPECT_EQ(local_aligned256, 2);
  EXPECT_EQ(aligned64.value, 3);
  EXPECT_EQ(aligned256.value, 4);

  // 实现定义项只锁「max_align_t 不小于标量」，不锁具体对齐值。
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(long double));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(double));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(void *));
}

// CONTRACT: cxx14:22
TEST(UmbrellaCxx14AlignAttrTls, AlignedStorageAndAlignedUnionBucketsThroughUmbrella)
{
  // aligned_storage：1..256 对齐桶的 alignof / sizeof 与 GCC 6.4 __aligned_storage_msa
  // 语义一致：sizeof = round_up(max(Len, Align), Align)，alignof = Align。
  static_assert(alignof(cxx14::aligned_storage<1, 1>::type) == 1, "storage bucket 1");
  static_assert(sizeof(cxx14::aligned_storage<1, 1>::type) == 1, "storage size 1");
  static_assert(alignof(cxx14::aligned_storage<3, 4>::type) == 4, "storage bucket 4");
  static_assert(sizeof(cxx14::aligned_storage<3, 4>::type) == 4, "storage size 4");
  static_assert(alignof(cxx14::aligned_storage<64, 64>::type) == 64, "storage bucket 64");
  static_assert(sizeof(cxx14::aligned_storage<64, 64>::type) == 64, "storage size 64");
  static_assert(alignof(cxx14::aligned_storage<256, 256>::type) == 256, "storage bucket 256");
  static_assert(sizeof(cxx14::aligned_storage<256, 256>::type) == 256, "storage size 256");
  static_assert(alignof(cxx14::aligned_storage<512, 64>::type) == 64, "storage large len bucket 64");
  static_assert(sizeof(cxx14::aligned_storage<512, 64>::type) == 512, "storage large len size 512");
  // 默认 Align 参数 = CXX14_ALIGNOF(long double)（i386 为 4，见 type_traits B31 边界）；
  // 只锁「覆盖 long double」，不锁具体默认值。
  static_assert(alignof(cxx14::aligned_storage<64>::type) >= alignof(long double),
                "default storage alignment covers long double");

  cxx14::aligned_storage<64, 64>::type storage64;
  int *constructed = new (&storage64) int(42);
  EXPECT_EQ(*constructed, 42);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&storage64) % 64, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(constructed) % 64, static_cast<std::uintptr_t>(0));

  cxx14::aligned_storage<256, 256>::type storage256;
  int *constructed256 = new (&storage256) int(7);
  EXPECT_EQ(*constructed256, 7);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&storage256) % 256,
            static_cast<std::uintptr_t>(0));

  // aligned_union：0..8 元变参、Len 下限、alignment_value 类外定义（1.1.8 P0 修复）
  // 经伞头可 ODR 使用（取地址/比较都会实例化该静态成员的定义）。
  static_assert(alignof(cxx14::aligned_union<16, UmbrellaAligned256, int>::type) == 256,
                "aligned_union align");
  static_assert(sizeof(cxx14::aligned_union<16, UmbrellaAligned256, int>::type) == 256,
                "aligned_union size");
  static_assert(sizeof(cxx14::aligned_union<0, UmbrellaAligned64, int>::type) == 64,
                "aligned_union covers largest type");
  static_assert(sizeof(cxx14::aligned_union<512, int, char>::type) == 512,
                "aligned_union covers len floor");
  typedef cxx14::aligned_union<16, UmbrellaAligned256, int> UmbrellaUnion256;
  typedef cxx14::aligned_union<0, UmbrellaAligned64, int> UmbrellaUnion64;

  const std::size_t *align_value = &UmbrellaUnion256::alignment_value;
  EXPECT_EQ(*align_value, static_cast<std::size_t>(256));
  EXPECT_EQ(UmbrellaUnion256::alignment_value, static_cast<std::size_t>(256));
  EXPECT_EQ(alignof(UmbrellaUnion256::type), static_cast<std::size_t>(256));
  EXPECT_EQ(UmbrellaUnion64::alignment_value, static_cast<std::size_t>(64));
}

// CONTRACT: cxx14:22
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

  // 公开面 `throw_with_nested` 的 C++14 [[noreturn]] 语义：抛出的嵌套异常可被
  // nested_exception 基类捕获，且原异常可经 rethrow_nested 原样重抛（见下一用例）。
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

// CONTRACT: cxx14:23
TEST(UmbrellaCxx14AlignAttrTls, PublicNoreturnConsumersNeverReturn)
{
  // 公开 `rethrow_exception`（CXX14_NORETURN → C++14 [[noreturn]]）：重抛后不返回。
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

  // 公开 `nested_exception::rethrow_nested`（CXX14_NORETURN）：按 GCC 6.4
  // nested_exception() : _M_ptr(current_exception()) 语义，在 catch 处理块内用
  // throw_with_nested 包装当前异常，捕获 nested_exception 后 rethrow_nested 会
  // 重抛原异常且不返回。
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

// CONTRACT: cxx14:22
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

  // 新线程看到各自的 thread_local 初始值（标量 0、过对齐对象 0、非平凡对象经
  // 构造函数初始化 1），不受主线程写入影响。
  EXPECT_EQ(first.scalar_initial, 0);
  EXPECT_EQ(first.aligned_initial, 0);
  EXPECT_EQ(first.object_initial, 1);
  EXPECT_EQ(second.scalar_initial, 0);
  EXPECT_EQ(second.aligned_initial, 0);
  EXPECT_EQ(second.object_initial, 1);

  // 线程内写入互相隔离。
  EXPECT_EQ(first.scalar_final, 11);
  EXPECT_EQ(first.aligned_final, 21);
  EXPECT_EQ(first.object_final, 31);
  EXPECT_EQ(second.scalar_final, 12);
  EXPECT_EQ(second.aligned_final, 22);
  EXPECT_EQ(second.object_final, 32);

  // 每线程的过对齐 thread_local 对象地址满足 alignas(64)。
  EXPECT_EQ(first.aligned_offset, static_cast<std::uintptr_t>(0));
  EXPECT_EQ(second.aligned_offset, static_cast<std::uintptr_t>(0));

  // 主线程状态不被工作线程污染。
  EXPECT_EQ(umbrella_tls_scalar, 5);
  EXPECT_EQ(umbrella_tls_aligned.value, 7);
  EXPECT_EQ(umbrella_tls_object.value, 9);

  // 两个工作线程退出时各析构一次 thread_local 非平凡对象（主线程对象尚未析构）。
  EXPECT_EQ(umbrella_tls_dtor_hits.load(), dtor_before + 2);
}

// 本用例覆盖契约 §1 #24（C 类：TLS 无公开 API；内部载体经 notify_all_at_thread_exit
// 服务）的公开面证据；C 类行不贴 CONTRACT 标记（check_contract_refs 只允许 A/B 行）。
TEST(UmbrellaCxx14AlignAttrTls, InternalTlsCarrierServesNotifyAllAtThreadExit)
{
  // notify_all_at_thread_exit 是库内使用平台 TLS 载体（pthread key / FLS，经
  // native_* 垫片）的唯一公开消费路径：工作线程登记退出回调，线程退出时回调解锁
  // 互斥量并 notify_all；等待方经伞头公开面（mutex/condition_variable/unique_lock）
  // 观察到唤醒且不丢通知。不引用任何 detail 名。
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

  // 同一线程内的 thread_local 状态不受上述并发路径影响。
  EXPECT_EQ(umbrella_tls_scalar, 5);
  EXPECT_EQ(umbrella_tls_aligned.value, 7);
}
