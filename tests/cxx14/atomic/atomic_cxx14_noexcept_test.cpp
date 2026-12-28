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

	static_assert(nothrow_traits_match_from<S, C, T>::value,
	              "atomic<T> is_nothrow_* trait 对拍失败");

		static_assert(noexcept_match<noexcept(S()), noexcept(C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::atomic()");

		static_assert(noexcept_match<noexcept(S(std::declval<T>())), noexcept(C(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::atomic(T)");

		static_assert(noexcept_match<noexcept(std::declval<S&>().~S()), noexcept(std::declval<C&>().~C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::~atomic()");

		static_assert(noexcept_match<noexcept(static_cast<T>(std::declval<const S&>())), noexcept(static_cast<T>(std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::operator T() const");

		static_assert(noexcept_match<noexcept(static_cast<T>(std::declval<volatile S&>())), noexcept(static_cast<T>(std::declval<volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::operator T() volatile");

		static_assert(noexcept_match<noexcept(static_cast<T>(std::declval<const volatile S&>())), noexcept(static_cast<T>(std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T>::operator T() const volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>() = std::declval<T>()), noexcept(std::declval<C&>() = std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() = std::declval<T>()), noexcept(std::declval<volatile C&>() = std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().is_lock_free()), noexcept(std::declval<const C&>().is_lock_free())>::value,
	              "atomic C++14 noexcept 对拍失败: " "is_lock_free() const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().is_lock_free()), noexcept(std::declval<volatile C&>().is_lock_free())>::value,
	              "atomic C++14 noexcept 对拍失败: " "is_lock_free() volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().store(std::declval<T>())), noexcept(std::declval<C&>().store(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(T) const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().store(std::declval<T>())), noexcept(std::declval<volatile C&>().store(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().load()), noexcept(std::declval<const C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load() const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().load()), noexcept(std::declval<volatile C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().exchange(std::declval<T>())), noexcept(std::declval<C&>().exchange(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "exchange(T) const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().exchange(std::declval<T>())), noexcept(std::declval<volatile C&>().exchange(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "exchange(T) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_weak( std::declval<T&>(), std::declval<T>())), noexcept(std::declval<C&>().compare_exchange_weak( std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak(T&, T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().compare_exchange_weak( std::declval<T&>(), std::declval<T>())), noexcept(std::declval<volatile C&>().compare_exchange_weak( std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak(T&, T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_strong( std::declval<T&>(), std::declval<T>())), noexcept(std::declval<C&>().compare_exchange_strong( std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_strong(T&, T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().compare_exchange_strong( std::declval<T&>(), std::declval<T>())), noexcept(std::declval<volatile C&>().compare_exchange_strong( std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_strong(T&, T) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_add(std::declval<T>())), noexcept(std::declval<C&>().fetch_add(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_add(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_add(std::declval<T>())), noexcept(std::declval<volatile C&>().fetch_add(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_add(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_sub(std::declval<T>())), noexcept(std::declval<C&>().fetch_sub(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_sub(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_sub(std::declval<T>())), noexcept(std::declval<volatile C&>().fetch_sub(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_sub(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_and(std::declval<T>())), noexcept(std::declval<C&>().fetch_and(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_and(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_and(std::declval<T>())), noexcept(std::declval<volatile C&>().fetch_and(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_and(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_or(std::declval<T>())), noexcept(std::declval<C&>().fetch_or(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_or(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_or(std::declval<T>())), noexcept(std::declval<volatile C&>().fetch_or(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_or(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_xor(std::declval<T>())), noexcept(std::declval<C&>().fetch_xor(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_xor(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_xor(std::declval<T>())), noexcept(std::declval<volatile C&>().fetch_xor(std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_xor(T) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().operator++()), noexcept(std::declval<C&>().operator++())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator++()), noexcept(std::declval<volatile C&>().operator++())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator++(0)), noexcept(std::declval<C&>().operator++(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++(int)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator++(0)), noexcept(std::declval<volatile C&>().operator++(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++(int) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator--()), noexcept(std::declval<C&>().operator--())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator--()), noexcept(std::declval<volatile C&>().operator--())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator--(0)), noexcept(std::declval<C&>().operator--(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--(int)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator--(0)), noexcept(std::declval<volatile C&>().operator--(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--(int) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>() += std::declval<T>()), noexcept(std::declval<C&>() += std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator+=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() += std::declval<T>()), noexcept(std::declval<volatile C&>() += std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator+=(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() -= std::declval<T>()), noexcept(std::declval<C&>() -= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator-=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() -= std::declval<T>()), noexcept(std::declval<volatile C&>() -= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator-=(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() &= std::declval<T>()), noexcept(std::declval<C&>() &= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator&=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() &= std::declval<T>()), noexcept(std::declval<volatile C&>() &= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator&=(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() |= std::declval<T>()), noexcept(std::declval<C&>() |= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator|=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() |= std::declval<T>()), noexcept(std::declval<volatile C&>() |= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator|=(T) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() ^= std::declval<T>()), noexcept(std::declval<C&>() ^= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator^=(T)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() ^= std::declval<T>()), noexcept(std::declval<volatile C&>() ^= std::declval<T>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator^=(T) volatile");


		static_assert(noexcept_match<noexcept(std::atomic_is_lock_free(&std::declval<const S&>())), noexcept(cxx14::atomic_is_lock_free(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_is_lock_free");

		static_assert(noexcept_match<noexcept(std::atomic_is_lock_free( &std::declval<const volatile S&>())), noexcept(cxx14::atomic_is_lock_free(&std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_is_lock_free volatile");

		static_assert(noexcept_match<noexcept(std::atomic_store(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_store(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_store");

		static_assert(noexcept_match<noexcept(std::atomic_store(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_store(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_store volatile");

		static_assert(noexcept_match<noexcept(std::atomic_load(&std::declval<const S&>())), noexcept(cxx14::atomic_load(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_load");

		static_assert(noexcept_match<noexcept(std::atomic_load(&std::declval<const volatile S&>())), noexcept(cxx14::atomic_load(&std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_load volatile");

		static_assert(noexcept_match<noexcept(std::atomic_exchange(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_exchange(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_exchange");

		static_assert(noexcept_match<noexcept(std::atomic_exchange(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_exchange(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_exchange volatile");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_weak( &std::declval<S&>(), &std::declval<T&>(), std::declval<T>())), noexcept(cxx14::atomic_compare_exchange_weak( &std::declval<C&>(), &std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_weak");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_weak( &std::declval<volatile S&>(), &std::declval<T&>(), std::declval<T>())), noexcept(cxx14::atomic_compare_exchange_weak( &std::declval<volatile C&>(), &std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_weak volatile");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_strong( &std::declval<S&>(), &std::declval<T&>(), std::declval<T>())), noexcept(cxx14::atomic_compare_exchange_strong( &std::declval<C&>(), &std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_strong");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_strong( &std::declval<volatile S&>(), &std::declval<T&>(), std::declval<T>())), noexcept(cxx14::atomic_compare_exchange_strong( &std::declval<volatile C&>(), &std::declval<T&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_strong volatile");


		static_assert(noexcept_match<noexcept(std::atomic_fetch_add(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_add(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_add");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_add(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_add(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_add volatile");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_sub(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_sub(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_sub");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_sub(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_sub(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_sub volatile");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_and(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_and(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_and");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_and(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_and(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_and volatile");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_or(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_or(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_or");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_or(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_or(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_or volatile");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_xor(&std::declval<S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_xor(&std::declval<C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_xor");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_xor(&std::declval<volatile S&>(), std::declval<T>())), noexcept(cxx14::atomic_fetch_xor(&std::declval<volatile C&>(), std::declval<T>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_xor volatile");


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

	static_assert(nothrow_traits_match_from<S, C, bool>::value,
	              "atomic<bool> is_nothrow_* trait 对拍失败");

		static_assert(noexcept_match<noexcept(S()), noexcept(C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::atomic()");

		static_assert(noexcept_match<noexcept(S(std::declval<bool>())), noexcept(C(std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::atomic(bool)");

		static_assert(noexcept_match<noexcept(std::declval<S&>().~S()), noexcept(std::declval<C&>().~C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::~atomic()");

		static_assert(noexcept_match<noexcept(static_cast<bool>(std::declval<const S&>())), noexcept(static_cast<bool>(std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::operator bool() const");

		static_assert(noexcept_match<noexcept(static_cast<bool>(std::declval<volatile S&>())), noexcept(static_cast<bool>(std::declval<volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::operator bool() volatile");

		static_assert(noexcept_match<noexcept(static_cast<bool>(std::declval<const volatile S&>())), noexcept(static_cast<bool>(std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<bool>::operator bool() const volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() = std::declval<bool>()), noexcept(std::declval<C&>() = std::declval<bool>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(bool)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() = std::declval<bool>()), noexcept(std::declval<volatile C&>() = std::declval<bool>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(bool) volatile");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().is_lock_free()), noexcept(std::declval<const C&>().is_lock_free())>::value,
	              "atomic C++14 noexcept 对拍失败: " "is_lock_free() const");

		static_assert(noexcept_match<noexcept(std::declval<S&>().store(std::declval<bool>())), noexcept(std::declval<C&>().store(std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(bool) const");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().load()), noexcept(std::declval<const C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load() const");

		static_assert(noexcept_match<noexcept(std::declval<S&>().exchange(std::declval<bool>())), noexcept(std::declval<C&>().exchange(std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "exchange(bool) const");

		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_weak( std::declval<bool&>(), std::declval<bool>())), noexcept(std::declval<C&>().compare_exchange_weak( std::declval<bool&>(), std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak(bool&, bool)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().compare_exchange_strong( std::declval<bool&>(), std::declval<bool>())), noexcept(std::declval<volatile C&>().compare_exchange_strong( std::declval<bool&>(), std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_strong(bool&, bool) volatile");

		static_assert(noexcept_match<noexcept(std::atomic_is_lock_free(&std::declval<const S&>())), noexcept(cxx14::atomic_is_lock_free(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_is_lock_free");

		static_assert(noexcept_match<noexcept(std::atomic_store(&std::declval<S&>(), std::declval<bool>())), noexcept(cxx14::atomic_store(&std::declval<C&>(), std::declval<bool>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_store");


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

	static_assert(nothrow_traits_match_from<S, C, P>::value,
	              "atomic<T*> is_nothrow_* trait 对拍失败");

		static_assert(noexcept_match<noexcept(S()), noexcept(C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::atomic()");

		static_assert(noexcept_match<noexcept(S(std::declval<P>())), noexcept(C(std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::atomic(T*)");

		static_assert(noexcept_match<noexcept(std::declval<S&>().~S()), noexcept(std::declval<C&>().~C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::~atomic()");

		static_assert(noexcept_match<noexcept(static_cast<P>(std::declval<const S&>())), noexcept(static_cast<P>(std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::operator T*() const");

		static_assert(noexcept_match<noexcept(static_cast<P>(std::declval<volatile S&>())), noexcept(static_cast<P>(std::declval<volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::operator T*() volatile");

		static_assert(noexcept_match<noexcept(static_cast<P>(std::declval<const volatile S&>())), noexcept(static_cast<P>(std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<T*>::operator T*() const volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() = std::declval<P>()), noexcept(std::declval<C&>() = std::declval<P>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(T*)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() = std::declval<P>()), noexcept(std::declval<volatile C&>() = std::declval<P>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator=(T*) volatile");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().is_lock_free()), noexcept(std::declval<const C&>().is_lock_free())>::value,
	              "atomic C++14 noexcept 对拍失败: " "is_lock_free() const");

		static_assert(noexcept_match<noexcept(std::declval<S&>().store(std::declval<P>())), noexcept(std::declval<C&>().store(std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(T*) const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().store(std::declval<P>())), noexcept(std::declval<volatile C&>().store(std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(T*) volatile");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().load()), noexcept(std::declval<const C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load() const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().load()), noexcept(std::declval<volatile C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().exchange(std::declval<P>())), noexcept(std::declval<C&>().exchange(std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "exchange(T*) const");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().exchange(std::declval<P>())), noexcept(std::declval<volatile C&>().exchange(std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "exchange(T*) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_weak( std::declval<P&>(), std::declval<P>())), noexcept(std::declval<C&>().compare_exchange_weak( std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak(T*&, T*)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().compare_exchange_weak( std::declval<P&>(), std::declval<P>())), noexcept(std::declval<volatile C&>().compare_exchange_weak( std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak(T*&, T*) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_strong( std::declval<P&>(), std::declval<P>())), noexcept(std::declval<C&>().compare_exchange_strong( std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_strong(T*&, T*)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().compare_exchange_strong( std::declval<P&>(), std::declval<P>())), noexcept(std::declval<volatile C&>().compare_exchange_strong( std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_strong(T*&, T*) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_add( std::declval<std::ptrdiff_t>())), noexcept(std::declval<C&>().fetch_add( std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_add(ptrdiff_t)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_add( std::declval<std::ptrdiff_t>())), noexcept(std::declval<volatile C&>().fetch_add( std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_add(ptrdiff_t) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().fetch_sub( std::declval<std::ptrdiff_t>())), noexcept(std::declval<C&>().fetch_sub( std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_sub(ptrdiff_t)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().fetch_sub( std::declval<std::ptrdiff_t>())), noexcept(std::declval<volatile C&>().fetch_sub( std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "fetch_sub(ptrdiff_t) volatile");


		static_assert(noexcept_match<noexcept(std::declval<S&>().operator++()), noexcept(std::declval<C&>().operator++())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator++()), noexcept(std::declval<volatile C&>().operator++())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator++(0)), noexcept(std::declval<C&>().operator++(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++(int)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator++(0)), noexcept(std::declval<volatile C&>().operator++(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator++(int) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator--()), noexcept(std::declval<C&>().operator--())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator--()), noexcept(std::declval<volatile C&>().operator--())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().operator--(0)), noexcept(std::declval<C&>().operator--(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--(int)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().operator--(0)), noexcept(std::declval<volatile C&>().operator--(0))>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator--(int) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() += std::declval<std::ptrdiff_t>()), noexcept(std::declval<C&>() += std::declval<std::ptrdiff_t>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator+=(ptrdiff_t)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() += std::declval<std::ptrdiff_t>()), noexcept(std::declval<volatile C&>() += std::declval<std::ptrdiff_t>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator+=(ptrdiff_t) volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>() -= std::declval<std::ptrdiff_t>()), noexcept(std::declval<C&>() -= std::declval<std::ptrdiff_t>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator-=(ptrdiff_t)");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>() -= std::declval<std::ptrdiff_t>()), noexcept(std::declval<volatile C&>() -= std::declval<std::ptrdiff_t>())>::value,
	              "atomic C++14 noexcept 对拍失败: " "operator-=(ptrdiff_t) volatile");


		static_assert(noexcept_match<noexcept(std::atomic_is_lock_free(&std::declval<const S&>())), noexcept(cxx14::atomic_is_lock_free(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_is_lock_free");

		static_assert(noexcept_match<noexcept(std::atomic_store(&std::declval<S&>(), std::declval<P>())), noexcept(cxx14::atomic_store(&std::declval<C&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_store");

		static_assert(noexcept_match<noexcept(std::atomic_load(&std::declval<const S&>())), noexcept(cxx14::atomic_load(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_load");

		static_assert(noexcept_match<noexcept(std::atomic_exchange(&std::declval<S&>(), std::declval<P>())), noexcept(cxx14::atomic_exchange(&std::declval<C&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_exchange");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_weak( &std::declval<volatile S&>(), &std::declval<P&>(), std::declval<P>())), noexcept(cxx14::atomic_compare_exchange_weak( &std::declval<volatile C&>(), &std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_weak");

		static_assert(noexcept_match<noexcept(std::atomic_compare_exchange_strong( &std::declval<S&>(), &std::declval<P&>(), std::declval<P>())), noexcept(cxx14::atomic_compare_exchange_strong( &std::declval<C&>(), &std::declval<P&>(), std::declval<P>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_compare_exchange_strong");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_add(&std::declval<S&>(), std::declval<std::ptrdiff_t>())), noexcept(cxx14::atomic_fetch_add(&std::declval<C&>(), std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_add");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_add(&std::declval<volatile S&>(), std::declval<std::ptrdiff_t>())), noexcept(cxx14::atomic_fetch_add(&std::declval<volatile C&>(), std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_add volatile");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_sub(&std::declval<S&>(), std::declval<std::ptrdiff_t>())), noexcept(cxx14::atomic_fetch_sub(&std::declval<C&>(), std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_sub");

		static_assert(noexcept_match<noexcept(std::atomic_fetch_sub(&std::declval<volatile S&>(), std::declval<std::ptrdiff_t>())), noexcept(cxx14::atomic_fetch_sub(&std::declval<volatile C&>(), std::declval<std::ptrdiff_t>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_fetch_sub volatile");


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

	static_assert(nothrow_traits_match_from<S, C, void*>::value,
	              "atomic<void*> is_nothrow_* trait 对拍失败");

		static_assert(noexcept_match<noexcept(S()), noexcept(C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<void*>::atomic()");

		static_assert(noexcept_match<noexcept(S(std::declval<void*>())), noexcept(C(std::declval<void*>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<void*>::atomic(void*)");

		static_assert(noexcept_match<noexcept(static_cast<void*>(std::declval<const S&>())), noexcept(static_cast<void*>(std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<void*>::operator void*() const");

		static_assert(noexcept_match<noexcept(static_cast<void*>(std::declval<const volatile S&>())), noexcept(static_cast<void*>(std::declval<const volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic<void*>::operator void*() const volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().store(std::declval<void*>())), noexcept(std::declval<C&>().store(std::declval<void*>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "store(void*)");

		static_assert(noexcept_match<noexcept(std::declval<const S&>().load()), noexcept(std::declval<const C&>().load())>::value,
	              "atomic C++14 noexcept 对拍失败: " "load()");

		static_assert(noexcept_match<noexcept(std::declval<S&>().compare_exchange_weak( std::declval<void*&>(), std::declval<void*>())), noexcept(std::declval<C&>().compare_exchange_weak( std::declval<void*&>(), std::declval<void*>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "compare_exchange_weak");

		static_assert(noexcept_match<noexcept(std::atomic_is_lock_free(&std::declval<const S&>())), noexcept(cxx14::atomic_is_lock_free(&std::declval<const C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_is_lock_free");

		static_assert(noexcept_match<noexcept(std::atomic_store(&std::declval<S&>(), std::declval<void*>())), noexcept(cxx14::atomic_store(&std::declval<C&>(), std::declval<void*>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_store");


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

	static_assert(nothrow_traits_match<S, C>::value,
	              "atomic_flag is_nothrow_* trait 对拍失败");

		static_assert(noexcept_match<noexcept(S()), noexcept(C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::atomic_flag()");

		static_assert(noexcept_match<noexcept(std::declval<S&>().~S()), noexcept(std::declval<C&>().~C())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::~atomic_flag()");

		static_assert(noexcept_match<noexcept(std::declval<S&>().test_and_set()), noexcept(std::declval<C&>().test_and_set())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::test_and_set()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().test_and_set()), noexcept(std::declval<volatile C&>().test_and_set())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::test_and_set() volatile");

		static_assert(noexcept_match<noexcept(std::declval<S&>().clear()), noexcept(std::declval<C&>().clear())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::clear()");

		static_assert(noexcept_match<noexcept(std::declval<volatile S&>().clear()), noexcept(std::declval<volatile C&>().clear())>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag::clear() volatile");

		static_assert(noexcept_match<noexcept(std::atomic_flag_test_and_set(&std::declval<S&>())), noexcept(cxx14::atomic_flag_test_and_set(&std::declval<C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag_test_and_set");

		static_assert(noexcept_match<noexcept(std::atomic_flag_test_and_set( &std::declval<volatile S&>())), noexcept(cxx14::atomic_flag_test_and_set( &std::declval<volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag_test_and_set volatile");

		static_assert(noexcept_match<noexcept(std::atomic_flag_clear(&std::declval<S&>())), noexcept(cxx14::atomic_flag_clear(&std::declval<C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag_clear");

		static_assert(noexcept_match<noexcept(std::atomic_flag_clear(&std::declval<volatile S&>())), noexcept(cxx14::atomic_flag_clear(&std::declval<volatile C&>()))>::value,
	              "atomic C++14 noexcept 对拍失败: " "atomic_flag_clear volatile");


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
