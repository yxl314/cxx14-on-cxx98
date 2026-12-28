// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <string>
#include <valarray>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

TEST(RangeAccess, ContainerBeginEnd)
{
  std::vector<int> values(3);
  values[0] = 10;
  values[1] = 20;
  values[2] = 30;

  std::vector<int>::iterator first = cxx14::begin(values);
  std::vector<int>::iterator last = cxx14::end(values);
  EXPECT_TRUE(first == values.begin());
  EXPECT_TRUE(last == values.end());
  EXPECT_EQ(3, cxx14::distance(first, last));
  *first = 11;
  EXPECT_EQ(11, values[0]);

  const std::vector<int>& const_values = values;
  std::vector<int>::const_iterator const_first = cxx14::begin(const_values);
  std::vector<int>::const_iterator const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == const_values.begin());
  EXPECT_TRUE(const_last == const_values.end());
  EXPECT_EQ(11, *const_first);

  std::vector<int>::const_iterator cfirst = cxx14::cbegin(values);
  std::vector<int>::const_iterator clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == values.begin());
  EXPECT_TRUE(clast == values.end());
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  std::string text("ab");
  EXPECT_EQ('a', *cxx14::begin(text));
  *cxx14::begin(text) = 'z';
  EXPECT_EQ("zb", text);
  EXPECT_EQ(2, cxx14::distance(cxx14::begin(text), cxx14::end(text)));
}

TEST(RangeAccess, Arrays)
{
  int values[3] = {1, 2, 3};

  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values);
  EXPECT_TRUE(last == values + 3);
  EXPECT_EQ(3, last - first);
  EXPECT_EQ(1, *first);
  *first = 9;
  EXPECT_EQ(9, values[0]);

  const int const_values[3] = {4, 5, 6};
  const int* const_first = cxx14::begin(const_values);
  const int* const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == const_values);
  EXPECT_TRUE(const_last == const_values + 3);
  EXPECT_EQ(3, const_last - const_first);

  const int* cfirst = cxx14::cbegin(values);
  const int* clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == values);
  EXPECT_TRUE(clast == values + 3);
  EXPECT_EQ(9, *cfirst);

  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int (*row_first)[3] = cxx14::begin(grid);
  int (*row_last)[3] = cxx14::end(grid);
  EXPECT_TRUE(row_first == &grid[0]);
  EXPECT_TRUE(row_last == &grid[0] + 2);
  EXPECT_EQ(2, row_last - row_first);
  EXPECT_EQ(4, row_first[1][0]);
  EXPECT_EQ(2, cxx14::distance(row_first, row_last));

  int* cell_first = cxx14::begin(grid[1]);
  int* cell_last = cxx14::end(grid[1]);
  EXPECT_EQ(3, cell_last - cell_first);
  EXPECT_EQ(6, *(cell_last - 1));
}

TEST(RangeAccess, ReverseAccess)
{
  std::vector<int> values(3);
  values[0] = 1;
  values[1] = 2;
  values[2] = 3;

  std::vector<int>::reverse_iterator rfirst = cxx14::rbegin(values);
  std::vector<int>::reverse_iterator rlast = cxx14::rend(values);
  EXPECT_TRUE(rfirst == values.rbegin());
  EXPECT_TRUE(rlast == values.rend());
  EXPECT_EQ(3, *rfirst);
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (std::vector<int>::reverse_iterator it = rfirst; it != rlast; ++it)
    collected[index++] = *it;
  EXPECT_EQ(3, index);
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);

  const std::vector<int>& const_values = values;
  std::vector<int>::const_reverse_iterator const_rfirst =
    cxx14::rbegin(const_values);
  std::vector<int>::const_reverse_iterator const_rlast =
    cxx14::rend(const_values);
  EXPECT_TRUE(const_rfirst == const_values.rbegin());
  EXPECT_TRUE(const_rlast == const_values.rend());
  EXPECT_EQ(3, *const_rfirst);

  int array[3] = {7, 8, 9};
  cxx14::reverse_iterator<int*> array_first = cxx14::rbegin(array);
  cxx14::reverse_iterator<int*> array_last = cxx14::rend(array);
  EXPECT_TRUE(array_first.base() == array + 3);
  EXPECT_TRUE(array_last.base() == array);
  EXPECT_EQ(9, *array_first);
  ++array_first;
  EXPECT_EQ(8, *array_first);
}

TEST(RangeAccess, ConstReverseAccess)
{
  std::vector<int> values(2);
  values[0] = 5;
  values[1] = 6;

  std::vector<int>::const_reverse_iterator crfirst = cxx14::crbegin(values);
  std::vector<int>::const_reverse_iterator crlast = cxx14::crend(values);
  EXPECT_TRUE(crfirst == values.rbegin());
  EXPECT_TRUE(crlast == values.rend());
  EXPECT_EQ(6, *crfirst);

  int array[3] = {1, 2, 3};
  cxx14::reverse_iterator<const int*> array_first = cxx14::crbegin(array);
  cxx14::reverse_iterator<const int*> array_last = cxx14::crend(array);
  EXPECT_TRUE(array_first.base() == array + 3);
  EXPECT_TRUE(array_last.base() == array);
  EXPECT_EQ(3, *array_first);
  ++array_first;
  EXPECT_EQ(2, *array_first);
}

TEST(RangeAccess, ValarrayInterop)
{
  std::valarray<int> values(3);
  values[0] = 10;
  values[1] = 20;
  values[2] = 30;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == &values[0]);
  EXPECT_EQ(3, last - first);
  EXPECT_EQ(10, *first);
  *first = 11;
  EXPECT_EQ(11, values[0]);

  const std::valarray<int>& const_values = values;
  const int* const_first = cxx14::begin(const_values);
  const int* const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == &values[0]);
  EXPECT_EQ(3, const_last - const_first);
  EXPECT_EQ(11, *const_first);

  const int* cfirst = cxx14::cbegin(values);
  const int* clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == &values[0]);
  EXPECT_TRUE(clast == &values[0] + 3);
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  std::valarray<int> single(1);
  EXPECT_EQ(1, cxx14::end(single) - cxx14::begin(single));
  EXPECT_EQ(0, single[0]);
  single[0] = 99;
  EXPECT_EQ(99, *cxx14::begin(single));

  std::valarray<iterator_test_support::address_hijack_null> trapped(2);
  trapped[0].value = 3;
  trapped[1].value = 4;
  iterator_test_support::address_hijack_null* trapped_first =
    cxx14::begin(trapped);
  iterator_test_support::address_hijack_null* trapped_last =
    cxx14::end(trapped);
  ASSERT_TRUE(trapped_first != 0);
  EXPECT_EQ(3, trapped_first->value);
  EXPECT_TRUE(trapped_last == trapped_first + 2);
  EXPECT_EQ(2, trapped_last - trapped_first);

  const std::valarray<iterator_test_support::address_hijack_null>& const_trapped =
    trapped;
  const iterator_test_support::address_hijack_null* const_trapped_first =
    cxx14::begin(const_trapped);
  ASSERT_TRUE(const_trapped_first != 0);
  EXPECT_EQ(3, const_trapped_first->value);
  const iterator_test_support::address_hijack_null* const_trapped_last =
    cxx14::end(const_trapped);
  EXPECT_TRUE(const_trapped_last == const_trapped_first + 2);
}

namespace
{

struct member_only_range
{
  int data[3];
  member_only_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
};

struct member_only_const_range
{
  int data[3];
  member_only_const_range()
  {
    data[0] = 4;
    data[1] = 5;
    data[2] = 6;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
  const int* begin() const { return data; }
  const int* end() const { return data + 3; }
};

struct member_only_custom_range
{
  int data[3];
  iterator_test_support::counters ops;
  member_only_custom_range()
  {
    data[0] = 7;
    data[1] = 8;
    data[2] = 9;
  }
  iterator_test_support::random_counting_iterator begin()
  {
    return iterator_test_support::random_counting_iterator(data, &ops);
  }
  iterator_test_support::random_counting_iterator end()
  {
    return iterator_test_support::random_counting_iterator(data + 3, &ops);
  }
  iterator_test_support::random_counting_iterator begin() const
  {
    return iterator_test_support::random_counting_iterator(data, 0);
  }
  iterator_test_support::random_counting_iterator end() const
  {
    return iterator_test_support::random_counting_iterator(data + 3, 0);
  }
};

struct member_only_reverse_range
{
  int data[3];
  member_only_reverse_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  cxx14::reverse_iterator<int*> rbegin()
  { return cxx14::reverse_iterator<int*>(data + 3); }
  cxx14::reverse_iterator<int*> rend()
  { return cxx14::reverse_iterator<int*>(data); }
  cxx14::reverse_iterator<const int*> rbegin() const
  { return cxx14::reverse_iterator<const int*>(data + 3); }
  cxx14::reverse_iterator<const int*> rend() const
  { return cxx14::reverse_iterator<const int*>(data); }
};

}

TEST(RangeAccess, MemberOnlyRangeBeginEnd)
{
  member_only_range values;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values.data);
  EXPECT_TRUE(last == values.data + 3);
  EXPECT_EQ(1, *first);
  EXPECT_EQ(3, cxx14::distance(first, last));

  member_only_const_range writeable;
  int* writable_first = cxx14::begin(writeable);
  *writable_first = 40;
  EXPECT_EQ(40, writeable.data[0]);
  EXPECT_EQ(3, cxx14::distance(cxx14::begin(writeable), cxx14::end(writeable)));

  const member_only_const_range& read_only = writeable;
  const int* const_first = cxx14::begin(read_only);
  const int* const_last = cxx14::end(read_only);
  EXPECT_TRUE(const_first == writeable.data);
  EXPECT_TRUE(const_last == writeable.data + 3);
  EXPECT_EQ(40, *const_first);

  const int* cfirst = cxx14::cbegin(writeable);
  const int* clast = cxx14::cend(writeable);
  EXPECT_TRUE(cfirst == writeable.data);
  EXPECT_TRUE(clast == writeable.data + 3);
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  member_only_custom_range custom;
  iterator_test_support::random_counting_iterator cit = cxx14::begin(custom);
  iterator_test_support::random_counting_iterator cend = cxx14::end(custom);
  EXPECT_EQ(7, *cit);
  EXPECT_EQ(3, cxx14::distance(cit, cend));
  int sum = 0;
  for (; cit != cend; ++cit) sum += *cit;
  EXPECT_EQ(24, sum);

  iterator_test_support::random_counting_iterator advanced = cxx14::begin(custom);
  cxx14::advance(advanced, 2);
  EXPECT_EQ(9, *advanced);
  EXPECT_EQ(8, *cxx14::next(cxx14::begin(custom)));

  std::vector<int> host(3);
  host[0] = 10;
  std::vector<int>::iterator host_first = cxx14::begin(host);
  std::vector<int>::iterator host_last = cxx14::end(host);
  EXPECT_TRUE(host_first == host.begin());
  EXPECT_TRUE(host_last == host.end());

  cxx14::vector<int> own(2);
  own[0] = 21;
  cxx14::vector<int>::iterator own_first = cxx14::begin(own);
  cxx14::vector<int>::iterator own_last = cxx14::end(own);
  EXPECT_TRUE(own_first == own.begin());
  EXPECT_TRUE(own_last == own.end());
  EXPECT_EQ(21, *own_first);

  int native[3] = {11, 12, 13};
  int* native_first = cxx14::begin(native);
  int* native_last = cxx14::end(native);
  EXPECT_TRUE(native_first == native);
  EXPECT_EQ(3, native_last - native_first);
  const int* native_cfirst = cxx14::cbegin(native);
  EXPECT_TRUE(native_cfirst == native);
}

TEST(RangeAccess, MemberOnlyRangeReverseAccess)
{
  member_only_reverse_range values;
  cxx14::reverse_iterator<int*> rfirst = cxx14::rbegin(values);
  cxx14::reverse_iterator<int*> rlast = cxx14::rend(values);
  EXPECT_EQ(3, *rfirst);
  EXPECT_TRUE(rlast.base() == values.data);
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (cxx14::reverse_iterator<int*> it = rfirst; it != rlast; ++it)
    collected[index++] = *it;
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);
  EXPECT_EQ(3, cxx14::distance(rfirst, rlast));

  const member_only_reverse_range& read_only = values;
  cxx14::reverse_iterator<const int*> crfirst = cxx14::rbegin(read_only);
  cxx14::reverse_iterator<const int*> crlast = cxx14::rend(read_only);
  EXPECT_EQ(3, *crfirst);
  EXPECT_TRUE(crlast.base() == values.data);
  EXPECT_EQ(3, cxx14::distance(crfirst, crlast));

  cxx14::reverse_iterator<const int*> ccrfirst = cxx14::crbegin(values);
  cxx14::reverse_iterator<const int*> ccrlast = cxx14::crend(values);
  EXPECT_EQ(3, *ccrfirst);
  EXPECT_TRUE(ccrlast.base() == values.data);

  int native[3] = {1, 2, 3};
  cxx14::reverse_iterator<int*> arr_first = cxx14::rbegin(native);
  cxx14::reverse_iterator<int*> arr_last = cxx14::rend(native);
  EXPECT_EQ(3, *arr_first);
  EXPECT_TRUE(arr_last.base() == native);
  cxx14::reverse_iterator<const int*> arr_cfirst = cxx14::crbegin(native);
  EXPECT_EQ(3, *arr_cfirst);
}
