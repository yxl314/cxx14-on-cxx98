// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic · C++14 标准模式 constexpr 对拍测试（1.1.6 constexpr/auto/返回类型审查）。
//
// 目标：锁定 C++14 模式下公开 atomic 特化的常量表达式值构造、literal type
// 属性、异常规范与非 explicit 转换（A-ATOMIC-1.1.6-001）：
//   * A-ATOMIC-1.1.6-001：按 N4140 [atomics.types.generic]/3，atomic 模板的每个
//     特化须有 constexpr 值构造；本库的 atomic<bool>、atomic<T*> 与 12 个整型
//     特化（以及为其提供存储/值构造的公开兼容基类）必须能以常量表达式构造，
//     并与 ::std::atomic 同型对拍（C++14+ 档；C++98/C++11 档不承诺常量表达式，
//     登记 B 类边界）；
//   * 常量表达式构造出的对象须为 literal type（is_literal_type 对拍）；
//   * 值构造的异常规范（noexcept 对拍）与非 explicit 隐式转换（is_convertible 对拍）
//     与 ::std::atomic 一致；
//   * 运行期把 constexpr 对象 load 出的值与 ::std::atomic 同表达式结果逐项对拍；
//     位/指针表示与原值一致（含 bool、int*、const int*、long*）；
//   * 默认构造按 N4140/GCC 6.4 不要求 constexpr，本文件不作 constexpr 断言。
//
// 口径说明：C++14 的 atomic 成员操作（load/store/exchange/CAS/fetch_* 等）均非
// constexpr，本文件不对其常量求值；`std::atomic<T>::is_always_lock_free` 等
// C++17+ 设施不在 C++14 范围。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 不含条件编译/平台探测/实现宏。

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

// 值构造异常规范/隐式转换对拍辅助（模板承载两侧结果，避免直接书写比较被
// GCC 的 -Wtautological-compare 误报；口径与 atomic_cxx14_traits_test.cpp 一致）。
template <typename C, typename S, typename A>
struct value_ctor_noexcept_match
{
	static const bool value =
	    noexcept(C(std::declval<A>())) == noexcept(S(std::declval<A>()));
};

template <typename C, typename S, typename A>
struct value_ctor_implicit_match
{
	static const bool value =
	    std::is_convertible<A, C>::value == std::is_convertible<A, S>::value;
};

// ===========================================================================
// 1. 常量表达式值构造：12 个整型特化 + bool + 指针特化（A-ATOMIC-1.1.6-001）
// ===========================================================================
constexpr cxx14::atomic<char>               g_cxx_char(1);
constexpr cxx14::atomic<signed char>        g_cxx_schar(-2);
constexpr cxx14::atomic<unsigned char>      g_cxx_uchar(3);
constexpr cxx14::atomic<short>              g_cxx_short(-4);
constexpr cxx14::atomic<unsigned short>     g_cxx_ushort(5);
constexpr cxx14::atomic<int>                g_cxx_int(42);
constexpr cxx14::atomic<unsigned int>       g_cxx_uint(7u);
constexpr cxx14::atomic<long>               g_cxx_long(-8L);
constexpr cxx14::atomic<unsigned long>      g_cxx_ulong(9UL);
constexpr cxx14::atomic<long long>          g_cxx_llong(-10LL);
constexpr cxx14::atomic<unsigned long long> g_cxx_ullong(11ULL);
constexpr cxx14::atomic<wchar_t>            g_cxx_wchar(12);

constexpr ::std::atomic<char>               g_std_char(1);
constexpr ::std::atomic<signed char>        g_std_schar(-2);
constexpr ::std::atomic<unsigned char>      g_std_uchar(3);
constexpr ::std::atomic<short>              g_std_short(-4);
constexpr ::std::atomic<unsigned short>     g_std_ushort(5);
constexpr ::std::atomic<int>                g_std_int(42);
constexpr ::std::atomic<unsigned int>       g_std_uint(7u);
constexpr ::std::atomic<long>               g_std_long(-8L);
constexpr ::std::atomic<unsigned long>      g_std_ulong(9UL);
constexpr ::std::atomic<long long>          g_std_llong(-10LL);
constexpr ::std::atomic<unsigned long long> g_std_ullong(11ULL);
constexpr ::std::atomic<wchar_t>            g_std_wchar(12);

constexpr cxx14::atomic<bool>               g_cxx_bool(true);
constexpr ::std::atomic<bool>               g_std_bool(true);

constexpr cxx14::atomic<int *>              g_cxx_ptr(0);
constexpr ::std::atomic<int *>              g_std_ptr(0);
constexpr cxx14::atomic<const int *>        g_cxx_cptr(0);
constexpr ::std::atomic<const int *>        g_std_cptr(0);
constexpr cxx14::atomic<long *>             g_cxx_lptr(0);
constexpr ::std::atomic<long *>             g_std_lptr(0);

// 别名族（typedef 到同型特化；抽样防别名映射漂移）。
constexpr cxx14::atomic_int                 g_cxx_alias_int(13);
constexpr ::std::atomic_int                 g_std_alias_int(13);
constexpr cxx14::atomic_llong               g_cxx_alias_llong(-14LL);
constexpr ::std::atomic_llong               g_std_alias_llong(-14LL);

// literal type：cxx14 侧为真且与 std 侧一致（C++14+ 档）。
static_assert(std::is_literal_type<cxx14::atomic<char> >::value, "cxx14::atomic<char> literal");
static_assert(std::is_literal_type<cxx14::atomic<signed char> >::value, "cxx14::atomic<signed char> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned char> >::value, "cxx14::atomic<unsigned char> literal");
static_assert(std::is_literal_type<cxx14::atomic<short> >::value, "cxx14::atomic<short> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned short> >::value, "cxx14::atomic<unsigned short> literal");
static_assert(std::is_literal_type<cxx14::atomic<int> >::value, "cxx14::atomic<int> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned int> >::value, "cxx14::atomic<unsigned int> literal");
static_assert(std::is_literal_type<cxx14::atomic<long> >::value, "cxx14::atomic<long> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned long> >::value, "cxx14::atomic<unsigned long> literal");
static_assert(std::is_literal_type<cxx14::atomic<long long> >::value, "cxx14::atomic<long long> literal");
static_assert(std::is_literal_type<cxx14::atomic<unsigned long long> >::value, "cxx14::atomic<unsigned long long> literal");
static_assert(std::is_literal_type<cxx14::atomic<wchar_t> >::value, "cxx14::atomic<wchar_t> literal");
static_assert(std::is_literal_type<cxx14::atomic<bool> >::value, "cxx14::atomic<bool> literal");
static_assert(std::is_literal_type<cxx14::atomic<int *> >::value, "cxx14::atomic<int*> literal");
static_assert(std::is_literal_type<cxx14::atomic<const int *> >::value, "cxx14::atomic<const int*> literal");
static_assert(std::is_literal_type<cxx14::atomic<long *> >::value, "cxx14::atomic<long*> literal");

static_assert(std::is_literal_type<cxx14::atomic<int> >::value ==
              std::is_literal_type<::std::atomic<int> >::value, "literal parity: int");
static_assert(std::is_literal_type<cxx14::atomic<unsigned char> >::value ==
              std::is_literal_type<::std::atomic<unsigned char> >::value, "literal parity: unsigned char");
static_assert(std::is_literal_type<cxx14::atomic<long long> >::value ==
              std::is_literal_type<::std::atomic<long long> >::value, "literal parity: long long");
static_assert(std::is_literal_type<cxx14::atomic<bool> >::value ==
              std::is_literal_type<::std::atomic<bool> >::value, "literal parity: bool");
static_assert(std::is_literal_type<cxx14::atomic<int *> >::value ==
              std::is_literal_type<::std::atomic<int *> >::value, "literal parity: pointer");

// 常量表达式语境中的值构造（不仅静态初始化可用，也可直接出现在常量表达式内）。
static_assert((cxx14::atomic<int>(42), true), "cxx14::atomic<int> value ctor in constant expression");
static_assert((cxx14::atomic<bool>(true), true), "cxx14::atomic<bool> value ctor in constant expression");
static_assert((cxx14::atomic<int *>(0), true), "cxx14::atomic<int*> value ctor in constant expression");

// 值构造 noexcept：cxx14 与 std 同型一致（C++14 [atomics.types.generic]/3 要求 noexcept）。
static_assert(noexcept(cxx14::atomic<int>(0)), "cxx14::atomic<int> value ctor noexcept");
static_assert(noexcept(cxx14::atomic<bool>(true)), "cxx14::atomic<bool> value ctor noexcept");
static_assert(noexcept(cxx14::atomic<int *>(0)), "cxx14::atomic<int*> value ctor noexcept");
static_assert(value_ctor_noexcept_match<cxx14::atomic<int>, ::std::atomic<int>, int>::value,
              "int value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<unsigned char>, ::std::atomic<unsigned char>, unsigned char>::value,
              "unsigned char value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<long long>, ::std::atomic<long long>, long long>::value,
              "long long value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<bool>, ::std::atomic<bool>, bool>::value,
              "bool value ctor noexcept parity");
static_assert(value_ctor_noexcept_match<cxx14::atomic<int *>, ::std::atomic<int *>, int *>::value,
              "pointer value ctor noexcept parity");

// 值构造声明为非 explicit（与 GCC 6.4 / std 一致）；因拷贝构造被标准封印，
// `is_convertible<A, atomic<...>>` 两侧均为 false（拷贝初始化不可用），故以
// 「构造可行性 + 与 std 同型对拍」表达：直接初始化/static_cast 均可用。
static_assert(std::is_constructible<cxx14::atomic<int>, int>::value, "int value ctor constructible");
static_assert(std::is_constructible<cxx14::atomic<bool>, bool>::value, "bool value ctor constructible");
static_assert(std::is_constructible<cxx14::atomic<int *>, int *>::value, "pointer value ctor constructible");
static_assert(value_ctor_implicit_match<cxx14::atomic<int>, ::std::atomic<int>, int>::value,
              "int value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<long long>, ::std::atomic<long long>, long long>::value,
              "long long value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<bool>, ::std::atomic<bool>, bool>::value,
              "bool value ctor implicit parity");
static_assert(value_ctor_implicit_match<cxx14::atomic<int *>, ::std::atomic<int *>, int *>::value,
              "pointer value ctor implicit parity");

// ===========================================================================
// 2. 运行期：constexpr 对象 load 出的值与 std 逐项对拍
// ===========================================================================
TEST(AtomicCxx14Constexpr, ConstexprObjectsLoadExpectedValues)
{
	EXPECT_EQ(g_cxx_char.load(), g_std_char.load());
	EXPECT_EQ(g_cxx_char.load(), static_cast<char>(1));
	EXPECT_EQ(g_cxx_schar.load(), g_std_schar.load());
	EXPECT_EQ(g_cxx_uchar.load(), g_std_uchar.load());
	EXPECT_EQ(g_cxx_short.load(), g_std_short.load());
	EXPECT_EQ(g_cxx_ushort.load(), g_std_ushort.load());
	EXPECT_EQ(g_cxx_int.load(), g_std_int.load());
	EXPECT_EQ(g_cxx_int.load(), 42);
	EXPECT_EQ(g_cxx_uint.load(), g_std_uint.load());
	EXPECT_EQ(g_cxx_long.load(), g_std_long.load());
	EXPECT_EQ(g_cxx_ulong.load(), g_std_ulong.load());
	EXPECT_EQ(g_cxx_llong.load(), g_std_llong.load());
	EXPECT_EQ(g_cxx_ullong.load(), g_std_ullong.load());
	EXPECT_EQ(g_cxx_wchar.load(), g_std_wchar.load());
	EXPECT_EQ(g_cxx_bool.load(), g_std_bool.load());
	EXPECT_TRUE(g_cxx_bool.load());
	EXPECT_EQ(g_cxx_ptr.load(), g_std_ptr.load());
	EXPECT_EQ(g_cxx_ptr.load(), static_cast<int *>(0));
	EXPECT_EQ(g_cxx_cptr.load(), g_std_cptr.load());
	EXPECT_EQ(g_cxx_lptr.load(), g_std_lptr.load());
	EXPECT_EQ(g_cxx_alias_int.load(), g_std_alias_int.load());
	EXPECT_EQ(g_cxx_alias_llong.load(), g_std_alias_llong.load());
}

// 运行期构造与常量表达式构造的值/无锁属性一致；隐式转换构造与 std 一致。
TEST(AtomicCxx14Constexpr, ValueConstructionAgreesWithStdAtRuntime)
{
	cxx14::atomic<int> c_int(42);
	::std::atomic<int> s_int(42);
	EXPECT_EQ(c_int.load(), s_int.load());
	EXPECT_EQ(c_int.load(), g_cxx_int.load());
	EXPECT_EQ(c_int.is_lock_free(), s_int.is_lock_free());
	EXPECT_EQ(g_cxx_int.is_lock_free(), g_std_int.is_lock_free());

	cxx14::atomic<int> c_int_direct(7);
	::std::atomic<int> s_int_direct(7);
	EXPECT_EQ(c_int_direct.load(), s_int_direct.load());
	EXPECT_EQ(static_cast<int>(c_int_direct), static_cast<int>(s_int_direct));

	cxx14::atomic<bool> c_bool(false);
	::std::atomic<bool> s_bool(false);
	EXPECT_EQ(c_bool.load(), s_bool.load());
	EXPECT_EQ(c_bool.is_lock_free(), s_bool.is_lock_free());

	int value = 0;
	cxx14::atomic<int *> c_ptr(&value);
	::std::atomic<int *> s_ptr(&value);
	EXPECT_EQ(c_ptr.load(), s_ptr.load());
	EXPECT_EQ(c_ptr.load(), &value);
	EXPECT_EQ(c_ptr.is_lock_free(), s_ptr.is_lock_free());
	EXPECT_EQ(g_cxx_ptr.is_lock_free(), g_std_ptr.is_lock_free());
}

} // namespace
