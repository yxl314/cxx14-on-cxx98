// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

typedef cxx14::map<int, int, cxx14::less<> > LessMap;
typedef cxx14::set<int, cxx14::greater<> > GreaterSet;
typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<> > EqUSet;
typedef cxx14::multimap<int, int, cxx14::less<> > LessMultiMap;

}

TEST(AssocTransparentSingleHeader, MapLessVoidHeterogeneousFindInCxx98)
{
  cxx14::map<int, int> __plain;
  __plain[1] = 10;
  __plain[2] = 20;
  EXPECT_EQ(__plain.find(2)->second, 20);

  LessMap __m;
  __m[1] = 10;
  __m[2] = 20;
  __m[3] = 30;
  LessMap::iterator __it = __m.find(2L);
  EXPECT_TRUE(__it != __m.end());
  EXPECT_EQ(__it->first, 2);
  EXPECT_EQ(__it->second, 20);
  EXPECT_TRUE(__m.find(9L) == __m.end());
  EXPECT_EQ(__m.count(3L), static_cast<LessMap::size_type>(1));
  EXPECT_EQ(__m.lower_bound(2L)->first, 2);
  EXPECT_EQ(__m.upper_bound(2L)->first, 3);

  cxx14::pair<LessMap::iterator, LessMap::iterator> __range =
      __m.equal_range(2L);
  EXPECT_EQ(__range.first->first, 2);
  EXPECT_EQ(__range.second->first, 3);

  LessMultiMap __mm;
  __mm.insert(cxx14::make_pair(1, 10));
  __mm.insert(cxx14::make_pair(1, 20));
  __mm.insert(cxx14::make_pair(2, 30));
  EXPECT_EQ(__mm.count(1L), static_cast<LessMultiMap::size_type>(2));
  EXPECT_EQ(__mm.lower_bound(2L)->first, 2);
}

TEST(AssocTransparentSingleHeader, SetGreaterVoidAndUnorderedEqualVoidInCxx98)
{
  cxx14::set<int> __plain_set;
  __plain_set.insert(1);
  __plain_set.insert(2);
  EXPECT_EQ(*__plain_set.begin(), 1);

  GreaterSet __s;
  __s.insert(1);
  __s.insert(2);
  __s.insert(3);
  EXPECT_EQ(*__s.begin(), 3);
  EXPECT_TRUE(__s.find(2L) != __s.end());
  EXPECT_EQ(*__s.find(2L), 2);
  EXPECT_TRUE(__s.find(7L) == __s.end());
  EXPECT_EQ(__s.count(1L), static_cast<GreaterSet::size_type>(1));

  EqUSet __us;
  __us.insert(1);
  __us.insert(2);
  __us.insert(3);
  EXPECT_TRUE(__us.find(2L) != __us.end());
  EXPECT_EQ(*__us.find(2L), 2);
  EXPECT_EQ(__us.count(3L), static_cast<EqUSet::size_type>(1));
  EXPECT_TRUE(__us.find(9L) == __us.end());
}

TEST(AssocTransparentSingleHeader, TransparentObjectsUsableInCxx98)
{
  cxx14::less<> __less;
  cxx14::greater<> __greater;
  cxx14::equal_to<> __eq;
  cxx14::logical_and<> __and;
  cxx14::less<int> __plain_less;

  EXPECT_TRUE(__less(1, 2L));
  EXPECT_FALSE(__less(2, 1L));
  EXPECT_TRUE(__greater(2L, 1));
  EXPECT_TRUE(__eq(2, 2L));
  EXPECT_TRUE(__and(1, 2));
  EXPECT_TRUE(__plain_less(1, 2));
}
