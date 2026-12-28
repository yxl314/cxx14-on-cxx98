// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace
{

template <typename T>
using tag_of = cxx14::tag<T>;

using std::declval;

typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUMap;
typedef cxx14::unordered_multimap<int, int> IntUMultiMap;
typedef cxx14::unordered_set<int> IntUSet;
typedef cxx14::unordered_multiset<int> IntUMultiSet;
struct ArmedLess
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  bool operator()(int a, int b) const
  {
    if (armed())
      throw std::runtime_error("ArmedLess: compare");
    return a < b;
  }
};

struct ArmedHash
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  std::size_t operator()(int key) const
  {
    if (armed())
      throw std::runtime_error("ArmedHash: hash");
    return static_cast<std::size_t>(key);
  }
};

struct ArmedSwap
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  int value;
  ArmedSwap(int v = 0) : value(v) { }
  ArmedSwap(const ArmedSwap& o) : value(o.value)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: copy");
  }
  ArmedSwap& operator=(const ArmedSwap& o)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: assign");
    value = o.value;
    return *this;
  }
  void swap(ArmedSwap& o)
  {
    if (armed())
      throw std::runtime_error("ArmedSwap: swap");
    int t = value;
    value = o.value;
    o.value = t;
  }
};

TEST(ContainerNoexceptCxx14A, ThrowingComparatorInMapInsertPropagates)
{
  ArmedLess::armed() = false;
  cxx14::map<int, int, ArmedLess> m;
  m.insert(std::make_pair(1, 10));
  ArmedLess::armed() = true;
  bool threw = false;
  try
    {
      m.insert(std::make_pair(2, 20));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedLess::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
}

TEST(ContainerNoexceptCxx14A, ThrowingHashInUnorderedInsertPropagates)
{
  ArmedHash::armed() = false;
  cxx14::unordered_map<int, int, ArmedHash> m;
  m.insert(std::make_pair(1, 10));
  ArmedHash::armed() = true;
  bool threw = false;
  try
    {
      m.insert(std::make_pair(2, 20));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedHash::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
}

TEST(ContainerNoexceptCxx14A, ThrowingElementSwapInArrayPropagates)
{
  ArmedSwap::armed() = false;
  cxx14::array<ArmedSwap, 2> a = {{ArmedSwap(1), ArmedSwap(2)}};
  cxx14::array<ArmedSwap, 2> b = {{ArmedSwap(3), ArmedSwap(4)}};
  ArmedSwap::armed() = true;
  bool threw = false;
  try
    {
      a.swap(b);
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedSwap::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(2), a.size());
}

TEST(ContainerNoexceptCxx14A, TagMoveStealsNodesAndBucketsCxx14Mode)
{
  cxx14::list<int> l;
  for (int i = 0; i < 4; ++i)
    l.push_back(i);
  cxx14::list<int> moved(cxx14::move(l));
  EXPECT_TRUE(l.empty());
  EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
  EXPECT_EQ(0, moved.front());
  EXPECT_EQ(3, moved.back());
  l.push_back(9);
  EXPECT_EQ(9, l.front());

  cxx14::unordered_map<int, int> m;
  for (int i = 0; i < 30; ++i)
    m.insert(std::make_pair(i, i * 2));
  const std::size_t bc = m.bucket_count();
  cxx14::unordered_map<int, int> moved_map(cxx14::move(m));
  EXPECT_EQ(bc, moved_map.bucket_count());
  EXPECT_EQ(static_cast<std::size_t>(30), moved_map.size());
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), m.bucket_count());
  m.insert(std::make_pair(7, 14));
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  EXPECT_EQ(14, moved_map.find(7)->second);
}

}
