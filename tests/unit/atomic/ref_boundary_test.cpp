// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// atomic 模块 1.1.2「ref 限定 / 左右值调用 / const& 边界 / volatile 互操作」回归测试。
//
// C++14 std::atomic 没有 & / && ref-qualified 成员（[atomics.types.generic] 无），
// 因此本测试覆盖的是：无 ref 限定成员在左值/右值对象上的可调用性、const 边界、
// 以及 volatile 限定对象的构造/赋值/读取互操作。逐项与 C++14 std 语义对拍
// （见 docs/验证/1.1.2/atomic.md §2 矩阵，240 项表达式 + 21 项 cv 赋值/构造边界的
// 编译结果全部与 std 一致）。
//
// 1.1.2 P0 回归：integral 特化的 `atomic& operator=(const atomic&) volatile`
// 此前缺失（bool/指针/flag 在 1.1.1 已封印）⇒ `volatile atomic<int> a;
// atomic<int> b; a = b;` 会经“值转换 + operator=(int) volatile”静默编译；
// C++14 该重载为 = delete ⇒ 1.1.2 在 12 个 integral 特化上补私有未定义声明封印。
//
// 契约行：atomic A1/A8/A19（构造、赋值/转换、基本操作）；只包含公开聚合头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// ---- 构造 / 拷贝边界（C++14：atomic 不可拷贝；const 源不可构造；
//      volatile / const volatile 源可经值转换构造，与 std 行为一致） ----
TEST(AtomicRefBoundary, CopyAndCvConstructionTraits)
{
  typedef cxx14::atomic<int> ai;
  typedef cxx14::atomic<bool> ab;
  typedef cxx14::atomic<int *> ap;
  typedef cxx14::atomic_flag af;

  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ai>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ai>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ab>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ab>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ap>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ap>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<af>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<af>::value));

  /* const 源：不可拷贝/构造（std 同为 deleted / 无可行构造）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ai, const ai &>::value));
  /* volatile / const volatile 源：std 经“值构造 + 转换运算符”可构造（陷阱式
     C++14 行为，cxx14 对拍一致）。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, const volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<ai, int>::value));
  /* atomic_flag 无转换到值类型 ⇒ volatile 源构造不可行（std 一致）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<af, volatile af &>::value));
  /* const 对象不可赋值（值赋值运算符非 const）。 */
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ai &, int>::value));
}

// ---- P0 回归：volatile 对象的拷贝赋值边界 ----
TEST(AtomicRefBoundary, VolatileAssignmentBoundary)
{
  typedef cxx14::atomic<int> ai;
  /* C++14 [atomics.types.generic]：atomic& operator=(const atomic&) volatile
     = delete ⇒ const/非 const 左值源都不可赋给 volatile 对象；
     volatile 源可经值转换走 operator=(int) volatile（std 同结论）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, const ai &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, ai &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, ai>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_assignable<volatile ai &, volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ai &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const volatile ai &, ai &>::value));

  /* volatile 对象的赋值语义：值赋值可用；volatile 源按“取值再赋值”。 */
  volatile cxx14::atomic<int> a(1);
  a = 5;
  EXPECT_EQ(5, a.load());
  volatile cxx14::atomic<int> b(2);
  a = b; /* std 同法：值转换 + operator=(int) volatile */
  EXPECT_EQ(2, a.load());
}

// ---- 右值对象上的非 ref-qualified 成员调用（std 全部允许） ----
TEST(AtomicRefBoundary, RvalueObjectMemberCalls)
{
  EXPECT_EQ(5, cxx14::atomic<int>(5).load());
  EXPECT_EQ(5, static_cast<int>(cxx14::atomic<int>(5)));
  cxx14::atomic<int>(5).store(6);
  cxx14::atomic<int>(5) = 7;
  ++cxx14::atomic<int>(1);
  (void)cxx14::atomic<int>(2).fetch_add(1);
  (void)cxx14::atomic<int>(3).exchange(4);
  cxx14::atomic_flag().clear();
  (void)cxx14::atomic_flag().test_and_set();

  int x = 0;
  int y = 0;
  EXPECT_TRUE(cxx14::atomic<int *>(&x).load() == &x);
  (void)cxx14::atomic<int *>(&x).fetch_add(1);
  (void)cxx14::atomic<int *>(&x).exchange(&y);

  EXPECT_TRUE(cxx14::atomic<bool>(true).load());
  cxx14::atomic<bool>(true).store(false);
  (void)cxx14::atomic<bool>(true).exchange(false);
  bool expected = true;
  (void)cxx14::atomic<bool>(true).compare_exchange_weak(expected, false);
}

// ---- const 对象 / const 引用 / const&& 只读调用边界 ----
TEST(AtomicRefBoundary, ConstReadAndConstRvalueCalls)
{
  const cxx14::atomic<int> ca(5);
  EXPECT_EQ(5, ca.load());
  EXPECT_EQ(5, static_cast<int>(ca));
  (void)ca.is_lock_free();
  /* const&& 语境（C++98 近似：cxx14::move 的 const 降级返回 const T&）：
     const 成员可调用，修改成员不可用。 */
  EXPECT_EQ(5, cxx14::move(ca).load());
  EXPECT_EQ(5, static_cast<int>(cxx14::move(ca)));

  const volatile cxx14::atomic<int> cva(7);
  EXPECT_EQ(7, cva.load());
  EXPECT_EQ(7, static_cast<int>(cva));
  (void)cva.is_lock_free();
}

// ---- volatile 互操作：值读取 / 构造自 volatile 源 / 算术 ----
TEST(AtomicRefBoundary, VolatileInteropReadsAndConstruction)
{
  volatile cxx14::atomic<int> va(9);
  EXPECT_EQ(9, va.load());
  EXPECT_EQ(9, static_cast<int>(va));
  int copied = va; /* 值转换（const volatile operator int()） */
  EXPECT_EQ(9, copied);

  /* 构造自 volatile 源：std 经“值构造 + 转换”得到当前值副本（cxx14 对拍一致）。 */
  cxx14::atomic<int> from_volatile(va);
  EXPECT_EQ(9, from_volatile.load());

  va.store(11);
  EXPECT_EQ(11, va.load());
  va = 12;
  EXPECT_EQ(12, va.load());
  va += 1;
  ++va;
  EXPECT_EQ(14, va.load());

  volatile cxx14::atomic<int *> vp(&copied);
  EXPECT_TRUE(vp.load() == &copied);

  volatile cxx14::atomic<bool> vb(false);
  vb = true;
  EXPECT_TRUE(vb.load());
}
