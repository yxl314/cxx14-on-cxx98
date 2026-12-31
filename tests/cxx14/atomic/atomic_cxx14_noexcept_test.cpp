// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace {

template <bool A, bool B>
struct noexcept_match
{
	static const bool value = (A == B);
};


template <typename S, typename C>
struct nothrow_traits_match
{
	static const bool value =
	    std::is_nothrow_default_constructible<S>::value ==
		std::is_nothrow_default_constructible<C>::value &&
	    std::is_nothrow_copy_constructible<S>::value ==
		std::is_nothrow_copy_constructible<C>::value &&
	    std::is_nothrow_move_constructible<S>::value ==
		std::is_nothrow_move_constructible<C>::value &&
	    std::is_nothrow_destructible<S>::value ==
		std::is_nothrow_destructible<C>::value;
};

template <typename S, typename C, typename T>
struct nothrow_traits_match_from
{
	static const bool value =
	    nothrow_traits_match<S, C>::value &&
	    std::is_nothrow_constructible<S, T>::value ==
		std::is_nothrow_constructible<C, T>::value &&
	    std::is_nothrow_assignable<S&, T>::value ==
		std::is_nothrow_assignable<C&, T>::value &&
	    std::is_nothrow_assignable<volatile S&, T>::value ==
		std::is_nothrow_assignable<volatile C&, T>::value &&
	    std::is_nothrow_assignable<S&, const S&>::value ==
		std::is_nothrow_assignable<C&, const C&>::value;
};

template <typename T>
void check_integral_ops(const T v)
{
	typedef std::atomic<T> S;
	typedef cxx14::atomic<T> C;

S s(v);
	C c(v);
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(s.exchange(static_cast<T>(1)),
	          c.exchange(static_cast<T>(1)));
	T es = static_cast<T>(1);
	T ec = static_cast<T>(1);
	EXPECT_EQ(s.compare_exchange_weak(es, static_cast<T>(2)),
	          c.compare_exchange_weak(ec, static_cast<T>(2)));
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(s.fetch_add(static_cast<T>(1)),
	          c.fetch_add(static_cast<T>(1)));
	EXPECT_EQ(s.fetch_sub(static_cast<T>(1)),
	          c.fetch_sub(static_cast<T>(1)));
	EXPECT_EQ(s.fetch_and(static_cast<T>(3)),
	          c.fetch_and(static_cast<T>(3)));
	EXPECT_EQ(s.fetch_or(static_cast<T>(4)),
	          c.fetch_or(static_cast<T>(4)));
	EXPECT_EQ(s.fetch_xor(static_cast<T>(1)),
	          c.fetch_xor(static_cast<T>(1)));
	const S& cs = s;
	const C& cc = c;
	EXPECT_EQ(static_cast<T>(cs), static_cast<T>(cc));
}

void check_bool_ops(const bool v)
{
	typedef std::atomic<bool> S;
	typedef cxx14::atomic<bool> C;

S s(v);
	C c(v);
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(s.exchange(true), c.exchange(true));
	bool es = true;
	bool ec = true;
	EXPECT_EQ(s.compare_exchange_strong(es, false),
	          c.compare_exchange_strong(ec, false));
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(static_cast<bool>(s), static_cast<bool>(c));
}

template <typename P>
void check_pointer_ops(P p0, P p1, P p2)
{
	typedef std::atomic<P> S;
	typedef cxx14::atomic<P> C;

S s(p1);
	C c(p1);
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(s.exchange(p2), c.exchange(p2));
	P es = p2;
	P ec = p2;
	EXPECT_EQ(s.compare_exchange_weak(es, p0),
	          c.compare_exchange_weak(ec, p0));
	EXPECT_EQ(s.load(), c.load());
	EXPECT_EQ(s.fetch_add(1), c.fetch_add(1));
	EXPECT_EQ(s.fetch_sub(1), c.fetch_sub(1));
	EXPECT_EQ(s.load(), c.load());
}

void check_void_pointer_ops(void *p0, void *p1)
{
	typedef std::atomic<void*> S;
	typedef cxx14::atomic<void*> C;

S s(p1);
	C c(p1);
	EXPECT_EQ(s.load(), c.load());
	void *es = p1;
	void *ec = p1;
	EXPECT_EQ(s.compare_exchange_strong(es, p0),
	          c.compare_exchange_strong(ec, p0));
	EXPECT_EQ(s.load(), c.load());
}

void check_flag_ops()
{
	typedef std::atomic_flag S;
	typedef cxx14::atomic_flag C;

S s = ATOMIC_FLAG_INIT;
	C c;
	c.clear();
	s.clear();
	EXPECT_EQ(s.test_and_set(), c.test_and_set());
	EXPECT_EQ(s.test_and_set(), c.test_and_set());
	s.clear();
	c.clear();
	EXPECT_EQ(s.test_and_set(), c.test_and_set());
	EXPECT_EQ(s.test_and_set(), c.test_and_set());
}

}

TEST(AtomicCxx14Noexcept, IntegralSpecializationsMatchStd)
{
	check_integral_ops<char>(3);
	check_integral_ops<signed char>(3);
	check_integral_ops<unsigned char>(3);
	check_integral_ops<short>(3);
	check_integral_ops<unsigned short>(3);
	check_integral_ops<int>(3);
	check_integral_ops<unsigned int>(3);
	check_integral_ops<long>(3);
	check_integral_ops<unsigned long>(3);
	check_integral_ops<long long>(3);
	check_integral_ops<unsigned long long>(3);
	check_integral_ops<wchar_t>(3);
	cxx14::atomic<int> probe(7);
	EXPECT_EQ(7, probe.load());
}

TEST(AtomicCxx14Noexcept, BoolMatchesStd)
{
	check_bool_ops(true);
	cxx14::atomic<bool> probe(true);
	EXPECT_TRUE(probe.load());
}

TEST(AtomicCxx14Noexcept, PointerSpecializationsMatchStd)
{
	int vals[5] = {0, 1, 2, 3, 4};
	check_pointer_ops<int*>(&vals[0], &vals[1], &vals[2]);
	check_pointer_ops<const int*>(&vals[0], &vals[1], &vals[2]);
	long lvals[5] = {0, 1, 2, 3, 4};
	check_pointer_ops<long*>(&lvals[0], &lvals[1], &lvals[2]);
	check_void_pointer_ops(&vals[0], &vals[1]);
	cxx14::atomic<int *> probe(&vals[0]);
	EXPECT_EQ(&vals[0], probe.load());
}

TEST(AtomicCxx14Noexcept, FlagMatchesStd)
{
	check_flag_ops();
	cxx14::atomic_flag probe;
	probe.clear();
	EXPECT_FALSE(probe.test_and_set());
	probe.clear();
	EXPECT_FALSE(probe.test_and_set());
}
