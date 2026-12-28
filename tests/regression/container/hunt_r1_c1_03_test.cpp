// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

struct Item
{
  int key;
  int seq;
};

bool operator<(const Item& lhs, const Item& rhs)
{
  return lhs.key < rhs.key;
}

struct ByKey
{
  bool operator()(const Item& lhs, const Item& rhs) const
  {
    return lhs.key < rhs.key;
  }
};

typedef cxx14::forward_list<Item> ItemForwardList;
typedef cxx14::list<Item> ItemList;

Item make_item(int key, int seq)
{
  Item item;
  item.key = key;
  item.seq = seq;
  return item;
}

void fill_forward(ItemForwardList& values, const int* keys, const int* seqs,
                  std::size_t n)
{
  for (std::size_t i = n; i > 0; --i)
    values.push_front(make_item(keys[i - 1], seqs[i - 1]));
}

void fill_list(ItemList& values, const int* keys, const int* seqs,
               std::size_t n)
{
  for (std::size_t i = 0; i < n; ++i)
    values.push_back(make_item(keys[i], seqs[i]));
}

template <typename List>
void expect_sequence(const List& values, const int* keys, const int* seqs,
                     std::size_t n)
{
  std::size_t i = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it, ++i)
  {
    ASSERT_LT(i, n);
    EXPECT_EQ(keys[i], it->key);
    EXPECT_EQ(seqs[i], it->seq);
  }
  EXPECT_EQ(n, i);
}

}

TEST(ContainerRegression, HuntR1C103ForwardListSortCompIsStableForEqualKeys)
{
  const int keys[5] = {7, 7, 7, 7, 7};
  const int seqs[5] = {0, 1, 2, 3, 4};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 5);

  values.sort(ByKey());

  const int expected_keys[5] = {7, 7, 7, 7, 7};
  const int expected_seqs[5] = {0, 1, 2, 3, 4};
  expect_sequence(values, expected_keys, expected_seqs, 5);
}

TEST(ContainerRegression, HuntR1C103ForwardListSortDefaultIsStableForEqualKeys)
{
  const int keys[5] = {9, 9, 9, 9, 9};
  const int seqs[5] = {0, 1, 2, 3, 4};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 5);

  values.sort();

  const int expected_keys[5] = {9, 9, 9, 9, 9};
  const int expected_seqs[5] = {0, 1, 2, 3, 4};
  expect_sequence(values, expected_keys, expected_seqs, 5);
}

TEST(ContainerRegression, HuntR1C103ForwardListSortMixedKeysKeepsEqualGroupOrder)
{
  const int keys[6] = {1, 1, 1, 2, 2, 2};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_seqs[6] = {0, 1, 2, 3, 4, 5};
  expect_sequence(values, keys, expected_seqs, 6);
}

TEST(ContainerRegression, HuntR1C103ForwardListSortAlternatingKeysIsStable)
{
  const int keys[6] = {2, 1, 2, 1, 2, 1};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemForwardList values;
  fill_forward(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_keys[6] = {1, 1, 1, 2, 2, 2};
  const int expected_seqs[6] = {1, 3, 5, 0, 2, 4};
  expect_sequence(values, expected_keys, expected_seqs, 6);
}

TEST(ContainerRegression, HuntR1C103ListSortRemainsStable)
{
  const int keys[6] = {1, 1, 1, 2, 2, 2};
  const int seqs[6] = {0, 1, 2, 3, 4, 5};
  ItemList values;
  fill_list(values, keys, seqs, 6);

  values.sort(ByKey());

  const int expected_seqs[6] = {0, 1, 2, 3, 4, 5};
  expect_sequence(values, keys, expected_seqs, 6);
}
