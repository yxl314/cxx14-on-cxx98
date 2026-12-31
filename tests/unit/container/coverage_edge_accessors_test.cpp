// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

TEST(ContainerConstAccessors, ConstReverseTraversalMatchesValues)
{
  cxx14::deque<int> deque_values;
  deque_values.push_back(1);
  deque_values.push_back(2);
  const cxx14::deque<int>& const_deque = deque_values;
  EXPECT_EQ(1, *(const_deque.rend() - 1));
  EXPECT_EQ(2, *const_deque.rbegin());
  EXPECT_EQ(2, *const_deque.crbegin());
  EXPECT_TRUE(const_deque.crend() == const_deque.rend());

  cxx14::map<int, int> map_values;
  map_values.insert(cxx14::make_pair(1, 10));
  map_values.insert(cxx14::make_pair(2, 20));
  const cxx14::map<int, int>& const_map = map_values;
  EXPECT_EQ(10, const_map.begin()->second);
  EXPECT_EQ(20, const_map.rbegin()->second);
  EXPECT_TRUE(const_map.rend() == map_values.rend());
  EXPECT_TRUE(const_map.crbegin() == map_values.crbegin());
  EXPECT_TRUE(const_map.crend() == map_values.crend());

  cxx14::multimap<int, int> multimap_values;
  multimap_values.insert(cxx14::make_pair(1, 10));
  multimap_values.insert(cxx14::make_pair(1, 11));
  const cxx14::multimap<int, int>& const_multimap = multimap_values;
  EXPECT_EQ(static_cast<std::size_t>(2), const_multimap.size());
  EXPECT_TRUE(const_multimap.rbegin() != const_multimap.rend());
  EXPECT_TRUE(const_multimap.end() != const_multimap.begin());
  EXPECT_TRUE(const_multimap.cend() != const_multimap.cbegin());
  EXPECT_TRUE(const_multimap.crend() == multimap_values.crend());

  cxx14::multiset<int> multiset_values;
  multiset_values.insert(3);
  multiset_values.insert(5);
  const cxx14::multiset<int>& const_multiset = multiset_values;
  EXPECT_EQ(3, *const_multiset.begin());
  EXPECT_EQ(5, *const_multiset.rbegin());
  EXPECT_EQ(static_cast<std::size_t>(2), const_multiset.size());
  EXPECT_TRUE(const_multiset.rend() == multiset_values.rend());
  EXPECT_TRUE(const_multiset.end() == multiset_values.end());
  EXPECT_TRUE(const_multiset.cend() == multiset_values.cend());
  EXPECT_TRUE(const_multiset.crend() == multiset_values.crend());

  cxx14::set<int> set_values;
  set_values.insert(4);
  const cxx14::set<int>& const_set = set_values;
  EXPECT_EQ(4, *const_set.begin());
  EXPECT_EQ(4, *const_set.rbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), const_set.size());
  EXPECT_TRUE(const_set.crend() == set_values.crend());
}

TEST(ContainerConstAccessors, BucketCountsAndForwardListBounds)
{
  cxx14::unordered_multimap<int, int> unordered_multimap_values;
  unordered_multimap_values.insert(cxx14::make_pair(1, 10));
  unordered_multimap_values.insert(cxx14::make_pair(1, 11));
  EXPECT_GE(unordered_multimap_values.max_bucket_count(),
            unordered_multimap_values.bucket_count());
  EXPECT_EQ(static_cast<std::size_t>(2), unordered_multimap_values.count(1));

  cxx14::unordered_multiset<int> unordered_multiset_values;
  unordered_multiset_values.insert(7);
  unordered_multiset_values.insert(7);
  EXPECT_GE(unordered_multiset_values.max_bucket_count(),
            unordered_multiset_values.bucket_count());
  EXPECT_EQ(static_cast<std::size_t>(2), unordered_multiset_values.count(7));

  cxx14::forward_list<int> forward_values;
  forward_values.push_front(5);
  forward_values.push_front(4);
  const cxx14::forward_list<int>& const_forward = forward_values;
  EXPECT_EQ(4, *const_forward.begin());
  EXPECT_TRUE(const_forward.before_begin() != const_forward.end());
  EXPECT_TRUE(const_forward.cbefore_begin() != const_forward.cbegin());

  cxx14::vector<bool> bit_values;
  bit_values.push_back(true);
  bit_values.push_back(false);
  const cxx14::vector<bool>& const_bits = bit_values;
  EXPECT_EQ(static_cast<std::size_t>(2), const_bits.size());
  EXPECT_TRUE(static_cast<bool>(*const_bits.begin()));
  EXPECT_FALSE(static_cast<bool>(*const_bits.rbegin()));
  EXPECT_TRUE(const_bits.crend() == bit_values.crend());
}
