// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R1-C2-04 —— unordered_* 的 tag 移动赋值（allocator 实例
// 不等路径）必须把源的 hash_function / key_equal / max_load_factor 搬移/复制
// 到目标（C++14 [unord.req]/10；libstdc++ 6.4 `_M_move_assign(false_type)`
// 同语义），并保持桶/加载因子自洽。当前实现曾只搬元素，哈希器/谓词保持目标值。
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

} // namespace

// REGRESSION: HUNT-R1-C2-04
TEST(ContainerRegression, HuntR1C204MoveAssignmentCopiesHashAndEqual)
{
  hunt_r1_c2::Ledger::reset();
  {
    // 分配器实例不等（id 1 vs 2）：走逐元素重建路径。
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
    EXPECT_EQ(2, target.get_allocator().id()); // POC-MA=false：实例不变
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target.find(1) != target.end());
    EXPECT_TRUE(target.find(9) == target.end());
    EXPECT_TRUE(source.empty());
    // 容器自洽：桶索引 = 哈希 % 桶数，加载因子不超上限。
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

// REGRESSION: HUNT-R1-C2-04
TEST(ContainerRegression, HuntR1C204MoveAssignmentCopiesHashOnEqualAllocator)
{
  // 分配器实例相等（id 7 == 7）：O(1) 接管路径同样搬移 hash/eq/mlf。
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
