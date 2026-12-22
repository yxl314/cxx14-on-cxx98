// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef · C++14 标准模式测试（1.1.7 virtual/override/final 审计：无多态类证据）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/cstddef.md）：
//   * cstddef 公开面无任何用户声明类成员函数/虚函数/虚析构/override/final 站点
//     （`include/cxx14/cstddef.hpp` 52 行与 `detail/platform/compiler/stddef.hpp`
//     72 行中 virtual/override/final 关键字 0 次）；唯一用户声明类类型
//     `cxx14::max_align_t` 是 4 个公开标量成员的聚合 POD，无基类、无虚函数、
//     非抽象、非 final；
//   * `cxx14::size_t` / `cxx14::ptrdiff_t` 是宿主标量整型别名（using 转发），
//     非类类型，不可能具备虚函数/析构/覆盖语义；
//   * 本模块无公开多态类、无内部 final 候选、无 `-Wsuggest-override` 告警，
//     `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 在 cstddef 两头 0 引用；
//   * 负向证据：`dynamic_cast` 的源类型必须为多态类型；从 `max_align_t*` 做
//     `dynamic_cast<void*>` 必须编译失败 → 见
//     `tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp`
//     （`NEG-STD: c++14`）。
//
// 对拍口径：
//   * 编译期：`max_align_t`/标量别名的多态、虚析构、抽象、final 与平凡性质
//     逐项与 std 对拍；4 成员公开聚合初始化可编译（访问控制证据）；非 final
//     可派生（若误加 final 则本 TU 编译失败）；
//   * 运行期：同型/字面值/对齐下界与 `std` 对拍；不比较实现定义布局字节数。
//
// 编译标准：-std=c++14（tests/cxx14/README.md）；不写 #if 分支，不引用内部名。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

// 非 final 证据：若 max_align_t 被误标 final，本派生定义会直接编译失败。
struct derived_from_max_align : cx::max_align_t {};

// 4 个公开标量成员的聚合初始化：访问控制证据（成员须为 public 且顺序固定）。
constexpr cx::max_align_t full_aggregate = {1.0L, 2LL, nullptr, nullptr};
constexpr cx::max_align_t empty_aggregate = {};

// ---- 编译期：公开类型不带任何多态/覆盖/final 语义 ----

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
// 注：标准只要求 max_align_t 为 POD，未规定实现是否可标 final；不拿宿主
// std::max_align_t 的 is_final 作对拍基准，只锁本库实现选择「非 final、可派生」
// （用户从 max_align_t 派生时不得因库内部误标 final 而编译失败）。
static_assert(!std::is_final<cx::max_align_t>::value,
              "max_align_t 不得标 final");
static_assert(!std::is_final<derived_from_max_align>::value,
              "由 max_align_t 派生的测试类不得标 final");
static_assert(std::is_base_of<cx::max_align_t, derived_from_max_align>::value,
              "max_align_t 必须可作基类（非 final 证据）");
static_assert(std::is_class<cx::max_align_t>::value,
              "max_align_t 为聚合类类型");

// 普通聚合 POD/字面类型性质与 std 对拍（1.1.6 已锁定，本轮作为属性面旁证）。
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

// 标量别名：非类、非多态、非 final，且与宿主 std 同型。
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

// 无用户声明函数 → 无异常规范站点；聚合值的隐式特殊成员均应可 noexcept 构造。
static_assert(noexcept(cx::max_align_t()) == noexcept(std::max_align_t()),
              "max_align_t 隐式默认构造异常规范须与 std 对拍");
static_assert(noexcept(cx::max_align_t{1.0L, 2LL, nullptr, nullptr}) ==
                  noexcept(std::max_align_t()),
              "max_align_t 聚合初始化不得抛出（隐式特殊成员）");

TEST(CstddefCxx14VirtualFinal, MaxAlignTypeIsNonPolymorphicAggregate)
{
  // 编译期断言已在命名空间作用域完成；运行期复核关键属性与可移植对齐下界。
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
  // 非 final + 公开聚合成员：派生类可定义，基类成员可经聚合初始化赋值。
  derived_from_max_align derived = {};
  (void)derived;
  EXPECT_TRUE((std::is_base_of<cx::max_align_t, derived_from_max_align>::value));
  EXPECT_FALSE(std::is_polymorphic<derived_from_max_align>::value);
  EXPECT_FALSE(std::has_virtual_destructor<derived_from_max_align>::value);

  // 聚合初始化成功即证明 4 个标量成员均 public 且顺序为
  // (long double, long long, void*, void (*)())——访问控制证据。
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

} // namespace
