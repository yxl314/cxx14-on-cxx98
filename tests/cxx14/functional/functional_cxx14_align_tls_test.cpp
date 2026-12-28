// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

struct OverAlignedFunctor
{
  typedef int result_type;

  alignas(64) int base;

  explicit OverAlignedFunctor(int __b = 0) : base(__b) {}

  int operator()(int __x) const { return this->base + __x; }
};

struct OverWideFunctor
{
  alignas(128) int base;

  explicit OverWideFunctor(int __b = 0) : base(__b) {}

  int operator()(int __x) const { return this->base * 10 + __x; }
};

struct NullaryOverAligned
{
  alignas(64) char cxx14_align_pad_ = 0;
  int operator()() const { return 1; }
};

struct BaselineAlignedFunctor
{
  alignas(16) int base;

  explicit BaselineAlignedFunctor(int __b = 0) : base(__b) {}

  int operator()(int __x) const { return this->base + __x; }
};

struct OverAlignedArgument
{
  alignas(64) int value;

  explicit OverAlignedArgument(int __v = 0) : value(__v) {}
};

int g_bound_arg_mod = -1;

int read_over_aligned_argument(const OverAlignedArgument& __arg, int __add)
{
  g_bound_arg_mod =
      static_cast<int>(reinterpret_cast<std::uintptr_t>(&__arg) % 64u);
  return __arg.value + __add;
}

struct TrackedFunctor
{
  static int live;
  static int misaligned;

  alignas(64) int value;

  explicit TrackedFunctor(int __v = 0) : value(__v) { ++live; }

  TrackedFunctor(const TrackedFunctor& __o) : value(__o.value) { ++live; }

  ~TrackedFunctor() { --live; }

  int operator()() const
  {
    if (reinterpret_cast<std::uintptr_t>(this) % 64u != 0)
      ++misaligned;
    return this->value;
  }

private:
  TrackedFunctor& operator=(const TrackedFunctor&);
};

int TrackedFunctor::live = 0;
int TrackedFunctor::misaligned = 0;

struct ThrowCopy
{
};

struct ThrowingCopyFunctor
{
  static int constructed;
  static int live;
  static int copies;
  static int throw_on_copy;

  alignas(64) int value;

  explicit ThrowingCopyFunctor(int __v = 0) : value(__v)
  {
    ++constructed;
    ++live;
  }

  ThrowingCopyFunctor(const ThrowingCopyFunctor& __other) : value(__other.value)
  {
    ++copies;
    if (copies >= throw_on_copy)
      throw ThrowCopy();
    ++constructed;
    ++live;
  }

  ~ThrowingCopyFunctor() { --live; }

  int operator()() const { return this->value; }

private:
  ThrowingCopyFunctor& operator=(const ThrowingCopyFunctor&);
};

int ThrowingCopyFunctor::constructed = 0;
int ThrowingCopyFunctor::live = 0;
int ThrowingCopyFunctor::copies = 0;
int ThrowingCopyFunctor::throw_on_copy = 1;

struct TlsOverAlignedSlot
{
  alignas(64) int value;

  TlsOverAlignedSlot() : value(0) {}
};

thread_local cxx14::function<int(int)> g_tls_function;
thread_local TlsOverAlignedSlot g_tls_slot;

int surface_add_one(int __x) { return __x + 1; }

struct SurfaceTarget
{
  int value;
  int data;

  explicit SurfaceTarget(int __v = 0) : value(__v), data(0) {}

  int compute(int __x) const { return this->value + __x; }
};

static_assert(alignof(OverAlignedFunctor) == 64,
              "测试前置：OverAlignedFunctor 须为 alignas(64)");
static_assert(alignof(OverWideFunctor) == 128,
              "测试前置：OverWideFunctor 须为 alignas(128)");
static_assert(alignof(OverAlignedFunctor) > alignof(long double),
              "测试前置：OverAlignedFunctor 须严格 over-aligned（> 基础对齐）");
static_assert(alignof(OverWideFunctor) > alignof(long double),
              "测试前置：OverWideFunctor 须严格 over-aligned（> 基础对齐）");
static_assert(sizeof(OverAlignedFunctor) % 64 == 0,
              "over-aligned 类型尺寸应为对齐整数倍");
static_assert(alignof(BaselineAlignedFunctor) == 16,
              "测试前置：BaselineAlignedFunctor 须为 alignas(16)");
static_assert(alignof(NullaryOverAligned) == 64,
              "测试前置：NullaryOverAligned 须为 alignas(64)");
static_assert(alignof(TrackedFunctor) == 64,
              "测试前置：TrackedFunctor 须为 alignas(64)");
static_assert(alignof(OverAlignedArgument) == 64,
              "测试前置：OverAlignedArgument 须为 alignas(64)");
static_assert(alignof(ThrowingCopyFunctor) == 64,
              "测试前置：ThrowingCopyFunctor 须为 alignas(64)");

}

TEST(FunctionalCxx14AlignTls, EmptyCallThrowsBadFunctionCall)
{
  static_assert(
      !noexcept(std::declval<const cxx14::function<int()>&>()()),
      "function::operator() 不得声明 noexcept（空调用需抛 bad_function_call）");
  static_assert(
      noexcept(std::declval<const cxx14::bad_function_call&>().what()),
      "bad_function_call::what() 沿用 1.1.7 noexcept 口径");
  static_assert(
      std::is_base_of<std::exception, cxx14::bad_function_call>::value,
      "bad_function_call 须派生 std::exception");

  cxx14::function<int()> empty;
  EXPECT_FALSE(static_cast<bool>(empty));

  bool caught = false;
  try
    {
      empty();
    }
  catch (const cxx14::bad_function_call& __e)
    {
      caught = true;
      EXPECT_TRUE(__e.what() != 0);
      if (__e.what() != 0)
        {
          EXPECT_GT(std::strlen(__e.what()), static_cast<std::size_t>(0));
        }
    }
  EXPECT_TRUE(caught);

  const cxx14::function<int()>& const_empty = empty;
  EXPECT_THROW(const_empty(), cxx14::bad_function_call);

  cxx14::function<int(int, int)> empty_two;
  EXPECT_THROW(empty_two(1, 2), cxx14::bad_function_call);

  cxx14::function<void(int)> empty_void;
  EXPECT_THROW(empty_void(1), cxx14::bad_function_call);

  bool base_caught = false;
  try
    {
      empty();
    }
  catch (const std::exception&)
    {
      base_caught = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(base_caught);

  empty = NullaryOverAligned();
  EXPECT_EQ(1, empty());
  cxx14::function<int()> another_empty;
  empty = another_empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_THROW(empty(), cxx14::bad_function_call);
}

TEST(FunctionalCxx14AlignTls, OverAlignedFunctorStoredAndCopiedAligned)
{
  cxx14::function<int(int)> f = OverAlignedFunctor(10);
  OverAlignedFunctor* p = f.target<OverAlignedFunctor>();
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(p) % 64u);
  EXPECT_EQ(15, f(5));

  cxx14::function<int(int)> g(f);
  OverAlignedFunctor* gp = g.target<OverAlignedFunctor>();
  ASSERT_TRUE(gp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(gp) % 64u);
  EXPECT_NE(p, gp);
  EXPECT_EQ(15, g(5));

  f = OverAlignedFunctor(20);
  OverAlignedFunctor* fp = f.target<OverAlignedFunctor>();
  ASSERT_TRUE(fp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(fp) % 64u);
  EXPECT_EQ(25, f(5));

  cxx14::function<int(int)> wide = OverWideFunctor(3);
  OverWideFunctor* wp = wide.target<OverWideFunctor>();
  ASSERT_TRUE(wp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(wp) % 128u);
  EXPECT_EQ(34, wide(4));

  cxx14::function<int(int)> base = BaselineAlignedFunctor(6);
  BaselineAlignedFunctor* bp = base.target<BaselineAlignedFunctor>();
  ASSERT_TRUE(bp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(bp) % 16u);
  EXPECT_EQ(11, base(5));
}

TEST(FunctionalCxx14AlignTls, OverAlignedBindResultStoredAligned)
{
  g_bound_arg_mod = -1;
  auto bound = cxx14::bind(&read_over_aligned_argument, OverAlignedArgument(7), 5);
  static_assert(alignof(decltype(bound)) == 64,
                "含 alignas(64) 绑定实参的 bind 结果类型须为 64 对齐");
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&bound) % 64u);
  EXPECT_EQ(12, bound());
  EXPECT_EQ(0, g_bound_arg_mod);

  g_bound_arg_mod = -1;
  cxx14::function<int()> fns[8];
  for (int __i = 0; __i < 8; ++__i)
    {
      g_bound_arg_mod = -1;
      fns[__i] = cxx14::bind(&read_over_aligned_argument,
                             OverAlignedArgument(7), __i);
      g_bound_arg_mod = -1;
      EXPECT_EQ(7 + __i, fns[__i]());
      EXPECT_EQ(0, g_bound_arg_mod);
    }

  g_bound_arg_mod = -1;
  cxx14::function<int()> g(fns[3]);
  EXPECT_EQ(10, g());
  EXPECT_EQ(0, g_bound_arg_mod);
}

TEST(FunctionalCxx14AlignTls, OverAlignedLifecyclePairsAllocationAndRelease)
{
  TrackedFunctor::live = 0;
  TrackedFunctor::misaligned = 0;
  {
    cxx14::function<int()> f = TrackedFunctor(1);
    EXPECT_EQ(1, TrackedFunctor::live);
    EXPECT_EQ(1, f());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    cxx14::function<int()> g(f);
    EXPECT_EQ(2, TrackedFunctor::live);
    EXPECT_EQ(1, g());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    cxx14::function<int()> empty;
    f = empty;
    EXPECT_FALSE(static_cast<bool>(f));
    EXPECT_EQ(1, TrackedFunctor::live);

    g = TrackedFunctor(5);
    EXPECT_EQ(1, TrackedFunctor::live);
    EXPECT_EQ(5, g());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    cxx14::function<int()> h(g);
    EXPECT_EQ(2, TrackedFunctor::live);
    EXPECT_EQ(5, h());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    h.swap(g);
    EXPECT_EQ(2, TrackedFunctor::live);
    EXPECT_EQ(5, h());
    EXPECT_EQ(5, g());
    EXPECT_EQ(0, TrackedFunctor::misaligned);
  }
  EXPECT_EQ(0, TrackedFunctor::live);
  EXPECT_EQ(0, TrackedFunctor::misaligned);
}

TEST(FunctionalCxx14AlignTls, OverAlignedCopyThrowPropagates)
{
  ThrowingCopyFunctor::constructed = 0;
  ThrowingCopyFunctor::live = 0;
  ThrowingCopyFunctor::copies = 0;
  ThrowingCopyFunctor::throw_on_copy = 1;
  ThrowingCopyFunctor src(3);
  EXPECT_EQ(1, ThrowingCopyFunctor::constructed);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);

  bool caught = false;
  try
    {
      cxx14::function<int()> f(src);
      (void)f;
    }
  catch (const ThrowCopy&)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(1, ThrowingCopyFunctor::copies);
  EXPECT_EQ(1, ThrowingCopyFunctor::constructed);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);

  bool caught_again = false;
  try
    {
      cxx14::function<int()> g(src);
      (void)g;
    }
  catch (const ThrowCopy&)
    {
      caught_again = true;
    }
  EXPECT_TRUE(caught_again);
  EXPECT_EQ(2, ThrowingCopyFunctor::copies);
  EXPECT_EQ(1, ThrowingCopyFunctor::constructed);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);

  ThrowingCopyFunctor::constructed = 0;
  ThrowingCopyFunctor::live = 0;
  ThrowingCopyFunctor::copies = 0;
  ThrowingCopyFunctor::throw_on_copy = 2;
  cxx14::function<int()> holder = ThrowingCopyFunctor(4);
  EXPECT_TRUE(static_cast<bool>(holder));
  EXPECT_EQ(1, ThrowingCopyFunctor::copies);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);
  EXPECT_EQ(4, holder());

  bool clone_caught = false;
  try
    {
      cxx14::function<int()> dup(holder);
      (void)dup;
    }
  catch (const ThrowCopy&)
    {
      clone_caught = true;
    }
  EXPECT_TRUE(clone_caught);
  EXPECT_EQ(2, ThrowingCopyFunctor::copies);
  EXPECT_EQ(2, ThrowingCopyFunctor::constructed);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);
  EXPECT_EQ(4, holder());

  holder = cxx14::function<int()>();
  EXPECT_EQ(0, ThrowingCopyFunctor::live);
}

TEST(FunctionalCxx14AlignTls, ThreadLocalFunctionAndOverAlignedTlsIsolated)
{
  g_tls_function = OverAlignedFunctor(10);
  g_tls_slot.value = 5;
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&g_tls_slot) % 64u);
  EXPECT_EQ(12, g_tls_function(2));

  bool worker_empty_threw = false;
  int worker_result = -1;
  unsigned long worker_fn_align = 999u;
  unsigned long worker_slot_align = 999u;
  int worker_slot_value = -1;

  std::thread worker([&]() {
    try
      {
        g_tls_function(1);
      }
    catch (const cxx14::bad_function_call&)
      {
        worker_empty_threw = true;
      }

    g_tls_slot.value = 77;
    worker_slot_value = g_tls_slot.value;
    worker_slot_align =
        static_cast<unsigned long>(reinterpret_cast<std::uintptr_t>(&g_tls_slot) % 64u);

    g_tls_function = OverAlignedFunctor(40);
    worker_result = g_tls_function(2);
    OverAlignedFunctor* p = g_tls_function.target<OverAlignedFunctor>();
    worker_fn_align =
        (p == 0)
            ? 999u
            : static_cast<unsigned long>(reinterpret_cast<std::uintptr_t>(p) % 64u);
  });
  worker.join();

  EXPECT_TRUE(worker_empty_threw);
  EXPECT_EQ(42, worker_result);
  EXPECT_EQ(0u, worker_fn_align);
  EXPECT_EQ(0u, worker_slot_align);
  EXPECT_EQ(77, worker_slot_value);

  EXPECT_EQ(5, g_tls_slot.value);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&g_tls_slot) % 64u);
  EXPECT_EQ(12, g_tls_function(2));
  OverAlignedFunctor* mp = g_tls_function.target<OverAlignedFunctor>();
  ASSERT_TRUE(mp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(mp) % 64u);
}

TEST(FunctionalCxx14AlignTls, PublicSurfaceAndAttributeSentinel)
{
  static_assert(
      std::is_same<cxx14::result_of<OverAlignedFunctor(int)>::type, int>::value,
      "result_of<OverAlignedFunctor(int)> 应取 result_type 为 int");

  int local = 10;
  cxx14::reference_wrapper<int> rw = cxx14::ref(local);
  rw.get() += 5;
  EXPECT_EQ(15, local);

  SurfaceTarget target(100);
  EXPECT_EQ(107, cxx14::mem_fn(&SurfaceTarget::compute)(target, 7));
  int seven = 7;
  EXPECT_EQ(107, cxx14::invoke(&SurfaceTarget::compute, target, seven));
  int& data_ref = cxx14::mem_fn(&SurfaceTarget::data)(target);
  data_ref = 9;
  EXPECT_EQ(9, target.data);

  cxx14::function<int(int)> bound =
      cxx14::bind(&SurfaceTarget::compute, target, cxx14::placeholders::_1);
  int two = 2;
  EXPECT_EQ(102, bound(two));

  cxx14::function<int(int)> fn = surface_add_one;
  int three = 3;
  EXPECT_EQ(4, fn(three));

  cxx14::bad_function_call bad;
  EXPECT_TRUE(bad.what() != 0);
  if (bad.what() != 0)
    {
      EXPECT_GT(std::strlen(bad.what()), static_cast<std::size_t>(0));
    }
}
