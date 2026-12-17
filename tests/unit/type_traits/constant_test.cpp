// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 编译期常量载体 + 数组/未求值辅助
//
// 契约行：A29（integral_constant 成员语义）、A30（true_type/false_type）、
// A31（integral_constant::value 的类外定义/ODR）、A50（rank）、A51（extent）、
// A52（declval）、A53（数组版 swap，载体由 move 模块公开聚合头提供）。
// 只使用公开聚合头：<cxx14/type_traits/type_traits.hpp> +
// <cxx14/move/move.hpp>（契约 A53 明确数组 swap 由 move 模块提供）。
//
// A52 注：declval 只声明不定义，只能在未求值上下文使用（sizeof / SFINAE），
// 本文件从不求值它；C++98 下 declval<T>() 返回 T&（公开头文档化的单一语义）。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

// A52：declval 在模板实参/SFINAE 中的真实使用——成员存在性探测。
template <typename T>
struct has_member_value
{
  template <typename U>
  static char test(char (*)[sizeof(cxx14::declval<U>().value)]);

  template <typename U>
  static char (&test(...))[2];

  enum { value = sizeof(test<T>(0)) == 1 };
};

} // namespace

// A52：C++98 单一语义探针。declval<int>() 是 int&（左值）→ 命中 int& 重载；
// 若返回右值（C++11 的 int&&）则只能命中 const int& 重载。全程 sizeof 未求值。
// 放在具名命名空间（外部链接）以免「内部链接函数未被调用」的可移植告警。
namespace tt_probe
{

struct one_byte
{
  char c;
};

struct two_bytes
{
  char c[2];
};

// 定义存在但从不被求值（只在 sizeof 中用）；返回类型尺寸用于观察重载选择。
one_byte declval_lvalue_probe(int&)
{
  one_byte result = {0};
  return result;
}

two_bytes declval_lvalue_probe(const int&)
{
  two_bytes result = {{0, 0}};
  return result;
}

} // namespace tt_probe

// CONTRACT: type_traits:A29
TEST(TypeTraitsConstant, IntegralConstantMembers)
{
  typedef cxx14::integral_constant<int, 5> five_type;

  ttfix::static_check<cxx14::is_same<five_type::value_type, int>::value>();
  ttfix::static_check<
      cxx14::is_same<five_type::type, cxx14::integral_constant<int, 5> >::value>();
  ttfix::static_check<cxx14::is_same<cxx14::true_type::value_type, bool>::value>();

  // 显式值初始化：C++98 的 `const T x;` 在「T 无用户提供默认构造」时被老
  // 编译器判为 ill-formed（CWG 253 前的口径；GCC 4.4 / Clang 3.4 报
  // uninitialized const）。`= T()` 是同一语义的可移植写法。
  const five_type five = five_type();
  const int converted = five;             // operator value_type()
  EXPECT_EQ(5, converted);
  EXPECT_EQ(5, five());                   // operator()()（C++14 可调用语义）
  EXPECT_EQ(5, five_type::value);         // 静态常量成员

  typedef cxx14::integral_constant<bool, true> yes_type;
  const yes_type yes = yes_type();
  const bool yes_value = yes;
  EXPECT_TRUE(yes_value);
  EXPECT_TRUE(yes());

  typedef cxx14::integral_constant<bool, false> no_type;
  const no_type no = no_type();
  const bool no_value = no;
  EXPECT_FALSE(no_value);
  EXPECT_FALSE(no());
}

// CONTRACT: type_traits:A30
TEST(TypeTraitsConstant, TrueFalseTypeAliases)
{
  ttfix::static_check<
      cxx14::is_same<cxx14::true_type,
                     cxx14::integral_constant<bool, true> >::value>();
  ttfix::static_check<
      cxx14::is_same<cxx14::false_type,
                     cxx14::integral_constant<bool, false> >::value>();
  ttfix::static_check<cxx14::true_type::value>();
  ttfix::static_check<!cxx14::false_type::value>();

  EXPECT_TRUE(cxx14::true_type::value);
  EXPECT_FALSE(cxx14::false_type::value);
  EXPECT_EQ(1, static_cast<int>(cxx14::true_type()));
  EXPECT_EQ(0, static_cast<int>(cxx14::false_type()));
}

// CONTRACT: type_traits:A31
TEST(TypeTraitsConstant, IntegralConstantValueHasExternalDefinition)
{
  // 编译期比较 + 运行期 odr-use 双保险。
  ttfix::static_check<cxx14::integral_constant<int, 7>::value == 7>();
  ttfix::static_check<cxx14::integral_constant<bool, true>::value>();

  // odr-use（取址/绑定引用）必须链接到 header 里的类外定义。
  const int* const address = &cxx14::integral_constant<int, 7>::value;
  const int& reference = cxx14::integral_constant<int, 7>::value;

  EXPECT_EQ(7, *address);
  EXPECT_EQ(7, reference);
  // 类外定义是唯一的：另一 TU 取同一实例的地址必须相等（ODR 回归面）。
  EXPECT_EQ(address, ttfix::integral_constant_odr_address_tu1());
}

// CONTRACT: type_traits:A50
TEST(TypeTraitsConstant, Rank)
{
  ttfix::static_check<cxx14::rank<int>::value == 0>();
  ttfix::static_check<cxx14::rank<int[3]>::value == 1>();
  ttfix::static_check<cxx14::rank<int[2][3]>::value == 2>();
  ttfix::static_check<cxx14::rank<int[][3]>::value == 2>();
  ttfix::static_check<cxx14::rank<int[2][3][4]>::value == 3>();
  ttfix::static_check<cxx14::rank<void>::value == 0>();
  ttfix::static_check<cxx14::rank<int*>::value == 0>();
  ttfix::static_check<
      cxx14::is_same<cxx14::rank<int[2]>::value_type, ::std::size_t>::value>();

  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::rank<int>::value));
  EXPECT_EQ(1u, static_cast<unsigned>(cxx14::rank<int[3]>::value));
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::rank<int[2][3]>::value));
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::rank<int[2][3][4]>::value));
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::rank<int[][3]>::value));
}

// CONTRACT: type_traits:A51
TEST(TypeTraitsConstant, Extent)
{
  ttfix::static_check<cxx14::extent<int>::value == 0>();
  ttfix::static_check<cxx14::extent<int[3]>::value == 3>();
  ttfix::static_check<cxx14::extent<int[3][4]>::value == 3>();
  ttfix::static_check<cxx14::extent<int[3][4], 1>::value == 4>();
  ttfix::static_check<cxx14::extent<int[3][4], 2>::value == 0>();
  ttfix::static_check<cxx14::extent<int[]>::value == 0>();
  // 无界数组的第 0 维未知（0），更高维仍可取（公开头文档化行为）。
  ttfix::static_check<cxx14::extent<int[][4]>::value == 0>();
  ttfix::static_check<cxx14::extent<int[][4], 1>::value == 4>();
  ttfix::static_check<cxx14::extent<const int[2]>::value == 2>();

  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::extent<int[3]>::value));
  EXPECT_EQ(4u, static_cast<unsigned>(cxx14::extent<int[3][4], 1>::value));
  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::extent<int[3][4], 2>::value));
  EXPECT_EQ(0u, static_cast<unsigned>(cxx14::extent<int[]>::value));
  EXPECT_EQ(4u, static_cast<unsigned>(cxx14::extent<int[][4], 1>::value));
}

// CONTRACT: type_traits:A52
TEST(TypeTraitsConstant, DeclvalUsableInUnevaluatedContext)
{
  // 未求值上下文：sizeof / 模板实参 / SFINAE，不产生运行期代码。
  ttfix::static_check<(sizeof(cxx14::declval<int>()) == sizeof(int))>();
  ttfix::static_check<(sizeof(cxx14::declval<double>()) == sizeof(double))>();
  ttfix::static_check<
      (sizeof(cxx14::declval<int*>()) == sizeof(int*))>();

  // 成员探测：对含 value 成员的类为真，对 int 无该成员为假（SFINAE）。
  ttfix::static_check<has_member_value<ttfix::NonEmpty>::value>();
  ttfix::static_check<!has_member_value<int>::value>();

  // C++98 单一语义：declval<int>() 是 int&（左值）。
  EXPECT_EQ(1u, static_cast<unsigned>(
                    sizeof(tt_probe::declval_lvalue_probe(cxx14::declval<int>()))));
  EXPECT_TRUE(static_cast<bool>(has_member_value<ttfix::NonEmpty>::value));
  EXPECT_FALSE(static_cast<bool>(has_member_value<int>::value));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int>()));
}

// CONTRACT: type_traits:A53
TEST(TypeTraitsConstant, ArraySwapSwapsElementwise)
{
  int left[3] = {1, 2, 3};
  int right[3] = {4, 5, 6};

  cxx14::swap(left, right);

  EXPECT_EQ(4, left[0]);
  EXPECT_EQ(5, left[1]);
  EXPECT_EQ(6, left[2]);
  EXPECT_EQ(1, right[0]);
  EXPECT_EQ(2, right[1]);
  EXPECT_EQ(3, right[2]);

  // 多维数组逐层递归到最内层元素。
  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int other[2][3] = {{7, 8, 9}, {10, 11, 12}};

  cxx14::swap(grid, other);

  EXPECT_EQ(7, grid[0][0]);
  EXPECT_EQ(9, grid[0][2]);
  EXPECT_EQ(12, grid[1][2]);
  EXPECT_EQ(1, other[0][0]);
  EXPECT_EQ(6, other[1][2]);
}
