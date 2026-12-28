// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>

#include <atomic>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

template<typename Cx, typename Std, bool IsFlag>
struct atomic_literal_parity
{
	static_assert(std::is_literal_type<Cx>::value,
		      "atomic form must be a literal type");
	static_assert(std::is_literal_type<Cx>::value ==
		      std::is_literal_type<Std>::value,
		      "literal parity with std::atomic");
};

template<typename Cx, typename Std>
struct atomic_literal_parity<Cx, Std, true>
{
	static_assert(!std::is_literal_type<Cx>::value,
		      "B14: atomic_flag is not a literal type (1.1.6 boundary)");
};

template<typename Cx, typename Std, bool IsFlag = false>
struct atomic_form_parity : atomic_literal_parity<Cx, Std, IsFlag>
{
	static_assert(std::is_trivially_copyable<Cx>::value ==
		      std::is_trivially_copyable<Std>::value,
		      "trivially copyable parity with std::atomic");
	static_assert(!std::is_copy_constructible<Cx>::value,
		      "atomic form must not be copy constructible");
	static_assert(std::is_copy_constructible<Cx>::value ==
		      std::is_copy_constructible<Std>::value,
		      "copy constructible parity with std::atomic");
	static_assert(!std::is_copy_assignable<Cx>::value,
		      "atomic form must not be copy assignable");
	static_assert(std::is_copy_assignable<Cx>::value ==
		      std::is_copy_assignable<Std>::value,
		      "copy assignable parity with std::atomic");
	static_assert(!std::is_move_constructible<Cx>::value,
		      "atomic form must not be move constructible");
	static_assert(std::is_move_constructible<Cx>::value ==
		      std::is_move_constructible<Std>::value,
		      "move constructible parity with std::atomic");
	static_assert(!std::is_move_assignable<Cx>::value,
		      "atomic form must not be move assignable");
	static_assert(std::is_move_assignable<Cx>::value ==
		      std::is_move_assignable<Std>::value,
		      "move assignable parity with std::atomic");

	static_assert(std::is_default_constructible<Cx>::value,
		      "atomic form must be default constructible");
	static_assert(std::is_default_constructible<Cx>::value ==
		      std::is_default_constructible<Std>::value,
		      "default constructible parity with std::atomic");
	static_assert(std::is_nothrow_default_constructible<Cx>::value,
		      "atomic form default ctor must be noexcept");
	static_assert(std::is_nothrow_default_constructible<Cx>::value ==
		      std::is_nothrow_default_constructible<Std>::value,
		      "nothrow default constructible parity with std::atomic");
	static_assert(std::is_destructible<Cx>::value,
		      "atomic form must be destructible");
	static_assert(std::is_nothrow_destructible<Cx>::value,
		      "atomic form destructor must be noexcept");
	static_assert(std::is_nothrow_destructible<Cx>::value ==
		      std::is_nothrow_destructible<Std>::value,
		      "nothrow destructible parity with std::atomic");
	static_assert(std::is_trivially_destructible<Cx>::value,
		      "atomic form must be trivially destructible");
	static_assert(std::is_trivially_destructible<Cx>::value ==
		      std::is_trivially_destructible<Std>::value,
		      "trivially destructible parity with std::atomic");

	static_assert(std::is_standard_layout<Cx>::value,
		      "atomic form must be standard-layout");
	static_assert(std::is_standard_layout<Cx>::value ==
		      std::is_standard_layout<Std>::value,
		      "standard-layout parity with std::atomic");
	static_assert(!std::is_empty<Cx>::value, "atomic form must not be empty");
	static_assert(std::is_empty<Cx>::value == std::is_empty<Std>::value,
		      "empty parity with std::atomic");
	static_assert(!std::is_polymorphic<Cx>::value,
		      "atomic form must not be polymorphic");
	static_assert(std::is_polymorphic<Cx>::value ==
		      std::is_polymorphic<Std>::value,
		      "polymorphic parity with std::atomic");
	static_assert(!std::is_abstract<Cx>::value,
		      "atomic form must not be abstract");
	static_assert(std::is_abstract<Cx>::value ==
		      std::is_abstract<Std>::value,
		      "abstract parity with std::atomic");

	static_assert(!std::is_final<Cx>::value, "atomic form is not final");

	static_assert(!std::is_trivially_default_constructible<Cx>::value,
		      "B1/B2 boundary: value-init default ctor is user-provided");
	static_assert(!std::is_trivial<Cx>::value,
		      "B1/B2 boundary: non-trivial default ctor");
	static_assert(!std::is_pod<Cx>::value,
		      "B1/B2 boundary: non-POD (non-trivial default ctor)");
};

static_assert(sizeof(atomic_form_parity<cxx14::atomic_flag, std::atomic_flag, true>) > 0, "flag");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<bool>, std::atomic<bool> >) > 0, "bool");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<char>, std::atomic<char> >) > 0, "char");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<signed char>, std::atomic<signed char> >) > 0, "schar");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<unsigned char>, std::atomic<unsigned char> >) > 0, "uchar");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<short>, std::atomic<short> >) > 0, "short");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<unsigned short>, std::atomic<unsigned short> >) > 0, "ushort");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<int>, std::atomic<int> >) > 0, "int");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<unsigned int>, std::atomic<unsigned int> >) > 0, "uint");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<long>, std::atomic<long> >) > 0, "long");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<unsigned long>, std::atomic<unsigned long> >) > 0, "ulong");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<long long>, std::atomic<long long> >) > 0, "llong");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<unsigned long long>, std::atomic<unsigned long long> >) > 0, "ullong");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<wchar_t>, std::atomic<wchar_t> >) > 0, "wchar");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<int*>, std::atomic<int*> >) > 0, "ptr");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<const int*>, std::atomic<const int*> >) > 0, "cptr");
static_assert(sizeof(atomic_form_parity<cxx14::atomic<void*>, std::atomic<void*> >) > 0, "vptr");

template<typename Cx, typename Std>
struct atomic_base_parity
{
	static_assert(std::is_trivially_copyable<Cx>::value ==
		      std::is_trivially_copyable<Std>::value,
		      "compat atomic base trivial-copyable parity with std::atomic");
	static_assert(!std::is_copy_constructible<Cx>::value, "compat base copy ctor deleted");
	static_assert(!std::is_copy_assignable<Cx>::value, "compat base copy assign deleted");
	static_assert(!std::is_move_constructible<Cx>::value, "compat base not move constructible");
	static_assert(!std::is_move_assignable<Cx>::value, "compat base not move assignable");
	static_assert(std::is_standard_layout<Cx>::value, "compat base standard-layout");
	static_assert(std::is_trivially_destructible<Cx>::value, "compat base trivial dtor");
	static_assert(std::is_literal_type<Cx>::value, "compat base literal");
	static_assert(std::is_default_constructible<Cx>::value, "compat base default ctor");
	static_assert(std::is_nothrow_default_constructible<Cx>::value, "compat base nothrow default ctor");
	static_assert(!std::is_trivially_default_constructible<Cx>::value,
		      "compat base value-init default ctor is user-provided (B)");
	static_assert(!std::is_trivial<Cx>::value, "compat base non-trivial (B)");
	static_assert(!std::is_pod<Cx>::value, "compat base non-POD (B)");
	static_assert(!std::is_final<Cx>::value, "compat base not final");
	static_assert(!std::is_polymorphic<Cx>::value, "compat base not polymorphic");
};

static_assert(sizeof(atomic_base_parity<cxx14::CXX14_ATOMIC_BASE<int>, std::atomic<int> >) > 0, "base int");
static_assert(sizeof(atomic_base_parity<cxx14::CXX14_ATOMIC_BASE<int*>, std::atomic<int*> >) > 0, "base int*");

static_assert(std::is_trivially_copyable<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base trivially copyable");
static_assert(std::is_trivial<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base trivial");
static_assert(std::is_trivially_default_constructible<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base trivially default constructible");
static_assert(std::is_standard_layout<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base standard-layout");
static_assert(std::is_literal_type<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base literal");
static_assert(std::is_trivially_destructible<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base trivial dtor");
static_assert(std::is_nothrow_default_constructible<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base nothrow default ctor");
static_assert(std::is_copy_constructible<cxx14::CXX14_ATOMIC_FLAG_BASE>::value,
	      "flag base carrier itself remains copyable POD");

TEST(AtomicCxx14TypeAttrs, DefaultValueInitAndClearBoundary)
{
	cxx14::atomic<int> ai;
	cxx14::atomic<bool> ab;
	cxx14::atomic<int*> ap;
	cxx14::atomic<long long> all;
	EXPECT_EQ(0, ai.load());
	EXPECT_FALSE(ab.load());
	EXPECT_EQ(static_cast<int*>(0), ap.load());
	EXPECT_EQ(0, all.load());

	cxx14::atomic_flag af;
	EXPECT_FALSE(af.test_and_set());
	EXPECT_TRUE(af.test_and_set());
	af.clear();
	EXPECT_FALSE(af.test_and_set());
}

TEST(AtomicCxx14TypeAttrs, AtomicFlagDefaultAndLiteralBoundary)
{
	static_assert(!std::is_literal_type<cxx14::atomic_flag>::value,
		      "B14: atomic_flag is not a literal type");
	EXPECT_EQ(1u, sizeof(cxx14::atomic_flag));

	cxx14::atomic_flag runtime_flag;
	EXPECT_FALSE(runtime_flag.test_and_set());
	runtime_flag.clear();
	EXPECT_FALSE(runtime_flag.test_and_set());
}

TEST(AtomicCxx14TypeAttrs, NonCopyableValueAssignmentStillWorks)
{
	cxx14::atomic<int> a(1);
	a = 2;
	EXPECT_EQ(2, a.load());
	a += 3;
	EXPECT_EQ(5, a.load());
	EXPECT_EQ(6, ++a);
	EXPECT_EQ(6, a++);
	EXPECT_EQ(7, a.load());
	a -= 4;
	EXPECT_EQ(3, a.load());

	cxx14::atomic<int*> p(static_cast<int*>(0));
	int value = 42;
	p = &value;
	EXPECT_EQ(&value, p.load());

	cxx14::atomic<bool> b(false);
	b = true;
	EXPECT_TRUE(b.load());
	b = false;
	EXPECT_FALSE(b.load());

	cxx14::atomic_flag f = { };
	EXPECT_FALSE(f.test_and_set());
	EXPECT_TRUE(f.test_and_set());
	f.clear();
	EXPECT_FALSE(f.test_and_set());
}

TEST(AtomicCxx14TypeAttrs, CompatBaseDefaultValueInitBoundary)
{
	cxx14::CXX14_ATOMIC_BASE<int> base_int;
	cxx14::CXX14_ATOMIC_BASE<int*> base_ptr;
	cxx14::CXX14_ATOMIC_FLAG_BASE flag_base = { };
	EXPECT_EQ(0, base_int.load());
	EXPECT_EQ(static_cast<int*>(0), base_ptr.load());
	EXPECT_EQ(0, static_cast<int>(flag_base._M_i));
}

}
