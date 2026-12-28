// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>
#include <typeinfo>
#include <utility>

#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

struct TypeIndexAlpha { };
struct TypeIndexBeta { };
struct TypeIndexGamma { };

template <typename Container>
void self_tag_assign(Container& container)
{
  container = cxx14::move(container);
}

}

TEST(AssocContract, EraseCbegin)
{
  cxx14::map<int, int> map_container;
  map_container.insert(cxx14::make_pair(1, 1));
  map_container.insert(cxx14::make_pair(2, 2));
  map_container.erase(map_container.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), map_container.size());

  cxx14::multimap<int, int> multimap_container;
  multimap_container.insert(cxx14::make_pair(1, 1));
  multimap_container.insert(cxx14::make_pair(2, 2));
  multimap_container.erase(multimap_container.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), multimap_container.size());

  cxx14::set<int> set_container;
  set_container.insert(1);
  set_container.insert(2);
  set_container.erase(set_container.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), set_container.size());

  cxx14::multiset<int> multiset_container;
  multiset_container.insert(1);
  multiset_container.insert(2);
  multiset_container.erase(multiset_container.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), multiset_container.size());

  cxx14::unordered_map<int, int> umap;
  umap.insert(cxx14::make_pair(1, 1));
  umap.insert(cxx14::make_pair(2, 2));
  umap.erase(umap.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), umap.size());

  cxx14::unordered_multimap<int, int> umultimap;
  umultimap.insert(cxx14::make_pair(1, 1));
  umultimap.insert(cxx14::make_pair(2, 2));
  umultimap.erase(umultimap.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), umultimap.size());

  cxx14::unordered_set<int> uset;
  uset.insert(1);
  uset.insert(2);
  uset.erase(uset.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), uset.size());

  cxx14::unordered_multiset<int> umultiset;
  umultiset.insert(1);
  umultiset.insert(2);
  umultiset.erase(umultiset.cbegin());
  EXPECT_EQ(static_cast<std::size_t>(1), umultiset.size());
}

TEST(AssocContract, SelfTagAssignmentMatrix)
{
  cxx14::map<int, int> map_container;
  map_container.insert(cxx14::make_pair(1, 10));
  self_tag_assign(map_container);
  EXPECT_EQ(static_cast<std::size_t>(1), map_container.size());

  cxx14::multimap<int, int> multimap_container;
  multimap_container.insert(cxx14::make_pair(1, 10));
  self_tag_assign(multimap_container);
  EXPECT_EQ(static_cast<std::size_t>(1), multimap_container.size());

  cxx14::set<int> set_container;
  set_container.insert(1);
  self_tag_assign(set_container);
  EXPECT_EQ(static_cast<std::size_t>(1), set_container.size());

  cxx14::multiset<int> multiset_container;
  multiset_container.insert(1);
  self_tag_assign(multiset_container);
  EXPECT_EQ(static_cast<std::size_t>(1), multiset_container.size());

  cxx14::unordered_map<int, int> umap;
  umap.insert(cxx14::make_pair(1, 10));
  self_tag_assign(umap);
  EXPECT_EQ(static_cast<std::size_t>(1), umap.size());

  cxx14::unordered_multimap<int, int> umultimap;
  umultimap.insert(cxx14::make_pair(1, 10));
  self_tag_assign(umultimap);
  EXPECT_EQ(static_cast<std::size_t>(1), umultimap.size());

  cxx14::unordered_set<int> uset;
  uset.insert(1);
  self_tag_assign(uset);
  EXPECT_EQ(static_cast<std::size_t>(1), uset.size());

  cxx14::unordered_multiset<int> umultiset;
  umultiset.insert(1);
  self_tag_assign(umultiset);
  EXPECT_EQ(static_cast<std::size_t>(1), umultiset.size());
}

TEST(AssocContract, TypeIndexKeySwapAdl)
{
  typedef cxx14::type_index Key;
  cxx14::unordered_set<Key> us;
  us.insert(Key(typeid(TypeIndexAlpha)));
  us.insert(Key(typeid(TypeIndexBeta)));
  us.insert(Key(typeid(TypeIndexAlpha)));
  EXPECT_EQ(static_cast<std::size_t>(2), us.size());
  EXPECT_TRUE(us.find(Key(typeid(TypeIndexAlpha))) != us.end());
  EXPECT_TRUE(us.find(Key(typeid(TypeIndexGamma))) == us.end());
  EXPECT_EQ(static_cast<std::size_t>(1), us.count(Key(typeid(TypeIndexBeta))));

  cxx14::unordered_map<Key, int> um;
  um[Key(typeid(TypeIndexAlpha))] = 7;
  um[Key(typeid(TypeIndexGamma))] = 9;
  EXPECT_EQ(static_cast<std::size_t>(2), um.size());
  EXPECT_EQ(7, um.find(Key(typeid(TypeIndexAlpha)))->second);

  cxx14::unordered_set<Key> other;
  other.insert(Key(typeid(TypeIndexGamma)));
  us.swap(other);
  EXPECT_EQ(static_cast<std::size_t>(1), us.size());
  EXPECT_EQ(static_cast<std::size_t>(2), other.size());
  cxx14::swap(us, other);
  EXPECT_EQ(static_cast<std::size_t>(2), us.size());
  EXPECT_EQ(static_cast<std::size_t>(1), other.size());
  std::swap(us, other);
  EXPECT_EQ(static_cast<std::size_t>(1), us.size());
  EXPECT_EQ(static_cast<std::size_t>(2), other.size());

  cxx14::multiset<Key> ordered;
  ordered.insert(Key(typeid(TypeIndexAlpha)));
  ordered.insert(Key(typeid(TypeIndexAlpha)));
  ordered.insert(Key(typeid(TypeIndexBeta)));
  EXPECT_EQ(static_cast<std::size_t>(2), ordered.count(Key(typeid(TypeIndexAlpha))));
  EXPECT_TRUE(ordered.find(Key(typeid(TypeIndexGamma))) == ordered.end());
}

TEST(AssocContract, OrderedLogarithmicComplexity)
{
  int compares = 0;
  assoc_support::CountedLess less(&compares);
  cxx14::map<int, int, assoc_support::CountedLess> m(less);
  const int n = 1024;
  for (int i = 0; i < n; ++i)
    m.insert(cxx14::make_pair(i, i));

  const int bound = 22;

  compares = 0;
  EXPECT_TRUE(m.find(500) != m.end());
  EXPECT_LE(compares, bound);

  compares = 0;
  EXPECT_TRUE(m.find(2000) == m.end());
  EXPECT_LE(compares, bound);

  compares = 0;
  EXPECT_EQ(static_cast<std::size_t>(1), m.count(500));
  EXPECT_LE(compares, bound);

  compares = 0;
  EXPECT_EQ(500, m.lower_bound(500)->first);
  EXPECT_LE(compares, bound);

  compares = 0;
  EXPECT_EQ(501, m.upper_bound(500)->first);
  EXPECT_LE(compares, bound);

  compares = 0;
  m.erase(500);
  EXPECT_LE(compares, bound);

  compares = 0;
  m.insert(cxx14::make_pair(2000, 0));
  EXPECT_LE(compares, bound);

  compares = 0;
  m.insert(m.end(), cxx14::make_pair(3000, 0));
  EXPECT_LE(compares, 6);
}

TEST(AssocContract, UnorderedAmortizedConstantComplexity)
{
  int hash_calls = 0;
  int eq_calls = 0;
  assoc_support::CountingHash hasher(&hash_calls);
  assoc_support::CountingEq equal(&eq_calls);
  cxx14::unordered_map<int, int, assoc_support::CountingHash,
                       assoc_support::CountingEq>
      m(0, hasher, equal, cxx14::container::allocator<
                                 cxx14::pair<const int, int> >());

  const int n = 4096;
  for (int i = 0; i < n; ++i)
    m.insert(cxx14::make_pair(i, i));
  EXPECT_LE(hash_calls, 12 * n);
  EXPECT_LE(eq_calls, 12 * n);

  hash_calls = 0;
  EXPECT_TRUE(m.find(1234) != m.end());
  EXPECT_LE(hash_calls, 2);

  hash_calls = 0;
  EXPECT_TRUE(m.find(999999) == m.end());
  EXPECT_LE(hash_calls, 3);

  hash_calls = 0;
  EXPECT_EQ(static_cast<std::size_t>(1), m.count(1234));
  EXPECT_LE(hash_calls, 2);

  int reserve_hash_calls = 0;
  cxx14::unordered_map<int, int, assoc_support::IdentityHash> reserved(
      0, assoc_support::IdentityHash(&reserve_hash_calls));
  reserved.reserve(2048);
  const std::size_t bucket_count_before = reserved.bucket_count();
  for (int i = 0; i < 1024; ++i)
    reserved.insert(cxx14::make_pair(i, i));
  EXPECT_EQ(bucket_count_before, reserved.bucket_count());
}

TEST(AssocContract, InsertExceptionStrongGuarantee)
{
  typedef cxx14::map<int, assoc_support::Thrower> ThrowerMap;
  ThrowerMap m;
  assoc_support::Thrower::arm(100);
  m.insert(cxx14::make_pair(1, assoc_support::Thrower(1)));
  const std::size_t size_before = m.size();

  assoc_support::Thrower value(2);
  assoc_support::Thrower::arm(0);
  bool threw = false;
  try
    {
      m.emplace(2, value);
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(size_before, m.size());
  EXPECT_TRUE(m.find(2) == m.end());
  EXPECT_EQ(1, m.find(1)->second.value);

  typedef cxx14::map<int, assoc_support::DefaultThrower> DefaultThrowerMap;
  DefaultThrowerMap default_map;
  default_map.emplace(1, assoc_support::DefaultThrower(10));
  const std::size_t default_size_before = default_map.size();

  assoc_support::DefaultThrower::arm(0);
  threw = false;
  try
    {
      default_map[2];
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(default_size_before, default_map.size());
  EXPECT_TRUE(default_map.find(2) == default_map.end());
}

TEST(AssocContract, InsertAllocFailureGuarantee)
{
  typedef cxx14::map<int, int, cxx14::container::less<int>,
                     assoc_support::ThrowingAlloc<cxx14::pair<const int, int> > >
      FailingMap;
  assoc_support::ThrowLedger::reset();
  {
    FailingMap m;
    m.insert(cxx14::make_pair(1, 10));
    const std::size_t size_before = m.size();

    assoc_support::ThrowLedger::armed() = 1;
    bool threw = false;
    try
      {
        m.insert(cxx14::make_pair(2, 20));
      }
    catch (const std::bad_alloc&)
      {
        threw = true;
      }
    assoc_support::ThrowLedger::armed() = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(size_before, m.size());
    EXPECT_TRUE(m.find(2) == m.end());
    EXPECT_EQ(10, m.find(1)->second);
  }
  EXPECT_EQ(assoc_support::ThrowLedger::allocations(),
            assoc_support::ThrowLedger::deallocations());
}

TEST(AssocContract, EraseNoThrow)
{
  cxx14::map<int, int> m;
  for (int i = 0; i < 8; ++i)
    m.insert(cxx14::make_pair(i, i));
  bool threw = false;
  try
    {
      m.erase(m.begin());
      m.erase(0);
      m.erase(m.begin(), m.end());
      m.erase(m.begin(), m.end());
      m.erase(42);
    }
  catch (...)
    {
      threw = true;
    }
  EXPECT_FALSE(threw);
  EXPECT_TRUE(m.empty());

  cxx14::unordered_map<int, int> um;
  um.insert(cxx14::make_pair(1, 1));
  um.insert(cxx14::make_pair(2, 2));
  threw = false;
  try
    {
      um.erase(um.begin());
      um.erase(1);
      um.erase(um.begin(), um.end());
    }
  catch (...)
    {
      threw = true;
    }
  EXPECT_FALSE(threw);
  EXPECT_TRUE(um.empty());
}

TEST(AssocContract, MapAtOutOfRange)
{
  cxx14::map<int, int> m;
  m.insert(cxx14::make_pair(1, 10));
  const cxx14::map<int, int>& cm = m;
  EXPECT_THROW(m.at(2), std::out_of_range);
  EXPECT_THROW(cm.at(2), std::out_of_range);
  EXPECT_EQ(10, m.at(1));
  EXPECT_EQ(10, cm.at(1));
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  m[3] = 30;
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());
  EXPECT_EQ(30, m[3]);
}
