// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{

typedef int ref_boundary_row[3];

void ref_boundary_function() {}

class function_reference_iterator
{
public:
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef void value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef void (*pointer)();
  typedef void (&reference)();

  function_reference_iterator() {}

  reference operator*() const { return ref_boundary_function; }
  pointer operator->() const { return &ref_boundary_function; }

  function_reference_iterator &operator++() { return *this; }
  function_reference_iterator operator++(int) { return *this; }
  function_reference_iterator &operator--() { return *this; }
  function_reference_iterator operator--(int) { return *this; }
  bool operator==(const function_reference_iterator &) const { return true; }
  bool operator!=(const function_reference_iterator &) const { return false; }
};

}

TEST(RefBoundary, MoveIteratorArrayReference)
{
  ref_boundary_row rows[2] = {{1, 2, 3}, {4, 5, 6}};

  typedef cxx14::move_iterator<ref_boundary_row *> move_row;
  EXPECT_TRUE((cxx14::is_same<move_row::reference, ref_boundary_row &>::value));

  move_row first(rows);
  ref_boundary_row &row0 = *first;
  EXPECT_TRUE(&row0 == rows);
  EXPECT_EQ(1, row0[0]);
  EXPECT_EQ(3, row0[2]);

  (*first)[1] = 20;
  EXPECT_EQ(20, rows[0][1]);

  ref_boundary_row &row1 = first[1];
  EXPECT_TRUE(&row1 == rows + 1);
  EXPECT_EQ(6, row1[2]);

  EXPECT_TRUE(first.base() == rows);
  EXPECT_TRUE(first.operator->() == rows);
}

TEST(RefBoundary, MoveIteratorCvArrayReference)
{
  ref_boundary_row rows[2] = {{1, 2, 3}, {4, 5, 6}};

  const ref_boundary_row *const_rows = rows;
  typedef cxx14::move_iterator<const ref_boundary_row *> const_move_row;
  EXPECT_TRUE(
    (cxx14::is_same<const_move_row::reference,
                    const ref_boundary_row &>::value));
  const_move_row cfirst(const_rows);
  const ref_boundary_row &const_row0 = *cfirst;
  EXPECT_TRUE(&const_row0 == const_rows);
  EXPECT_EQ(1, const_row0[0]);
  const ref_boundary_row &const_row1 = cfirst[1];
  EXPECT_TRUE(&const_row1 == const_rows + 1);

  volatile ref_boundary_row volatile_row;
  volatile_row[0] = 7;
  typedef cxx14::move_iterator<volatile ref_boundary_row *> volatile_move_row;
  EXPECT_TRUE(
    (cxx14::is_same<volatile_move_row::reference,
                    volatile ref_boundary_row &>::value));
  volatile_move_row vfirst(&volatile_row);
  volatile ref_boundary_row &volatile_ref = *vfirst;
  EXPECT_TRUE(&volatile_ref == &volatile_row);
}

TEST(RefBoundary, MoveIteratorFunctionReference)
{
  typedef cxx14::move_iterator<function_reference_iterator> move_function;
  EXPECT_TRUE((cxx14::is_same<move_function::reference,
                              void (&)()>::value));

  move_function first;
  void (&function_ref)() = *first;
  EXPECT_TRUE(&function_ref == &ref_boundary_function);

  function_ref();
  EXPECT_TRUE((*first, true));
}

TEST(RefBoundary, ReverseIteratorOverArrayAndMoveIterator)
{
  ref_boundary_row rows[4] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {9, 10, 11}};

  cxx14::reverse_iterator<ref_boundary_row *> reverse(rows + 4);
  ref_boundary_row &last_row = *reverse;
  EXPECT_TRUE(&last_row == rows + 3);
  EXPECT_EQ(9, last_row[0]);
  EXPECT_TRUE(reverse.operator->() == rows + 3);
  ref_boundary_row &previous_row = reverse[1];
  EXPECT_TRUE(&previous_row == rows + 2);

  typedef cxx14::reverse_iterator<cxx14::move_iterator<ref_boundary_row *> >
    composed_reverse;
  EXPECT_TRUE((cxx14::is_same<composed_reverse::reference,
                              ref_boundary_row &>::value));
  composed_reverse reverse_move(cxx14::move_iterator<ref_boundary_row *>(rows + 4));
  ref_boundary_row &composed_last = *reverse_move;
  EXPECT_TRUE(&composed_last == rows + 3);
  EXPECT_EQ(9, composed_last[0]);
  EXPECT_TRUE(reverse_move.operator->() == rows + 3);
}

TEST(RefBoundary, DereferenceValueCategoryBoundary)
{
  int values[4] = {1, 2, 3, 4};

  int *pointer = values;
  int &plain_lvalue = *pointer;
  EXPECT_EQ(1, plain_lvalue);

  cxx14::reverse_iterator<int *> reverse(values + 4);
  int &reverse_lvalue = *reverse;
  EXPECT_EQ(4, reverse_lvalue);
  int &reverse_subscript_lvalue = reverse[1];
  EXPECT_EQ(3, reverse_subscript_lvalue);

  cxx14::move_iterator<int *> move_first(values);
  int moved_value = *move_first;
  const int &moved_const_ref = *move_first;
  EXPECT_EQ(1, moved_value);
  EXPECT_EQ(1, moved_const_ref);
  int moved_subscript = move_first[2];
  EXPECT_EQ(3, moved_subscript);

  int proxy_values[2] = {10, 20};
  iterator_test_support::proxy_iterator proxy_first(proxy_values);
  cxx14::move_iterator<iterator_test_support::proxy_iterator> proxy_move(
    proxy_first);
  *proxy_move = 11;
  EXPECT_EQ(11, proxy_values[0]);
  iterator_test_support::proxy_reference proxy_copy = *proxy_move;
  EXPECT_EQ(11, proxy_copy.get());

  iterator_test_support::proxy_iterator proxy_last(proxy_values + 2);
  cxx14::reverse_iterator<iterator_test_support::proxy_iterator> proxy_reverse(
    proxy_last);
  *proxy_reverse = 21;
  EXPECT_EQ(21, proxy_values[1]);
}

TEST(RefBoundary, RefQualifiedMemberBoundary)
{
  int values[4] = {1, 2, 3, 4};

  EXPECT_TRUE(cxx14::reverse_iterator<int *>(values + 4).base() == values + 4);
  EXPECT_EQ(4, *cxx14::reverse_iterator<int *>(values + 4));
  EXPECT_TRUE(cxx14::move_iterator<int *>(values).base() == values);
  EXPECT_EQ(1, *cxx14::move_iterator<int *>(values));
  EXPECT_TRUE(cxx14::move_iterator<int *>(values).operator->() == values);

  std::vector<int> container;
  *cxx14::back_inserter(container) = 5;
  EXPECT_EQ(static_cast<cxx14::size_t>(1), container.size());
  EXPECT_EQ(5, container[0]);

  std::ostringstream output;
  EXPECT_FALSE(cxx14::ostreambuf_iterator<char>(output).failed());

  std::istringstream input("7");
  const char stream_char = *cxx14::istreambuf_iterator<char>(input);
  EXPECT_EQ('7', stream_char);
}
