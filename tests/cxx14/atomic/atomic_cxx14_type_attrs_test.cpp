// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic · C++14 标准模式 · 1.1.10 类型/成员/模板属性复核
//
// 审计结论（证据见 docs/验证/1.1.10/atomic.md）：
//   * P0-1：17 个公开原子型的拷贝构造/拷贝赋值（含 volatile 拷贝赋值）此前
//     以私有未定义声明封印（C++98 无 `= delete` 的近似）；C++11+ 档下这使
//     `is_trivially_copyable` 为假，与 C++14 [atomics.types.generic]/3、
//     [atomics.flag]/3 及 GCC 6.4（`bits/atomic_base.h`）的 `= delete` 不符。
//     1.1.10 起 C++11+ 档按 GCC 6.4 原形 `= delete`（C++98 档保留私有未定义，
//     继续由负向 #12 锁定），17 型 `is_trivially_copyable` 恢复为真、错误形态
//     为 deleted；17 处封印点（含 2 个公开兼容基类）同步。
//   * B 类边界（不回退，契约 B14）：B1/B2 的默认构造值初始化使 17 型
//     `is_trivially_default_constructible`/`is_trivial`/`is_pod` 为假，而
//     GCC 6.4/宿主 std 为真（既有代价）；其中 `atomic_flag` 还因 1.1.6 结论
//     「C++14 不要求默认构造 constexpr、保持不加」且不提供 `constexpr
//     atomic_flag(bool)` 扩展（D2/D3，ATOMIC_FLAG_INIT 载体），
//     `is_literal_type<atomic_flag>` 为假，而 GCC 6.4/宿主 std 经该扩展为真；
//     公开兼容基类 `CXX14_ATOMIC_BASE<T>` 同为显式值初始化（非标准兼容设施，
//     不承诺 trivial/POD）。其余 16 型经 constexpr 值构造为 literal，与 std 对拍。
//   * 对齐/尺寸、成员布局、聚合性（C++17 探针：17 型均非聚合，与 GCC 6.4 同；
//     C++14 无 is_aggregate）、final/多态性（非 final、非多态，1.1.7 既有）不在
//     本文件重复断言。
//
// 对拍口径：C++14 强制可观察类型属性（trivially copyable / standard-layout /
// trivially destructible / literal / 不可拷贝移动 / 默认构造与析构 noexcept /
// 非空/非多态/非抽象）与宿主 std::atomic 逐值对拍；标准未强制或已登记 B 边界
// 的属性（非 final、is_trivial/is_pod 边界）单独锁定本库取值。
// 只 include 公开头 <cxx14/atomic/atomic.hpp> + 标准 oracle 头 + gtest；不引用
// 内部名（CXX14_DETAIL_* / cxx14::detail::），无条件编译/平台探测宏/跳过断言。
// CONTRACT: atomic:A34, atomic:B14

#include <cxx14/atomic/atomic.hpp>

#include <atomic>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

/* literal 属性对拍：16 个非 flag 型要求与 std 一致；atomic_flag 走 B14 边界
 * （见上，非 literal）。 */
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

/* 17 个公开原子型对拍矩阵（flag + bool + 11 个整型特化 + wchar_t + 3 个指针
 * 特化；与 1.1.9 契约 A33 的 17 型同集），Cx = 本库、Std = 宿主 std::atomic。 */
template<typename Cx, typename Std, bool IsFlag = false>
struct atomic_form_parity : atomic_literal_parity<Cx, Std, IsFlag>
{
	/* [atomics.types.generic]/3、[atomics.flag]/3：拷贝构造/拷贝赋值已删除
	 * ⇒ trivially copyable 且不可拷贝/不可移动（与 GCC 6.4 及宿主 std 对拍）。 */
	/* 1.1.10 收口：MSVC 19.52 的 is_trivially_copyable 对 `= delete` 拷贝
	 * 构造判 false（std::atomic* 自身亦为 false，实测 probe）；GCC/Clang 与
	 * GCC 6.4 判 true。故固定 GCC 6.4 真值的断言改由与宿主 std::atomic
	 * 同值对拍承担：GCC/Clang 要求 true，MSVC 允许 false，但 cxx14 与 std
	 * 必须一致。拷贝/移动不可构造仍由下方断言锁定 `= delete`。 */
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

	/* 默认构造/析构：C++14 要求默认构造与析构可用且 noexcept。 */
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

	/* 标准强制可观察布局/字面类型/非空/非多态/非抽象属性。 */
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

	/* 1.1.7 既有实现选择：非 final、可派生（标准未强制 std::atomic 的
	 * final 性；GCC 6.4 亦非 final）。 */
	static_assert(!std::is_final<Cx>::value, "atomic form is not final");

	/* B1/B2 既有边界（契约 B14，不回退）：默认构造值初始化（显式清零）使
	 * 默认构造为用户提供 → 非平凡默认构造、非 trivial、非 POD；GCC 6.4/
	 * 宿主 std 的 `= default` 默认构造为平凡（trivial/POD=1）。标准强制
	 * 属性与这组派生属性的边界分别锁定，不把 B 当 A。 */
	static_assert(!std::is_trivially_default_constructible<Cx>::value,
		      "B1/B2 boundary: value-init default ctor is user-provided");
	static_assert(!std::is_trivial<Cx>::value,
		      "B1/B2 boundary: non-trivial default ctor");
	static_assert(!std::is_pod<Cx>::value,
		      "B1/B2 boundary: non-POD (non-trivial default ctor)");
};

/* 显式实例化对拍矩阵：17 型全部命中。 */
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

/* 公开兼容基类 CXX14_ATOMIC_BASE<T>（atomic<T> 的公开基类）：C++11+ 档同按
 * GCC 6.4 `__atomic_base` 三连 `= delete`，GCC/Clang 下 trivially copyable；
 * MSVC 的 trait 对 `= delete` 判 false（std::atomic 同），故与 std::atomic
 * 同值对拍。其默认构造仍为显式值初始化（B 口径，非标准兼容设施）。 */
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

/* 公开兼容基类 CXX14_ATOMIC_FLAG_BASE（atomic_flag 的公开基类，POD 联合载体）。 */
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
	/* B1（既有边界，不回退）：默认构造值初始化（显式零初始化），不是未初始化。 */
	cxx14::atomic<int> ai;
	cxx14::atomic<bool> ab;
	cxx14::atomic<int*> ap;
	cxx14::atomic<long long> all;
	EXPECT_EQ(0, ai.load());
	EXPECT_FALSE(ab.load());
	EXPECT_EQ(static_cast<int*>(0), ap.load());
	EXPECT_EQ(0, all.load());

	/* B2（既有边界，不回退）：atomic_flag 默认构造显式清零，可直接 test_and_set。 */
	cxx14::atomic_flag af;
	EXPECT_FALSE(af.test_and_set());
	EXPECT_TRUE(af.test_and_set());
	af.clear();
	EXPECT_FALSE(af.test_and_set());
}

TEST(AtomicCxx14TypeAttrs, AtomicFlagDefaultAndLiteralBoundary)
{
	/* B14（1.1.6 结论保持，不回退）：C++14 标准不要求 atomic_flag 为 literal；
	 * GCC 6.4/宿主 std 借 constexpr atomic_flag(bool) 扩展（ATOMIC_FLAG_INIT 载体）
	 * 为 literal，本库不提供该值构造（D2/D3）且默认构造非 constexpr → 非 literal；
	 * 默认构造仍显式清零（B2）。 */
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
	/* 拷贝封印改为 deleted 后，值赋值/算术修改/比较等非拷贝操作仍正常（等价语义）。 */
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
	/* 公开兼容基类的默认构造为显式值初始化（GCC 6.4 `__atomic_base` 的 `= default`
	 * 会留未初始化；本库保留 1.1.6 起的零初始化，B 口径不回退）。 */
	cxx14::CXX14_ATOMIC_BASE<int> base_int;
	cxx14::CXX14_ATOMIC_BASE<int*> base_ptr;
	cxx14::CXX14_ATOMIC_FLAG_BASE flag_base = { };
	EXPECT_EQ(0, base_int.load());
	EXPECT_EQ(static_cast<int*>(0), base_ptr.load());
	EXPECT_EQ(0, static_cast<int>(flag_base._M_i));
}

} // namespace
