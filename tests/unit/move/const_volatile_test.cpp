// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 单元测试：const / volatile / mutable 属性族（1.1.1 第一轮）。
//
// 审计对象：include/cxx14/move/** 的 const/volatile 成员与载体、const 对象的
// move/forward/swap 属性、const 重载；对照 C++14 std::move/forward/swap/exchange/
// move_if_noexcept 的可观察语义（C++98 无 T&&，const/volatile 左值走 ⑥/⑦ 降级入口）。
// 覆盖：
//   * const 对象的 move：返回 const T&（不窃取、消费端拷贝），const 平凡/指针/
//     成员指针/枚举同样可用；
//   * volatile 对象的 move：返回 volatile T&（no-op），不构造 tag、不拷贝；
//   * const volatile 对象的 move：引用形态保留 const volatile（不丢 cv）；
//   * const 数组四 cv 形态的绑定；
//   * move_if_noexcept(const T&)：const 实参走拷贝回退分支、不构造 tag；
//   * fwd/forward(const P&)：const 左值转发为 const P&（不标记、不窃取）；
//   * const tag<T>& / tag<const T> / tag<const T&> 等 cv 引用标签语义；
//   * const rvalue<T> 载体的 empty/get/移交（复制即转移，const 源经 mutable 置空）；
//   * exchange 接受 const 新值；const tag 新值可作 tag 入口实参；
//   * is_tag/is_rvalue 忽略顶层 cv（载体形态判定）。
//
// 只使用公开接口：<cxx14/move/move.hpp> 与 "unit/move/support_move_types.hpp"；
// 无平台/编译器/标准分支。负向边界（swap(const/volatile) 无匹配、const 结果不能
// 绑定非 const 引用等）由探针矩阵与 tests/negative/move 锁定。
#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::movable;

struct member_holder
{
	int member;
};

enum const_enum { const_enum_one = 1, const_enum_two = 2 };

} // namespace

// CONTRACT: move:10 —— 平凡类型的 const 对象：move 即拷贝（走 ⑥ 降级），源不变。
TEST(ConstVolatileMove, TrivialConstObjectMoveCopies)
{
	const int constant_int = 7;
	int copied_int = cxx14::move(constant_int);
	EXPECT_EQ(7, copied_int);
	EXPECT_EQ(7, constant_int);

	const long constant_long = 8L;
	long copied_long = cxx14::move(constant_long);
	EXPECT_EQ(8L, copied_long);

	const const_enum constant_enum = const_enum_two;
	const_enum copied_enum = cxx14::move(constant_enum);
	EXPECT_EQ(const_enum_two, copied_enum);

	int pointee = 9;
	int* const constant_pointer = &pointee;
	int* copied_pointer = cxx14::move(constant_pointer);
	EXPECT_TRUE(copied_pointer == &pointee);

	const int member_holder::* const constant_member_pointer = &member_holder::member;
	const int member_holder::* copied_member_pointer =
		cxx14::move(constant_member_pointer);
	EXPECT_TRUE(copied_member_pointer == &member_holder::member);
}

// CONTRACT: move:15 —— const 类对象：move 返回 const T&（不窃取），消费端只能拷贝。
TEST(ConstVolatileMove, ConstClassObjectDegradesToConstReference)
{
	movable::reset();
	{
		const movable source(3);
		const movable& reference = cxx14::move(source);
		EXPECT_TRUE(&reference == &source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);

		movable copy(cxx14::move(source));
		EXPECT_EQ(3, copy.value);
		EXPECT_EQ(3, source.value);
		EXPECT_EQ(1, movable::count().copy_ctor);
		EXPECT_EQ(0, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:16 —— volatile 对象：move 返回 volatile T&（no-op），不构造 tag/不拷贝。
TEST(ConstVolatileMove, VolatileObjectDegradesToVolatileReference)
{
	volatile int volatile_int = 5;
	volatile int& volatile_reference = cxx14::move(volatile_int);
	EXPECT_TRUE(&volatile_reference == &volatile_int);
	volatile_reference = 6;
	const int observed = volatile_int;
	EXPECT_EQ(6, observed);

	movable::reset();
	{
		volatile movable source(7);
		volatile movable& reference = cxx14::move(source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		const int value = reference.value;
		EXPECT_EQ(7, value);
	}
}

// CONTRACT: move:16 —— const volatile 对象：降级引用保留 const volatile（不丢 cv）。
TEST(ConstVolatileMove, ConstVolatileObjectKeepsCv)
{
	const volatile int source = 8;
	const volatile int& reference = cxx14::move(source);
	EXPECT_TRUE(&reference == &source);
	const int observed = source;
	EXPECT_EQ(8, observed);

	movable::reset();
	{
		const volatile movable class_source(9);
		const volatile movable& class_reference = cxx14::move(class_source);
		const int value = class_reference.value;
		EXPECT_EQ(9, value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
	}
}

// CONTRACT: move:14 —— 数组四 cv 形态：const/volatile 数组返回原引用（no-op），
// 绑定类型保留 cv，元素访问/写穿语义正确。
TEST(ConstVolatileMove, ConstVolatileArrayBindingForms)
{
	const int constant_array[2] = { 1, 2 };
	const int (&constant_reference)[2] = cxx14::move(constant_array);
	EXPECT_TRUE(&constant_reference[0] == &constant_array[0]);
	EXPECT_EQ(2, constant_reference[1]);

	volatile int volatile_array[2] = { 3, 4 };
	volatile int (&volatile_reference)[2] = cxx14::move(volatile_array);
	volatile_reference[0] = 30;
	const int observed = volatile_array[0];
	EXPECT_EQ(30, observed);

	const volatile int const_volatile_array[2] = { 5, 6 };
	const volatile int (&const_volatile_reference)[2] =
		cxx14::move(const_volatile_array);
	EXPECT_TRUE(&const_volatile_reference[1] == &const_volatile_array[1]);
	EXPECT_EQ(6, const_volatile_reference[1]);
}

// CONTRACT: move:18 —— move_if_noexcept(const T&)：const 实参走拷贝回退分支
// （move_traits<const T>::nothrow_move == 0），返回 const T&、不构造 tag。
TEST(ConstVolatileMove, MoveIfNoexceptConstObjectUsesCopyFallback)
{
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<const movable>::nothrow_move));
	EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<const copy_only>::nothrow_move));

	movable::reset();
	{
		const movable source(11);
		const movable& reference = cxx14::move_if_noexcept(source);
		EXPECT_TRUE(&reference == &source);

		movable copy(cxx14::move_if_noexcept(source));
		EXPECT_EQ(11, copy.value);
		EXPECT_EQ(11, source.value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(1, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);

	const int constant_int = 12;
	int copied_int = cxx14::move_if_noexcept(constant_int);
	EXPECT_EQ(12, copied_int);
}

// CONTRACT: move:19 —— fwd/forward(const P&)：const 左值转发为 const P&
// （不标记、不窃取、不拷贝）。
TEST(ConstVolatileMove, ForwardConstObjectAsConstReference)
{
	const int constant_int = 13;
	const int& forwarded_int = cxx14::fwd(constant_int);
	const int& explicit_forwarded_int = cxx14::forward(constant_int);
	EXPECT_TRUE(&forwarded_int == &constant_int);
	EXPECT_TRUE(&explicit_forwarded_int == &constant_int);

	movable::reset();
	{
		const movable source(14);
		const movable& forwarded_resource = cxx14::fwd(source);
		const movable& explicit_forwarded_resource = cxx14::forward(source);
		EXPECT_TRUE(&forwarded_resource == &source);
		EXPECT_TRUE(&explicit_forwarded_resource == &source);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

// CONTRACT: move:1 —— tag 的 const 语义：const tag<T>& 上 get() 仍返回可写 T&
// （契约规定被标记对象必须允许被搬空）；tag<const T> 返回 const T&；tag<cv T&>
// 引用标签保留 cv；move(const tag<T>&) 幂等。
TEST(ConstVolatileMove, ConstTagSemanticsAndReferenceNormalization)
{
	int value = 21;
	cxx14::tag<int> marked(value);
	const cxx14::tag<int>& read_only_view = marked;
	read_only_view.get() = 22;
	EXPECT_EQ(22, value);

	const int constant_value = 23;
	cxx14::tag<const int> const_marked(constant_value);
	const cxx14::tag<const int>& const_view = const_marked;
	const int& const_reference = const_view.get();
	EXPECT_TRUE(&const_reference == &constant_value);

	const int referenced_const = 24;
	volatile int referenced_volatile = 25;
	const volatile int referenced_const_volatile = 26;
	cxx14::tag<const int&> const_reference_tag(referenced_const);
	cxx14::tag<volatile int&> volatile_reference_tag(referenced_volatile);
	cxx14::tag<const volatile int&> const_volatile_reference_tag(
		referenced_const_volatile);
	EXPECT_EQ(24, const_reference_tag.get());
	volatile_reference_tag.get() = 250;
	const int observed_volatile = referenced_volatile;
	EXPECT_EQ(250, observed_volatile);
	EXPECT_EQ(26, const_volatile_reference_tag.get());

	// move(const tag<T>&) 幂等：const tag 也可再次标记（不移动对象）。
	cxx14::tag<int> idempotent = cxx14::move(read_only_view);
	EXPECT_EQ(22, idempotent.get());
	EXPECT_EQ(22, value);
}

// CONTRACT: move:4 —— const rvalue<T> 载体：empty/get 在 const 对象上可用；
// 复制即转移（const 源经 mutable 成员置空）；move(const rvalue<T>&) 转 tag 延迟转移。
TEST(ConstVolatileMove, ConstRvalueCarrierSemantics)
{
	movable::reset();
	{
		movable source(31);
		cxx14::rvalue<movable> carrier(cxx14::move(source));
		const cxx14::rvalue<movable>& const_carrier = carrier;
		EXPECT_FALSE(const_carrier.empty());
		EXPECT_EQ(31, const_carrier.get().value);

		// 复制即转移：从 const 载体复制 → 源载体被 mutable 状态置空。
		cxx14::rvalue<movable> transferred(const_carrier);
		EXPECT_TRUE(carrier.empty());
		EXPECT_FALSE(transferred.empty());

		// move(const rvalue<T>&) 转 tag：零副作用，转移推迟到消费点。
		cxx14::tag<movable> deferred = cxx14::move(transferred);
		EXPECT_EQ(31, deferred.get().value);
		EXPECT_FALSE(transferred.empty());

		movable target(deferred);
		EXPECT_EQ(31, target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:22 —— exchange(T&, const T&)：const 新值可作拷贝版入口实参；
// tag 入口接受 const tag<T> 新值（const 重载绑定）。
TEST(ConstVolatileMove, ExchangeAcceptsConstNewValue)
{
	int value = 41;
	const int const_new_value = 42;
	int previous = cxx14::exchange(value, const_new_value);
	EXPECT_EQ(41, previous);
	EXPECT_EQ(42, value);

	movable::reset();
	{
		movable target(43);
		const movable const_new_resource(44);
		movable previous_resource(cxx14::exchange(target, const_new_resource));
		EXPECT_EQ(43, previous_resource.value);
		EXPECT_EQ(44, target.value);
	}
	EXPECT_EQ(0, movable::count().live);

	movable::reset();
	{
		movable destination(45);
		movable source(46);
		cxx14::tag<movable> new_tag(cxx14::move(source));
		const cxx14::tag<movable>& const_new_tag = new_tag;
		cxx14::rvalue<movable> old_value =
			cxx14::exchange(destination, const_new_tag);
		EXPECT_EQ(45, old_value.get().value);
		EXPECT_EQ(46, destination.value);
	}
	EXPECT_EQ(0, movable::count().live);
}

// CONTRACT: move:9 —— is_tag / is_rvalue 忽略顶层 cv；引用形态不判入。
TEST(ConstVolatileMove, CvQualifiedCarrierTraits)
{
	EXPECT_TRUE((cxx14::is_tag<const cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<volatile cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<const volatile cxx14::tag<int> >::value));
	EXPECT_TRUE((cxx14::is_tag<const cxx14::rvalue<int> >::value));
	EXPECT_TRUE((cxx14::is_rvalue<const cxx14::rvalue<int> >::value));
	EXPECT_TRUE((cxx14::is_rvalue<volatile cxx14::rvalue<int> >::value));
	EXPECT_FALSE((cxx14::is_tag<int>::value));
	EXPECT_FALSE((cxx14::is_tag<cxx14::tag<int>&>::value));
	EXPECT_FALSE((cxx14::is_rvalue<cxx14::rvalue<int>&>::value));
	EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<int> >::value));
}
