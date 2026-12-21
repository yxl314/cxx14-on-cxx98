// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：类型与通用契约（atomic<bool> / 12 个整型特化 / 别名 /
// value_type / 默认构造）。
//
// 契约来源：docs/test-contract/atomic.md 的 §1 A/B 行（唯一来源）。本文件覆盖
//   A1  bool 特化成员集；A2 12 个整型特化；A10 value_type/difference_type；
//   A11 默认构造零初始化；B1 默认构造值初始化（文档化差异）。
// 只包含公开聚合头：<cxx14/atomic/atomic.hpp>，以及用于类型同一性断言的
// <cxx14/type_traits/type_traits.hpp>。无平台/编译器分支，不读 detail。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/atomic/support_atomic_traits.hpp"

namespace
{

// 12 个整型特化的通用可观察行为：默认/值构造、转换、赋值、store/load/exchange、
// CAS 成功/失败、fetch_*、自增/自减与复合赋值。模板体在任一实例上覆盖同一批
// 基类成员行；每实例化一次同时验证该「整型特化」本身完整可用（A2）。
template <typename A>
void exercise_integral_specialization()
{
  typedef typename A::value_type value_type;

  A default_constructed;
  EXPECT_EQ(static_cast<value_type>(0), default_constructed.load());

  A initialized(static_cast<value_type>(3));
  EXPECT_EQ(static_cast<value_type>(3), initialized.load());

  const value_type converted = initialized;
  EXPECT_EQ(static_cast<value_type>(3), converted);

  const value_type assigned = (initialized = static_cast<value_type>(4));
  EXPECT_EQ(static_cast<value_type>(4), assigned);
  EXPECT_EQ(static_cast<value_type>(4), initialized.load());

  EXPECT_EQ(static_cast<value_type>(4), initialized.exchange(static_cast<value_type>(5)));
  EXPECT_EQ(static_cast<value_type>(5), initialized.load());

  initialized.store(static_cast<value_type>(6));
  EXPECT_EQ(static_cast<value_type>(6), initialized.load());

  // CAS 成功：写入 desired、expected 不变、返回 true。
  value_type expected = static_cast<value_type>(6);
  EXPECT_TRUE(initialized.compare_exchange_strong(expected, static_cast<value_type>(7)));
  EXPECT_EQ(static_cast<value_type>(7), initialized.load());
  EXPECT_EQ(static_cast<value_type>(6), expected);

  // CAS 失败：值不变、expected 回写当前值、返回 false。
  expected = static_cast<value_type>(6);
  EXPECT_FALSE(initialized.compare_exchange_strong(expected, static_cast<value_type>(8)));
  EXPECT_EQ(static_cast<value_type>(7), initialized.load());
  EXPECT_EQ(static_cast<value_type>(7), expected);

  expected = static_cast<value_type>(7);
  EXPECT_TRUE(initialized.compare_exchange_weak(expected, static_cast<value_type>(9)));
  EXPECT_EQ(static_cast<value_type>(9), initialized.load());

  initialized.store(static_cast<value_type>(10));
  EXPECT_EQ(static_cast<value_type>(10), initialized.fetch_add(static_cast<value_type>(2)));
  EXPECT_EQ(static_cast<value_type>(12), initialized.load());
  EXPECT_EQ(static_cast<value_type>(12), initialized.fetch_sub(static_cast<value_type>(5)));
  EXPECT_EQ(static_cast<value_type>(7), initialized.load());
  EXPECT_EQ(static_cast<value_type>(7), initialized.fetch_and(static_cast<value_type>(3)));
  EXPECT_EQ(static_cast<value_type>(3), initialized.load());
  EXPECT_EQ(static_cast<value_type>(3), initialized.fetch_or(static_cast<value_type>(8)));
  EXPECT_EQ(static_cast<value_type>(11), initialized.load());
  EXPECT_EQ(static_cast<value_type>(11), initialized.fetch_xor(static_cast<value_type>(1)));
  EXPECT_EQ(static_cast<value_type>(10), initialized.load());

  initialized.store(static_cast<value_type>(10));
  EXPECT_EQ(static_cast<value_type>(11), ++initialized);
  EXPECT_EQ(static_cast<value_type>(11), initialized--);
  EXPECT_EQ(static_cast<value_type>(10), initialized.load());
  EXPECT_EQ(static_cast<value_type>(9), --initialized);
  EXPECT_EQ(static_cast<value_type>(9), initialized++);
  EXPECT_EQ(static_cast<value_type>(10), initialized.load());
  EXPECT_EQ(static_cast<value_type>(13), (initialized += static_cast<value_type>(3)));
  EXPECT_EQ(static_cast<value_type>(13), initialized.load());
  EXPECT_EQ(static_cast<value_type>(10), (initialized -= static_cast<value_type>(3)));
  EXPECT_EQ(static_cast<value_type>(10), initialized.load());

  // is_lock_free 与自由函数对同一对象一致（A9/A18 的成员-自由函数同源承诺）。
  EXPECT_EQ(initialized.is_lock_free(), cxx14::atomic_is_lock_free(&initialized));
}

// 底座整型已知的 10 个特化：value_type 与 difference_type 都等于底座类型（A10）。
template <typename A, typename ValueType>
void check_value_and_difference_type()
{
  EXPECT_TRUE((cxx14::is_same<typename A::value_type, ValueType>::value));
  EXPECT_TRUE((cxx14::is_same<typename A::difference_type, ValueType>::value));
}

// long long 底座类型不可在公开面命名（C++98 无 ISO 拼写）：按 A10 校验两个
// 兼容成员彼此相同（整型特化的 difference_type = value_type）。
template <typename A>
void check_difference_type_matches_value()
{
  EXPECT_TRUE((cxx14::is_same<typename A::difference_type,
                              typename A::value_type>::value));
}

} // namespace

// CONTRACT: atomic:A1 —— atomic<bool> 具备标准成员集；value_type = bool；
// 无 fetch/算术成员由 A25 的签名探针单独锁定。
// 单一 seq_cst 强序模型的公开特性宏（契约 §1 单一内存序政策）：值必须为 1，
// 且必须能作为常量表达式被消费者条件编译/断言使用（R7 死宏门禁要求有真实引用）。
TEST(AtomicTypes, SeqCstOnlyFeatureMacro)
{
  EXPECT_EQ(1, CXX14_ATOMIC_SEQ_CST_ONLY);
  char const_assert_[(CXX14_ATOMIC_SEQ_CST_ONLY == 1) ? 1 : -1];
  (void)const_assert_;
}

TEST(AtomicTypes, BoolSpecializationMemberSet)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_bool::value_type, bool>::value));

  cxx14::atomic<bool> default_constructed;
  EXPECT_FALSE(default_constructed.load());

  cxx14::atomic<bool> initialized(true);
  EXPECT_TRUE(initialized.load());
  EXPECT_TRUE(static_cast<bool>(initialized));

  // A8：赋值返回写入值（写入 false 时返回 false）。
  EXPECT_FALSE((initialized = false));
  EXPECT_FALSE(initialized.load());

  EXPECT_FALSE(initialized.exchange(true));
  EXPECT_TRUE(initialized.load());

  initialized.store(false);
  EXPECT_FALSE(initialized.load());

  bool expected = false;
  EXPECT_TRUE(initialized.compare_exchange_strong(expected, true));
  EXPECT_TRUE(initialized.load());
  EXPECT_FALSE(expected);

  expected = false;
  EXPECT_FALSE(initialized.compare_exchange_strong(expected, false));
  EXPECT_TRUE(expected);
  EXPECT_TRUE(initialized.load());

  expected = true;
  EXPECT_TRUE(initialized.compare_exchange_weak(expected, false));
  EXPECT_FALSE(initialized.load());

  EXPECT_EQ(initialized.is_lock_free(), cxx14::atomic_is_lock_free(&initialized));

  // A1 声明的成员确实存在（否则本行编译失败）。
  EXPECT_TRUE(atomic_test_support::has_standard_members<cxx14::atomic<bool> >::store);
  EXPECT_TRUE(atomic_test_support::has_standard_members<cxx14::atomic<bool> >::load);
  EXPECT_TRUE(atomic_test_support::has_standard_members<cxx14::atomic<bool> >::exchange);
  EXPECT_TRUE(atomic_test_support::has_standard_members<
              cxx14::atomic<bool> >::compare_exchange_weak);
  EXPECT_TRUE(atomic_test_support::has_standard_members<
              cxx14::atomic<bool> >::compare_exchange_strong);
  EXPECT_TRUE(atomic_test_support::has_standard_members<
              cxx14::atomic<bool> >::is_lock_free);
}

// CONTRACT: atomic:A2 —— 12 个整型特化逐个完整可用（含长整型载体）。
TEST(AtomicTypes, IntegralSpecializationsRoundtrip)
{
  exercise_integral_specialization<cxx14::atomic_char>();
  exercise_integral_specialization<cxx14::atomic_schar>();
  exercise_integral_specialization<cxx14::atomic_uchar>();
  exercise_integral_specialization<cxx14::atomic_short>();
  exercise_integral_specialization<cxx14::atomic_ushort>();
  exercise_integral_specialization<cxx14::atomic_int>();
  exercise_integral_specialization<cxx14::atomic_uint>();
  exercise_integral_specialization<cxx14::atomic_long>();
  exercise_integral_specialization<cxx14::atomic_ulong>();
  exercise_integral_specialization<cxx14::atomic_llong>();
  exercise_integral_specialization<cxx14::atomic_ullong>();
  exercise_integral_specialization<cxx14::atomic_wchar_t>();
  cxx14::atomic_int probe(9);
  EXPECT_EQ(9, probe.load());
}

// CONTRACT: atomic:A10 —— value_type / difference_type 兼容成员。
TEST(AtomicTypes, ValueTypeAndDifferenceType)
{
  check_value_and_difference_type<cxx14::atomic_char, char>();
  check_value_and_difference_type<cxx14::atomic_schar, signed char>();
  check_value_and_difference_type<cxx14::atomic_uchar, unsigned char>();
  check_value_and_difference_type<cxx14::atomic_short, short>();
  check_value_and_difference_type<cxx14::atomic_ushort, unsigned short>();
  check_value_and_difference_type<cxx14::atomic_int, int>();
  check_value_and_difference_type<cxx14::atomic_uint, unsigned int>();
  check_value_and_difference_type<cxx14::atomic_long, long>();
  check_value_and_difference_type<cxx14::atomic_ulong, unsigned long>();
  check_value_and_difference_type<cxx14::atomic_wchar_t, wchar_t>();

  check_difference_type_matches_value<cxx14::atomic_llong>();
  check_difference_type_matches_value<cxx14::atomic_ullong>();
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int::value_type, int>::value));
}

// CONTRACT: atomic:A11
// CONTRACT: atomic:B1 —— 默认构造给出确定值：整型 0 / bool false / 指针空
// （B1 文档化差异：C++14 默认构造不初始化，本库值初始化）。
TEST(AtomicTypes, DefaultConstructionGivesDeterministicValue)
{
  cxx14::atomic<char> character;
  EXPECT_EQ(0, static_cast<int>(character.load()));

  cxx14::atomic<short> short_integer;
  EXPECT_EQ(0, static_cast<int>(short_integer.load()));

  cxx14::atomic<int> integer;
  EXPECT_EQ(0, integer.load());

  cxx14::atomic<unsigned int> unsigned_integer;
  EXPECT_EQ(0u, unsigned_integer.load());

  cxx14::atomic<long> long_integer;
  EXPECT_EQ(0L, long_integer.load());

  cxx14::atomic<wchar_t> wide_character;
  EXPECT_EQ(0, static_cast<int>(wide_character.load()));

  cxx14::atomic<bool> boolean;
  EXPECT_FALSE(boolean.load());

  int value = 0;
  cxx14::atomic<int *> pointer;
  EXPECT_TRUE(pointer.load() == 0);
  EXPECT_TRUE(pointer.load() != &value);
}

// §1.5 别名表：每个别名必须指向对应 atomic<底座类型> 的同一类型。映射错误 =
// 本用例编译失败（比运行期断言更强）。表无 `#` 列，门禁不要求契约标记。
TEST(AtomicTypes, FortyThreeAliasesMapToExpectedSpecializations)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_bool, cxx14::atomic<bool> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_char, cxx14::atomic<char> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_schar,
                              cxx14::atomic<signed char> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uchar,
                              cxx14::atomic<unsigned char> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_wchar_t,
                              cxx14::atomic<wchar_t> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_short, cxx14::atomic<short> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_ushort,
                              cxx14::atomic<unsigned short> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int, cxx14::atomic<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint,
                              cxx14::atomic<unsigned int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_long, cxx14::atomic<long> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_ulong,
                              cxx14::atomic<unsigned long> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_llong,
                              cxx14::atomic<cxx14::atomic_llong::value_type> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_ullong,
                              cxx14::atomic<cxx14::atomic_ullong::value_type> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int8_t,
                              cxx14::atomic<cxx14::int8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint8_t,
                              cxx14::atomic<cxx14::uint8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int16_t,
                              cxx14::atomic<cxx14::int16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint16_t,
                              cxx14::atomic<cxx14::uint16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int32_t,
                              cxx14::atomic<cxx14::int32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint32_t,
                              cxx14::atomic<cxx14::uint32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int64_t,
                              cxx14::atomic<cxx14::int64_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint64_t,
                              cxx14::atomic<cxx14::uint64_t> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_least8_t,
                              cxx14::atomic<cxx14::int_least8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_least8_t,
                              cxx14::atomic<cxx14::uint_least8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_least16_t,
                              cxx14::atomic<cxx14::int_least16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_least16_t,
                              cxx14::atomic<cxx14::uint_least16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_least32_t,
                              cxx14::atomic<cxx14::int_least32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_least32_t,
                              cxx14::atomic<cxx14::uint_least32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_least64_t,
                              cxx14::atomic<cxx14::int_least64_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_least64_t,
                              cxx14::atomic<cxx14::uint_least64_t> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_fast8_t,
                              cxx14::atomic<cxx14::int_fast8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_fast8_t,
                              cxx14::atomic<cxx14::uint_fast8_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_fast16_t,
                              cxx14::atomic<cxx14::int_fast16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_fast16_t,
                              cxx14::atomic<cxx14::uint_fast16_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_fast32_t,
                              cxx14::atomic<cxx14::int_fast32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_fast32_t,
                              cxx14::atomic<cxx14::uint_fast32_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int_fast64_t,
                              cxx14::atomic<cxx14::int_fast64_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uint_fast64_t,
                              cxx14::atomic<cxx14::uint_fast64_t> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_intptr_t,
                              cxx14::atomic<cxx14::intptr_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_uintptr_t,
                              cxx14::atomic<cxx14::uintptr_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_size_t,
                              cxx14::atomic<cxx14::size_t> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::atomic_ptrdiff_t,
                              cxx14::atomic<cxx14::ptrdiff_t> >::value));

  // intmax/uintmax 的底座类型不在公开面可命名（detail 形制），只验证别名可用。
  cxx14::atomic_intmax_t intmax_atomic;
  intmax_atomic.store(static_cast<cxx14::atomic_intmax_t::value_type>(1));
  EXPECT_EQ(static_cast<cxx14::atomic_intmax_t::value_type>(1),
            intmax_atomic.load());
  cxx14::atomic_uintmax_t uintmax_atomic;
  uintmax_atomic.store(static_cast<cxx14::atomic_uintmax_t::value_type>(2));
  EXPECT_EQ(static_cast<cxx14::atomic_uintmax_t::value_type>(2),
            uintmax_atomic.load());
}

// CONTRACT: atomic:B8 —— atomic<T>/atomic_flag 的析构必须平凡（C++14
// [atomics.types.generic] 要求；task-17 删除全部用户定义空析构后的回归点）。
// 判定用公开 type_traits 聚合头的 is_trivially_destructible（不直接写编译器
// 内建/探测宏，跨编译器语义由 type_traits 模块负责）。
TEST(AtomicTypes, TriviallyDestructible)
{
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic<bool> >::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic<char> >::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic<long> >::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic_llong>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic_ullong>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic<int *> >::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::atomic_flag>::value));
}
