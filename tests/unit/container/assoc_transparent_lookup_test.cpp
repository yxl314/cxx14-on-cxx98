// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：透明比较器（is_transparent）异构查找单元测试。
//
// 契约来源：docs/test-contract/container-associative.md §1.1 #7 的 B 类边界：
// 「透明比较器（is_transparent）成员模板按 C++14 语义启用」——带有嵌套
// `is_transparent` typedef 的比较器使 find/count/lower_bound/upper_bound/
// equal_range 的成员模板以异构键类型参与重载（无需先转换成 key_type）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/container/assoc_support_types.hpp"

namespace
{

typedef cxx14::map<int, int, assoc_support::TransparentLess> TransparentMap;
typedef cxx14::multimap<int, int, assoc_support::TransparentLess>
    TransparentMultiMap;
typedef cxx14::set<int, assoc_support::TransparentLess> TransparentSet;
typedef cxx14::multiset<int, assoc_support::TransparentLess>
    TransparentMultiSet;

} // namespace

// CONTRACT: container-associative:7
// map：透明比较器启用异构键查找的 const/非 const 全部重载。
TEST(AssocTransparent, MapHeterogeneousLookup)
{
  TransparentMap m;
  m.insert(cxx14::make_pair(10, 100));
  m.insert(cxx14::make_pair(20, 200));
  m.insert(cxx14::make_pair(30, 300));

  // 异构键 long 直接参与比较（不做窄化转换）。
  const long key = 20;
  EXPECT_EQ(20, m.find(key)->first);
  EXPECT_TRUE(m.find(25L) == m.end());
  EXPECT_EQ(static_cast<std::size_t>(1), m.count(key));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(25L));
  EXPECT_EQ(20, m.lower_bound(key)->first);
  EXPECT_EQ(30, m.upper_bound(key)->first);
  EXPECT_TRUE(m.lower_bound(35L) == m.end());
  EXPECT_TRUE(m.upper_bound(30L) == m.end());
  cxx14::pair<TransparentMap::iterator, TransparentMap::iterator> range =
      m.equal_range(key);
  EXPECT_EQ(20, range.first->first);
  EXPECT_EQ(30, range.second->first);

  const TransparentMap& cm = m;
  EXPECT_EQ(20, cm.find(key)->first);
  EXPECT_TRUE(cm.find(25L) == cm.end());
  EXPECT_EQ(static_cast<std::size_t>(1), cm.count(key));
  EXPECT_EQ(20, cm.lower_bound(key)->first);
  EXPECT_EQ(30, cm.upper_bound(key)->first);
  EXPECT_TRUE(cm.lower_bound(35L) == cm.end());
  EXPECT_TRUE(cm.upper_bound(30L) == cm.end());
  cxx14::pair<TransparentMap::const_iterator, TransparentMap::const_iterator>
      crange = cm.equal_range(key);
  EXPECT_EQ(20, crange.first->first);
  EXPECT_EQ(30, crange.second->first);

  // 与 key_type 实参的结果一致（透明重载不改变语义）。
  EXPECT_TRUE(m.find(key) == m.find(20));
  EXPECT_EQ(m.count(20), m.count(key));
  EXPECT_TRUE(m.equal_range(key).first == m.equal_range(20).first);
  EXPECT_TRUE(m.equal_range(key).second == m.equal_range(20).second);
}

// CONTRACT: container-associative:7
// multimap：透明比较器启用异构键查找（等价键区间按多重性）。
TEST(AssocTransparent, MultiMapHeterogeneousLookup)
{
  TransparentMultiMap m;
  m.insert(cxx14::make_pair(10, 100));
  m.insert(cxx14::make_pair(20, 200));
  m.insert(cxx14::make_pair(20, 201));
  m.insert(cxx14::make_pair(30, 300));

  const long key = 20;
  EXPECT_EQ(20, m.find(key)->first);
  EXPECT_TRUE(m.find(25L) == m.end());
  EXPECT_EQ(static_cast<std::size_t>(2), m.count(key));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(25L));
  EXPECT_EQ(20, m.lower_bound(key)->first);
  EXPECT_EQ(30, m.upper_bound(key)->first);
  EXPECT_TRUE(m.lower_bound(35L) == m.end());
  EXPECT_TRUE(m.upper_bound(30L) == m.end());
  cxx14::pair<TransparentMultiMap::iterator, TransparentMultiMap::iterator>
      range = m.equal_range(key);
  std::size_t length = 0;
  for (TransparentMultiMap::iterator it = range.first; it != range.second; ++it)
    {
      EXPECT_EQ(20, it->first);
      ++length;
    }
  EXPECT_EQ(static_cast<std::size_t>(2), length);

  const TransparentMultiMap& cm = m;
  EXPECT_EQ(20, cm.find(key)->first);
  EXPECT_TRUE(cm.find(25L) == cm.end());
  EXPECT_EQ(static_cast<std::size_t>(2), cm.count(key));
  EXPECT_EQ(20, cm.lower_bound(key)->first);
  EXPECT_EQ(30, cm.upper_bound(key)->first);
  EXPECT_TRUE(cm.lower_bound(35L) == cm.end());
  EXPECT_TRUE(cm.upper_bound(30L) == cm.end());
  cxx14::pair<TransparentMultiMap::const_iterator,
              TransparentMultiMap::const_iterator>
      crange = cm.equal_range(key);
  EXPECT_EQ(200, crange.first->second);
  EXPECT_TRUE(crange.first != crange.second);
}

// CONTRACT: container-associative:7
// set：透明比较器启用异构键查找的 const/非 const 全部重载。
TEST(AssocTransparent, SetHeterogeneousLookup)
{
  TransparentSet s;
  s.insert(10);
  s.insert(20);
  s.insert(30);

  const long key = 20;
  EXPECT_EQ(20, *s.find(key));
  EXPECT_TRUE(s.find(25L) == s.end());
  EXPECT_EQ(static_cast<std::size_t>(1), s.count(key));
  EXPECT_EQ(static_cast<std::size_t>(0), s.count(25L));
  EXPECT_EQ(20, *s.lower_bound(key));
  EXPECT_EQ(30, *s.upper_bound(key));
  EXPECT_TRUE(s.lower_bound(35L) == s.end());
  EXPECT_TRUE(s.upper_bound(30L) == s.end());
  cxx14::pair<TransparentSet::iterator, TransparentSet::iterator> range =
      s.equal_range(key);
  EXPECT_EQ(20, *range.first);
  EXPECT_EQ(30, *range.second);

  const TransparentSet& cs = s;
  EXPECT_EQ(20, *cs.find(key));
  EXPECT_TRUE(cs.find(25L) == cs.end());
  EXPECT_EQ(static_cast<std::size_t>(1), cs.count(key));
  EXPECT_EQ(20, *cs.lower_bound(key));
  EXPECT_EQ(30, *cs.upper_bound(key));
  EXPECT_TRUE(cs.lower_bound(35L) == cs.end());
  EXPECT_TRUE(cs.upper_bound(30L) == cs.end());
  cxx14::pair<TransparentSet::const_iterator, TransparentSet::const_iterator>
      crange = cs.equal_range(key);
  EXPECT_EQ(20, *crange.first);
  EXPECT_EQ(30, *crange.second);

  EXPECT_TRUE(s.find(key) == s.find(20));
  EXPECT_EQ(s.count(20), s.count(key));
}

// CONTRACT: container-associative:7
// multiset：透明比较器启用异构键查找（等价键区间按多重性）。
TEST(AssocTransparent, MultiSetHeterogeneousLookup)
{
  TransparentMultiSet s;
  s.insert(10);
  s.insert(20);
  s.insert(20);
  s.insert(30);

  const long key = 20;
  EXPECT_EQ(20, *s.find(key));
  EXPECT_TRUE(s.find(25L) == s.end());
  EXPECT_EQ(static_cast<std::size_t>(2), s.count(key));
  EXPECT_EQ(static_cast<std::size_t>(0), s.count(25L));
  EXPECT_EQ(20, *s.lower_bound(key));
  EXPECT_EQ(30, *s.upper_bound(key));
  EXPECT_TRUE(s.lower_bound(35L) == s.end());
  EXPECT_TRUE(s.upper_bound(30L) == s.end());
  cxx14::pair<TransparentMultiSet::iterator, TransparentMultiSet::iterator>
      range = s.equal_range(key);
  std::size_t length = 0;
  for (TransparentMultiSet::iterator it = range.first; it != range.second; ++it)
    {
      EXPECT_EQ(20, *it);
      ++length;
    }
  EXPECT_EQ(static_cast<std::size_t>(2), length);

  const TransparentMultiSet& cs = s;
  EXPECT_EQ(20, *cs.find(key));
  EXPECT_TRUE(cs.find(25L) == cs.end());
  EXPECT_EQ(static_cast<std::size_t>(2), cs.count(key));
  EXPECT_EQ(20, *cs.lower_bound(key));
  EXPECT_EQ(30, *cs.upper_bound(key));
  EXPECT_TRUE(cs.lower_bound(35L) == cs.end());
  EXPECT_TRUE(cs.upper_bound(30L) == cs.end());
  cxx14::pair<TransparentMultiSet::const_iterator,
              TransparentMultiSet::const_iterator>
      crange = cs.equal_range(key);
  EXPECT_TRUE(crange.first != crange.second);
}

// CONTRACT: container-associative:7
// 1.0.5 补缺口（B 边界可复现性）：异构键 TaggedKey 与 int 可比较但**不可隐式
// 转换**，故只有「透明比较器成员模板直接以异构类型参与比较」一条路径可行；
// 原有用例的 long 可隐式转 int，即使没有透明重载也能通过 key_type 转换编译，
// 无法区分两条路径。本用例覆盖 find/count/lower_bound/upper_bound/equal_range
// 与 const 形态（map/set 及 multi 同族）。
TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)
{
  typedef assoc_support::TaggedKey TaggedKey;

  TransparentMap m;
  m.insert(cxx14::make_pair(10, 100));
  m.insert(cxx14::make_pair(20, 200));
  m.insert(cxx14::make_pair(30, 300));

  const TaggedKey key(20);
  EXPECT_EQ(20, m.find(key)->first);
  EXPECT_TRUE(m.find(TaggedKey(25)) == m.end());
  EXPECT_EQ(static_cast<std::size_t>(1), m.count(key));
  EXPECT_EQ(static_cast<std::size_t>(0), m.count(TaggedKey(25)));
  EXPECT_EQ(20, m.lower_bound(key)->first);
  EXPECT_EQ(30, m.upper_bound(key)->first);
  EXPECT_TRUE(m.lower_bound(TaggedKey(35)) == m.end());
  cxx14::pair<TransparentMap::iterator, TransparentMap::iterator> range =
      m.equal_range(key);
  EXPECT_EQ(20, range.first->first);
  EXPECT_EQ(30, range.second->first);

  const TransparentMap& cm = m;
  EXPECT_EQ(20, cm.find(key)->first);
  EXPECT_TRUE(cm.find(TaggedKey(25)) == cm.end());
  EXPECT_EQ(static_cast<std::size_t>(1), cm.count(key));
  EXPECT_EQ(20, cm.lower_bound(key)->first);
  EXPECT_EQ(30, cm.upper_bound(key)->first);
  cxx14::pair<TransparentMap::const_iterator, TransparentMap::const_iterator>
      crange = cm.equal_range(key);
  EXPECT_EQ(20, crange.first->first);
  EXPECT_EQ(30, crange.second->first);

  TransparentSet s;
  s.insert(10);
  s.insert(20);
  s.insert(30);

  EXPECT_EQ(20, *s.find(key));
  EXPECT_TRUE(s.find(TaggedKey(25)) == s.end());
  EXPECT_EQ(static_cast<std::size_t>(1), s.count(key));
  EXPECT_EQ(20, *s.lower_bound(key));
  EXPECT_EQ(30, *s.upper_bound(key));
  EXPECT_TRUE(s.upper_bound(TaggedKey(30)) == s.end());
  cxx14::pair<TransparentSet::iterator, TransparentSet::iterator> srange =
      s.equal_range(key);
  EXPECT_EQ(20, *srange.first);
  EXPECT_EQ(30, *srange.second);

  const TransparentSet& cs = s;
  EXPECT_EQ(20, *cs.find(key));
  EXPECT_TRUE(cs.find(TaggedKey(25)) == cs.end());
  EXPECT_EQ(static_cast<std::size_t>(1), cs.count(key));
  EXPECT_EQ(20, *cs.lower_bound(key));
  EXPECT_EQ(30, *cs.upper_bound(key));
  cxx14::pair<TransparentSet::const_iterator, TransparentSet::const_iterator>
      csrange = cs.equal_range(key);
  EXPECT_EQ(20, *csrange.first);
  EXPECT_EQ(30, *csrange.second);

  // multi 容器同族：等价键组按多重性参与异构查找。
  TransparentMultiMap mm;
  mm.insert(cxx14::make_pair(20, 200));
  mm.insert(cxx14::make_pair(20, 201));
  EXPECT_EQ(static_cast<std::size_t>(2), mm.count(key));
  cxx14::pair<TransparentMultiMap::iterator, TransparentMultiMap::iterator>
      mmrange = mm.equal_range(key);
  EXPECT_EQ(20, mmrange.first->first);
  EXPECT_TRUE(mmrange.second == mm.end());
  TransparentMultiMap::iterator second = mmrange.first;
  ++second;
  EXPECT_EQ(201, second->second);

  TransparentMultiSet ms;
  ms.insert(20);
  ms.insert(20);
  EXPECT_EQ(static_cast<std::size_t>(2), ms.count(key));
  EXPECT_EQ(20, *ms.find(key));
  EXPECT_EQ(20, *ms.lower_bound(key));
  EXPECT_TRUE(ms.upper_bound(key) == ms.end());
}
