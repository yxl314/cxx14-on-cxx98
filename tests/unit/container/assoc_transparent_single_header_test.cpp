// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联容器半区：透明特化 <void> 的「容器单头 + C++98 档」单元测试。
//
// 1.1.10 P0-3（契约 container-associative.md #47）：9 个透明 <void> 特化
// （`less<void>` + `greater/equal_to/not_equal_to/less_equal/greater_equal/
// logical_and/logical_or/logical_not` 的 `<void>` 特化）已迁入
// `detail/container/functional.hpp`，因此只包含容器公开聚合头
// `<cxx14/container/container.hpp>`（不包含 `<cxx14/functional/functional.hpp>`
// 或 `<cxx14/cxx14.hpp>`）即可使用 `cxx14::less<>` 等透明比较器；这些特化本身
// 是纯 C++98 可编译代码，故本文件以 C++98 档锁定「容器聚合头可达性」与
// 异构查找行为。
//
// 说明：只经容器公开聚合头（测试纯度 R1）；不引任何 detail 头/实现宏；
// 不依赖平台/编译器宏。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

typedef cxx14::map<int, int, cxx14::less<> > LessMap;
typedef cxx14::set<int, cxx14::greater<> > GreaterSet;
typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<> > EqUSet;
typedef cxx14::multimap<int, int, cxx14::less<> > LessMultiMap;

} // namespace

// C++98 档：容器单头即可用 less<>/greater<>/equal_to<> 并启用异构查找。
// CONTRACT: container-associative:47
TEST(AssocTransparentSingleHeader, MapLessVoidHeterogeneousFindInCxx98)
{
  // 具体类型主模板（非透明）仍照旧可用。
  cxx14::map<int, int> __plain;
  __plain[1] = 10;
  __plain[2] = 20;
  EXPECT_EQ(__plain.find(2)->second, 20);

  // less<> 透明查找：long 键直接参与重载。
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

  // multimap 同形。
  LessMultiMap __mm;
  __mm.insert(cxx14::make_pair(1, 10));
  __mm.insert(cxx14::make_pair(1, 20));
  __mm.insert(cxx14::make_pair(2, 30));
  EXPECT_EQ(__mm.count(1L), static_cast<LessMultiMap::size_type>(2));
  EXPECT_EQ(__mm.lower_bound(2L)->first, 2);
}

TEST(AssocTransparentSingleHeader, SetGreaterVoidAndUnorderedEqualVoidInCxx98)
{
  // set + greater<>：降序 + 异构查找。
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

  // unordered_set + hash + equal_to<>：C++98 档异构键查找。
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
