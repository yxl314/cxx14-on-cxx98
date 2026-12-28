// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace move_attrs_test {

struct assign_from_int
{
	int value;
	assign_from_int() : value(0) { }
	assign_from_int& operator=(int next) { value = next; return *this; }
};

struct attributed_base
{
	int value;
	attributed_base(int v = 0) : value(v) { }
	attributed_base(const attributed_base& other) : value(other.value) { }
	attributed_base& operator=(const attributed_base& other)
	{ value = other.value; return *this; }
};

struct attributed_derived : attributed_base
{
	int extra;
	attributed_derived(int v = 0) : attributed_base(v), extra(v + 1) { }
};

struct elem
{
	int value;
	elem() : value(0) { }
	elem(int v) : value(v) { }
	elem(const elem& other) : value(other.value) { }
	elem& operator=(const elem& other) { value = other.value; return *this; }
};

struct copy_only_target
{
	int value;
	copy_only_target() : value(0) { }
	copy_only_target(const copy_only_target& other) : value(other.value) { }
	copy_only_target& operator=(const copy_only_target& other)
	{ value = other.value; return *this; }
};

struct tracked
{
	static int live;
	static int tag_ctor_count;
	static int copy_assign_count;
	static int tag_assign_count;

	int value;

	tracked(int v = 0) : value(v) { ++live; }
	tracked(const tracked& other) : value(other.value) { ++live; }
	tracked(const cxx14::tag<tracked>& marker);
	tracked& operator=(const tracked& other);
	tracked& operator=(const cxx14::tag<tracked>& marker);
	~tracked() { --live; }

	static void reset()
	{
		live = 0;
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
	static void reset_counts()
	{
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
};

int tracked::live = 0;
int tracked::tag_ctor_count = 0;
int tracked::copy_assign_count = 0;
int tracked::tag_assign_count = 0;

tracked::tracked(const cxx14::tag<tracked>& marker)
	: value(marker.get().value)
{
	marker.get().value = 0;
	++tag_ctor_count;
	++live;
}

tracked& tracked::operator=(const tracked& other)
{
	value = other.value;
	++copy_assign_count;
	return *this;
}

tracked& tracked::operator=(const cxx14::tag<tracked>& marker)
{
	value = marker.get().value;
	marker.get().value = 0;
	++tag_assign_count;
	return *this;
}

static_assert(std::is_class<cxx14::tag<int> >::value, "tag<T> 是公开类模板");
static_assert(!std::is_default_constructible<cxx14::tag<int> >::value,
              "tag<T> 只能由显式标记/转换产生，无默认构造");
static_assert(std::is_copy_constructible<cxx14::tag<int> >::value,
              "tag<T> 可平凡复制（借用凭证按值传递）");
static_assert(std::is_trivially_copyable<cxx14::tag<int> >::value,
              "tag<T> 为平凡可拷贝（仅含 _M_ptr）");
static_assert(std::is_standard_layout<cxx14::tag<int> >::value,
              "tag<T> 为标准布局");
static_assert(!std::is_polymorphic<cxx14::tag<int> >::value,
              "tag<T> 无虚函数");
static_assert(!std::has_virtual_destructor<cxx14::tag<int> >::value,
              "tag<T> 无虚析构");
static_assert(!std::is_final<cxx14::tag<int> >::value, "tag<T> 非 final");
static_assert(std::is_destructible<cxx14::tag<int> >::value,
              "tag<T> 可析构");
static_assert(sizeof(cxx14::tag<int>) == sizeof(int*),
              "tag<T> 仅存一个对象指针");
static_assert(alignof(cxx14::tag<int>) == alignof(int*),
              "tag<T> 对齐等于指针对齐");

static_assert(std::is_empty<cxx14::tag<void> >::value, "tag<void> 为空类占位");
static_assert(sizeof(cxx14::tag<void>) == 1, "空类占位大小 1");
static_assert(!std::is_default_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可默认构造");
static_assert(!std::is_copy_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可拷贝构造（1.1.10 补齐私有拷贝构造）");
static_assert(!std::is_copy_assignable<cxx14::tag<void> >::value,
              "tag<void> 不可拷贝赋值（1.1.10 补齐私有拷贝赋值）");
static_assert(!std::is_move_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可移动构造");
static_assert(std::is_destructible<cxx14::tag<void> >::value,
              "tag<void> 可析构");
static_assert(cxx14::is_tag<cxx14::tag<void> >::value,
              "tag<void> 仍被 is_tag 识别为标签形态");
static_assert(!cxx14::is_rvalue<cxx14::tag<void> >::value,
              "tag<void> 不是 rvalue 载体");
static_assert(!cxx14::is_tag<int>::value, "int 不是 tag 形态");
static_assert(cxx14::is_tag<cxx14::tag<int> >::value, "tag<int> 是 tag 形态");
static_assert(cxx14::is_tag<const cxx14::tag<int> >::value,
              "顶层 const 的 tag 仍是 tag 形态");
static_assert(cxx14::is_tag<cxx14::rvalue<int> >::value,
              "rvalue 派生自 tag，is_tag 为真");
static_assert(cxx14::is_rvalue<cxx14::rvalue<int> >::value,
              "rvalue<int> 被 is_rvalue 识别");
static_assert(cxx14::is_rvalue<const cxx14::rvalue<int> >::value,
              "顶层 const 的 rvalue 仍是 rvalue 形态");
static_assert(!cxx14::is_rvalue<cxx14::tag<int> >::value,
              "tag 本身不是 rvalue");

static_assert(std::is_base_of<cxx14::tag<int>, cxx14::rvalue<int> >::value,
              "rvalue<T> 公开继承 tag<T>");
static_assert(!std::is_empty<cxx14::rvalue<int> >::value,
              "rvalue<T> 持有对齐存储，非空");
static_assert(!std::is_default_constructible<cxx14::rvalue<int> >::value,
              "rvalue<T> 无默认构造");
static_assert(std::is_copy_constructible<cxx14::rvalue<int> >::value,
              "rvalue<T> 可拷贝（复制即转移）");
static_assert(!std::is_polymorphic<cxx14::rvalue<int> >::value,
              "rvalue<T> 无虚函数");
static_assert(!std::has_virtual_destructor<cxx14::rvalue<int> >::value,
              "rvalue<T> 无虚析构");
static_assert(!std::is_final<cxx14::rvalue<int> >::value,
              "rvalue<T> 非 final");
static_assert(sizeof(cxx14::rvalue<int>) >= sizeof(int),
              "rvalue<T> 内部足够容纳 T");
static_assert(alignof(cxx14::rvalue<int>) >= alignof(int),
              "rvalue<T> 内对齐不小于 T 对齐");
static_assert(!std::is_trivially_copyable<cxx14::rvalue<int> >::value,
              "rvalue<T> 复制即转移，非平凡可拷贝");

static_assert(std::is_empty<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 为空类");
static_assert(std::is_trivially_copyable<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 平凡可拷贝");
static_assert(std::is_standard_layout<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 标准布局");
static_assert(std::is_default_constructible<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 可默认构造");
static_assert(std::is_base_of<cxx14::move_traits_base<tracked>,
                              cxx14::move_traits<tracked> >::value,
              "move_traits<T> 默认派生自 move_traits_base<T>");
static_assert(cxx14::move_traits<tracked>::nothrow_move == 1,
              "有 tag 构造时默认 nothrow_move=1");
static_assert(cxx14::move_traits<copy_only_target>::nothrow_move == 0,
              "无 tag 构造时默认 nothrow_move=0");
static_assert(!std::is_assignable<copy_only_target&, int>::value,
              "纯拷贝目标不可由 int 赋值（泛型 forward 的负向判据）");
static_assert(std::is_assignable<assign_from_int&, int>::value,
              "assign_from_int 可由 int 赋值");

static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<assign_from_int&>(), 7)),
	assign_from_int>::value,
	"exchange 异型 int 赋值返回 T（AssignFromInt）");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<int&>(), 5L)), int>::value,
	"exchange(T&, long) 按 U 推导并返回 T=int");
static_assert(std::is_same<
	decltype(cxx14::exchange<int, long>(
		std::declval<int&>(), std::declval<long>())), int>::value,
	"exchange<T, U> 显式模板实参可用");
static_assert(std::is_same<
	decltype(cxx14::exchange<int, int&>(
		std::declval<int&>(), std::declval<int&>())), int>::value,
	"exchange<T, U&> 显式模板实参可用");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<attributed_base&>(),
		std::declval<attributed_derived&>())), attributed_base>::value,
	"exchange(Base&, Derived&) 返回 Base（切片赋值）");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<int*&>(), nullptr)), int*>::value,
	"exchange(int*&, nullptr) 返回 int*");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<elem&>(), elem(3))), elem>::value,
	"exchange(Elem&, Elem&&) 返回 Elem");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<tracked&>(),
		std::declval<cxx14::tag<tracked> >())), cxx14::rvalue<tracked> >::value,
	"tag 新值仍走载体入口，返回 rvalue<T>");

}

namespace {

using move_attrs_test::assign_from_int;
using move_attrs_test::attributed_base;
using move_attrs_test::attributed_derived;
using move_attrs_test::copy_only_target;
using move_attrs_test::elem;
using move_attrs_test::tracked;

TEST(MoveTypeMemberAttrs, GenericExchangeForwardsHeterogeneousValue)
{
	assign_from_int target;
	target.value = 9;
	assign_from_int old = cxx14::exchange(target, 7);
	EXPECT_EQ(9, old.value);
	EXPECT_EQ(7, target.value);

	int number = 3;
	int old_number = cxx14::exchange(number, 5L);
	EXPECT_EQ(3, old_number);
	EXPECT_EQ(5, number);
	static_assert(std::is_same<decltype(old_number), int>::value,
	              "exchange 返回 T 的纯右值");

	int explicit_target = 4;
	int explicit_old = cxx14::exchange<int, long>(explicit_target, 9L);
	EXPECT_EQ(4, explicit_old);
	EXPECT_EQ(9, explicit_target);
	int source = 8;
	int alias_old = cxx14::exchange<int, int&>(explicit_target, source);
	EXPECT_EQ(9, alias_old);
	EXPECT_EQ(8, explicit_target);
	EXPECT_EQ(8, source);

	attributed_derived derived(11);
	attributed_base base(2);
	attributed_base old_base = cxx14::exchange(base, derived);
	EXPECT_EQ(2, old_base.value);
	EXPECT_EQ(11, base.value);
	EXPECT_EQ(11, derived.value);

	int cells[2] = { 1, 2 };
	int* pointer = cells;
	int* old_pointer = cxx14::exchange(pointer, nullptr);
	EXPECT_TRUE(old_pointer == cells);
	EXPECT_TRUE(pointer == 0);
	int* other = cells + 1;
	int* old_other = cxx14::exchange(pointer, other);
	EXPECT_TRUE(old_other == 0);
	EXPECT_TRUE(pointer == cells + 1);

	elem item(4);
	elem old_item = cxx14::exchange(item, {});
	EXPECT_EQ(4, old_item.value);
	EXPECT_EQ(0, item.value);
	elem old_rvalue = cxx14::exchange(item, elem(6));
	EXPECT_EQ(0, old_rvalue.value);
	EXPECT_EQ(6, item.value);
}

TEST(MoveTypeMemberAttrs, GenericExchangeSameTypeCopyAndSelfGuard)
{
	tracked::reset();
	{
		tracked first(3);
		tracked second(4);
		tracked old = cxx14::exchange(first, second);
		EXPECT_EQ(3, old.value);
		EXPECT_EQ(4, first.value);
		EXPECT_EQ(4, second.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
		EXPECT_EQ(3, tracked::live);
	}
	EXPECT_EQ(0, tracked::live);

	tracked::reset();
	{
		tracked value(5);
		tracked old = cxx14::exchange(value, static_cast<tracked&&>(value));
		EXPECT_EQ(5, old.value);
		EXPECT_EQ(0, value.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);

	tracked::reset();
	{
		tracked first(1);
		tracked second(2);
		const tracked& const_new = second;
		tracked old = cxx14::exchange(first, const_new);
		EXPECT_EQ(1, old.value);
		EXPECT_EQ(2, first.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

TEST(MoveTypeMemberAttrs, TagEntryStillOwnsTagArguments)
{
	tracked::reset();
	{
		tracked source(6);
		cxx14::rvalue<tracked> old = cxx14::exchange(source, cxx14::move(source));
		EXPECT_EQ(6, old.get().value);
		EXPECT_EQ(0, source.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

TEST(MoveTypeMemberAttrs, CarrierAndTraitRuntimeSurface)
{
	int raw = 7;
	cxx14::rvalue<int> carrier(raw);
	EXPECT_EQ(7, carrier.get());
	EXPECT_TRUE(&carrier.get() != &raw);
	EXPECT_EQ(7, raw);
	cxx14::rvalue<int> moved(carrier);
	EXPECT_EQ(7, moved.get());
	EXPECT_TRUE(carrier.empty());

	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<tracked>::nothrow_move));
	EXPECT_EQ(0,
		static_cast<int>(cxx14::move_traits<copy_only_target>::nothrow_move));

	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_rvalue<cxx14::tag<int> >::value == 0);
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value != 0);
}

TEST(MoveTypeMemberAttrs, TagVoidPlaceholderTraitFacts)
{
	cxx14::tag<void>* unused_pointer = 0;
	EXPECT_TRUE(unused_pointer == 0);
	EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::tag<void>)));
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value != 0);
	EXPECT_TRUE(std::is_empty<cxx14::tag<void> >::value);
}

}
