// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef 单元测试 · 1.1.5 异常规范审计（纯 C++98，跨编译器档稳定值）。
//
// 契约：`docs/test-contract/cxx14.md` 行 19（`<cxx14/cstddef.hpp>`）；证据与
// 分档见 `docs/验证/1.1.5/cstddef.md`。cstddef 公开面无用户声明函数：
//   * `max_align_t` 是 4 个公开标量成员的聚合，隐式默认/拷贝/移动构造、
//     赋值、析构全为平凡且不抛（C++98 档无 `noexcept` 关键字，由 trait 近似
//     与 std 口径对齐：现代档内建 / GCC 5–12 表达式探针 / 旧档 `__has_nothrow_*`）；
//   * `size_t` / `ptrdiff_t` 为宿主标量别名；`offsetof` 为宿主宏。
// 本 TU 只锁**跨档稳定值**（现代内建档、GCC 5–12 回退/表达式探针档、GCC 4.4–4.9
// 经典档与 MSVC 内建档一致）：正值不抛族 + `<max_align_t, int>` 负值；不锁
// `<max_align_t, max_align_t&>` 与 `is_nothrow_assignable` 正值（经典档为
// 既有的保守假阴性 B 类边界，由 type_traits 报告登记）。
// 只使用公开聚合头；纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::max_align_t max_align_type;

} // namespace

TEST(CstddefNothrow, MaxAlignNothrowSpecialMemberTraitsAreTrue)
{
	EXPECT_TRUE(
	    (cxx14::is_nothrow_default_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<max_align_type>::value));
}

TEST(CstddefNothrow, MaxAlignNothrowConstructibleTraitsFollowAvailability)
{
	// 0 元（默认构造）与 1 元拷贝形态：可构造且不抛。
	EXPECT_TRUE((cxx14::is_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_nothrow_constructible<max_align_type>::value));
	EXPECT_TRUE((cxx14::is_constructible<max_align_type,
	                                     const max_align_type &>::value));
	EXPECT_TRUE(
	    (cxx14::is_nothrow_constructible<max_align_type,
	                                     const max_align_type &>::value));

	// 不可由 int / long double 括号构造：不抛判定为假（与 std C++14 一致）。
	EXPECT_FALSE(
	    (cxx14::is_constructible<max_align_type, int>::value));
	EXPECT_FALSE(
	    (cxx14::is_nothrow_constructible<max_align_type, int>::value));
	EXPECT_FALSE(
	    (cxx14::is_constructible<max_align_type, long double>::value));
	EXPECT_FALSE(
	    (cxx14::is_nothrow_constructible<max_align_type, long double>::value));
}

TEST(CstddefNothrow, NothrowClaimsImplyUsability)
{
	// 核心不变量：trait 声称「不抛」⇒ 对应操作可用（不抛 ⇒ 可用）。
	EXPECT_TRUE((
	    !cxx14::is_nothrow_default_constructible<max_align_type>::value
	    || cxx14::is_default_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_copy_constructible<max_align_type>::value
	    || cxx14::is_copy_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_move_constructible<max_align_type>::value
	    || cxx14::is_move_constructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_copy_assignable<max_align_type>::value
	    || cxx14::is_copy_assignable<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_move_assignable<max_align_type>::value
	    || cxx14::is_move_assignable<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_destructible<max_align_type>::value
	    || cxx14::is_destructible<max_align_type>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_constructible<max_align_type,
	                                     const max_align_type &>::value
	    || cxx14::is_constructible<max_align_type,
	                               const max_align_type &>::value));
	EXPECT_TRUE((
	    !cxx14::is_nothrow_assignable<max_align_type &,
	                                  const max_align_type &>::value
	    || cxx14::is_assignable<max_align_type &,
	                            const max_align_type &>::value));
}

TEST(CstddefNothrow, ScalarAliasNothrowFamiliesAreTrue)
{
	EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<cxx14::size_t>::value));

	EXPECT_TRUE(
	    (cxx14::is_nothrow_default_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<cxx14::ptrdiff_t>::value));
}

TEST(CstddefNothrow, MaxAlignSpecialMembersAreUsableAtRuntime)
{
	// 不抛 trait 声称对应的操作在运行期确实可用（C++98 无 noexcept 运算符，
	// 以真实构造/拷贝/赋值/析构执行验证；本 TU 任何步骤抛异常即测试失败）。
	max_align_type empty = max_align_type();
	max_align_type full = {0, 0, 0, 0};
	max_align_type copied(empty);
	max_align_type assigned = max_align_type();
	assigned = copied;
	max_align_type value_initialized = max_align_type();

	(void)full;
	(void)assigned;
	(void)value_initialized;

	cxx14::size_t sz = 0;
	cxx14::ptrdiff_t diff = 0;
	sz = sz + 1;
	diff = diff - 1;
	EXPECT_EQ(static_cast<cxx14::size_t>(1), sz);
	EXPECT_EQ(static_cast<cxx14::ptrdiff_t>(-1), diff);
}
