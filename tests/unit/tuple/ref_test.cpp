// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：1.1.2 属性族「ref 限定 / 左右值调用」的引用元素边界。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * 数组引用元素 `tuple<T(&)[N]>`：逐元素构造、get（左值/const/tag 右值载体）、
//     tag 移动构造、tuple_cat 保留元素类型并可写穿 referent、按类型 get；
//   * 函数引用元素 `tuple<T(&)()>`（**1.1.2 P0 回归**）：C++14 std 合法形态；
//     1.1.1 基线在 tag 移动构造（以及 pair→tuple / 转换 tag 构造）上因
//     `tag<T>` 对函数类型「函数→指针 vs 引用绑定」二义而硬错；修复后
//     构造/get/tag 右值载体/移动构造/转换构造/pair 互操作全部可用；
//   * 多维数组引用、返回 int 的函数引用、混合元数（1/2/3/8 元）；
//   * 引用元素 tag 移动构造的 referent 恒等（不复制、不搬移）；
//   * 右值（临时量）tuple 的成员调用（swap/赋值/比较）与 C++14 一致
//     （成员无 ref 限定）；
//   * 成员函数无 `&`/`&&` ref 限定的精确签名（成员指针）；
//   * 左值路径回归。
//
// 右值引用语法（`T&&`）在 C++98 不可拼写，按契约 K1-K3 用 tag 载体表达；
// 对照见 docs/验证/1.1.2/tuple.md。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

void test_function()
{
}

int test_int_function()
{
  return 7;
}

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, int> t2;

} // namespace

// 数组引用元素：构造/get/const get/tag 右值载体/tag 移动构造/tuple_cat/按类型 get。
TEST(TupleRef, ArrayReferenceElementBoundaries)
{
  int array[3] = {1, 2, 3};

  cxx14::tuple<int (&)[3]> value(array);
  int (&reference)[3] = cxx14::get<0>(value);
  EXPECT_EQ(&array[0], &reference[0]);
  EXPECT_EQ(1, reference[0]);
  reference[1] = 20;
  EXPECT_EQ(20, array[1]);

  const cxx14::tuple<int (&)[3]> &const_value = value;
  int (&const_reference)[3] = cxx14::get<0>(const_value);
  EXPECT_EQ(&array[0], &const_reference[0]);

  // tag 右值载体：返回 referent 左值（调用点再 move 消费）。
  int (&moved_reference)[3] = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(&array[0], &moved_reference[0]);

  // tag 移动构造：引用元素绑定同一数组，不复制数组。
  cxx14::tuple<int (&)[3]> moved(cxx14::move(value));
  int (&moved_reference2)[3] = cxx14::get<0>(moved);
  EXPECT_EQ(&array[0], &moved_reference2[0]);
  moved_reference2[2] = 30;
  EXPECT_EQ(30, array[2]);

  // 多维数组引用。
  int matrix[2][3] = {{1, 2, 3}, {4, 5, 6}};
  cxx14::tuple<int (&)[2][3]> matrix_value(matrix);
  cxx14::tuple<int (&)[2][3]> matrix_moved(cxx14::move(matrix_value));
  int (&matrix_reference)[2][3] = cxx14::get<0>(matrix_moved);
  EXPECT_EQ(&matrix[0][0], &matrix_reference[0][0]);

  // tuple_cat 保留数组引用元素类型（写结果即写源）。
  cxx14::tuple<int> tail(9);
  cxx14::tuple<int (&)[3], int> whole = cxx14::tuple_cat(value, tail);
  int (&cat_reference)[3] = cxx14::get<0>(whole);
  cat_reference[2] = 31;
  EXPECT_EQ(31, array[2]);
  EXPECT_EQ(9, cxx14::get<1>(whole));

  // 按类型 get 引用元素。
  int (&by_type_reference)[3] = cxx14::get<int (&)[3]>(value);
  EXPECT_EQ(&array[0], &by_type_reference[0]);
}

// 函数引用元素（1.1.2 P0 回归）：构造/get/const get/tag 右值载体/tag 移动构造。
TEST(TupleRef, FunctionReferenceElementBoundaries)
{
  cxx14::tuple<void (&)()> value(test_function);
  void (&reference)() = cxx14::get<0>(value);
  reference();
  EXPECT_EQ(&test_function, &reference);

  const cxx14::tuple<void (&)()> &const_value = value;
  void (&const_reference)() = cxx14::get<0>(const_value);
  EXPECT_EQ(&test_function, &const_reference);

  // tag 右值载体（右值 tuple 按 index 取元素：C++14 get(tuple&&) 的 C++98 载体）。
  void (&moved_by_index)() = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(&test_function, &moved_by_index);

  // tag 移动构造：函数引用元素绑定原函数，不构造 tag（修复前此处二义硬错）。
  cxx14::tuple<void (&)()> moved(cxx14::move(value));
  void (&moved_reference)() = cxx14::get<0>(moved);
  EXPECT_EQ(&test_function, &moved_reference);
  moved_reference();

  // 返回 int 的函数引用。
  cxx14::tuple<int (&)()> int_value(test_int_function);
  int (&int_reference)() = cxx14::get<0>(int_value);
  EXPECT_EQ(7, int_reference());
  cxx14::tuple<int (&)()> int_moved(cxx14::move(int_value));
  EXPECT_EQ(7, cxx14::get<0>(int_moved)());
}

// 函数引用元素 + 多元素/高元数/转换 tag 构造/pair 互操作（同一 P0 面）。
TEST(TupleRef, FunctionReferenceElementCompositeBoundaries)
{
  int array[2] = {4, 5};

  // 混合 3 元：函数引用 + 数组引用 + 值元素。
  cxx14::tuple<void (&)(), int (&)[2], int> three(test_function, array, 1);
  cxx14::tuple<void (&)(), int (&)[2], int> three_moved(cxx14::move(three));
  EXPECT_EQ(&test_function, &cxx14::get<0>(three_moved));
  EXPECT_EQ(&array[0], &cxx14::get<1>(three_moved)[0]);
  EXPECT_EQ(1, cxx14::get<2>(three_moved));

  // 8 元（函数引用在首尾）。
  cxx14::tuple<void (&)(), int, int, int, int, int, int, int (&)()>
      eight(test_function, 1, 2, 3, 4, 5, 6, test_int_function);
  cxx14::tuple<void (&)(), int, int, int, int, int, int, int (&)()>
      eight_moved(cxx14::move(eight));
  EXPECT_EQ(&test_function, &cxx14::get<0>(eight_moved));
  EXPECT_EQ(7, cxx14::get<7>(eight_moved)());
  EXPECT_EQ(4, cxx14::get<4>(eight_moved));

  // 转换 tag 构造：源 tuple 元素类型可转换到目标（函数引用保持不变）。
  cxx14::tuple<void (&)(), long> source(test_function, 2L);
  cxx14::tuple<void (&)(), int> converted(cxx14::move(source));
  EXPECT_EQ(&test_function, &cxx14::get<0>(converted));
  EXPECT_EQ(2, cxx14::get<1>(converted));

  // pair 互操作：pair 函数引用元素经 tag 载体转 tuple（修复前按值转发导致
  // 函数引用退化为函数指针而硬错）。
  cxx14::pair<void (&)(), int> pair_value(test_function, 3);
  cxx14::tuple<void (&)(), int> from_pair(cxx14::move(pair_value));
  EXPECT_EQ(&test_function, &cxx14::get<0>(from_pair));
  EXPECT_EQ(3, cxx14::get<1>(from_pair));

  cxx14::pair<int (&)[2], int> pair_array(array, 4);
  cxx14::tuple<int (&)[2], int> from_array_pair(cxx14::move(pair_array));
  EXPECT_EQ(&array[0], &cxx14::get<0>(from_array_pair)[0]);
  EXPECT_EQ(4, cxx14::get<1>(from_array_pair));

  // tuple_cat 保留函数引用元素类型。
  cxx14::tuple<void (&)()> function_tuple(test_function);
  cxx14::tuple<int> tail(5);
  cxx14::tuple<void (&)(), int> cat_result =
      cxx14::tuple_cat(function_tuple, tail);
  EXPECT_EQ(&test_function, &cxx14::get<0>(cat_result));
  EXPECT_EQ(5, cxx14::get<1>(cat_result));
}

// 引用元素 tag 移动构造的 referent 恒等：int& / const int& / volatile int&。
TEST(TupleRef, ReferenceElementTagMoveIdentity)
{
  int x = 1;
  cxx14::tuple<int &> value(x);
  cxx14::tuple<int &> moved(cxx14::move(value));
  int &reference = cxx14::get<0>(moved);
  EXPECT_EQ(&x, &reference);
  reference = 11;
  EXPECT_EQ(11, x);

  const int constant = 2;
  cxx14::tuple<const int &> const_value(constant);
  cxx14::tuple<const int &> const_moved(cxx14::move(const_value));
  const int &const_reference = cxx14::get<0>(const_moved);
  EXPECT_EQ(&constant, &const_reference);

  volatile int volatile_value = 3;
  cxx14::tuple<volatile int &> volatile_tuple(volatile_value);
  cxx14::tuple<volatile int &> volatile_moved(cxx14::move(volatile_tuple));
  volatile int &volatile_reference = cxx14::get<0>(volatile_moved);
  EXPECT_TRUE(&volatile_value == &volatile_reference);
}

// 右值（临时量）tuple 的成员调用：C++14 成员无 ref 限定，临时量可调用。
TEST(TupleRef, RvalueObjectMemberCalls)
{
  // 比较：右值操作数。
  EXPECT_TRUE(t1(1) == t1(1));
  EXPECT_TRUE(t1(1) < t1(2));

  // get：右值 tuple 直接取元素（const 左值重载绑定临时量）。
  EXPECT_EQ(1, cxx14::get<0>(t1(1)));
  EXPECT_EQ(2, cxx14::get<1>(t2(1, 2)));

  // 成员 swap / 赋值在临时量上可调用（非 ref 限定成员）。
  t2 other(7, 8);
  t2(1, 2).swap(other);
  t2(3, 4) = other;
  EXPECT_EQ(1, cxx14::get<0>(other));

  // make_tuple 临时量结果直接 get。
  EXPECT_EQ(5, cxx14::get<0>(cxx14::make_tuple(5, 6)));
}

// 成员函数无 ref 限定的精确签名（成员指针）。
TEST(TupleRef, MemberFunctionRefQualifierAbsence)
{
  void (t2::*swap_pointer)(t2 &) = &t2::swap;
  t2 &(t2::*assign_pointer)(const t2 &) = &t2::operator=;

  EXPECT_TRUE(swap_pointer != 0);
  EXPECT_TRUE(assign_pointer != 0);

  // 通过成员指针调用（验证签名可用）。
  t2 first(1, 2);
  t2 second(3, 4);
  (first.*swap_pointer)(second);
  EXPECT_EQ(3, cxx14::get<0>(first));
  (first.*assign_pointer)(second);
  EXPECT_EQ(1, cxx14::get<0>(first));
}

// 左值路径回归：普通左值 tuple 的 get/赋值/swap/tie/tuple_cat 不被引用元素
// 载体改动影响。
TEST(TupleRef, LeftValueRegression)
{
  t2 value(1, 2);
  cxx14::get<0>(value) = 10;
  EXPECT_EQ(10, cxx14::get<0>(value));

  t2 copy(0, 0);
  copy = value;
  EXPECT_EQ(10, cxx14::get<0>(copy));

  t2 other(3, 4);
  copy.swap(other);
  EXPECT_EQ(3, cxx14::get<0>(copy));
  EXPECT_EQ(10, cxx14::get<0>(other));

  int first = 0;
  int second = 0;
  cxx14::tie(first, second) = value;
  EXPECT_EQ(10, first);
  EXPECT_EQ(2, second);

  t1 tail(9);
  cxx14::tuple<int, int, int> combined = cxx14::tuple_cat(value, tail);
  EXPECT_EQ(10, cxx14::get<0>(combined));
  EXPECT_EQ(9, cxx14::get<2>(combined));
}

// 函数左值经 make_tuple decay 成函数指针元素；函数引用元素 tuple 可比较；
// 值引用元素 tuple 可 swap（C++14 同语义）。
TEST(TupleRef, FunctionPointerDecayAndComparison)
{
  cxx14::tuple<void (*)()> made = cxx14::make_tuple(test_function);
  cxx14::get<0>(made)();
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, cxx14::tuple<void (*)()> >::type,
      void (*)()>::value));

  cxx14::tuple<void (&)()> first(test_function);
  cxx14::tuple<void (&)()> second(test_function);
  EXPECT_TRUE(first == second);

  int x = 1;
  int y = 2;
  cxx14::tuple<int &, int &> references(x, y);
  cxx14::tuple<int &, int &> other_references(x, y);
  references.swap(other_references);
  EXPECT_EQ(1, x);
  EXPECT_EQ(2, y);
}
