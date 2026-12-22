// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional · 1.1.8 接口属性族（标准属性 / 对齐 / TLS）回归
//
// 口径：
//   * P0-1 空调用抛出路径：function 的 0~8 元 operator() 空态经
//     __throw_bad_function_call()（[[noreturn]]/CXX14_NORETURN，异常关闭时
//     降级 abort）抛出 bad_function_call；本 TU 锁定空调用可捕获、what() 可读、
//     operator() 保持可抛（非 noexcept，否则空调用无法抛出）。
//   * P0-2 对齐：function 的目标恒堆存储（本库无 SBO）；C++14 下 ::operator new
//     只保证基础对齐，over-aligned 可调用体（alignof > alignof(long double)）
//     与含 over-aligned 绑定实参的 bind 结果必须按 alignof 对齐（经
//     detail::container::__aligned_alloc/__aligned_free 路径）；拷贝/赋值/交换/
//     析构配对释放、拷贝构造抛异常时先释放再重抛；基础对齐路径仍走原生 new。
//   * TLS：公开面不提供 thread_local API；C++14 用户可把 function 与 over-aligned
//     对象放进 thread_local，线程间互不串值、各自对齐。
//   * 标准属性：functional 公开面无 [[noreturn]]/[[deprecated]]/[[carries_dependency]]
//     消费点；本 TU 以 -Werror 完整调用公开面作编译期哨兵（误加 [[noreturn]] 或
//     对公开 API 加 [[deprecated]] 会触发严格档失败），并断言既有 noexcept 口径。
// 负向：tests/negative/functional/neg_functional_overaligned_private_copy.cpp
//       （over-aligned 可调用体私有拷贝构造仍拒绝）、
//       neg_functional_overaligned_callable_required.cpp（over-aligned 非可调用体
//       仍拒绝构造）。
// 不写平台/编译器条件分支；只断言标准强制属性与公开可观察行为；不锁 what() 文案；
// 只经公开聚合头。覆盖契约行见各 TEST 上方标记。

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

// ---- over-aligned 可调用体 / 绑定实参 ----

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

// ---- 生命周期计数（P0-2 分配/释放配对） ----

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

// ---- 拷贝构造抛异常（P0-2 异常安全：先释放再重抛） ----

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

// ---- TLS：thread_local function 与 over-aligned 对象 ----

struct TlsOverAlignedSlot
{
  alignas(64) int value;

  TlsOverAlignedSlot() : value(0) {}
};

thread_local cxx14::function<int(int)> g_tls_function;
thread_local TlsOverAlignedSlot g_tls_slot;

// ---- 公开面哨兵用最小类型 ----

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

} // namespace

// P0-1：空 function 调用经 __throw_bad_function_call 抛 bad_function_call；
// 0 元/多参/void 结果一致；operator() 不得为 noexcept（否则空调用无法抛出）；
// 标准属性：bad_function_call 派生 std::exception、what() 为 noexcept 虚覆盖。
// CONTRACT: functional:32, functional:34, functional:44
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

  // const 对象同样抛出；多参与 void 结果档位一致。
  const cxx14::function<int()>& const_empty = empty;
  EXPECT_THROW(const_empty(), cxx14::bad_function_call);

  cxx14::function<int(int, int)> empty_two;
  EXPECT_THROW(empty_two(1, 2), cxx14::bad_function_call);

  cxx14::function<void(int)> empty_void;
  EXPECT_THROW(empty_void(1), cxx14::bad_function_call);

  // 经 std::exception 基类捕获（public 继承）。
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

  // 非空 -> 空：重新变空后仍抛 bad_function_call。
  empty = NullaryOverAligned();
  EXPECT_EQ(1, empty());
  cxx14::function<int()> another_empty;
  empty = another_empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_THROW(empty(), cxx14::bad_function_call);
}

// P0-2：over-aligned 可调用体经 function 堆存储时按 alignof 对齐；
// 拷贝构造/模板赋值同样对齐；alignas(128) 无桶上限；基础对齐仍走原生 new。
// CONTRACT: functional:33, functional:35, functional:37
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
  EXPECT_NE(p, gp); // 深拷贝，各自独立对齐
  EXPECT_EQ(15, g(5));

  // 模板赋值路径（新建目标并替换）。
  f = OverAlignedFunctor(20);
  OverAlignedFunctor* fp = f.target<OverAlignedFunctor>();
  ASSERT_TRUE(fp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(fp) % 64u);
  EXPECT_EQ(25, f(5));

  // alignas(128)：over-aligned 判据无 64/256 桶上限。
  cxx14::function<int(int)> wide = OverWideFunctor(3);
  OverWideFunctor* wp = wide.target<OverWideFunctor>();
  ASSERT_TRUE(wp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(wp) % 128u);
  EXPECT_EQ(34, wide(4));

  // 基础对齐（alignas(16)，等于本机 long double 对齐）仍正确且原位对齐。
  cxx14::function<int(int)> base = BaselineAlignedFunctor(6);
  BaselineAlignedFunctor* bp = base.target<BaselineAlignedFunctor>();
  ASSERT_TRUE(bp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(bp) % 16u);
  EXPECT_EQ(11, base(5));
}

// P0-2：含 over-aligned 绑定实参的 bind 结果（_Bind 对象 alignof=64）经
// function 存储后，绑定实参在调用点仍位于 64 对齐地址；bind 直达与 function
// 拷贝两条路径一致。
// CONTRACT: functional:28, functional:37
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
  // 多个同时存活的绑定目标提高判别力：修复前堆块仅 16 对齐，单个目标可能
  // 偶然落在 64 对齐地址上；全部目标绑定实参均 64 对齐才通过。
  cxx14::function<int()> fns[8];
  for (int __i = 0; __i < 8; ++__i)
    {
      g_bound_arg_mod = -1;
      fns[__i] = cxx14::bind(&read_over_aligned_argument,
                             OverAlignedArgument(7), __i);
      g_bound_arg_mod = -1;
      EXPECT_EQ(7 + __i, fns[__i]());
      EXPECT_EQ(0, g_bound_arg_mod); // 绑定实参位于堆上 64 对齐的 binder 内
    }

  g_bound_arg_mod = -1;
  cxx14::function<int()> g(fns[3]);
  EXPECT_EQ(10, g());
  EXPECT_EQ(0, g_bound_arg_mod); // 拷贝后的 binder 同样对齐
}

// P0-2：over-aligned 目标经 function 的构造/拷贝/赋值/交换/析构后，
// 存活计数归零（分配与释放配对、无泄漏/重复析构），全程无未对齐 this。
// CONTRACT: functional:35, functional:40, functional:42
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
    f = empty; // 清空 f，仅 g 存活
    EXPECT_FALSE(static_cast<bool>(f));
    EXPECT_EQ(1, TrackedFunctor::live);

    g = TrackedFunctor(5); // 替换目标：旧目标释放、新目标对齐
    EXPECT_EQ(1, TrackedFunctor::live);
    EXPECT_EQ(5, g());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    cxx14::function<int()> h(g); // 深拷贝
    EXPECT_EQ(2, TrackedFunctor::live);
    EXPECT_EQ(5, h());
    EXPECT_EQ(0, TrackedFunctor::misaligned);

    h.swap(g); // 交换不改变存活数
    EXPECT_EQ(2, TrackedFunctor::live);
    EXPECT_EQ(5, h());
    EXPECT_EQ(5, g());
    EXPECT_EQ(0, TrackedFunctor::misaligned);
  }
  EXPECT_EQ(0, TrackedFunctor::live);
  EXPECT_EQ(0, TrackedFunctor::misaligned);
}

// P0-2 异常安全：over-aligned 可调用体拷贝构造抛出时，function 模板构造
// （_M_init_functor）与 function 拷贝构造（_M_clone）都传播原异常；内部对齐
// 原始块先释放再重抛（重复构造一致、失败克隆不破坏源目标、无泄漏/无重复释放）。
// CONTRACT: functional:37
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
  EXPECT_EQ(1, ThrowingCopyFunctor::constructed); // 仅源对象存活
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
  EXPECT_TRUE(caught_again); // 第二次仍按同一路径传播（释放配对无副作用）
  EXPECT_EQ(2, ThrowingCopyFunctor::copies);
  EXPECT_EQ(1, ThrowingCopyFunctor::constructed);
  EXPECT_EQ(1, ThrowingCopyFunctor::live);

  // function 拷贝构造走 _M_clone：允许第一份拷贝（源 function 持有目标），
  // 第二份拷贝（克隆到新 function）抛出；克隆原始块须在重抛前释放。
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
  EXPECT_EQ(2, ThrowingCopyFunctor::constructed); // 临时对象 + 源 function 堆目标
  EXPECT_EQ(1, ThrowingCopyFunctor::live);       // 失败克隆的原始块已释放
  EXPECT_EQ(4, holder());                  // 源目标未被破坏

  holder = cxx14::function<int()>();
  EXPECT_EQ(0, ThrowingCopyFunctor::live);
}

// TLS：thread_local function 每线程独立默认构造/赋目标/调用；over-aligned
// thread_local 对象每线程地址 64 对齐且互不串值；线程内空 function 调用仍抛
// bad_function_call（P0-1 与 TLS 组合）。
// CONTRACT: functional:33, functional:44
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
    // 新线程的 thread_local function 独立默认构造为空。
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

  // 主线程状态不被 worker 改写。
  EXPECT_EQ(5, g_tls_slot.value);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&g_tls_slot) % 64u);
  EXPECT_EQ(12, g_tls_function(2));
  OverAlignedFunctor* mp = g_tls_function.target<OverAlignedFunctor>();
  ASSERT_TRUE(mp != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(mp) % 64u);
}

// 公开面属性哨兵：完整调用引用包装/成员指针/invoke/mem_fn/bind/function/
// result_of 路径（-Werror 下误加 [[noreturn]] 或对公开 API 加 [[deprecated]]
// 会在此编译失败）；result_of 弱结果类型与 std 口径一致；不锁 what() 文案。
// CONTRACT: functional:6, functional:15, functional:20, functional:28, functional:32, functional:53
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
