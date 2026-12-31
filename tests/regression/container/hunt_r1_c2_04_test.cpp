// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "regression/container/hunt_r1_c2_support.hpp"

namespace
{

typedef hunt_r1_c2::PlainAlloc<int> SetAlloc;
typedef hunt_r1_c2::PlainAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::unordered_map<int, int, hunt_r1_c2::SaltHash,
                             hunt_r1_c2::TagEqual, MapAlloc>
    SaltUnorderedMap;
typedef cxx14::unordered_multimap<int, int, hunt_r1_c2::SaltHash,
                                  hunt_r1_c2::TagEqual, MapAlloc>
    SaltUnorderedMultiMap;
typedef cxx14::unordered_set<int, hunt_r1_c2::SaltHash,
                             hunt_r1_c2::TagEqual, SetAlloc>
    SaltUnorderedSet;
typedef cxx14::unordered_multiset<int, hunt_r1_c2::SaltHash,
                                  hunt_r1_c2::TagEqual, SetAlloc>
    SaltUnorderedMultiSet;

}

TEST(ContainerRegression, HuntR1C204MoveAssignmentCopiesHashAndEqual)
{
  hunt_r1_c2::Ledger::reset();
  {
    SaltUnorderedMap source(0, hunt_r1_c2::SaltHash(111),
                            hunt_r1_c2::TagEqual(222), MapAlloc(1));
    source.max_load_factor(0.25f);
    source.insert(cxx14::make_pair(1, 10));
    source.insert(cxx14::make_pair(2, 20));
    SaltUnorderedMap target(0, hunt_r1_c2::SaltHash(333),
                            hunt_r1_c2::TagEqual(444), MapAlloc(2));
    target.insert(cxx14::make_pair(9, 90));
    target = cxx14::move(source);
    EXPECT_EQ(111, target.hash_function().salt);
    EXPECT_EQ(222, target.key_eq().tag);
    EXPECT_FLOAT_EQ(0.25f, target.max_load_factor());
    EXPECT_EQ(2, target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target.find(1) != target.end());
    EXPECT_TRUE(target.find(9) == target.end());
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(target.bucket_count() > 0);
    EXPECT_LE(target.load_factor(), target.max_load_factor());
    EXPECT_EQ(static_cast<std::size_t>(target.hash_function()(1)
                                       % target.bucket_count()),
              target.bucket(1));

    SaltUnorderedMultiMap multimap_source(0, hunt_r1_c2::SaltHash(111),
                                          hunt_r1_c2::TagEqual(222),
                                          MapAlloc(1));
    multimap_source.max_load_factor(0.5f);
    multimap_source.insert(cxx14::make_pair(1, 10));
    multimap_source.insert(cxx14::make_pair(1, 20));
    SaltUnorderedMultiMap multimap_target(0, hunt_r1_c2::SaltHash(333),
                                          hunt_r1_c2::TagEqual(444),
                                          MapAlloc(2));
    multimap_target = cxx14::move(multimap_source);
    EXPECT_EQ(111, multimap_target.hash_function().salt);
    EXPECT_EQ(222, multimap_target.key_eq().tag);
    EXPECT_FLOAT_EQ(0.5f, multimap_target.max_load_factor());
    EXPECT_EQ(static_cast<std::size_t>(2), multimap_target.size());
    EXPECT_TRUE(multimap_source.empty());

    SaltUnorderedSet set_source(0, hunt_r1_c2::SaltHash(111),
                                hunt_r1_c2::TagEqual(222), SetAlloc(1));
    set_source.max_load_factor(0.25f);
    set_source.insert(1);
    set_source.insert(2);
    SaltUnorderedSet set_target(0, hunt_r1_c2::SaltHash(333),
                                hunt_r1_c2::TagEqual(444), SetAlloc(2));
    set_target = cxx14::move(set_source);
    EXPECT_EQ(111, set_target.hash_function().salt);
    EXPECT_EQ(222, set_target.key_eq().tag);
    EXPECT_FLOAT_EQ(0.25f, set_target.max_load_factor());
    EXPECT_EQ(static_cast<std::size_t>(2), set_target.size());
    EXPECT_TRUE(set_source.empty());

    SaltUnorderedMultiSet multiset_source(0, hunt_r1_c2::SaltHash(111),
                                          hunt_r1_c2::TagEqual(222),
                                          SetAlloc(1));
    multiset_source.max_load_factor(0.5f);
    multiset_source.insert(1);
    multiset_source.insert(1);
    SaltUnorderedMultiSet multiset_target(0, hunt_r1_c2::SaltHash(333),
                                          hunt_r1_c2::TagEqual(444),
                                          SetAlloc(2));
    multiset_target = cxx14::move(multiset_source);
    EXPECT_EQ(111, multiset_target.hash_function().salt);
    EXPECT_EQ(222, multiset_target.key_eq().tag);
    EXPECT_FLOAT_EQ(0.5f, multiset_target.max_load_factor());
    EXPECT_EQ(static_cast<std::size_t>(2), multiset_target.size());
    EXPECT_TRUE(multiset_source.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}

TEST(ContainerRegression, HuntR1C204MoveAssignmentCopiesHashOnEqualAllocator)
{
  hunt_r1_c2::Ledger::reset();
  {
    SaltUnorderedMap source(0, hunt_r1_c2::SaltHash(111),
                            hunt_r1_c2::TagEqual(222), MapAlloc(7));
    source.max_load_factor(0.25f);
    source.insert(cxx14::make_pair(1, 10));
    SaltUnorderedMap target(0, hunt_r1_c2::SaltHash(333),
                            hunt_r1_c2::TagEqual(444), MapAlloc(7));
    target = cxx14::move(source);
    EXPECT_EQ(111, target.hash_function().salt);
    EXPECT_EQ(222, target.key_eq().tag);
    EXPECT_FLOAT_EQ(0.25f, target.max_load_factor());
    EXPECT_EQ(static_cast<std::size_t>(1), target.size());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}
