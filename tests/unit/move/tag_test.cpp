// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块单元测试：tag<T> 调用点标记（契约 docs/test-contract/move.md #1/#2/#3/#9/#28/#30/#31）。
//
// 只使用公开接口：<cxx14/move/move.hpp> + 共享辅助类型 "unit/move/support_move_types.hpp"。
// 无平台/编译器分支；tag 的「借用凭证」语义只按契约的可观察承诺断言。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::counters;
using move_test_support::movable;

// 重载一元 operator& 返回空指针（COM/CComPtr 风格代理）。
struct null_handle
{
	int value;
	null_handle* operator&() { return 0; }
};

// 重载一元 operator& 返回「诱饵」真实对象地址（真实地址用 char& 转换取得，
// 不经过被重载的 operator&）。
struct proxy_handle
{
	int value;

	static proxy_handle* decoy()
	{
		static proxy_handle buffer;
		static proxy_handle* address = 0;
		if (address == 0)
		{
			address = reinterpret_cast<proxy_handle*>(
				&reinterpret_cast<char&>(buffer));
		}
		return address;
	}

	proxy_handle* operator&() { return decoy(); }
};

// 只有 const 形态的一元 operator&（返回空指针）：对非 const 对象取址会得到
// const 指针，tag 的地址捕获必须绕过它。
struct const_only_handle
{
	int value;
	const const_only_handle* operator&() const { return 0; }
};

} // namespace

// CONTRACT: move:1 —— explicit tag(T&) 构造、get() 返回可写 T&（即使 const tag<T>&）
TEST(MoveTag, ConstructGetAndWriteThrough)
{
	int value = 7;
	cxx14::tag<int> marked(value);
	EXPECT_EQ(7, marked.get());
	marked.get() = 11;
	EXPECT_EQ(11, value);

	const cxx14::tag<int>& read_only_view = marked;
	read_only_view.get() = 13;      // const tag<T>& 上 get() 仍返回可写 T&
	EXPECT_EQ(13, value);
}

// CONTRACT: move:1
// tag 只是借用凭证：打标记本身不构造/不转移被标记对象。
TEST(MoveTag, MarkingDoesNotOwnOrTransfer)
{
	movable::reset();
	{
		movable source(3);
		cxx14::tag<movable> marked = cxx14::move(source);
		EXPECT_EQ(3, marked.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);
		marked.get().value = 5;
		EXPECT_EQ(5, source.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:2 —— 取地址绕过用户 operator&（返回空指针形态）
TEST(MoveTag, AddressOfBypassesNullReturningOperatorAddress)
{
	null_handle handle;
	handle.value = 1;
	cxx14::move(handle).get().value = 2;
	EXPECT_EQ(2, handle.value);
}

// CONTRACT: move:2 —— 取地址绕过用户 operator&（返回代理缓冲区形态）
TEST(MoveTag, AddressOfBypassesProxyReturningOperatorAddress)
{
	proxy_handle handle;
	handle.value = 1;
	proxy_handle* decoy = &handle;   // 经用户重载的 operator& 拿到诱饵
	decoy->value = 100;

	cxx14::move(handle).get().value = 2;

	EXPECT_EQ(2, handle.value);              // 真实对象被写好
	EXPECT_EQ(100, decoy->value);            // 诱饵未被标签触碰
}

// CONTRACT: move:2 —— 取地址绕过用户 operator&（仅 const 重载形态）
TEST(MoveTag, AddressOfBypassesConstOnlyOperatorAddress)
{
	const_only_handle handle;
	handle.value = 4;
	cxx14::move(handle).get().value = 6;
	EXPECT_EQ(6, handle.value);
}

// CONTRACT: move:2 —— swap 自交换保护也必须用真实地址（见 swap_test 的正向回归）
TEST(MoveTag, AddressOfBypassIsObservableThroughWritingTarget)
{
	int first = 1;
	int second = 2;
	cxx14::tag<int> first_tag(first);
	cxx14::tag<int> second_tag(second);
	first_tag.get() = second_tag.get();
	EXPECT_EQ(2, first);
	EXPECT_EQ(2, second);
}

// CONTRACT: move:3 —— tag<T&> 引用归一化：可实例化、get() 返回被引用对象引用
TEST(MoveTag, ReferenceTagNormalization)
{
	int value = 1;
	cxx14::tag<int&> int_tag(value);
	EXPECT_EQ(1, int_tag.get());
	int_tag.get() = 2;
	EXPECT_EQ(2, value);

	const int const_value = 3;
	cxx14::tag<const int&> const_int_tag(const_value);
	EXPECT_EQ(3, const_int_tag.get());

	movable resource(4);
	cxx14::tag<movable&> resource_tag(resource);
	resource_tag.get().value = 5;
	EXPECT_EQ(5, resource.value);
	EXPECT_EQ(0, movable::count().tag_ctor);   // 引用标签同样只借用
}

// CONTRACT: move:9 —— is_tag / is_rvalue：认载体形态、忽略顶层 cv、引用不计
TEST(MoveTag, IsTagAndIsRvalueTraits)
{
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<const cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<volatile cxx14::tag<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<const cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value);

	EXPECT_FALSE(cxx14::is_tag<int>::value);
	EXPECT_FALSE(cxx14::is_tag<movable>::value);
	EXPECT_FALSE(cxx14::is_tag<cxx14::tag<int>&>::value);
	EXPECT_FALSE(cxx14::is_tag<const cxx14::rvalue<int>&>::value);

	EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);
	EXPECT_TRUE(cxx14::is_rvalue<const cxx14::rvalue<int> >::value);

	EXPECT_FALSE(cxx14::is_rvalue<cxx14::tag<int> >::value);
	EXPECT_FALSE(cxx14::is_rvalue<int>::value);
	EXPECT_FALSE(cxx14::is_rvalue<cxx14::rvalue<int>&>::value);
}

// CONTRACT: move:28 —— tag 构造 explicit：普通左值不会隐式变 tag（不会顺手移动）
TEST(MoveTag, ExplicitTagConstructionIsPureBorrow)
{
	movable::reset();
	{
		movable source(7);
		const cxx14::tag<movable> borrowed(source);   // 只能显式构造
		EXPECT_EQ(7, borrowed.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(1, movable::count().live);

		// move() 显式产生的 tag 可以 copy-init 保存为借用凭证
		cxx14::tag<movable> from_move = cxx14::move(source);
		EXPECT_EQ(7, from_move.get().value);
		EXPECT_EQ(0, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

// CONTRACT: move:30 —— tag 只在一条完整表达式内借用；跨语句保存用 rvalue<T>
TEST(MoveTag, BorrowLifetimeConfinedToFullExpression)
{
	movable::reset();
	{
		movable source(2);
		movable target(cxx14::move(source));   // 标记与消费在同一完整表达式内
		EXPECT_EQ(2, target.value);
		EXPECT_EQ(2, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));

	// 跨语句保存移动意图：用持有式载体 rvalue<T>，不使用裸 tag
	{
		movable source(3);
		cxx14::rvalue<movable> carrier = cxx14::move(source);
		EXPECT_FALSE(carrier.empty());
		movable target(cxx14::move(carrier));
		EXPECT_EQ(3, target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:31 —— 移动后源对象「有效但未指定」：可赋值、可析构、不双删
TEST(MoveTag, MovedFromSourceStaysDestructibleAndAssignable)
{
	movable::reset();
	{
		movable source(5);
		movable target(cxx14::move(source));
		EXPECT_EQ(5, target.value);

		// 不对 moved-from 的具体值做断言：只要求它能被重新赋值
		source = movable(6);
		EXPECT_EQ(6, source.value);
		EXPECT_EQ(2, movable::count().live);

		// 源可被再次用作移动来源（仍然有效）
		movable second_target(cxx14::move(source));
		EXPECT_EQ(6, second_target.value);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}
