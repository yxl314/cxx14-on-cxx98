// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区：跨切面契约单元测试。
//
// 契约来源：docs/test-contract/container-associative.md §1.1/§1.2 的 A/B 行中
// 的横切承诺（#1–#26 的共享语义）以及 §5「复杂度与异常保证证据」：
//   * 复杂度：有序 find/count/lower_bound/upper_bound/erase O(log n)（计数比较器
//     n=1024 上界 22 次）、单次 insert O(log n)、正确 hint 的 insert 摊还 O(1)
//     （≤6 次）；无序 insert/find 均摊 O(1)（计数哈希 n=4096 上界 12n，
//     find 命中 ≤2 / 未命中 ≤3 次哈希）；
//   * 异常保证：单元素 insert 失败容器不变（元素构造抛出 / 分配失败）、erase 不抛；
//   * #6 erase(cbegin())（CONTAINER-003）、自 tag 赋值、#26 type_index 键。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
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

// 对容器执行「自 tag 赋值」：C++14 未指定行为，本库落为安全 no-op。
template <typename Container>
void self_tag_assign(Container& container)
{
  container = cxx14::move(container);
}

} // namespace

// CONTRACT: container-associative:6
// erase(cbegin())：const_iterator 重载必须可用（CONTAINER-003），四类关联容器
// 与四类无序容器各测一次。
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

// CONTRACT: container-associative:3
// CONTRACT: container-associative:14
// 自 tag 赋值：八类容器均安全（不崩溃、不丢元素）。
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

// CONTRACT: container-associative:26
// type_index 键作无序容器键：单 TU 内判等正确；成员/自由/宿主 swap 均可用。
TEST(AssocContract, TypeIndexKeySwapAdl)
{
  typedef cxx14::type_index Key;
  cxx14::unordered_set<Key> us;
  us.insert(Key(typeid(TypeIndexAlpha)));
  us.insert(Key(typeid(TypeIndexBeta)));
  us.insert(Key(typeid(TypeIndexAlpha))); // 去重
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
  cxx14::swap(us, other); // ADL 非成员 swap
  EXPECT_EQ(static_cast<std::size_t>(2), us.size());
  EXPECT_EQ(static_cast<std::size_t>(1), other.size());
  std::swap(us, other); // 宿主 std::swap
  EXPECT_EQ(static_cast<std::size_t>(1), us.size());
  EXPECT_EQ(static_cast<std::size_t>(2), other.size());

  cxx14::multiset<Key> ordered;
  ordered.insert(Key(typeid(TypeIndexAlpha)));
  ordered.insert(Key(typeid(TypeIndexAlpha)));
  ordered.insert(Key(typeid(TypeIndexBeta)));
  EXPECT_EQ(static_cast<std::size_t>(2), ordered.count(Key(typeid(TypeIndexAlpha))));
  EXPECT_TRUE(ordered.find(Key(typeid(TypeIndexGamma))) == ordered.end());
}

// CONTRACT: container-associative:6
// CONTRACT: container-associative:7
// 有序容器复杂度上界（§5）：n=1024 时 find/count/lower_bound/upper_bound/erase
// 与单次 insert 的比较次数 ≤ 2*ceil(log2 n)+2 = 22。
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

  // 正确 hint（end 处插入最大键）摊还 O(1)：≤ 6 次比较。
  compares = 0;
  m.insert(m.end(), cxx14::make_pair(3000, 0));
  EXPECT_LE(compares, 6);
}

// CONTRACT: container-associative:17
// CONTRACT: container-associative:18
// CONTRACT: container-associative:21
// 无序容器均摊复杂度（§5）：n=4096 插入哈希总次数 ≤ 12n、相等 ≤ 12n；
// find 命中 ≤2 次哈希、未命中 ≤3 次；reserve 后桶数不变。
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

  // reserve 到容量内后插入不再 rehash（摊还 O(1) 的可观察面）。
  int reserve_hash_calls = 0;
  cxx14::unordered_map<int, int, assoc_support::IdentityHash> reserved(
      0, assoc_support::IdentityHash(&reserve_hash_calls));
  reserved.reserve(2048);
  const std::size_t bucket_count_before = reserved.bucket_count();
  for (int i = 0; i < 1024; ++i)
    reserved.insert(cxx14::make_pair(i, i));
  EXPECT_EQ(bucket_count_before, reserved.bucket_count());
}

// CONTRACT: container-associative:6
// CONTRACT: container-associative:10
// 单元素 insert 失败容器不变（强异常保证）：元素构造抛异常。
TEST(AssocContract, InsertExceptionStrongGuarantee)
{
  typedef cxx14::map<int, assoc_support::Thrower> ThrowerMap;
  ThrowerMap m;
  assoc_support::Thrower::arm(100);
  m.insert(cxx14::make_pair(1, assoc_support::Thrower(1)));
  const std::size_t size_before = m.size();

  assoc_support::Thrower value(2);
  assoc_support::Thrower::arm(0); // 预算用尽：节点内构造映射值抛异常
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

  // operator[] 的缺省值构造抛异常：容器不变。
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

// CONTRACT: container-associative:10
// CONTRACT: container-associative:24
// 单元素 insert 失败容器不变（强异常保证）：分配失败（bad_alloc）。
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

// CONTRACT: container-associative:6
// erase 不抛：单元素 / 区间 / 空容器 erase 均无异常且 size 正确。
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
      m.erase(m.begin(), m.end()); // 空容器区间 erase
      m.erase(42); // 缺失键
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

// CONTRACT: container-associative:9
// map::at 越界抛 std::out_of_range；operator[] 已有键不插入、缺失键插入默认值。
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
