// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <iterator>
#include <list>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{
typedef ::std::bidirectional_iterator_tag host_bidirectional_category;
}

TEST(ReverseIterator, TypedefsAndConstruction)
{
  int values[3] = {10, 20, 30};

  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::reference, int&>::value));

  reverse_type default_constructed;
  EXPECT_TRUE(default_constructed.base() == 0);

  reverse_type from_pointer(values + 3);
  EXPECT_TRUE(from_pointer.base() == values + 3);
  EXPECT_EQ(30, *from_pointer);

  reverse_type copy_constructed(from_pointer);
  EXPECT_TRUE(copy_constructed.base() == values + 3);
  EXPECT_EQ(30, *copy_constructed);

  cxx14::reverse_iterator<const int*> const_reverse(from_pointer);
  EXPECT_TRUE(const_reverse.base() == values + 3);
  EXPECT_EQ(30, *const_reverse);

  std::list<int> list_values;
  list_values.push_back(1);
  list_values.push_back(2);
  list_values.push_back(3);
  typedef cxx14::reverse_iterator<std::list<int>::iterator> list_reverse_type;
  EXPECT_TRUE((cxx14::is_same<list_reverse_type::iterator_category,
                              host_bidirectional_category>::value));
  EXPECT_TRUE((cxx14::is_same<list_reverse_type::value_type, int>::value));
  list_reverse_type list_reverse(list_values.end());
  EXPECT_EQ(3, *list_reverse);
  ++list_reverse;
  EXPECT_EQ(2, *list_reverse);
}

TEST(ReverseIterator, DereferenceAndArithmetic)
{
  int values[6] = {0, 1, 2, 3, 4, 5};
  typedef cxx14::reverse_iterator<int*> reverse_type;

  reverse_type r(values + 3);
  EXPECT_EQ(*(values + 2), *r);
  EXPECT_EQ(values + 2, &*r);
  *r = 42;
  EXPECT_EQ(42, values[2]);

  EXPECT_EQ(values[2], r[0]);
  EXPECT_EQ(values[1], r[1]);
  EXPECT_EQ(values[0], r[2]);
  EXPECT_EQ(values[3], r[-1]);

  reverse_type step(values + 3);
  EXPECT_TRUE((++step).base() == values + 2);
  EXPECT_EQ(values[1], *step);
  reverse_type post_increment = step++;
  EXPECT_TRUE(post_increment.base() == values + 2);
  EXPECT_TRUE(step.base() == values + 1);
  reverse_type post_decrement = step--;
  EXPECT_TRUE(post_decrement.base() == values + 1);
  EXPECT_TRUE(step.base() == values + 2);
  EXPECT_TRUE((--step).base() == values + 3);

  EXPECT_TRUE((r + 2).base() == values + 1);
  EXPECT_TRUE((r - 2).base() == values + 5);
  reverse_type compound(values + 3);
  compound += 2;
  EXPECT_TRUE(compound.base() == values + 1);
  compound -= 3;
  EXPECT_TRUE(compound.base() == values + 4);

  reverse_type low(values + 1);
  reverse_type high(values + 4);
  EXPECT_EQ(high.base(), (high + 0).base());
  reverse_type low_copy(values + 1);
  EXPECT_TRUE(low == low_copy);
  EXPECT_FALSE(low == high);
  EXPECT_TRUE(low != high);
  EXPECT_TRUE(high < low);
  EXPECT_TRUE(low > high);
  EXPECT_TRUE(high <= low);
  EXPECT_TRUE(low >= high);
  EXPECT_TRUE(low <= low_copy);
  EXPECT_TRUE(low >= low_copy);
  EXPECT_EQ(high.base() - low.base(), low - high);

  cxx14::reverse_iterator<const int*> const_low(values + 1);
  EXPECT_TRUE(const_low == low);
  EXPECT_FALSE(const_low == high);
  EXPECT_TRUE(const_low != high);
  EXPECT_TRUE(high < const_low);
  EXPECT_TRUE(const_low > high);
  EXPECT_TRUE(const_low <= low);
  EXPECT_TRUE(const_low >= low);
  EXPECT_EQ(high.base() - low.base(), const_low - high);

  EXPECT_TRUE(((1 + low)).base() == low.base() - 1);
  EXPECT_TRUE((0 + low).base() == low.base());

  reverse_type made = cxx14::make_reverse_iterator(values + 3);
  EXPECT_TRUE(made.base() == values + 3);
  EXPECT_EQ(*r, *made);

  std::list<int> list_values;
  list_values.push_back(1);
  list_values.push_back(2);
  list_values.push_back(3);
  cxx14::reverse_iterator<std::list<int>::iterator> list_first(list_values.end());
  cxx14::reverse_iterator<std::list<int>::iterator> list_last(list_values.begin());
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (; list_first != list_last; ++list_first)
    collected[index++] = *list_first;
  EXPECT_EQ(3, index);
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);
}

TEST(ReverseIterator, OperatorArrowUsesAddressof)
{
  int values[3] = {10, 20, 30};
  cxx14::reverse_iterator<int*> plain(values + 3);
  EXPECT_TRUE(plain.operator->() == values + 2);
  EXPECT_EQ(30, *(plain.operator->()));

  iterator_test_support::address_hijack_proxy proxy_values[3];
  proxy_values[0].value = 11;
  proxy_values[1].value = 21;
  proxy_values[2].value = 31;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_proxy*> proxy_it(
    proxy_values + 3);
  ASSERT_TRUE(proxy_it.operator->() != 0);
  EXPECT_TRUE(proxy_it.operator->() == proxy_values + 2);
  EXPECT_EQ(31, proxy_it->value);
  EXPECT_EQ(21, (proxy_it + 1)->value);

  iterator_test_support::address_hijack_null null_values[3];
  null_values[0].value = 12;
  null_values[1].value = 22;
  null_values[2].value = 32;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_null*> null_it(
    null_values + 3);
  ASSERT_TRUE(null_it.operator->() != 0);
  EXPECT_TRUE(null_it.operator->() == null_values + 2);
  EXPECT_EQ(32, null_it->value);

  iterator_test_support::address_hijack_const_only const_values[3];
  const_values[0].value = 13;
  const_values[1].value = 23;
  const_values[2].value = 33;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_const_only*>
    const_it(const_values + 3);
  ASSERT_TRUE(const_it.operator->() != 0);
  EXPECT_TRUE(const_it.operator->() == const_values + 2);
  EXPECT_EQ(33, const_it->value);
}
