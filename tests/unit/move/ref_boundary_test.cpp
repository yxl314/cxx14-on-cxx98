// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

int invoked_value = 0;

void function_zero_arg() { invoked_value = 1; }
void function_one_arg(int value) { invoked_value = value; }
long function_return_long() { return 7L; }

int one_dimensional[3] = { 1, 2, 3 };
const int const_array[3] = { 4, 5, 6 };

}

TEST(MoveRefBoundary, TagFunctionReferenceConstruction)
{
  cxx14::tag<void (&)()> zero_tag(function_zero_arg);
  void (&zero_reference)() = zero_tag.get();
  EXPECT_TRUE(&zero_reference == &function_zero_arg);
  zero_reference();
  EXPECT_EQ(1, invoked_value);

  cxx14::tag<void (&)(int)> one_tag(function_one_arg);
  one_tag.get()(42);
  EXPECT_EQ(42, invoked_value);

  cxx14::tag<long (&)()> return_tag(function_return_long);
  EXPECT_EQ(7L, return_tag.get()());

  const cxx14::tag<void (&)()> &const_view = zero_tag;
  const_view.get()();
  EXPECT_EQ(1, invoked_value);
}

TEST(MoveRefBoundary, TagFunctionTypeConstruction)
{
  cxx14::tag<void ()> zero_tag(function_zero_arg);
  zero_tag.get()();
  EXPECT_EQ(1, invoked_value);

  cxx14::tag<long ()> return_tag(function_return_long);
  EXPECT_EQ(7L, return_tag.get()());
}

TEST(MoveRefBoundary, TagArrayReferenceNormalization)
{
  int mutable_array[3] = { 1, 2, 3 };
  int (&mutable_reference)[3] = mutable_array;
  cxx14::tag<int (&)[3]> mutable_tag(mutable_reference);
  mutable_tag.get()[1] = 20;
  EXPECT_EQ(20, mutable_array[1]);
  EXPECT_TRUE(&mutable_tag.get()[0] == &mutable_array[0]);

  cxx14::tag<int[3]> array_type_tag(mutable_array);
  array_type_tag.get()[2] = 30;
  EXPECT_EQ(30, mutable_array[2]);

  const int (&const_reference)[3] = const_array;
  cxx14::tag<const int (&)[3]> const_tag(const_reference);
  const int (&read_only)[3] = const_tag.get();
  EXPECT_TRUE(&read_only[0] == &const_array[0]);
  EXPECT_EQ(6, read_only[2]);

  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<int (&)[3]> >::value));
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void (&)()> >::value));
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void ()> >::value));
}

TEST(MoveRefBoundary, PairFunctionReferenceTagGet)
{
  invoked_value = 0;
  cxx14::pair<void (&)(), int> owner(function_zero_arg, 11);
  void (&moved)() = cxx14::get<0>(cxx14::move(owner));
  moved();
  EXPECT_EQ(1, invoked_value);
  EXPECT_EQ(11, cxx14::get<1>(owner));

  cxx14::pair<void (&)(int), int> with_arg(function_one_arg, 12);
  void (&moved_with_arg)(int) = cxx14::get<0>(cxx14::move(with_arg));
  moved_with_arg(43);
  EXPECT_EQ(43, invoked_value);
}

TEST(MoveRefBoundary, PairArrayReferenceTagGet)
{
  int elements[3] = { 7, 8, 9 };
  int (&reference)[3] = elements;
  cxx14::pair<int (&)[3], int> owner(reference, 13);
  int (&moved)[3] = cxx14::get<0>(cxx14::move(owner));
  moved[1] = 80;
  EXPECT_EQ(80, elements[1]);
  EXPECT_EQ(13, cxx14::get<1>(owner));
}

TEST(MoveRefBoundary, MoveForwardArrayAndFunctionReferences)
{
  int (&moved_array)[3] = cxx14::move(one_dimensional);
  moved_array[0] = 10;
  EXPECT_EQ(10, one_dimensional[0]);

  const int (&forwarded_array)[3] = cxx14::fwd(const_array);
  EXPECT_TRUE(&forwarded_array[0] == &const_array[0]);

  void (&moved_function)() = cxx14::move(function_zero_arg);
  EXPECT_TRUE(&moved_function == &function_zero_arg);
  void (&forwarded_function)() = cxx14::forward(function_zero_arg);
  EXPECT_TRUE(&forwarded_function == &function_zero_arg);

  const int (&noexcept_array)[3] = cxx14::move_if_noexcept(const_array);
  EXPECT_TRUE(&noexcept_array[0] == &const_array[0]);
  void (&noexcept_function)() = cxx14::move_if_noexcept(function_zero_arg);
  EXPECT_TRUE(&noexcept_function == &function_zero_arg);
}

TEST(MoveRefBoundary, RvalueCarrierSemanticsUnchanged)
{
  int source_value = 21;
  cxx14::rvalue<int> carrier(source_value);
  EXPECT_FALSE(carrier.empty());
  EXPECT_EQ(21, carrier.get());

  cxx14::rvalue<int> transferred(carrier);
  EXPECT_TRUE(carrier.empty());
  EXPECT_FALSE(transferred.empty());

  cxx14::tag<int> tag_view = cxx14::move(transferred);
  EXPECT_EQ(21, tag_view.get());

  int target(tag_view.get());
  EXPECT_EQ(21, target);
}

TEST(MoveRefBoundary, SwapArrayLvalueBoundary)
{
  int left[2] = { 1, 2 };
  int right[2] = { 3, 4 };
  cxx14::swap(left, right);
  EXPECT_EQ(3, left[0]);
  EXPECT_EQ(1, right[0]);

  int matrix_left[2][2] = { { 1, 2 }, { 3, 4 } };
  int matrix_right[2][2] = { { 5, 6 }, { 7, 8 } };
  cxx14::swap(matrix_left, matrix_right);
  EXPECT_EQ(5, matrix_left[0][0]);
  EXPECT_EQ(1, matrix_right[0][0]);

  cxx14::swap(left, left);
  EXPECT_EQ(3, left[0]);
}
