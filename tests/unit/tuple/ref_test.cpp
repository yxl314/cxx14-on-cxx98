// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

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

  int (&moved_reference)[3] = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(&array[0], &moved_reference[0]);

  cxx14::tuple<int (&)[3]> moved(cxx14::move(value));
  int (&moved_reference2)[3] = cxx14::get<0>(moved);
  EXPECT_EQ(&array[0], &moved_reference2[0]);
  moved_reference2[2] = 30;
  EXPECT_EQ(30, array[2]);

  int matrix[2][3] = {{1, 2, 3}, {4, 5, 6}};
  cxx14::tuple<int (&)[2][3]> matrix_value(matrix);
  cxx14::tuple<int (&)[2][3]> matrix_moved(cxx14::move(matrix_value));
  int (&matrix_reference)[2][3] = cxx14::get<0>(matrix_moved);
  EXPECT_EQ(&matrix[0][0], &matrix_reference[0][0]);

  cxx14::tuple<int> tail(9);
  cxx14::tuple<int (&)[3], int> whole = cxx14::tuple_cat(value, tail);
  int (&cat_reference)[3] = cxx14::get<0>(whole);
  cat_reference[2] = 31;
  EXPECT_EQ(31, array[2]);
  EXPECT_EQ(9, cxx14::get<1>(whole));

  int (&by_type_reference)[3] = cxx14::get<int (&)[3]>(value);
  EXPECT_EQ(&array[0], &by_type_reference[0]);
}

TEST(TupleRef, FunctionReferenceElementBoundaries)
{
  cxx14::tuple<void (&)()> value(test_function);
  void (&reference)() = cxx14::get<0>(value);
  reference();
  EXPECT_EQ(&test_function, &reference);

  const cxx14::tuple<void (&)()> &const_value = value;
  void (&const_reference)() = cxx14::get<0>(const_value);
  EXPECT_EQ(&test_function, &const_reference);

  void (&moved_by_index)() = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(&test_function, &moved_by_index);

  cxx14::tuple<void (&)()> moved(cxx14::move(value));
  void (&moved_reference)() = cxx14::get<0>(moved);
  EXPECT_EQ(&test_function, &moved_reference);
  moved_reference();

  cxx14::tuple<int (&)()> int_value(test_int_function);
  int (&int_reference)() = cxx14::get<0>(int_value);
  EXPECT_EQ(7, int_reference());
  cxx14::tuple<int (&)()> int_moved(cxx14::move(int_value));
  EXPECT_EQ(7, cxx14::get<0>(int_moved)());
}

TEST(TupleRef, FunctionReferenceElementCompositeBoundaries)
{
  int array[2] = {4, 5};

  cxx14::tuple<void (&)(), int (&)[2], int> three(test_function, array, 1);
  cxx14::tuple<void (&)(), int (&)[2], int> three_moved(cxx14::move(three));
  EXPECT_EQ(&test_function, &cxx14::get<0>(three_moved));
  EXPECT_EQ(&array[0], &cxx14::get<1>(three_moved)[0]);
  EXPECT_EQ(1, cxx14::get<2>(three_moved));

  cxx14::tuple<void (&)(), int, int, int, int, int, int, int (&)()>
      eight(test_function, 1, 2, 3, 4, 5, 6, test_int_function);
  cxx14::tuple<void (&)(), int, int, int, int, int, int, int (&)()>
      eight_moved(cxx14::move(eight));
  EXPECT_EQ(&test_function, &cxx14::get<0>(eight_moved));
  EXPECT_EQ(7, cxx14::get<7>(eight_moved)());
  EXPECT_EQ(4, cxx14::get<4>(eight_moved));

  cxx14::tuple<void (&)(), long> source(test_function, 2L);
  cxx14::tuple<void (&)(), int> converted(cxx14::move(source));
  EXPECT_EQ(&test_function, &cxx14::get<0>(converted));
  EXPECT_EQ(2, cxx14::get<1>(converted));

  cxx14::pair<void (&)(), int> pair_value(test_function, 3);
  cxx14::tuple<void (&)(), int> from_pair(cxx14::move(pair_value));
  EXPECT_EQ(&test_function, &cxx14::get<0>(from_pair));
  EXPECT_EQ(3, cxx14::get<1>(from_pair));

  cxx14::pair<int (&)[2], int> pair_array(array, 4);
  cxx14::tuple<int (&)[2], int> from_array_pair(cxx14::move(pair_array));
  EXPECT_EQ(&array[0], &cxx14::get<0>(from_array_pair)[0]);
  EXPECT_EQ(4, cxx14::get<1>(from_array_pair));

  cxx14::tuple<void (&)()> function_tuple(test_function);
  cxx14::tuple<int> tail(5);
  cxx14::tuple<void (&)(), int> cat_result =
      cxx14::tuple_cat(function_tuple, tail);
  EXPECT_EQ(&test_function, &cxx14::get<0>(cat_result));
  EXPECT_EQ(5, cxx14::get<1>(cat_result));
}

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

TEST(TupleRef, RvalueObjectMemberCalls)
{
  EXPECT_TRUE(t1(1) == t1(1));
  EXPECT_TRUE(t1(1) < t1(2));

  EXPECT_EQ(1, cxx14::get<0>(t1(1)));
  EXPECT_EQ(2, cxx14::get<1>(t2(1, 2)));

  t2 other(7, 8);
  t2(1, 2).swap(other);
  t2(3, 4) = other;
  EXPECT_EQ(1, cxx14::get<0>(other));

  EXPECT_EQ(5, cxx14::get<0>(cxx14::make_tuple(5, 6)));
}

TEST(TupleRef, MemberFunctionRefQualifierAbsence)
{
  void (t2::*swap_pointer)(t2 &) = &t2::swap;
  t2 &(t2::*assign_pointer)(const t2 &) = &t2::operator=;

  EXPECT_TRUE(swap_pointer != 0);
  EXPECT_TRUE(assign_pointer != 0);

  t2 first(1, 2);
  t2 second(3, 4);
  (first.*swap_pointer)(second);
  EXPECT_EQ(3, cxx14::get<0>(first));
  (first.*assign_pointer)(second);
  EXPECT_EQ(1, cxx14::get<0>(first));
}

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
