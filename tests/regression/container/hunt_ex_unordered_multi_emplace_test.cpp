// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-EX-EM-01 —— 关联/无序容器 8 元 emplace/emplace_hint 返回类型。
//
// 缺陷行为（修复前）：`unordered_multiset::emplace` 的 const& 8 元重载把 multi
// hashtable 的 iterator 返回值误存为 `cxx14::pair<iterator, bool>`，任何对该重载
// 的实例化都会编译失败（base f7fca533 起即存在；默认/INFRA 测试从未实例化它，
// 故门禁全绿但公开重载不可用）。
//
// 修复后固化：
//   * 8 元 const& / 非 const& emplace 与 emplace_hint 在 unordered_multiset 上
//     返回 iterator（multi 语义），指向新插入元素且允许同键重复插入；
//   * 同族 multi 容器（multiset / multimap / unordered_multimap）8 元档同样返回
//     iterator；unique 容器（set / map / unordered_set / unordered_map）8 元档
//     返回 pair<iterator, bool>，首插 true、重复插入 false。
// 回归用例不使用 CONTRACT 标记；纯 C++98 + gtest 1.8.1，只使用公开聚合头。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

// 8 元定长构造载体：value = 各实参之和（校验实参转发）。
struct E
{
  E(int a) : v(a) { }
  E(int a, int b) : v(a + b) { }
  E(int a, int b, int c) : v(a + b + c) { }
  E(int a, int b, int c, int d) : v(a + b + c + d) { }
  E(int a, int b, int c, int d, int e) : v(a + b + c + d + e) { }
  E(int a, int b, int c, int d, int e, int f) : v(a + b + c + d + e + f) { }
  E(int a, int b, int c, int d, int e, int f, int g)
      : v(a + b + c + d + e + f + g) { }
  E(int a, int b, int c, int d, int e, int f, int g, int h)
      : v(a + b + c + d + e + f + g + h) { }
  E(const E& o) : v(o.v) { }
  E& operator=(const E& o) { v = o.v; return *this; }
  int v;
};
inline bool operator<(const E& l, const E& r) { return l.v < r.v; }
struct EHash
{
  std::size_t operator()(const E& e) const
  { return static_cast<std::size_t>(e.v); }
};
struct EEq
{
  bool operator()(const E& l, const E& r) const { return l.v == r.v; }
};

} // namespace

// REGRESSION: HUNT-EX-EM-01
TEST(ContainerRegression, HuntExEm01UnorderedMultisetEmplace8ReturnsIterator)
{
  typedef cxx14::unordered_multiset<E, EHash, EEq> Set;
  Set values;
  const int c = 1;
  int a = 1;

  // const& 8 元：修复前编译失败（误用 pair<iterator,bool>）；修复后返回 iterator。
  Set::iterator it = values.emplace(c, c, c, c, c, c, c, c);
  EXPECT_EQ(8, it->v);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());

  // multi 语义：同键/同值可重复插入，size 递增且返回新元素 iterator。
  Set::iterator again = values.emplace(c, c, c, c, c, c, c, c);
  EXPECT_EQ(8, again->v);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  // 非 const 左值 8 元：命中非 const 引用档，返回类型同样为 iterator。
  Set::iterator nc = values.emplace(a, a, a, a, a, a, a, a);
  EXPECT_EQ(8, nc->v);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
}

// REGRESSION: HUNT-EX-EM-01
TEST(ContainerRegression, HuntExEm01UnorderedMultisetEmplaceHint8ReturnsIterator)
{
  typedef cxx14::unordered_multiset<E, EHash, EEq> Set;
  Set values;
  const int c = 1;

  Set::iterator it = values.emplace_hint(values.begin(), c, c, c, c, c, c, c, c);
  EXPECT_EQ(8, it->v);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());

  int a = 1;
  Set::iterator it2 = values.emplace_hint(values.begin(), a, a, a, a, a, a, a, a);
  EXPECT_EQ(8, it2->v);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

// REGRESSION: HUNT-EX-EM-01
TEST(ContainerRegression, HuntExEm01MultiFamily8EmplaceReturnsIterator)
{
  const int c = 1;
  int a = 1;

  // multiset：8 元 const& / 非 const& emplace 与 emplace_hint 均返回 iterator。
  {
    cxx14::multiset<E> values;
    cxx14::multiset<E>::iterator it = values.emplace(c, c, c, c, c, c, c, c);
    EXPECT_EQ(8, it->v);
    cxx14::multiset<E>::iterator h =
        values.emplace_hint(values.begin(), c, c, c, c, c, c, c, c);
    EXPECT_EQ(8, h->v);
    cxx14::multiset<E>::iterator nc = values.emplace(a, a, a, a, a, a, a, a);
    EXPECT_EQ(8, nc->v);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  }
  // multimap：8 元（key + 7 个 mapped 实参）返回 iterator，键值转发正确。
  {
    cxx14::multimap<int, E> values;
    cxx14::multimap<int, E>::iterator it =
        values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_EQ(1, it->first);
    EXPECT_EQ(7, it->second.v);
    cxx14::multimap<int, E>::iterator h =
        values.emplace_hint(values.begin(), 2, c, c, c, c, c, c, c);
    EXPECT_EQ(2, h->first);
    EXPECT_EQ(7, h->second.v);
    cxx14::multimap<int, E>::iterator nc =
        values.emplace(3, a, a, a, a, a, a, a);
    EXPECT_EQ(3, nc->first);
    EXPECT_EQ(7, nc->second.v);
  }
  // unordered_multimap：同上（multi hashtable 返回 iterator）。
  {
    cxx14::unordered_multimap<int, E> values;
    cxx14::unordered_multimap<int, E>::iterator it =
        values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_EQ(1, it->first);
    EXPECT_EQ(7, it->second.v);
    cxx14::unordered_multimap<int, E>::iterator h =
        values.emplace_hint(values.begin(), 2, c, c, c, c, c, c, c);
    EXPECT_EQ(2, h->first);
    EXPECT_EQ(7, h->second.v);
    cxx14::unordered_multimap<int, E>::iterator nc =
        values.emplace(3, a, a, a, a, a, a, a);
    EXPECT_EQ(3, nc->first);
    EXPECT_EQ(7, nc->second.v);
  }
}

// REGRESSION: HUNT-EX-EM-01
TEST(ContainerRegression, HuntExEm01UniqueFamily8EmplaceReturnsPair)
{
  const int c = 1;
  int a = 1;

  // set：8 元档返回 pair<iterator,bool>，首插 true、重复 false。
  {
    cxx14::set<E> values;
    cxx14::pair<cxx14::set<E>::iterator, bool> r =
        values.emplace(c, c, c, c, c, c, c, c);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(8, r.first->v);
    r = values.emplace(c, c, c, c, c, c, c, c);
    EXPECT_FALSE(r.second);
    cxx14::set<E>::iterator h =
        values.emplace_hint(values.begin(), a, a, a, a, a, a, a, a);
    EXPECT_EQ(8, h->v);
  }
  // map：8 元（key + 7 个 mapped 实参）返回 pair<iterator,bool>，重复键 false。
  {
    cxx14::map<int, E> values;
    cxx14::pair<cxx14::map<int, E>::iterator, bool> r =
        values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(1, r.first->first);
    EXPECT_EQ(7, r.first->second.v);
    r = values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_FALSE(r.second);
    cxx14::map<int, E>::iterator h =
        values.emplace_hint(values.begin(), 2, a, a, a, a, a, a, a);
    EXPECT_EQ(2, h->first);
    EXPECT_EQ(7, h->second.v);
  }
  // unordered_set / unordered_map：同 unique 语义。
  {
    cxx14::unordered_set<E, EHash, EEq> values;
    cxx14::pair<cxx14::unordered_set<E, EHash, EEq>::iterator, bool> r =
        values.emplace(c, c, c, c, c, c, c, c);
    EXPECT_TRUE(r.second);
    r = values.emplace(c, c, c, c, c, c, c, c);
    EXPECT_FALSE(r.second);
  }
  {
    cxx14::unordered_map<int, E> values;
    cxx14::pair<cxx14::unordered_map<int, E>::iterator, bool> r =
        values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(7, r.first->second.v);
    r = values.emplace(1, c, c, c, c, c, c, c);
    EXPECT_FALSE(r.second);
  }
}
