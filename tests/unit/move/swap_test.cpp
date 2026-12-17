// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块单元测试：move 感知的泛型 swap（契约 #2/#20/#21）。
//
// 只使用公开接口：<cxx14/move/move.hpp> + 共享辅助类型。
// 覆盖三档分派（tag 构造+tag 赋值 / 仅 tag 构造+拷贝赋值 / 无 tag 构造=拷贝三交换）、
// union、二维数组递归、自交换保护与 addressof 绕过用户 operator&。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::hijack_address;
using move_test_support::movable;
using move_test_support::tag_ctor_copy_assign;

union union_value
{
	int integer;
	double real;
};

} // namespace

// CONTRACT: move:20 —— 档① 有 tag 移动构造 + tag 移动赋值：三次 tag 移动（零拷贝）
TEST(MoveSwap, TagCtorTagAssignUsesMovePath)
{
	movable::reset();
	{
		movable first(1);
		movable second(2);
		const int copies_before = movable::count().copy_ctor;
		const int copy_assigns_before = movable::count().copy_assign;

		cxx14::swap(first, second);

		EXPECT_EQ(2, first.value);
		EXPECT_EQ(1, second.value);
		EXPECT_EQ(copies_before, movable::count().copy_ctor);
		EXPECT_EQ(copy_assigns_before, movable::count().copy_assign);
		EXPECT_EQ(1, movable::count().tag_ctor);
		EXPECT_EQ(2, movable::count().tag_assign);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:20 —— 档② 只有 tag 构造、没有 tag 赋值：拷贝赋值回退混合路径
TEST(MoveSwap, TagCtorCopyAssignUsesCopyAssignFallback)
{
	tag_ctor_copy_assign::reset();
	{
		tag_ctor_copy_assign first(3);
		tag_ctor_copy_assign second(4);

		cxx14::swap(first, second);

		EXPECT_EQ(4, first.value);
		EXPECT_EQ(3, second.value);
		EXPECT_EQ(2, tag_ctor_copy_assign::count().tag_ctor);
		EXPECT_EQ(2, tag_ctor_copy_assign::count().copy_assign);
	}
	EXPECT_EQ(0, tag_ctor_copy_assign::count().live);
	EXPECT_TRUE(all_constructions_destroyed(tag_ctor_copy_assign::count()));
}

// CONTRACT: move:20 —— 档③ 无 tag 构造：三次拷贝交换
TEST(MoveSwap, CopyOnlyUsesCopyTripleSwap)
{
	copy_only::reset();
	{
		copy_only first(5);
		copy_only second(6);

		cxx14::swap(first, second);

		EXPECT_EQ(6, first.value);
		EXPECT_EQ(5, second.value);
		EXPECT_EQ(1, copy_only::count().copy_ctor);
		EXPECT_EQ(2, copy_only::count().copy_assign);
	}
	EXPECT_EQ(0, copy_only::count().live);
	EXPECT_TRUE(all_constructions_destroyed(copy_only::count()));
}

// CONTRACT: move:20 —— union 是 class type：必须可 swap（BUG-MOVE-002 回归）
TEST(MoveSwap, UnionCanBeSwapped)
{
	union_value first;
	union_value second;
	first.integer = 1;
	second.integer = 2;

	cxx14::swap(first, second);
	EXPECT_EQ(2, first.integer);
	EXPECT_EQ(1, second.integer);

	union_value first_array[2];
	union_value second_array[2];
	first_array[0].integer = 10;
	first_array[1].integer = 11;
	second_array[0].integer = 20;
	second_array[1].integer = 21;

	cxx14::swap(first_array, second_array);
	EXPECT_EQ(20, first_array[0].integer);
	EXPECT_EQ(21, first_array[1].integer);
	EXPECT_EQ(10, second_array[0].integer);
	EXPECT_EQ(11, second_array[1].integer);
}

// CONTRACT: move:20 —— 自交换不做任何移动/拷贝
TEST(MoveSwap, SelfSwapIsNoOp)
{
	movable::reset();
	{
		movable object(7);
		cxx14::swap(object, object);
		EXPECT_EQ(7, object.value);
		EXPECT_EQ(0, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().tag_assign);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(0, movable::count().copy_assign);
	}
	EXPECT_EQ(0, movable::count().live);
}

// CONTRACT: move:2 —— 自交换保护与 addressof 绕过重载 operator&（BUG-MOVE-001 回归）
TEST(MoveSwap, AddressOfBypassKeepsSelfSwapGuardCorrect)
{
	hijack_address first(1);
	hijack_address second(2);

	cxx14::swap(first, second);         // 若用裸 & 取址，两者都被判成“同一对象”而不交换
	EXPECT_EQ(2, first.value);
	EXPECT_EQ(1, second.value);

	cxx14::swap(first, first);          // 真正的自交换仍然 no-op
	EXPECT_EQ(2, first.value);
}

// CONTRACT: move:21 —— 数组重载逐元素交换（标量 / 类元素 / 二维递归）
TEST(MoveSwap, PredefinedArrayOverloadSwapsElementwise)
{
	int first[3] = { 1, 2, 3 };
	int second[3] = { 4, 5, 6 };
	cxx14::swap(first, second);
	EXPECT_EQ(4, first[0]);
	EXPECT_EQ(5, first[1]);
	EXPECT_EQ(6, first[2]);
	EXPECT_EQ(1, second[0]);
	EXPECT_EQ(2, second[1]);
	EXPECT_EQ(3, second[2]);

	movable::reset();
	{
		movable left[2];
		movable right[2];
		left[0].value = 10;
		left[1].value = 11;
		right[0].value = 20;
		right[1].value = 21;

		cxx14::swap(left, right);
		EXPECT_EQ(20, left[0].value);
		EXPECT_EQ(21, left[1].value);
		EXPECT_EQ(10, right[0].value);
		EXPECT_EQ(11, right[1].value);
	}
	EXPECT_EQ(0, movable::count().live);

	int grid_first[2][2] = { { 1, 2 }, { 3, 4 } };
	int grid_second[2][2] = { { 5, 6 }, { 7, 8 } };
	cxx14::swap(grid_first, grid_second);
	EXPECT_EQ(5, grid_first[0][0]);
	EXPECT_EQ(6, grid_first[0][1]);
	EXPECT_EQ(7, grid_first[1][0]);
	EXPECT_EQ(8, grid_first[1][1]);
	EXPECT_EQ(1, grid_second[0][0]);
	EXPECT_EQ(4, grid_second[1][1]);
}

// CONTRACT: move:21 —— 数组自交换 no-op
TEST(MoveSwap, SelfArraySwapIsNoOp)
{
	int values[3] = { 1, 2, 3 };
	cxx14::swap(values, values);
	EXPECT_EQ(1, values[0]);
	EXPECT_EQ(2, values[1]);
	EXPECT_EQ(3, values[2]);

	movable::reset();
	{
		movable objects[2];
		objects[0].value = 9;
		objects[1].value = 8;
		cxx14::swap(objects, objects);
		EXPECT_EQ(9, objects[0].value);
		EXPECT_EQ(8, objects[1].value);
		EXPECT_EQ(0, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}
