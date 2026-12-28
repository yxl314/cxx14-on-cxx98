// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

struct derived_from_max_align : cx::max_align_t {};

constexpr cx::max_align_t full_aggregate = {1.0L, 2LL, nullptr, nullptr};
constexpr cx::max_align_t empty_aggregate = {};

static_assert(std::is_polymorphic<cx::max_align_t>::value ==
                  std::is_polymorphic<std::max_align_t>::value,
              "max_align_t 的 is_polymorphic 须与 std 对拍一致");
static_assert(!std::is_polymorphic<cx::max_align_t>::value,
              "max_align_t 不得为多态类型（无虚函数/虚析构）");
static_assert(std::has_virtual_destructor<cx::max_align_t>::value ==
                  std::has_virtual_destructor<std::max_align_t>::value,
              "max_align_t 的 has_virtual_destructor 须与 std 对拍一致");
static_assert(!std::has_virtual_destructor<cx::max_align_t>::value,
              "max_align_t 不得有虚析构");
static_assert(std::is_abstract<cx::max_align_t>::value ==
                  std::is_abstract<std::max_align_t>::value,
              "max_align_t 的 is_abstract 须与 std 对拍一致");
static_assert(!std::is_abstract<cx::max_align_t>::value,
              "max_align_t 不得为抽象类（无纯虚函数）");
static_assert(!std::is_final<cx::max_align_t>::value,
              "max_align_t 不得标 final");
static_assert(!std::is_final<derived_from_max_align>::value,
              "由 max_align_t 派生的测试类不得标 final");
static_assert(std::is_base_of<cx::max_align_t, derived_from_max_align>::value,
              "max_align_t 必须可作基类（非 final 证据）");
static_assert(std::is_class<cx::max_align_t>::value,
              "max_align_t 为聚合类类型");

static_assert(std::is_standard_layout<cx::max_align_t>::value,
              "max_align_t 须为 standard-layout");
static_assert(std::is_pod<cx::max_align_t>::value, "max_align_t 须为 POD");
static_assert(std::is_literal_type<cx::max_align_t>::value,
              "max_align_t 须为字面类型");
static_assert(std::is_trivially_copyable<cx::max_align_t>::value,
              "max_align_t 须为 trivially copyable");
static_assert(std::is_trivially_default_constructible<cx::max_align_t>::value,
              "max_align_t 须可平凡默认构造");
static_assert(std::is_trivially_destructible<cx::max_align_t>::value,
              "max_align_t 须可平凡析构");

static_assert(std::is_same<cx::size_t, std::size_t>::value,
              "cxx14::size_t 与 std::size_t 须同型");
static_assert(std::is_same<cx::ptrdiff_t, std::ptrdiff_t>::value,
              "cxx14::ptrdiff_t 与 std::ptrdiff_t 须同型");
static_assert(!std::is_class<cx::size_t>::value, "size_t 非类类型");
static_assert(!std::is_class<cx::ptrdiff_t>::value, "ptrdiff_t 非类类型");
static_assert(!std::is_polymorphic<cx::size_t>::value,
              "size_t 不得为多态类型");
static_assert(!std::is_polymorphic<cx::ptrdiff_t>::value,
              "ptrdiff_t 不得为多态类型");
static_assert(!std::has_virtual_destructor<cx::size_t>::value,
              "size_t 不得有虚析构");
static_assert(!std::has_virtual_destructor<cx::ptrdiff_t>::value,
              "ptrdiff_t 不得有虚析构");
static_assert(!std::is_final<cx::size_t>::value, "size_t 不得为 class final");
static_assert(!std::is_final<cx::ptrdiff_t>::value,
              "ptrdiff_t 不得为 class final");
static_assert(std::is_integral<cx::size_t>::value, "size_t 须为整型");
static_assert(std::is_integral<cx::ptrdiff_t>::value, "ptrdiff_t 须为整型");
static_assert(std::is_literal_type<cx::size_t>::value, "size_t 须为字面类型");
static_assert(std::is_literal_type<cx::ptrdiff_t>::value,
              "ptrdiff_t 须为字面类型");

static_assert(noexcept(cx::max_align_t()) == noexcept(std::max_align_t()),
              "max_align_t 隐式默认构造异常规范须与 std 对拍");
static_assert(noexcept(cx::max_align_t{1.0L, 2LL, nullptr, nullptr}) ==
                  noexcept(std::max_align_t()),
              "max_align_t 聚合初始化不得抛出（隐式特殊成员）");

TEST(CstddefCxx14VirtualFinal, MaxAlignTypeIsNonPolymorphicAggregate)
{
  EXPECT_FALSE(std::is_polymorphic<cx::max_align_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::max_align_t>::value);
  EXPECT_FALSE(std::is_abstract<cx::max_align_t>::value);
  EXPECT_FALSE(std::is_final<cx::max_align_t>::value);
  EXPECT_TRUE(std::is_standard_layout<cx::max_align_t>::value);
  EXPECT_TRUE(std::is_pod<cx::max_align_t>::value);

  cx::max_align_t runtime_full = {1.0L, 2LL, nullptr, nullptr};
  cx::max_align_t runtime_empty = {};
  EXPECT_EQ(sizeof(cx::max_align_t), sizeof(full_aggregate));
  EXPECT_EQ(sizeof(cx::max_align_t), sizeof(empty_aggregate));
  EXPECT_EQ(sizeof(cx::max_align_t), sizeof(runtime_full));
  EXPECT_EQ(sizeof(cx::max_align_t), sizeof(runtime_empty));
  EXPECT_GE(alignof(cx::max_align_t), alignof(std::max_align_t));
  EXPECT_EQ(alignof(cx::max_align_t) % alignof(long double), 0u);
}

TEST(CstddefCxx14VirtualFinal, PublicAggregateMembersAllowDerivation)
{
  derived_from_max_align derived = {};
  (void)derived;
  EXPECT_TRUE((std::is_base_of<cx::max_align_t, derived_from_max_align>::value));
  EXPECT_FALSE(std::is_polymorphic<derived_from_max_align>::value);
  EXPECT_FALSE(std::has_virtual_destructor<derived_from_max_align>::value);

  EXPECT_GE(sizeof(cx::max_align_t), sizeof(long double) + sizeof(long long));
  EXPECT_GE(alignof(cx::max_align_t), alignof(void *));
  EXPECT_GE(alignof(cx::max_align_t), alignof(void (*)()));
}

TEST(CstddefCxx14VirtualFinal, SizeAliasesAreScalarNonPolymorphic)
{
  EXPECT_TRUE((std::is_same<cx::size_t, std::size_t>::value));
  EXPECT_TRUE((std::is_same<cx::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_FALSE(std::is_class<cx::size_t>::value);
  EXPECT_FALSE(std::is_class<cx::ptrdiff_t>::value);
  EXPECT_FALSE(std::is_polymorphic<cx::size_t>::value);
  EXPECT_FALSE(std::is_polymorphic<cx::ptrdiff_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::size_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::ptrdiff_t>::value);
  EXPECT_TRUE(std::is_integral<cx::size_t>::value);
  EXPECT_TRUE(std::is_integral<cx::ptrdiff_t>::value);

  constexpr cx::size_t width = sizeof(cx::max_align_t);
  constexpr cx::ptrdiff_t diff = 0;
  EXPECT_GT(width, 0u);
  EXPECT_EQ(diff, 0);
  EXPECT_EQ(static_cast<cx::size_t>(diff), 0u);
}

}
