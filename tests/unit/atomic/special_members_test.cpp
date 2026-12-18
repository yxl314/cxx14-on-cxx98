// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// atomic 模块 1.1.3「特殊成员 / delete-default / 访问控制 / move-only」回归测试。
//
// 覆盖：
//   1. atomic<int>/atomic<bool>/atomic<T*>/atomic_flag 与其公开实现基类
//      CXX14_ATOMIC_BASE<T>/CXX14_ATOMIC_BASE<T*> 均不可拷贝/不可赋值（C++14
//      `= delete` → C++98 private 未定义）；1.1.3 P0：基类此前隐式可拷贝
//      （`= 5` / 拷贝构造 / 拷贝赋值 / volatile 拷贝赋值）已按 std __atomic_base 封印；
//   2. 值构造与值赋值语义保持（1.1.3 起 integral 特化显式转发非 volatile /
//      volatile 两档 operator=(T)，替代原来的 `using __base_type::operator=;`）；
//   3. 默认构造与析构可用性（运行期构造-销毁；默认零初始化/atomic_flag 默认清零
//      为本库文档化 B 偏差）；
//   4. 访问控制：基类拷贝封印后 using 声明移除；值赋值仍公开可达。
//
// 参考：C++14 [atomics.types.generic]（atomic 不可拷贝、`atomic& operator=(const
// atomic&) volatile = delete`）；vendored GCC 6.4 bits/atomic_base.h 的
// `__atomic_base` 拷贝三连封印（拷贝构造/拷贝赋值/volatile 拷贝赋值）。
//
// 契约行：atomic A1/A8/A23（构造、赋值/转换、类型族）；只包含公开聚合头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// ---- 拷贝/移动封印：atomic 家族 + 公开实现基类 ----
TEST(AtomicSpecialMembers, CopyAndMoveAreSealed)
{
  typedef cxx14::atomic<int> ai;
  typedef cxx14::atomic<bool> ab;
  typedef cxx14::atomic<int *> ap;
  typedef cxx14::atomic_flag af;
  typedef cxx14::CXX14_ATOMIC_BASE<int> ib;
  typedef cxx14::CXX14_ATOMIC_BASE<int *> pb;

  /* 1.1.3 P0 回归：基类（公开实现类型，对应 libstdc++ __atomic_base）不可拷贝。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ib>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ib>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ib, ib &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ib, const ib &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<ib &, const ib &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_convertible<ib &, ib>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<pb>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<pb>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<pb, const pb &>::value));

  /* atomic 各类特化：不可拷贝/不可移动（本库 C++98 档 move trait 与 copy 同值）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ai>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ai>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_move_constructible<ai>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ab>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ab>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<ap>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<ap>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_constructible<af>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_copy_assignable<af>::value));

  /* const/右值来源均不可构造：atomic 无移动构造（std 同：copy 已 delete 且未声明 move）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ai, const ai &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ab, const ab &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<ap, const ap &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_constructible<af, const af &>::value));
}

// ---- cv 拷贝赋值边界：volatile 对象的赋值语义与 std 对拍 ----
TEST(AtomicSpecialMembers, CvCopyAssignmentBoundary)
{
  typedef cxx14::atomic<int> ai;
  typedef cxx14::CXX14_ATOMIC_BASE<int> ib;

  /* atomic<T>：const/非 const 左值都不可赋给 volatile 对象（volatile 拷贝赋值
     = delete）；volatile 源与值赋值走 operator=(int) volatile（std 同法）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, const ai &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, ai &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ai &, ai>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_assignable<volatile ai &, volatile ai &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ai &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const volatile ai &, ai &>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ai &, int>::value));

  /* CXX14_ATOMIC_BASE：与 std __atomic_base 的三连封印一致
     （copy assign deleted；volatile copy assign deleted；仅 volatile 源可经值赋值）。 */
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ib &, const ib &>::value));
  CXX14_EXPECT_TRAIT_FALSE((bool)(cxx14::is_assignable<volatile ib &, ib &>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_assignable<volatile ib &, volatile ib &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<volatile ib &, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<ib &, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_assignable<const ib &, int>::value));
}

// ---- 值构造 / 值赋值 / 运算转发保持可用 ----
TEST(AtomicSpecialMembers, ValueConstructionAndAssignmentStillWork)
{
  /* 直接初始化：std 允许（`atomic<int> a(5)`）；拷贝初始化 `= 5` 在 std 因
     copy ctor deleted 而失败，cxx14 同（见 CopyInitBoundaries）。 */
  cxx14::atomic<int> a(1);
  a = 5;
  EXPECT_EQ(5, a.load());
  a += 3;
  ++a;
  EXPECT_EQ(9, a.load());

  volatile cxx14::atomic<int> va(1);
  va = 6;
  va += 2;
  ++va;
  EXPECT_EQ(9, va.load());

  cxx14::atomic<char> c('a');
  c = 'z';
  EXPECT_EQ('z', c.load());

  cxx14::atomic<short> s(1);
  s = 2;
  EXPECT_EQ(2, s.load());

  cxx14::atomic<unsigned int> u(1);
  u = 3;
  EXPECT_EQ(3u, u.load());

  cxx14::atomic<bool> flag(false);
  flag = true;
  EXPECT_TRUE(flag.load());

  int x = 0;
  int y = 0;
  cxx14::atomic<int *> p(&x);
  p = &y;
  EXPECT_TRUE(p.load() == &y);

  /* 公开实现基类：值构造 + 值赋值（显式转发 operator=）仍可用。 */
  cxx14::CXX14_ATOMIC_BASE<int> ib(4);
  ib = 6;
  EXPECT_EQ(6, ib.load());
  ib += 1;
  EXPECT_EQ(7, ib.load());
  volatile cxx14::CXX14_ATOMIC_BASE<int> vib(1);
  vib = 2;
  EXPECT_EQ(2, vib.load());

  int z = 0;
  int w = 0;
  cxx14::CXX14_ATOMIC_BASE<int *> pb(&z);
  pb = &w;
  EXPECT_TRUE(pb.load() == &w);
}

// ---- 构造/转换边界对拍（std：atomic(T) 可直构但拷贝初始化 `= T` 被 copy deleted 阻断） ----
TEST(AtomicSpecialMembers, CopyInitAndConversionBoundaries)
{
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<bool>, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int *>, int *>::value));
  /* 说明：std::atomic 的 T 构造非 explicit，但拷贝构造被删除；is_convertible
     在不同编译器/标准库的 C++98 兼容 trait 实现上对“删除拷贝 + 隐式转换”
     判定不一致（GCC=false / MSVC=true），故此处只锁 is_constructible。 */

  /* volatile 源可经值转换构造（std 同法，见 1.1.2 ref 轮测试）。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::atomic<int>,
                                   volatile cxx14::atomic<int> &>::value));

  /* 基类：值构造可直构；拷贝初始化 `= 5` 被 copy deleted 阻断（std 同）。 */
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::CXX14_ATOMIC_BASE<int>, int>::value));
}

// ---- 默认构造 / 析构 ----
TEST(AtomicSpecialMembers, DefaultConstructionAndDestruction)
{
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::atomic<int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::atomic<bool> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::atomic<int *> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::atomic_flag>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::CXX14_ATOMIC_BASE<int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<cxx14::CXX14_ATOMIC_BASE<int *> >::value));

  /* 默认构造零初始化（本库文档化 B 偏差：C++14 std 默认构造不初始化值）。 */
  cxx14::atomic<int> zi;
  cxx14::atomic<bool> zb;
  cxx14::atomic<int *> zp;
  cxx14::atomic_flag zf;
  EXPECT_EQ(0, zi.load());
  EXPECT_FALSE(zb.load());
  EXPECT_TRUE(zp.load() == 0);
  EXPECT_FALSE(zf.test_and_set()); /* 默认即 clear（文档化 B） */

  /* 运行期构造/析构全家族（作用域退出即析构，无崩溃/泄漏即可）。 */
  {
    cxx14::atomic<char> c(1);
    cxx14::atomic<short> s(2);
    cxx14::atomic<unsigned int> u(3);
    cxx14::atomic<int> i(4);
    cxx14::atomic<bool> b(true);
    int x = 0;
    cxx14::atomic<int *> p(&x);
    cxx14::atomic_flag f;
    cxx14::CXX14_ATOMIC_BASE<int> ib(5);
    cxx14::CXX14_ATOMIC_BASE<int *> pb(&x);
    EXPECT_EQ(1, c.load());
    EXPECT_EQ(2, s.load());
    EXPECT_EQ(3u, u.load());
    EXPECT_EQ(4, i.load());
    EXPECT_TRUE(b.load());
    EXPECT_TRUE(p.load() == &x);
    (void)f; (void)ib; (void)pb;
  }
}
