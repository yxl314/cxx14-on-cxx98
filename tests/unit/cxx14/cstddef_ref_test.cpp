// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef 单元测试：1.1.2 属性轮 —— ref 限定 / 类型引用 / 左右值边界。
//
// 覆盖（docs/验证/1.1.2/cstddef.md）：
//   1. cxx14::size_t / ptrdiff_t 与宿主同型（using 转发）及其引用绑定
//      （左值引用、const 引用、函数返回引用身份）；
//   2. 尺寸/对齐类型的左右值实参绑定（按值 / const& / 非 const& 形参）；
//   3. offsetof 宏结果（size_t prvalue）的 const 引用绑定与算术使用；
//   4. cxx14::max_align_t 的对象/引用/数组/指针/聚合形态与引用绑定；
//   5. C++14 档右值引用绑定（size_t&& / max_align_t&& / offsetof 结果 &&）
//      由桌面 tmp 探针验证（C++98 不可表达，B 类登记）；
//   6. `nullptr_t` 不提供（C 类政策）由负向探针锁定。
//
// cstddef 公开面只有类型别名与 offsetof 宏（无函数/成员函数）→ 无 ref-qualified
// 实体；本测试验证类型引用与左右值边界。纯 C++98，只用 gtest 断言。
#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include <cxx14/cstddef.hpp>

namespace
{

// 类型同一性判定（不依赖 type_traits 模块，保证本 TU 只包含公开头）。
template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

/* 引用参数探针：验证左值/const 左值/右值实参绑定 */
std::size_t take_value(std::size_t value) { return value; }
const std::size_t& take_const_ref(const std::size_t& value) { return value; }
std::size_t& take_lvalue_ref(std::size_t& value) { return value; }
std::ptrdiff_t take_ptrdiff_value(std::ptrdiff_t value) { return value; }

/* 返回引用探针：验证返回的引用指向实参本身 */
cxx14::size_t& size_ref_identity(cxx14::size_t& value) { return value; }
cxx14::max_align_t& max_align_ref_identity(cxx14::max_align_t& value)
{ return value; }
const cxx14::max_align_t& max_align_const_ref_identity(
    const cxx14::max_align_t& value)
{ return value; }

struct offset_holder
{
  char first;
  long second;
  double third;
};

struct align_holder
{
  char prefix;
  cxx14::max_align_t value;
};

} // namespace

// CONTRACT: cxx14:19
TEST(CstddefRef, SizeAndDifferenceTypesAreHostTypes)
{
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, std::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_EQ(sizeof(std::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(std::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_LT(cxx14::ptrdiff_t(-1), cxx14::ptrdiff_t(0));
  EXPECT_GT(cxx14::size_t(-1), cxx14::size_t(0));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, SizeTypesReferenceBinding)
{
  cxx14::size_t value = 5;
  std::size_t host_value = 6;

  /* size_t 与宿主同型 → 引用可直接互绑（using 转发的类型同一性） */
  cxx14::size_t& ref = value;
  const cxx14::size_t& const_ref = value;
  cxx14::size_t& host_ref = host_value;
  EXPECT_EQ(&value, &ref);
  EXPECT_EQ(&value, &const_ref);
  EXPECT_EQ(&host_value, &host_ref);
  EXPECT_EQ(5u, static_cast<std::size_t>(ref));
  EXPECT_EQ(6u, static_cast<std::size_t>(host_ref));

  /* 数组元素引用与指针形态 */
  cxx14::size_t values[3] = { 7, 8, 9 };
  cxx14::size_t& element = values[1];
  cxx14::size_t* pointer = values;
  EXPECT_EQ(&values[1], &element);
  EXPECT_EQ(&values[2], pointer + 2);
  element = 80;
  EXPECT_EQ(80u, static_cast<std::size_t>(values[1]));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, SizeTypesValueCategoryArguments)
{
  cxx14::size_t lvalue = 4;
  const cxx14::size_t const_lvalue = 5;

  /* 按值 / const& / 非 const& 形参对左值、const 左值、右值实参的绑定 */
  EXPECT_EQ(4u, static_cast<std::size_t>(take_value(lvalue)));
  EXPECT_EQ(5u, static_cast<std::size_t>(take_value(const_lvalue)));
  EXPECT_EQ(6u, static_cast<std::size_t>(take_value(cxx14::size_t(6))));
  EXPECT_EQ(4u, static_cast<std::size_t>(take_const_ref(lvalue)));
  EXPECT_EQ(6u, static_cast<std::size_t>(take_const_ref(cxx14::size_t(6))));
  EXPECT_EQ(&lvalue, &take_lvalue_ref(lvalue));
  EXPECT_EQ(-7, static_cast<int>(take_ptrdiff_value(cxx14::ptrdiff_t(-7))));

  /* 函数返回引用指向实参本身 */
  EXPECT_EQ(&lvalue, &size_ref_identity(lvalue));
  size_ref_identity(lvalue) = 40;
  EXPECT_EQ(40u, static_cast<std::size_t>(lvalue));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, PtrdiffReferenceAndValueCategories)
{
  cxx14::ptrdiff_t difference = -9;
  const cxx14::ptrdiff_t const_difference = 12;
  cxx14::ptrdiff_t& ref = difference;
  EXPECT_EQ(&difference, &ref);
  EXPECT_EQ(-9, static_cast<int>(ref));
  EXPECT_EQ(12, static_cast<int>(const_difference));
  EXPECT_EQ(12, static_cast<int>(cxx14::ptrdiff_t(12)));
  ref = -10;
  EXPECT_EQ(-10, static_cast<int>(difference));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, MaxAlignReferenceBinding)
{
  cxx14::max_align_t object;
  cxx14::max_align_t& ref = max_align_ref_identity(object);
  const cxx14::max_align_t& const_ref = max_align_const_ref_identity(object);
  EXPECT_EQ(&object, &ref);
  EXPECT_EQ(&object, &const_ref);

  /* const 引用绑定到临时对象（const 引用延长临时量生命期） */
  const cxx14::max_align_t& temporary_ref = cxx14::max_align_t();
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(temporary_ref));

  /* 数组元素引用 */
  cxx14::max_align_t array[2];
  cxx14::max_align_t& element = array[1];
  EXPECT_EQ(&array[1], &element);
}

// CONTRACT: cxx14:19
TEST(CstddefRef, MaxAlignAggregateAndPointerForms)
{
  /* C++11 max_align_t 是 POD 聚合；cxx14 同（全 public 标量成员） */
  cxx14::max_align_t zero = cxx14::max_align_t();
  cxx14::max_align_t aggregate = {0, 0, 0, 0};
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(zero));
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(aggregate));

  cxx14::max_align_t array[3];
  cxx14::max_align_t* pointer = array;
  EXPECT_EQ(&array[0], pointer);
  EXPECT_EQ(&array[2], pointer + 2);

  /* 对齐载体：char 前缀后的成员偏移 >= 常见最大标量对齐（ABI 探针） */
  EXPECT_GE(offsetof(align_holder, value), sizeof(long double));
  EXPECT_GE(offsetof(align_holder, value), sizeof(void*));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, OffsetofResultValueCategories)
{
  const std::size_t second = offsetof(offset_holder, second);
  const std::size_t third = offsetof(offset_holder, third);

  /* offsetof 结果为 size_t prvalue：可绑 const 引用、可参与算术 */
  const std::size_t& ref = offsetof(offset_holder, second);
  EXPECT_EQ(second, ref);
  EXPECT_GT(second, 0u);
  EXPECT_GE(third, second);
  EXPECT_EQ(offsetof(offset_holder, third) + sizeof(double),
            third + sizeof(double));
}

// CONTRACT: cxx14:19
TEST(CstddefRef, CvReferenceBinding)
{
  cxx14::size_t value = 3;
  const cxx14::size_t const_value = 4;
  volatile cxx14::size_t volatile_value = 5;

  cxx14::size_t& ref = value;
  const cxx14::size_t& const_ref = const_value;
  volatile cxx14::size_t& volatile_ref = volatile_value;
  const volatile cxx14::size_t& cv_ref = volatile_value;
  EXPECT_EQ(&value, &ref);
  EXPECT_EQ(&const_value, &const_ref);
  /* gtest 1.8.1 的指针打印器不能实例化 volatile 指针，故用 bool 比较 */
  EXPECT_TRUE(&volatile_value == &volatile_ref);
  EXPECT_TRUE(&volatile_value == &cv_ref);
}

// CONTRACT: cxx14:19
TEST(CstddefRef, ReferenceSizeProperties)
{
  /* 引用类型的大小 == 被引用类型大小（C++98 无引用折叠，语义与 C++14 相同） */
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(cxx14::size_t&));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(cxx14::ptrdiff_t&));
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(cxx14::max_align_t&));
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            sizeof(const cxx14::max_align_t&));
}
