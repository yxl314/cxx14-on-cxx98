// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（异常规范 1.1.5 补充）：分配失败 / 就地不分配 / 抛后存储复用。
//
// 契约来源：docs/test-contract/variadic.md（#17 apply 0 元、#18 apply 1~8 元、
// #19 in_place 0~8 元、#27 tag 透传；异常保证列均为“分配/构造异常透传”）。
// 既有用例覆盖“构造体内抛 int 的透传”（variadic_construct_test.cpp 的
// CtorExceptionPropagates / ArityExceptionPropagates、hunt_r2_construct_test.cpp
// 的 Exceptions、variadic_tag_test.cpp 的 apply 路径）；本文件补的是同一契约
// 下尚未固化的四类可观察行为：
//   (1) 分配阶段失败（operator new 抛 std::bad_alloc）经 apply 原样透传，
//       0 元与带参路径都不得吞异常、不得进入构造函数；
//   (2) 构造抛出时 new 表达式自动调用释放函数（分配/释放计数相等，无泄漏）；
//   (3) in_place 不额外分配（目标类自带抛 bad_alloc 的 operator new，就地
//       构造仍成功；契约 #19 的“不额外分配（make_shared 单次分配路径）”）；
//   (4) in_place 抛出后对象生存期未开始、原始存储可复用；tag 载体路径同样
//       透传目标 tag 构造异常且存储可复用。
// 编译口径：unit 目标（-std=c++98）；只用公开头 + 本目录测试脚手架，不假设
// 实现细节（异常类型、对象布局均按公开契约可观察面断言）。
// 契约标记格式（一行一个）：// CONTRACT: variadic:<契约行号>

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

#include "unit/variadic/support_variadic_types.hpp"
#include "unit/variadic/support_variadic_tag.hpp"

namespace
{

// 分配失败目标：构造本身可用（0/1/8 元），但类专属 operator new 恒抛
// std::bad_alloc；用于验证 apply 在“分配”阶段的异常透传，ctor_calls 保持 0。
struct AllocFailTarget
{
  static int ctor_calls;

  AllocFailTarget() { ++ctor_calls; }
  explicit AllocFailTarget(int) { ++ctor_calls; }
  AllocFailTarget(int, int, int, int, int, int, int, int) { ++ctor_calls; }

  static void* operator new(std::size_t) { throw std::bad_alloc(); }
  static void operator delete(void*) {}
  static void operator delete(void*, std::size_t) {}
};

int AllocFailTarget::ctor_calls = 0;

// 就地构造目标：类专属 operator new 被调用即计数并抛 bad_alloc；
// in_place 走 placement new，不得触碰该分配函数（契约 #19）。
struct InPlaceNoAllocTarget
{
  static int alloc_calls;

  InPlaceNoAllocTarget() : value(11) {}
  explicit InPlaceNoAllocTarget(int v) : value(v) {}

  static void* operator new(std::size_t)
  {
    ++alloc_calls;
    throw std::bad_alloc();
  }
  static void operator delete(void*) {}
  static void operator delete(void*, std::size_t) {}

  int value;
};

int InPlaceNoAllocTarget::alloc_calls = 0;

// 构造抛出目标：分配成功、构造函数抛 int 9；operator new/delete 计数用于
// 断言 new 表达式在构造抛出时自动回收已分配内存（无泄漏）。
struct TrackedThrower
{
  static int alloc_calls;
  static int free_calls;
  static int ctor_attempts;

  explicit TrackedThrower(int)
  {
    ++ctor_attempts;
    throw 9;
  }

  static void* operator new(std::size_t n)
  {
    ++alloc_calls;
    return ::operator new(n);
  }
  static void operator delete(void* p)
  {
    ++free_calls;
    ::operator delete(p);
  }
  static void operator delete(void* p, std::size_t)
  {
    ++free_calls;
    ::operator delete(p);
  }
};

int TrackedThrower::alloc_calls = 0;
int TrackedThrower::free_calls = 0;
int TrackedThrower::ctor_attempts = 0;

// 首次构造抛异常的普通目标：用于验证 in_place 抛出后存储可复用。
struct ThrowingOnceTarget
{
  static bool should_throw;
  static int ctor_success;

  explicit ThrowingOnceTarget(int v) : value(v)
  {
    if (should_throw)
      throw 21;
    ++ctor_success;
  }

  int value;
};

bool ThrowingOnceTarget::should_throw = true;
int ThrowingOnceTarget::ctor_success = 0;

// tag 载体路径首次构造抛异常的目标：构造取回被标记对象地址，由目标自己
// 置 moved；抛异常时不改动载荷（生存期/职责均在目标构造体内）。
struct ThrowingOnceTagConsumer
{
  static bool should_throw;

  explicit ThrowingOnceTagConsumer(const cxx14::tag<vtest::Payload>& t)
    : pointer(&t.get())
  {
    if (should_throw)
      throw 33;
    t.get().moved = true;
  }

  vtest::Payload* pointer;
};

bool ThrowingOnceTagConsumer::should_throw = true;

} // namespace

// CONTRACT: variadic:17
// CONTRACT: variadic:18
// 分配失败（operator new -> std::bad_alloc）经 apply 原样透传：0 元与 1/8 元
// 路径均不进入构造函数、不 terminate、不转换为别的异常类型。
TEST(VariadicExceptions, AllocationFailurePropagatesThroughApply)
{
  AllocFailTarget::ctor_calls = 0;

  EXPECT_THROW((cxx14::variadic::construct<AllocFailTarget, cxx14::null_type>::apply()),
               std::bad_alloc);
  EXPECT_THROW(
    (cxx14::variadic::construct<AllocFailTarget, CXX14_TYPELIST_1(int)>::apply(3)),
    std::bad_alloc);
  EXPECT_THROW(
    (cxx14::variadic::construct<AllocFailTarget,
                                CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                 int)>::apply(1, 2, 3, 4, 5, 6, 7, 8)),
    std::bad_alloc);

  // 分配失败发生在对象生存期开始之前：构造函数一次都未进入。
  EXPECT_EQ(0, AllocFailTarget::ctor_calls);
}

// CONTRACT: variadic:18
// 构造抛出时 new 表达式自动释放已分配存储：alloc==free==1、构造只尝试一次。
TEST(VariadicExceptions, CtorThrowReleasesAllocatedStorage)
{
  TrackedThrower::alloc_calls = 0;
  TrackedThrower::free_calls = 0;
  TrackedThrower::ctor_attempts = 0;

  EXPECT_THROW(
    (cxx14::variadic::construct<TrackedThrower, CXX14_TYPELIST_1(int)>::apply(5)),
    int);
  EXPECT_EQ(1, TrackedThrower::ctor_attempts);
  EXPECT_EQ(1, TrackedThrower::alloc_calls);
  EXPECT_EQ(1, TrackedThrower::free_calls);

  // 再次调用仍按同一路径成对分配/释放（不残留状态）。
  EXPECT_THROW(
    (cxx14::variadic::construct<TrackedThrower, CXX14_TYPELIST_1(int)>::apply(6)),
    int);
  EXPECT_EQ(2, TrackedThrower::alloc_calls);
  EXPECT_EQ(2, TrackedThrower::free_calls);
}

// CONTRACT: variadic:19
// in_place 不额外分配：目标类专属 operator new 恒抛 bad_alloc，0 元与带参
// 就地构造均不得调用它，并返回 storage 起始地址与正确状态。
TEST(VariadicExceptions, InPlaceDoesNotAllocate)
{
  InPlaceNoAllocTarget::alloc_calls = 0;

  vtest::storage<InPlaceNoAllocTarget> s0;
  InPlaceNoAllocTarget* p0 =
    cxx14::variadic::construct<InPlaceNoAllocTarget, cxx14::null_type>::in_place(
      s0.address());
  EXPECT_EQ(s0.address(), static_cast<void*>(p0));
  EXPECT_EQ(11, p0->value);
  p0->~InPlaceNoAllocTarget();

  vtest::storage<InPlaceNoAllocTarget> s1;
  InPlaceNoAllocTarget* p1 =
    cxx14::variadic::construct<InPlaceNoAllocTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s1.address(), 37);
  EXPECT_EQ(s1.address(), static_cast<void*>(p1));
  EXPECT_EQ(37, p1->value);
  p1->~InPlaceNoAllocTarget();

  EXPECT_EQ(0, InPlaceNoAllocTarget::alloc_calls);
}

// CONTRACT: variadic:19
// in_place 抛出后对象生存期未开始：异常原样透传、存储未被占用，可在同一块
// 原始存储上再次就地构造成功。
TEST(VariadicExceptions, InPlaceThrowLeavesStorageReusable)
{
  ThrowingOnceTarget::should_throw = true;
  ThrowingOnceTarget::ctor_success = 0;

  vtest::storage<ThrowingOnceTarget> s;
  EXPECT_THROW(
    (cxx14::variadic::construct<ThrowingOnceTarget,
                                CXX14_TYPELIST_1(int)>::in_place(s.address(), 5)),
    int);
  EXPECT_EQ(0, ThrowingOnceTarget::ctor_success);

  // 抛后复用同一存储：成功构造、返回同一地址、状态正确、可手动析构。
  ThrowingOnceTarget::should_throw = false;
  ThrowingOnceTarget* p =
    cxx14::variadic::construct<ThrowingOnceTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s.address(), 37);
  EXPECT_EQ(s.address(), static_cast<void*>(p));
  EXPECT_EQ(1, ThrowingOnceTarget::ctor_success);
  EXPECT_EQ(37, p->value);
  p->~ThrowingOnceTarget();
  // 析构后再就地构造一次（存储可反复使用）。
  ThrowingOnceTarget* q =
    cxx14::variadic::construct<ThrowingOnceTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s.address(), 41);
  EXPECT_EQ(s.address(), static_cast<void*>(q));
  EXPECT_EQ(2, ThrowingOnceTarget::ctor_success);
  EXPECT_EQ(41, q->value);
  q->~ThrowingOnceTarget();
}

// CONTRACT: variadic:27
// tag 透传的 in_place 路径：目标 tag 构造异常原样透传（载荷未被改动，目标
// 构造体内的消费责任未发生）；抛后同一存储可复用，成功时只透传不拷贝。
TEST(VariadicExceptions, TagInPlaceThrowPropagatesAndStorageReusable)
{
  typedef cxx14::typelist<cxx14::tag<vtest::Payload> > tag_list;
  typedef cxx14::variadic::construct<ThrowingOnceTagConsumer, tag_list>
    construct_tag;

  vtest::Payload payload;
  payload.value = 5;
  payload.moved = false;
  ThrowingOnceTagConsumer::should_throw = true;

  vtest::storage<ThrowingOnceTagConsumer> s;
  EXPECT_THROW((construct_tag::in_place(s.address(), cxx14::move(payload))), int);
  EXPECT_FALSE(payload.moved); // 目标构造抛出：消费未发生、路径原样透传

  ThrowingOnceTagConsumer::should_throw = false;
  ThrowingOnceTagConsumer* consumer =
    construct_tag::in_place(s.address(), cxx14::move(payload));
  EXPECT_EQ(s.address(), static_cast<void*>(consumer));
  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_TRUE(payload.moved);
  EXPECT_EQ(0, vtest::payload_copy_count());
  consumer->~ThrowingOnceTagConsumer();
}
