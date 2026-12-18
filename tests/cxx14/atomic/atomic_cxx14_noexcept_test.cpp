// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.5 异常规范审计 · atomic 模块 C++14 标准模式测试（noexcept/throw() 对拍）。
//
// 口径：本库以 C++98 `throw()` 声明公开操作（C++14 起等价 noexcept(true)），
// 以 std::atomic 为裁判，逐 API 对拍 `noexcept(表达式)` 与 `is_nothrow_*` trait：
//   1) 12 个整型特化 + bool：构造/析构/各 cv 转换/赋值/is_lock_free/store/load/
//      exchange/compare_exchange_{weak,strong}/fetch_*/算符（含 volatile 形态、
//      自由函数与 6 个 trait）；
//   2) atomic<T*>（int*、const int*、long* 全套 + void* 基础形态）；
//   3) atomic_flag（成员与自由函数，含 volatile）。
// 编译期 static_assert 即对拍断言：任何一处不一致都会使本 TU 编译失败。
// 只经公开聚合头；无平台/标准版本条件分支。

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace {

// 编译期对拍断言（失败信息带 API 名）。
#define NOEXCEPT_EQ(name, std_expr, cxx_expr)                               \
  static_assert(noexcept(std_expr) == noexcept(cxx_expr),                   \
                "atomic C++14 noexcept 对拍失败: " name)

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

// ---------------------------------------------------------------- 整型特化 --

template <typename T>
void check_integral_ops(const T v)
{
	typedef std::atomic<T> S;
	typedef cxx14::atomic<T> C;

	static_assert(nothrow_traits_match_from<S, C, T>::value,
	              "atomic<T> is_nothrow_* trait 对拍失败");

	NOEXCEPT_EQ("atomic<T>::atomic()", S(), C());
	NOEXCEPT_EQ("atomic<T>::atomic(T)",
	            S(std::declval<T>()), C(std::declval<T>()));
	NOEXCEPT_EQ("atomic<T>::~atomic()",
	            std::declval<S&>().~S(), std::declval<C&>().~C());
	NOEXCEPT_EQ("atomic<T>::operator T() const",
	            static_cast<T>(std::declval<const S&>()),
	            static_cast<T>(std::declval<const C&>()));
	NOEXCEPT_EQ("atomic<T>::operator T() volatile",
	            static_cast<T>(std::declval<volatile S&>()),
	            static_cast<T>(std::declval<volatile C&>()));
	NOEXCEPT_EQ("atomic<T>::operator T() const volatile",
	            static_cast<T>(std::declval<const volatile S&>()),
	            static_cast<T>(std::declval<const volatile C&>()));

	NOEXCEPT_EQ("operator=(T)", std::declval<S&>() = std::declval<T>(),
	            std::declval<C&>() = std::declval<T>());
	NOEXCEPT_EQ("operator=(T) volatile",
	            std::declval<volatile S&>() = std::declval<T>(),
	            std::declval<volatile C&>() = std::declval<T>());
	NOEXCEPT_EQ("is_lock_free() const",
	            std::declval<const S&>().is_lock_free(),
	            std::declval<const C&>().is_lock_free());
	NOEXCEPT_EQ("is_lock_free() volatile",
	            std::declval<volatile S&>().is_lock_free(),
	            std::declval<volatile C&>().is_lock_free());

	NOEXCEPT_EQ("store(T) const", std::declval<S&>().store(std::declval<T>()),
	            std::declval<C&>().store(std::declval<T>()));
	NOEXCEPT_EQ("store(T) volatile",
	            std::declval<volatile S&>().store(std::declval<T>()),
	            std::declval<volatile C&>().store(std::declval<T>()));
	NOEXCEPT_EQ("load() const", std::declval<const S&>().load(),
	            std::declval<const C&>().load());
	NOEXCEPT_EQ("load() volatile", std::declval<volatile S&>().load(),
	            std::declval<volatile C&>().load());
	NOEXCEPT_EQ("exchange(T) const",
	            std::declval<S&>().exchange(std::declval<T>()),
	            std::declval<C&>().exchange(std::declval<T>()));
	NOEXCEPT_EQ("exchange(T) volatile",
	            std::declval<volatile S&>().exchange(std::declval<T>()),
	            std::declval<volatile C&>().exchange(std::declval<T>()));

	NOEXCEPT_EQ("compare_exchange_weak(T&, T)",
	            std::declval<S&>().compare_exchange_weak(
	                std::declval<T&>(), std::declval<T>()),
	            std::declval<C&>().compare_exchange_weak(
	                std::declval<T&>(), std::declval<T>()));
	NOEXCEPT_EQ("compare_exchange_weak(T&, T) volatile",
	            std::declval<volatile S&>().compare_exchange_weak(
	                std::declval<T&>(), std::declval<T>()),
	            std::declval<volatile C&>().compare_exchange_weak(
	                std::declval<T&>(), std::declval<T>()));
	NOEXCEPT_EQ("compare_exchange_strong(T&, T)",
	            std::declval<S&>().compare_exchange_strong(
	                std::declval<T&>(), std::declval<T>()),
	            std::declval<C&>().compare_exchange_strong(
	                std::declval<T&>(), std::declval<T>()));
	NOEXCEPT_EQ("compare_exchange_strong(T&, T) volatile",
	            std::declval<volatile S&>().compare_exchange_strong(
	                std::declval<T&>(), std::declval<T>()),
	            std::declval<volatile C&>().compare_exchange_strong(
	                std::declval<T&>(), std::declval<T>()));

	NOEXCEPT_EQ("fetch_add(T)",
	            std::declval<S&>().fetch_add(std::declval<T>()),
	            std::declval<C&>().fetch_add(std::declval<T>()));
	NOEXCEPT_EQ("fetch_add(T) volatile",
	            std::declval<volatile S&>().fetch_add(std::declval<T>()),
	            std::declval<volatile C&>().fetch_add(std::declval<T>()));
	NOEXCEPT_EQ("fetch_sub(T)",
	            std::declval<S&>().fetch_sub(std::declval<T>()),
	            std::declval<C&>().fetch_sub(std::declval<T>()));
	NOEXCEPT_EQ("fetch_sub(T) volatile",
	            std::declval<volatile S&>().fetch_sub(std::declval<T>()),
	            std::declval<volatile C&>().fetch_sub(std::declval<T>()));
	NOEXCEPT_EQ("fetch_and(T)",
	            std::declval<S&>().fetch_and(std::declval<T>()),
	            std::declval<C&>().fetch_and(std::declval<T>()));
	NOEXCEPT_EQ("fetch_and(T) volatile",
	            std::declval<volatile S&>().fetch_and(std::declval<T>()),
	            std::declval<volatile C&>().fetch_and(std::declval<T>()));
	NOEXCEPT_EQ("fetch_or(T)",
	            std::declval<S&>().fetch_or(std::declval<T>()),
	            std::declval<C&>().fetch_or(std::declval<T>()));
	NOEXCEPT_EQ("fetch_or(T) volatile",
	            std::declval<volatile S&>().fetch_or(std::declval<T>()),
	            std::declval<volatile C&>().fetch_or(std::declval<T>()));
	NOEXCEPT_EQ("fetch_xor(T)",
	            std::declval<S&>().fetch_xor(std::declval<T>()),
	            std::declval<C&>().fetch_xor(std::declval<T>()));
	NOEXCEPT_EQ("fetch_xor(T) volatile",
	            std::declval<volatile S&>().fetch_xor(std::declval<T>()),
	            std::declval<volatile C&>().fetch_xor(std::declval<T>()));

	NOEXCEPT_EQ("operator++()", std::declval<S&>().operator++(),
	            std::declval<C&>().operator++());
	NOEXCEPT_EQ("operator++() volatile",
	            std::declval<volatile S&>().operator++(),
	            std::declval<volatile C&>().operator++());
	NOEXCEPT_EQ("operator++(int)", std::declval<S&>().operator++(0),
	            std::declval<C&>().operator++(0));
	NOEXCEPT_EQ("operator++(int) volatile",
	            std::declval<volatile S&>().operator++(0),
	            std::declval<volatile C&>().operator++(0));
	NOEXCEPT_EQ("operator--()", std::declval<S&>().operator--(),
	            std::declval<C&>().operator--());
	NOEXCEPT_EQ("operator--() volatile",
	            std::declval<volatile S&>().operator--(),
	            std::declval<volatile C&>().operator--());
	NOEXCEPT_EQ("operator--(int)", std::declval<S&>().operator--(0),
	            std::declval<C&>().operator--(0));
	NOEXCEPT_EQ("operator--(int) volatile",
	            std::declval<volatile S&>().operator--(0),
	            std::declval<volatile C&>().operator--(0));

	NOEXCEPT_EQ("operator+=(T)",
	            std::declval<S&>() += std::declval<T>(),
	            std::declval<C&>() += std::declval<T>());
	NOEXCEPT_EQ("operator+=(T) volatile",
	            std::declval<volatile S&>() += std::declval<T>(),
	            std::declval<volatile C&>() += std::declval<T>());
	NOEXCEPT_EQ("operator-=(T)",
	            std::declval<S&>() -= std::declval<T>(),
	            std::declval<C&>() -= std::declval<T>());
	NOEXCEPT_EQ("operator-=(T) volatile",
	            std::declval<volatile S&>() -= std::declval<T>(),
	            std::declval<volatile C&>() -= std::declval<T>());
	NOEXCEPT_EQ("operator&=(T)",
	            std::declval<S&>() &= std::declval<T>(),
	            std::declval<C&>() &= std::declval<T>());
	NOEXCEPT_EQ("operator&=(T) volatile",
	            std::declval<volatile S&>() &= std::declval<T>(),
	            std::declval<volatile C&>() &= std::declval<T>());
	NOEXCEPT_EQ("operator|=(T)",
	            std::declval<S&>() |= std::declval<T>(),
	            std::declval<C&>() |= std::declval<T>());
	NOEXCEPT_EQ("operator|=(T) volatile",
	            std::declval<volatile S&>() |= std::declval<T>(),
	            std::declval<volatile C&>() |= std::declval<T>());
	NOEXCEPT_EQ("operator^=(T)",
	            std::declval<S&>() ^= std::declval<T>(),
	            std::declval<C&>() ^= std::declval<T>());
	NOEXCEPT_EQ("operator^=(T) volatile",
	            std::declval<volatile S&>() ^= std::declval<T>(),
	            std::declval<volatile C&>() ^= std::declval<T>());

	// 自由函数（非 volatile / volatile 指针重载）。
	NOEXCEPT_EQ("atomic_is_lock_free",
	            std::atomic_is_lock_free(&std::declval<const S&>()),
	            cxx14::atomic_is_lock_free(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_is_lock_free volatile",
	            std::atomic_is_lock_free(
	                &std::declval<const volatile S&>()),
	            cxx14::atomic_is_lock_free(&std::declval<const volatile C&>()));
	NOEXCEPT_EQ("atomic_store",
	            std::atomic_store(&std::declval<S&>(), std::declval<T>()),
	            cxx14::atomic_store(&std::declval<C&>(), std::declval<T>()));
	NOEXCEPT_EQ("atomic_store volatile",
	            std::atomic_store(&std::declval<volatile S&>(),
	                              std::declval<T>()),
	            cxx14::atomic_store(&std::declval<volatile C&>(),
	                                std::declval<T>()));
	NOEXCEPT_EQ("atomic_load",
	            std::atomic_load(&std::declval<const S&>()),
	            cxx14::atomic_load(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_load volatile",
	            std::atomic_load(&std::declval<const volatile S&>()),
	            cxx14::atomic_load(&std::declval<const volatile C&>()));
	NOEXCEPT_EQ("atomic_exchange",
	            std::atomic_exchange(&std::declval<S&>(), std::declval<T>()),
	            cxx14::atomic_exchange(&std::declval<C&>(),
	                                   std::declval<T>()));
	NOEXCEPT_EQ("atomic_exchange volatile",
	            std::atomic_exchange(&std::declval<volatile S&>(),
	                                 std::declval<T>()),
	            cxx14::atomic_exchange(&std::declval<volatile C&>(),
	                                   std::declval<T>()));
	NOEXCEPT_EQ("atomic_compare_exchange_weak",
	            std::atomic_compare_exchange_weak(
	                &std::declval<S&>(), &std::declval<T&>(),
	                std::declval<T>()),
	            cxx14::atomic_compare_exchange_weak(
	                &std::declval<C&>(), &std::declval<T&>(),
	                std::declval<T>()));
	NOEXCEPT_EQ("atomic_compare_exchange_weak volatile",
	            std::atomic_compare_exchange_weak(
	                &std::declval<volatile S&>(), &std::declval<T&>(),
	                std::declval<T>()),
	            cxx14::atomic_compare_exchange_weak(
	                &std::declval<volatile C&>(), &std::declval<T&>(),
	                std::declval<T>()));
	NOEXCEPT_EQ("atomic_compare_exchange_strong",
	            std::atomic_compare_exchange_strong(
	                &std::declval<S&>(), &std::declval<T&>(),
	                std::declval<T>()),
	            cxx14::atomic_compare_exchange_strong(
	                &std::declval<C&>(), &std::declval<T&>(),
	                std::declval<T>()));
	NOEXCEPT_EQ("atomic_compare_exchange_strong volatile",
	            std::atomic_compare_exchange_strong(
	                &std::declval<volatile S&>(), &std::declval<T&>(),
	                std::declval<T>()),
	            cxx14::atomic_compare_exchange_strong(
	                &std::declval<volatile C&>(), &std::declval<T&>(),
	                std::declval<T>()));

	NOEXCEPT_EQ("atomic_fetch_add",
	            std::atomic_fetch_add(&std::declval<S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_add(&std::declval<C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_add volatile",
	            std::atomic_fetch_add(&std::declval<volatile S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_add(&std::declval<volatile C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_sub",
	            std::atomic_fetch_sub(&std::declval<S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_sub(&std::declval<C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_sub volatile",
	            std::atomic_fetch_sub(&std::declval<volatile S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_sub(&std::declval<volatile C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_and",
	            std::atomic_fetch_and(&std::declval<S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_and(&std::declval<C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_and volatile",
	            std::atomic_fetch_and(&std::declval<volatile S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_and(&std::declval<volatile C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_or",
	            std::atomic_fetch_or(&std::declval<S&>(),
	                                 std::declval<T>()),
	            cxx14::atomic_fetch_or(&std::declval<C&>(),
	                                   std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_or volatile",
	            std::atomic_fetch_or(&std::declval<volatile S&>(),
	                                 std::declval<T>()),
	            cxx14::atomic_fetch_or(&std::declval<volatile C&>(),
	                                   std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_xor",
	            std::atomic_fetch_xor(&std::declval<S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_xor(&std::declval<C&>(),
	                                    std::declval<T>()));
	NOEXCEPT_EQ("atomic_fetch_xor volatile",
	            std::atomic_fetch_xor(&std::declval<volatile S&>(),
	                                  std::declval<T>()),
	            cxx14::atomic_fetch_xor(&std::declval<volatile C&>(),
	                                    std::declval<T>()));

	// 运行期行为对拍（确认抛/不抛与值语义一致）。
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

// ------------------------------------------------------------------ bool --

void check_bool_ops(const bool v)
{
	typedef std::atomic<bool> S;
	typedef cxx14::atomic<bool> C;

	static_assert(nothrow_traits_match_from<S, C, bool>::value,
	              "atomic<bool> is_nothrow_* trait 对拍失败");

	NOEXCEPT_EQ("atomic<bool>::atomic()", S(), C());
	NOEXCEPT_EQ("atomic<bool>::atomic(bool)",
	            S(std::declval<bool>()), C(std::declval<bool>()));
	NOEXCEPT_EQ("atomic<bool>::~atomic()",
	            std::declval<S&>().~S(), std::declval<C&>().~C());
	NOEXCEPT_EQ("atomic<bool>::operator bool() const",
	            static_cast<bool>(std::declval<const S&>()),
	            static_cast<bool>(std::declval<const C&>()));
	NOEXCEPT_EQ("atomic<bool>::operator bool() volatile",
	            static_cast<bool>(std::declval<volatile S&>()),
	            static_cast<bool>(std::declval<volatile C&>()));
	NOEXCEPT_EQ("atomic<bool>::operator bool() const volatile",
	            static_cast<bool>(std::declval<const volatile S&>()),
	            static_cast<bool>(std::declval<const volatile C&>()));
	NOEXCEPT_EQ("operator=(bool)", std::declval<S&>() = std::declval<bool>(),
	            std::declval<C&>() = std::declval<bool>());
	NOEXCEPT_EQ("operator=(bool) volatile",
	            std::declval<volatile S&>() = std::declval<bool>(),
	            std::declval<volatile C&>() = std::declval<bool>());
	NOEXCEPT_EQ("is_lock_free() const",
	            std::declval<const S&>().is_lock_free(),
	            std::declval<const C&>().is_lock_free());
	NOEXCEPT_EQ("store(bool) const",
	            std::declval<S&>().store(std::declval<bool>()),
	            std::declval<C&>().store(std::declval<bool>()));
	NOEXCEPT_EQ("load() const", std::declval<const S&>().load(),
	            std::declval<const C&>().load());
	NOEXCEPT_EQ("exchange(bool) const",
	            std::declval<S&>().exchange(std::declval<bool>()),
	            std::declval<C&>().exchange(std::declval<bool>()));
	NOEXCEPT_EQ("compare_exchange_weak(bool&, bool)",
	            std::declval<S&>().compare_exchange_weak(
	                std::declval<bool&>(), std::declval<bool>()),
	            std::declval<C&>().compare_exchange_weak(
	                std::declval<bool&>(), std::declval<bool>()));
	NOEXCEPT_EQ("compare_exchange_strong(bool&, bool) volatile",
	            std::declval<volatile S&>().compare_exchange_strong(
	                std::declval<bool&>(), std::declval<bool>()),
	            std::declval<volatile C&>().compare_exchange_strong(
	                std::declval<bool&>(), std::declval<bool>()));
	NOEXCEPT_EQ("atomic_is_lock_free",
	            std::atomic_is_lock_free(&std::declval<const S&>()),
	            cxx14::atomic_is_lock_free(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_store",
	            std::atomic_store(&std::declval<S&>(), std::declval<bool>()),
	            cxx14::atomic_store(&std::declval<C&>(),
	                                std::declval<bool>()));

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

// -------------------------------------------------------------- atomic<T*> --

template <typename P>
void check_pointer_ops(P p0, P p1, P p2)
{
	typedef std::atomic<P> S;
	typedef cxx14::atomic<P> C;

	static_assert(nothrow_traits_match_from<S, C, P>::value,
	              "atomic<T*> is_nothrow_* trait 对拍失败");

	NOEXCEPT_EQ("atomic<T*>::atomic()", S(), C());
	NOEXCEPT_EQ("atomic<T*>::atomic(T*)",
	            S(std::declval<P>()), C(std::declval<P>()));
	NOEXCEPT_EQ("atomic<T*>::~atomic()",
	            std::declval<S&>().~S(), std::declval<C&>().~C());
	NOEXCEPT_EQ("atomic<T*>::operator T*() const",
	            static_cast<P>(std::declval<const S&>()),
	            static_cast<P>(std::declval<const C&>()));
	NOEXCEPT_EQ("atomic<T*>::operator T*() volatile",
	            static_cast<P>(std::declval<volatile S&>()),
	            static_cast<P>(std::declval<volatile C&>()));
	NOEXCEPT_EQ("atomic<T*>::operator T*() const volatile",
	            static_cast<P>(std::declval<const volatile S&>()),
	            static_cast<P>(std::declval<const volatile C&>()));
	NOEXCEPT_EQ("operator=(T*)",
	            std::declval<S&>() = std::declval<P>(),
	            std::declval<C&>() = std::declval<P>());
	NOEXCEPT_EQ("operator=(T*) volatile",
	            std::declval<volatile S&>() = std::declval<P>(),
	            std::declval<volatile C&>() = std::declval<P>());
	NOEXCEPT_EQ("is_lock_free() const",
	            std::declval<const S&>().is_lock_free(),
	            std::declval<const C&>().is_lock_free());
	NOEXCEPT_EQ("store(T*) const",
	            std::declval<S&>().store(std::declval<P>()),
	            std::declval<C&>().store(std::declval<P>()));
	NOEXCEPT_EQ("store(T*) volatile",
	            std::declval<volatile S&>().store(std::declval<P>()),
	            std::declval<volatile C&>().store(std::declval<P>()));
	NOEXCEPT_EQ("load() const", std::declval<const S&>().load(),
	            std::declval<const C&>().load());
	NOEXCEPT_EQ("load() volatile", std::declval<volatile S&>().load(),
	            std::declval<volatile C&>().load());
	NOEXCEPT_EQ("exchange(T*) const",
	            std::declval<S&>().exchange(std::declval<P>()),
	            std::declval<C&>().exchange(std::declval<P>()));
	NOEXCEPT_EQ("exchange(T*) volatile",
	            std::declval<volatile S&>().exchange(std::declval<P>()),
	            std::declval<volatile C&>().exchange(std::declval<P>()));
	NOEXCEPT_EQ("compare_exchange_weak(T*&, T*)",
	            std::declval<S&>().compare_exchange_weak(
	                std::declval<P&>(), std::declval<P>()),
	            std::declval<C&>().compare_exchange_weak(
	                std::declval<P&>(), std::declval<P>()));
	NOEXCEPT_EQ("compare_exchange_weak(T*&, T*) volatile",
	            std::declval<volatile S&>().compare_exchange_weak(
	                std::declval<P&>(), std::declval<P>()),
	            std::declval<volatile C&>().compare_exchange_weak(
	                std::declval<P&>(), std::declval<P>()));
	NOEXCEPT_EQ("compare_exchange_strong(T*&, T*)",
	            std::declval<S&>().compare_exchange_strong(
	                std::declval<P&>(), std::declval<P>()),
	            std::declval<C&>().compare_exchange_strong(
	                std::declval<P&>(), std::declval<P>()));
	NOEXCEPT_EQ("compare_exchange_strong(T*&, T*) volatile",
	            std::declval<volatile S&>().compare_exchange_strong(
	                std::declval<P&>(), std::declval<P>()),
	            std::declval<volatile C&>().compare_exchange_strong(
	                std::declval<P&>(), std::declval<P>()));

	NOEXCEPT_EQ("fetch_add(ptrdiff_t)",
	            std::declval<S&>().fetch_add(
	                std::declval<std::ptrdiff_t>()),
	            std::declval<C&>().fetch_add(
	                std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("fetch_add(ptrdiff_t) volatile",
	            std::declval<volatile S&>().fetch_add(
	                std::declval<std::ptrdiff_t>()),
	            std::declval<volatile C&>().fetch_add(
	                std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("fetch_sub(ptrdiff_t)",
	            std::declval<S&>().fetch_sub(
	                std::declval<std::ptrdiff_t>()),
	            std::declval<C&>().fetch_sub(
	                std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("fetch_sub(ptrdiff_t) volatile",
	            std::declval<volatile S&>().fetch_sub(
	                std::declval<std::ptrdiff_t>()),
	            std::declval<volatile C&>().fetch_sub(
	                std::declval<std::ptrdiff_t>()));

	NOEXCEPT_EQ("operator++()", std::declval<S&>().operator++(),
	            std::declval<C&>().operator++());
	NOEXCEPT_EQ("operator++() volatile",
	            std::declval<volatile S&>().operator++(),
	            std::declval<volatile C&>().operator++());
	NOEXCEPT_EQ("operator++(int)", std::declval<S&>().operator++(0),
	            std::declval<C&>().operator++(0));
	NOEXCEPT_EQ("operator++(int) volatile",
	            std::declval<volatile S&>().operator++(0),
	            std::declval<volatile C&>().operator++(0));
	NOEXCEPT_EQ("operator--()", std::declval<S&>().operator--(),
	            std::declval<C&>().operator--());
	NOEXCEPT_EQ("operator--() volatile",
	            std::declval<volatile S&>().operator--(),
	            std::declval<volatile C&>().operator--());
	NOEXCEPT_EQ("operator--(int)", std::declval<S&>().operator--(0),
	            std::declval<C&>().operator--(0));
	NOEXCEPT_EQ("operator--(int) volatile",
	            std::declval<volatile S&>().operator--(0),
	            std::declval<volatile C&>().operator--(0));
	NOEXCEPT_EQ("operator+=(ptrdiff_t)",
	            std::declval<S&>() += std::declval<std::ptrdiff_t>(),
	            std::declval<C&>() += std::declval<std::ptrdiff_t>());
	NOEXCEPT_EQ("operator+=(ptrdiff_t) volatile",
	            std::declval<volatile S&>() +=
	                std::declval<std::ptrdiff_t>(),
	            std::declval<volatile C&>() +=
	                std::declval<std::ptrdiff_t>());
	NOEXCEPT_EQ("operator-=(ptrdiff_t)",
	            std::declval<S&>() -= std::declval<std::ptrdiff_t>(),
	            std::declval<C&>() -= std::declval<std::ptrdiff_t>());
	NOEXCEPT_EQ("operator-=(ptrdiff_t) volatile",
	            std::declval<volatile S&>() -=
	                std::declval<std::ptrdiff_t>(),
	            std::declval<volatile C&>() -=
	                std::declval<std::ptrdiff_t>());

	NOEXCEPT_EQ("atomic_is_lock_free",
	            std::atomic_is_lock_free(&std::declval<const S&>()),
	            cxx14::atomic_is_lock_free(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_store",
	            std::atomic_store(&std::declval<S&>(), std::declval<P>()),
	            cxx14::atomic_store(&std::declval<C&>(),
	                                std::declval<P>()));
	NOEXCEPT_EQ("atomic_load",
	            std::atomic_load(&std::declval<const S&>()),
	            cxx14::atomic_load(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_exchange",
	            std::atomic_exchange(&std::declval<S&>(),
	                                 std::declval<P>()),
	            cxx14::atomic_exchange(&std::declval<C&>(),
	                                   std::declval<P>()));
	NOEXCEPT_EQ("atomic_compare_exchange_weak",
	            std::atomic_compare_exchange_weak(
	                &std::declval<volatile S&>(), &std::declval<P&>(),
	                std::declval<P>()),
	            cxx14::atomic_compare_exchange_weak(
	                &std::declval<volatile C&>(), &std::declval<P&>(),
	                std::declval<P>()));
	NOEXCEPT_EQ("atomic_compare_exchange_strong",
	            std::atomic_compare_exchange_strong(
	                &std::declval<S&>(), &std::declval<P&>(),
	                std::declval<P>()),
	            cxx14::atomic_compare_exchange_strong(
	                &std::declval<C&>(), &std::declval<P&>(),
	                std::declval<P>()));
	NOEXCEPT_EQ("atomic_fetch_add",
	            std::atomic_fetch_add(&std::declval<S&>(),
	                                  std::declval<std::ptrdiff_t>()),
	            cxx14::atomic_fetch_add(&std::declval<C&>(),
	                                    std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("atomic_fetch_add volatile",
	            std::atomic_fetch_add(&std::declval<volatile S&>(),
	                                  std::declval<std::ptrdiff_t>()),
	            cxx14::atomic_fetch_add(&std::declval<volatile C&>(),
	                                    std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("atomic_fetch_sub",
	            std::atomic_fetch_sub(&std::declval<S&>(),
	                                  std::declval<std::ptrdiff_t>()),
	            cxx14::atomic_fetch_sub(&std::declval<C&>(),
	                                    std::declval<std::ptrdiff_t>()));
	NOEXCEPT_EQ("atomic_fetch_sub volatile",
	            std::atomic_fetch_sub(&std::declval<volatile S&>(),
	                                  std::declval<std::ptrdiff_t>()),
	            cxx14::atomic_fetch_sub(&std::declval<volatile C&>(),
	                                    std::declval<std::ptrdiff_t>()));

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

// atomic<void*>：无指针算术成员，只对拍构造/转换/存储/CAS/自由函数。
void check_void_pointer_ops(void *p0, void *p1)
{
	typedef std::atomic<void*> S;
	typedef cxx14::atomic<void*> C;

	static_assert(nothrow_traits_match_from<S, C, void*>::value,
	              "atomic<void*> is_nothrow_* trait 对拍失败");

	NOEXCEPT_EQ("atomic<void*>::atomic()", S(), C());
	NOEXCEPT_EQ("atomic<void*>::atomic(void*)",
	            S(std::declval<void*>()), C(std::declval<void*>()));
	NOEXCEPT_EQ("atomic<void*>::operator void*() const",
	            static_cast<void*>(std::declval<const S&>()),
	            static_cast<void*>(std::declval<const C&>()));
	NOEXCEPT_EQ("atomic<void*>::operator void*() const volatile",
	            static_cast<void*>(std::declval<const volatile S&>()),
	            static_cast<void*>(std::declval<const volatile C&>()));
	NOEXCEPT_EQ("store(void*)",
	            std::declval<S&>().store(std::declval<void*>()),
	            std::declval<C&>().store(std::declval<void*>()));
	NOEXCEPT_EQ("load()", std::declval<const S&>().load(),
	            std::declval<const C&>().load());
	NOEXCEPT_EQ("compare_exchange_weak",
	            std::declval<S&>().compare_exchange_weak(
	                std::declval<void*&>(), std::declval<void*>()),
	            std::declval<C&>().compare_exchange_weak(
	                std::declval<void*&>(), std::declval<void*>()));
	NOEXCEPT_EQ("atomic_is_lock_free",
	            std::atomic_is_lock_free(&std::declval<const S&>()),
	            cxx14::atomic_is_lock_free(&std::declval<const C&>()));
	NOEXCEPT_EQ("atomic_store",
	            std::atomic_store(&std::declval<S&>(),
	                              std::declval<void*>()),
	            cxx14::atomic_store(&std::declval<C&>(),
	                                std::declval<void*>()));

	S s(p1);
	C c(p1);
	EXPECT_EQ(s.load(), c.load());
	void *es = p1;
	void *ec = p1;
	EXPECT_EQ(s.compare_exchange_strong(es, p0),
	          c.compare_exchange_strong(ec, p0));
	EXPECT_EQ(s.load(), c.load());
}

// ------------------------------------------------------------ atomic_flag --

void check_flag_ops()
{
	typedef std::atomic_flag S;
	typedef cxx14::atomic_flag C;

	static_assert(nothrow_traits_match<S, C>::value,
	              "atomic_flag is_nothrow_* trait 对拍失败");

	NOEXCEPT_EQ("atomic_flag::atomic_flag()", S(), C());
	NOEXCEPT_EQ("atomic_flag::~atomic_flag()",
	            std::declval<S&>().~S(), std::declval<C&>().~C());
	NOEXCEPT_EQ("atomic_flag::test_and_set()",
	            std::declval<S&>().test_and_set(),
	            std::declval<C&>().test_and_set());
	NOEXCEPT_EQ("atomic_flag::test_and_set() volatile",
	            std::declval<volatile S&>().test_and_set(),
	            std::declval<volatile C&>().test_and_set());
	NOEXCEPT_EQ("atomic_flag::clear()",
	            std::declval<S&>().clear(),
	            std::declval<C&>().clear());
	NOEXCEPT_EQ("atomic_flag::clear() volatile",
	            std::declval<volatile S&>().clear(),
	            std::declval<volatile C&>().clear());
	NOEXCEPT_EQ("atomic_flag_test_and_set",
	            std::atomic_flag_test_and_set(&std::declval<S&>()),
	            cxx14::atomic_flag_test_and_set(&std::declval<C&>()));
	NOEXCEPT_EQ("atomic_flag_test_and_set volatile",
	            std::atomic_flag_test_and_set(
	                &std::declval<volatile S&>()),
	            cxx14::atomic_flag_test_and_set(
	                &std::declval<volatile C&>()));
	NOEXCEPT_EQ("atomic_flag_clear",
	            std::atomic_flag_clear(&std::declval<S&>()),
	            cxx14::atomic_flag_clear(&std::declval<C&>()));
	NOEXCEPT_EQ("atomic_flag_clear volatile",
	            std::atomic_flag_clear(&std::declval<volatile S&>()),
	            cxx14::atomic_flag_clear(&std::declval<volatile C&>()));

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

}  // namespace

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
}

TEST(AtomicCxx14Noexcept, BoolMatchesStd)
{
	check_bool_ops(true);
}

TEST(AtomicCxx14Noexcept, PointerSpecializationsMatchStd)
{
	int vals[5] = {0, 1, 2, 3, 4};
	check_pointer_ops<int*>(&vals[0], &vals[1], &vals[2]);
	check_pointer_ops<const int*>(&vals[0], &vals[1], &vals[2]);
	long lvals[5] = {0, 1, 2, 3, 4};
	check_pointer_ops<long*>(&lvals[0], &lvals[1], &lvals[2]);
	check_void_pointer_ops(&vals[0], &vals[1]);
}

TEST(AtomicCxx14Noexcept, FlagMatchesStd)
{
	check_flag_ops();
}
