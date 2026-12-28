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
};

template<typename Cx, typename Std>
struct atomic_literal_parity<Cx, Std, true>
{
};

template<typename Cx, typename Std, bool IsFlag = false>
struct atomic_form_parity : atomic_literal_parity<Cx, Std, IsFlag>
{
};

template<typename Cx, typename Std>
struct atomic_base_parity
{
};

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
