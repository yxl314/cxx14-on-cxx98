// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：指针特化 atomic<T*>（读写/CAS/元素单位指针算术/自由函数）。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A13 指针特化的构造/operator=/operator T*/is_lock_free/store/load/exchange/CAS；
//   A14 fetch_add/fetch_sub/++/--/+=/-= 以**元素**为单位（历史 BUG-atomic-003 回归）；
//   A15 value_type=T*、difference_type=ptrdiff_t；
//   A22 自由函数 atomic_fetch_add/sub(atomic<T*>*, ptrdiff_t)。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp> 与类型同一性断言所需的
// <cxx14/type_traits/type_traits.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cxx14/cstddef.hpp>

#include "unit/atomic/support_atomic_traits.hpp"

namespace
{

// 元素宽度远大于 1 字节：若实现把「元素单位」误做成「字节单位」，指针会落在
// 元素内部而不是下一个元素（A14 的断言点）。
struct wide_element
{
  long words[4];
};

// 只声明、不定义：不完整对象类型（A26 的编译期准入边界）。
struct incomplete_holder;

} // namespace

// CONTRACT: atomic:A13 —— 指针值原子读写与 CAS；expected 失败回写。
TEST(AtomicPointer, LoadStoreExchangeAndCompareExchange)
{
  int first = 0;
  int second = 0;

  cxx14::atomic<int *> pointer;
  EXPECT_TRUE(pointer.load() == 0);

  pointer.store(&first);
  EXPECT_TRUE(pointer.load() == &first);

  EXPECT_TRUE(pointer.exchange(&second) == &first);
  EXPECT_TRUE(pointer.load() == &second);

  int *expected = &second;
  EXPECT_TRUE(pointer.compare_exchange_strong(expected, &first));
  EXPECT_TRUE(pointer.load() == &first);
  EXPECT_TRUE(expected == &second); // 成功时 expected 不变

  expected = &second;
  EXPECT_FALSE(pointer.compare_exchange_strong(expected, &second));
  EXPECT_TRUE(pointer.load() == &first);
  EXPECT_TRUE(expected == &first); // 失败时 expected 回写当前值

  expected = &first;
  EXPECT_TRUE(pointer.compare_exchange_weak(expected, &second));
  EXPECT_TRUE(pointer.load() == &second);

  const int *converted = pointer; // operator T*
  EXPECT_TRUE(converted == &second);
  int *const assigned = (pointer = &first);
  EXPECT_TRUE(assigned == &first);
  EXPECT_TRUE(pointer.load() == &first);

  EXPECT_EQ(pointer.is_lock_free(), cxx14::atomic_is_lock_free(&pointer));
  EXPECT_TRUE(atomic_test_support::has_standard_members<cxx14::atomic<int *> >::store);
  EXPECT_TRUE(atomic_test_support::has_standard_members<
              cxx14::atomic<int *> >::compare_exchange_weak);
}

// CONTRACT: atomic:A15 —— value_type / difference_type 兼容成员。
TEST(AtomicPointer, ValueTypeAndDifferenceType)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<int *>::value_type, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<int *>::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<wide_element *>::value_type,
                              wide_element *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic<wide_element *>::difference_type,
                              cxx14::ptrdiff_t>::value));
}

// CONTRACT: atomic:A14 —— fetch_add/fetch_sub 以元素为单位，返回旧指针。
TEST(AtomicPointer, FetchAddSubUsesElementUnits)
{
  int values[6];
  for (int i = 0; i < 6; ++i)
    values[i] = i;

  cxx14::atomic<int *> pointer(&values[0]);
  EXPECT_TRUE(pointer.fetch_add(2) == &values[0]);
  EXPECT_TRUE(pointer.load() == &values[2]);
  EXPECT_TRUE(pointer.fetch_sub(1) == &values[2]);
  EXPECT_TRUE(pointer.load() == &values[1]);

  // 非 1 字节元素：错误的字节单位实现会把指针落在元素内部。
  wide_element elements[3];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(wide_pointer.fetch_add(1) == &elements[0]);
  EXPECT_TRUE(wide_pointer.load() == &elements[1]);
  EXPECT_TRUE(wide_pointer.fetch_sub(1) == &elements[1]);
  EXPECT_TRUE(wide_pointer.load() == &elements[0]);
}

// CONTRACT: atomic:A14 —— ++/--（前后缀）与 +=/-= 的返回值/元素步进。
TEST(AtomicPointer, IncrementDecrementAndCompoundAssignments)
{
  int values[6];
  cxx14::atomic<int *> pointer(&values[0]);

  EXPECT_TRUE(++pointer == &values[1]); // 前缀返回新值
  EXPECT_TRUE(pointer.load() == &values[1]);
  EXPECT_TRUE(pointer++ == &values[1]); // 后缀返回旧值
  EXPECT_TRUE(pointer.load() == &values[2]);
  EXPECT_TRUE(--pointer == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[1]);
  EXPECT_TRUE(pointer-- == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[0]);

  EXPECT_TRUE((pointer += 3) == &values[3]);
  EXPECT_TRUE(pointer.load() == &values[3]);
  EXPECT_TRUE((pointer -= 2) == &values[1]);
  EXPECT_TRUE(pointer.load() == &values[1]);

  wide_element elements[4];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(++wide_pointer == &elements[1]);
  EXPECT_TRUE(wide_pointer.load() == &elements[1]);
  EXPECT_TRUE((wide_pointer += 2) == &elements[3]);
  EXPECT_TRUE(wide_pointer.load() == &elements[3]);
}

// CONTRACT: atomic:A22 —— 自由函数 atomic_fetch_add/sub(atomic<T*>*, ptrdiff_t)。
TEST(AtomicPointer, FreeFetchAddSubUsesElementUnits)
{
  int values[6];
  cxx14::atomic<int *> pointer(&values[2]);

  EXPECT_TRUE(cxx14::atomic_fetch_add(&pointer, 1) == &values[2]);
  EXPECT_TRUE(pointer.load() == &values[3]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&pointer, 3) == &values[3]);
  EXPECT_TRUE(pointer.load() == &values[0]);

  wide_element elements[1];
  cxx14::atomic<wide_element *> wide_pointer(&elements[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&wide_pointer, 0) == &elements[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&wide_pointer, 0) == &elements[0]);
}

// CONTRACT: atomic:A26 —— 指针算术要求完整对象类型：完整对象 T 的 fetch_add
// 编译期准入成立（元素单位）；void/函数/不完整类型指针的 fetch_add/++/+= 是
// 编译错误，由负向用例 tests/negative/atomic/neg_void_pointer_arithmetic_rejected.cpp
// 固化（C8 与 A26 同一约束）。本运行时用例锁定「准入正例 + 非算术操作仍可用」。
TEST(AtomicPointer, PointerArithmeticRequiresCompleteObjectType)
{
  // 完整对象类型：fetch_add 可用（元素单位）。
  int values[2];
  cxx14::atomic<int *> complete_pointer(&values[0]);
  EXPECT_TRUE(complete_pointer.fetch_add(1) == &values[0]);
  EXPECT_TRUE(complete_pointer.load() == &values[1]);

  // 不完整对象类型：不走指针算术的操作（读写/CAS）仍合法；一旦实例化
  // fetch_add/++/+= 就会在编译期触发「完整对象类型」静态检查并失败。
  cxx14::atomic<incomplete_holder *> incomplete_pointer;
  EXPECT_TRUE(incomplete_pointer.load() == 0);
  incomplete_holder *expected = 0;
  EXPECT_TRUE(incomplete_pointer.compare_exchange_strong(expected, expected));
  EXPECT_TRUE(expected == 0);
  EXPECT_TRUE(incomplete_pointer.load() == 0);
}
