// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区：emplace/emplace_hint 0~8 元返回类型与转发语义
// 全族审计（HUNT-EX-EM-01 修复配套）。
//
// 背景：`unordered_multiset::emplace` 的 const& 8 元重载历史上把 multi 容器的
// iterator 返回值误存为 `pair<iterator,bool>`（实例化即编译失败，HUNT-EX-EM-01）。
// 本用例把 set/multiset/map/multimap 与四个 unordered_* 的 const& / 非 const&
// emplace + emplace_hint 1~8 元 **全部实例化并运行**：
//   * unique 容器（set/unordered_set/map/unordered_map）返回 pair<iterator,bool>，
//     首插 second=true、重复插入 second=false；
//   * multi 容器（multiset/unordered_multiset/map 系 multi）返回 iterator，指向
//     新插入元素；
//   * 非 const 左值与 const 左值分别命中非 const 引用档 / const& 档，值转发正确。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

// 0~8 元定长构造载体：value = 各实参之和，便于校验转发值。
struct E
{
  E(int a) : v(a) { }
  E(int a, int b) : v(a + b) { }
  E(int a, int b, int c) : v(a + b + c) { }
  E(int a, int b, int c, int d) : v(a + b + c + d) { }
  E(int a, int b, int c, int d, int e) : v(a + b + c + d + e) { }
  E(int a, int b, int c, int d, int e, int f) : v(a + b + c + d + e + f) { }
  E(int a, int b, int c, int d, int e, int f, int g) : v(a + b + c + d + e + f + g) { }
  E(int a, int b, int c, int d, int e, int f, int g, int h) : v(a + b + c + d + e + f + g + h) { }
  E(const E& o) : v(o.v) { }
  E& operator=(const E& o) { v = o.v; return *this; }
  int v;
};
inline bool operator<(const E& l, const E& r) { return l.v < r.v; }
struct EHash { std::size_t operator()(const E& e) const { return static_cast<std::size_t>(e.v); } };
struct EEq { bool operator()(const E& l, const E& r) const { return l.v == r.v; } };

typedef cxx14::set<E> ESet;
typedef cxx14::multiset<E> EMultiSet;
typedef cxx14::map<int, E> EMap;
typedef cxx14::multimap<int, E> EMultiMap;
typedef cxx14::unordered_set<E, EHash, EEq> EUSet;
typedef cxx14::unordered_multiset<E, EHash, EEq> EUMultiSet;
typedef cxx14::unordered_map<int, E> EUMap;
typedef cxx14::unordered_multimap<int, E> EUMultiMap;
} // namespace

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, SetUniqueAllArities)
{
  int a10 = 10;
  const int c10 = 10;
  int a20 = 20;
  const int c20 = 20;
  int a21 = 21;
  const int c21 = 21;
  int a30 = 30;
  const int c30 = 30;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a40 = 40;
  const int c40 = 40;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a50 = 50;
  const int c50 = 50;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a60 = 60;
  const int c60 = 60;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a70 = 70;
  const int c70 = 70;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a80 = 80;
  const int c80 = 80;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef ESet C;
  {
    C c;
    // const& 1 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c10);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(10, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c10);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(10, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a10);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(10, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c10);
    EXPECT_EQ(10, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a10);
    EXPECT_EQ(10, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 2 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c20, c21);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(41, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c20, c21);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(41, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a20, a21);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(41, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c20, c21);
    EXPECT_EQ(41, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a20, a21);
    EXPECT_EQ(41, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 3 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c30, c31, c32);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(93, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c30, c31, c32);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(93, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a30, a31, a32);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(93, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c30, c31, c32);
    EXPECT_EQ(93, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a30, a31, a32);
    EXPECT_EQ(93, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 4 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c40, c41, c42, c43);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(166, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c40, c41, c42, c43);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(166, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a40, a41, a42, a43);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(166, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c40, c41, c42, c43);
    EXPECT_EQ(166, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a40, a41, a42, a43);
    EXPECT_EQ(166, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 5 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(260, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(260, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a50, a51, a52, a53, a54);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(260, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c50, c51, c52, c53, c54);
    EXPECT_EQ(260, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a50, a51, a52, a53, a54);
    EXPECT_EQ(260, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 6 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(375, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(375, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a60, a61, a62, a63, a64, a65);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(375, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 7 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(511, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(511, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a70, a71, a72, a73, a74, a75, a76);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(511, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 8 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(668, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(668, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(668, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, UnorderedSetUniqueAllArities)
{
  int a10 = 10;
  const int c10 = 10;
  int a20 = 20;
  const int c20 = 20;
  int a21 = 21;
  const int c21 = 21;
  int a30 = 30;
  const int c30 = 30;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a40 = 40;
  const int c40 = 40;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a50 = 50;
  const int c50 = 50;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a60 = 60;
  const int c60 = 60;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a70 = 70;
  const int c70 = 70;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a80 = 80;
  const int c80 = 80;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EUSet C;
  {
    C c;
    // const& 1 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c10);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(10, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c10);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(10, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a10);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(10, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c10);
    EXPECT_EQ(10, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a10);
    EXPECT_EQ(10, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 2 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c20, c21);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(41, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c20, c21);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(41, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a20, a21);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(41, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c20, c21);
    EXPECT_EQ(41, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a20, a21);
    EXPECT_EQ(41, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 3 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c30, c31, c32);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(93, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c30, c31, c32);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(93, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a30, a31, a32);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(93, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c30, c31, c32);
    EXPECT_EQ(93, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a30, a31, a32);
    EXPECT_EQ(93, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 4 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c40, c41, c42, c43);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(166, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c40, c41, c42, c43);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(166, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a40, a41, a42, a43);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(166, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c40, c41, c42, c43);
    EXPECT_EQ(166, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a40, a41, a42, a43);
    EXPECT_EQ(166, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 5 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(260, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(260, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a50, a51, a52, a53, a54);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(260, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c50, c51, c52, c53, c54);
    EXPECT_EQ(260, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a50, a51, a52, a53, a54);
    EXPECT_EQ(260, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 6 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(375, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(375, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a60, a61, a62, a63, a64, a65);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(375, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 7 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(511, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(511, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a70, a71, a72, a73, a74, a75, a76);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(511, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
  {
    C c;
    // const& 8 元：返回 pair<iterator,bool>，首插 true、重复 false。
    cxx14::pair<C::iterator, bool> r = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(668, r.first->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    r = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_FALSE(r.second);
    EXPECT_EQ(668, r.first->v);
    // 非 const 左值同元数：命中非 const 引用档，语义一致。
    C c2;
    cxx14::pair<C::iterator, bool> r2 = c2.emplace(a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_TRUE(r2.second);
    EXPECT_EQ(668, r2.first->v);
    EXPECT_TRUE(c2.size() == 1);
    // emplace_hint const&/非 const 同元数：返回 iterator 且指向元素。
    C::iterator h = c2.emplace_hint(c2.begin(), c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, h2->v);
    // unique：同值重复插入被拒绝，size 仍为 1。
    EXPECT_EQ(static_cast<std::size_t>(1), c2.size());
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, MultisetMultiAllArities)
{
  int a10 = 10;
  const int c10 = 10;
  int a20 = 20;
  const int c20 = 20;
  int a21 = 21;
  const int c21 = 21;
  int a30 = 30;
  const int c30 = 30;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a40 = 40;
  const int c40 = 40;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a50 = 50;
  const int c50 = 50;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a60 = 60;
  const int c60 = 60;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a70 = 70;
  const int c70 = 70;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a80 = 80;
  const int c80 = 80;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EMultiSet C;
  {
    C c;
    // const& 1 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c10);
    EXPECT_EQ(10, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c10);
    EXPECT_EQ(10, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a10);
    EXPECT_EQ(10, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c10);
    EXPECT_EQ(10, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a10);
    EXPECT_EQ(10, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 2 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c20, c21);
    EXPECT_EQ(41, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c20, c21);
    EXPECT_EQ(41, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a20, a21);
    EXPECT_EQ(41, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c20, c21);
    EXPECT_EQ(41, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a20, a21);
    EXPECT_EQ(41, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 3 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c30, c31, c32);
    EXPECT_EQ(93, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c30, c31, c32);
    EXPECT_EQ(93, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a30, a31, a32);
    EXPECT_EQ(93, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c30, c31, c32);
    EXPECT_EQ(93, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a30, a31, a32);
    EXPECT_EQ(93, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 4 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c40, c41, c42, c43);
    EXPECT_EQ(166, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c40, c41, c42, c43);
    EXPECT_EQ(166, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a40, a41, a42, a43);
    EXPECT_EQ(166, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c40, c41, c42, c43);
    EXPECT_EQ(166, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a40, a41, a42, a43);
    EXPECT_EQ(166, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 5 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_EQ(260, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_EQ(260, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a50, a51, a52, a53, a54);
    EXPECT_EQ(260, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c50, c51, c52, c53, c54);
    EXPECT_EQ(260, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a50, a51, a52, a53, a54);
    EXPECT_EQ(260, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 6 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 7 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 8 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, UnorderedMultisetMultiAllArities)
{
  int a10 = 10;
  const int c10 = 10;
  int a20 = 20;
  const int c20 = 20;
  int a21 = 21;
  const int c21 = 21;
  int a30 = 30;
  const int c30 = 30;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a40 = 40;
  const int c40 = 40;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a50 = 50;
  const int c50 = 50;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a60 = 60;
  const int c60 = 60;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a70 = 70;
  const int c70 = 70;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a80 = 80;
  const int c80 = 80;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EUMultiSet C;
  {
    C c;
    // const& 1 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c10);
    EXPECT_EQ(10, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c10);
    EXPECT_EQ(10, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a10);
    EXPECT_EQ(10, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c10);
    EXPECT_EQ(10, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a10);
    EXPECT_EQ(10, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 2 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c20, c21);
    EXPECT_EQ(41, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c20, c21);
    EXPECT_EQ(41, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a20, a21);
    EXPECT_EQ(41, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c20, c21);
    EXPECT_EQ(41, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a20, a21);
    EXPECT_EQ(41, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 3 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c30, c31, c32);
    EXPECT_EQ(93, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c30, c31, c32);
    EXPECT_EQ(93, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a30, a31, a32);
    EXPECT_EQ(93, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c30, c31, c32);
    EXPECT_EQ(93, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a30, a31, a32);
    EXPECT_EQ(93, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 4 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c40, c41, c42, c43);
    EXPECT_EQ(166, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c40, c41, c42, c43);
    EXPECT_EQ(166, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a40, a41, a42, a43);
    EXPECT_EQ(166, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c40, c41, c42, c43);
    EXPECT_EQ(166, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a40, a41, a42, a43);
    EXPECT_EQ(166, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 5 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_EQ(260, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c50, c51, c52, c53, c54);
    EXPECT_EQ(260, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a50, a51, a52, a53, a54);
    EXPECT_EQ(260, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c50, c51, c52, c53, c54);
    EXPECT_EQ(260, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a50, a51, a52, a53, a54);
    EXPECT_EQ(260, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 6 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c60, c61, c62, c63, c64, c65);
    EXPECT_EQ(375, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a60, a61, a62, a63, a64, a65);
    EXPECT_EQ(375, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 7 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c70, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(511, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a70, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(511, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
  {
    C c;
    // const& 8 元：返回 iterator（multi 语义），可直接迭代/取值。
    C::iterator it = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, it->v);
    EXPECT_EQ(static_cast<std::size_t>(1), c.size());
    C::iterator it2 = c.emplace(c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, it2->v);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C c2;
    C::iterator n1 = c2.emplace(a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, n1->v);
    C::iterator h = c2.emplace_hint(c2.begin(), c80, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(668, h->v);
    C::iterator h2 = c2.emplace_hint(c2.begin(), a80, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(668, h2->v);
    EXPECT_EQ(static_cast<std::size_t>(3), c2.size());
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, MapUniqueAllArities)
{
  int a21 = 21;
  const int c21 = 21;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EMap C;
  {
    C c;
    C::value_type item(1, E(11));
    const C::value_type citem(item);
    cxx14::pair<C::iterator, bool> r = c.emplace(citem);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(1, r.first->first);
    EXPECT_EQ(11, r.first->second.v);
    r = c.emplace(item);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), item);
    EXPECT_EQ(1, h->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(2, c21);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(2, r.first->first);
    EXPECT_EQ(21, r.first->second.v);
    r = c.emplace(2, c21);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 2, c21);
    EXPECT_EQ(2, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(102, a21);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(21, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 102, a21);
    EXPECT_EQ(102, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(3, c31, c32);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(3, r.first->first);
    EXPECT_EQ(63, r.first->second.v);
    r = c.emplace(3, c31, c32);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 3, c31, c32);
    EXPECT_EQ(3, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(103, a31, a32);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(63, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 103, a31, a32);
    EXPECT_EQ(103, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(4, c41, c42, c43);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(4, r.first->first);
    EXPECT_EQ(126, r.first->second.v);
    r = c.emplace(4, c41, c42, c43);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 4, c41, c42, c43);
    EXPECT_EQ(4, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(104, a41, a42, a43);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(126, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 104, a41, a42, a43);
    EXPECT_EQ(104, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(5, r.first->first);
    EXPECT_EQ(210, r.first->second.v);
    r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 5, c51, c52, c53, c54);
    EXPECT_EQ(5, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(105, a51, a52, a53, a54);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(210, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 105, a51, a52, a53, a54);
    EXPECT_EQ(105, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(6, r.first->first);
    EXPECT_EQ(315, r.first->second.v);
    r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(106, a61, a62, a63, a64, a65);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(315, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 106, a61, a62, a63, a64, a65);
    EXPECT_EQ(106, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(7, r.first->first);
    EXPECT_EQ(441, r.first->second.v);
    r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(107, a71, a72, a73, a74, a75, a76);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(441, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 107, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(107, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(8, r.first->first);
    EXPECT_EQ(588, r.first->second.v);
    r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(588, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(108, nh->first);
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, UnorderedMapUniqueAllArities)
{
  int a21 = 21;
  const int c21 = 21;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EUMap C;
  {
    C c;
    C::value_type item(1, E(11));
    const C::value_type citem(item);
    cxx14::pair<C::iterator, bool> r = c.emplace(citem);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(1, r.first->first);
    EXPECT_EQ(11, r.first->second.v);
    r = c.emplace(item);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), item);
    EXPECT_EQ(1, h->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(2, c21);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(2, r.first->first);
    EXPECT_EQ(21, r.first->second.v);
    r = c.emplace(2, c21);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 2, c21);
    EXPECT_EQ(2, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(102, a21);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(21, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 102, a21);
    EXPECT_EQ(102, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(3, c31, c32);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(3, r.first->first);
    EXPECT_EQ(63, r.first->second.v);
    r = c.emplace(3, c31, c32);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 3, c31, c32);
    EXPECT_EQ(3, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(103, a31, a32);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(63, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 103, a31, a32);
    EXPECT_EQ(103, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(4, c41, c42, c43);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(4, r.first->first);
    EXPECT_EQ(126, r.first->second.v);
    r = c.emplace(4, c41, c42, c43);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 4, c41, c42, c43);
    EXPECT_EQ(4, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(104, a41, a42, a43);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(126, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 104, a41, a42, a43);
    EXPECT_EQ(104, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(5, r.first->first);
    EXPECT_EQ(210, r.first->second.v);
    r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 5, c51, c52, c53, c54);
    EXPECT_EQ(5, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(105, a51, a52, a53, a54);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(210, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 105, a51, a52, a53, a54);
    EXPECT_EQ(105, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(6, r.first->first);
    EXPECT_EQ(315, r.first->second.v);
    r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(106, a61, a62, a63, a64, a65);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(315, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 106, a61, a62, a63, a64, a65);
    EXPECT_EQ(106, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(7, r.first->first);
    EXPECT_EQ(441, r.first->second.v);
    r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(107, a71, a72, a73, a74, a75, a76);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(441, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 107, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(107, nh->first);
  }
  {
    C c;
    cxx14::pair<C::iterator, bool> r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_TRUE(r.second);
    EXPECT_EQ(8, r.first->first);
    EXPECT_EQ(588, r.first->second.v);
    r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_FALSE(r.second);
    C::iterator h = c.emplace_hint(c.begin(), 8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, h->first);
    cxx14::pair<C::iterator, bool> nr = c.emplace(108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_TRUE(nr.second);
    EXPECT_EQ(588, nr.first->second.v);
    C::iterator nh = c.emplace_hint(c.begin(), 108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(108, nh->first);
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, MultimapMultiAllArities)
{
  int a21 = 21;
  const int c21 = 21;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EMultiMap C;
  {
    C c;
    C::value_type item(1, E(11));
    const C::value_type citem(item);
    C::iterator r = c.emplace(citem);
    EXPECT_EQ(1, r->first);
    EXPECT_EQ(11, r->second.v);
    C::iterator r2 = c.emplace(item);
    EXPECT_EQ(1, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), item);
    EXPECT_EQ(1, h->first);
  }
  {
    C c;
    C::iterator r = c.emplace(2, c21);
    EXPECT_EQ(2, r->first);
    EXPECT_EQ(21, r->second.v);
    C::iterator r2 = c.emplace(2, c21);
    EXPECT_EQ(2, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 2, c21);
    EXPECT_EQ(2, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 102, a21);
    EXPECT_EQ(102, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(3, c31, c32);
    EXPECT_EQ(3, r->first);
    EXPECT_EQ(63, r->second.v);
    C::iterator r2 = c.emplace(3, c31, c32);
    EXPECT_EQ(3, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 3, c31, c32);
    EXPECT_EQ(3, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 103, a31, a32);
    EXPECT_EQ(103, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(4, c41, c42, c43);
    EXPECT_EQ(4, r->first);
    EXPECT_EQ(126, r->second.v);
    C::iterator r2 = c.emplace(4, c41, c42, c43);
    EXPECT_EQ(4, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 4, c41, c42, c43);
    EXPECT_EQ(4, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 104, a41, a42, a43);
    EXPECT_EQ(104, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_EQ(5, r->first);
    EXPECT_EQ(210, r->second.v);
    C::iterator r2 = c.emplace(5, c51, c52, c53, c54);
    EXPECT_EQ(5, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 5, c51, c52, c53, c54);
    EXPECT_EQ(5, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 105, a51, a52, a53, a54);
    EXPECT_EQ(105, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, r->first);
    EXPECT_EQ(315, r->second.v);
    C::iterator r2 = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 106, a61, a62, a63, a64, a65);
    EXPECT_EQ(106, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, r->first);
    EXPECT_EQ(441, r->second.v);
    C::iterator r2 = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 107, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(107, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, r->first);
    EXPECT_EQ(588, r->second.v);
    C::iterator r2 = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(108, nh->first);
  }
}

// CONTRACT: container-associative:6
TEST(AssocEmplaceReturnType, UnorderedMultimapMultiAllArities)
{
  int a21 = 21;
  const int c21 = 21;
  int a31 = 31;
  const int c31 = 31;
  int a32 = 32;
  const int c32 = 32;
  int a41 = 41;
  const int c41 = 41;
  int a42 = 42;
  const int c42 = 42;
  int a43 = 43;
  const int c43 = 43;
  int a51 = 51;
  const int c51 = 51;
  int a52 = 52;
  const int c52 = 52;
  int a53 = 53;
  const int c53 = 53;
  int a54 = 54;
  const int c54 = 54;
  int a61 = 61;
  const int c61 = 61;
  int a62 = 62;
  const int c62 = 62;
  int a63 = 63;
  const int c63 = 63;
  int a64 = 64;
  const int c64 = 64;
  int a65 = 65;
  const int c65 = 65;
  int a71 = 71;
  const int c71 = 71;
  int a72 = 72;
  const int c72 = 72;
  int a73 = 73;
  const int c73 = 73;
  int a74 = 74;
  const int c74 = 74;
  int a75 = 75;
  const int c75 = 75;
  int a76 = 76;
  const int c76 = 76;
  int a81 = 81;
  const int c81 = 81;
  int a82 = 82;
  const int c82 = 82;
  int a83 = 83;
  const int c83 = 83;
  int a84 = 84;
  const int c84 = 84;
  int a85 = 85;
  const int c85 = 85;
  int a86 = 86;
  const int c86 = 86;
  int a87 = 87;
  const int c87 = 87;
  typedef EUMultiMap C;
  {
    C c;
    C::value_type item(1, E(11));
    const C::value_type citem(item);
    C::iterator r = c.emplace(citem);
    EXPECT_EQ(1, r->first);
    EXPECT_EQ(11, r->second.v);
    C::iterator r2 = c.emplace(item);
    EXPECT_EQ(1, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), item);
    EXPECT_EQ(1, h->first);
  }
  {
    C c;
    C::iterator r = c.emplace(2, c21);
    EXPECT_EQ(2, r->first);
    EXPECT_EQ(21, r->second.v);
    C::iterator r2 = c.emplace(2, c21);
    EXPECT_EQ(2, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 2, c21);
    EXPECT_EQ(2, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 102, a21);
    EXPECT_EQ(102, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(3, c31, c32);
    EXPECT_EQ(3, r->first);
    EXPECT_EQ(63, r->second.v);
    C::iterator r2 = c.emplace(3, c31, c32);
    EXPECT_EQ(3, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 3, c31, c32);
    EXPECT_EQ(3, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 103, a31, a32);
    EXPECT_EQ(103, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(4, c41, c42, c43);
    EXPECT_EQ(4, r->first);
    EXPECT_EQ(126, r->second.v);
    C::iterator r2 = c.emplace(4, c41, c42, c43);
    EXPECT_EQ(4, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 4, c41, c42, c43);
    EXPECT_EQ(4, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 104, a41, a42, a43);
    EXPECT_EQ(104, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(5, c51, c52, c53, c54);
    EXPECT_EQ(5, r->first);
    EXPECT_EQ(210, r->second.v);
    C::iterator r2 = c.emplace(5, c51, c52, c53, c54);
    EXPECT_EQ(5, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 5, c51, c52, c53, c54);
    EXPECT_EQ(5, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 105, a51, a52, a53, a54);
    EXPECT_EQ(105, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, r->first);
    EXPECT_EQ(315, r->second.v);
    C::iterator r2 = c.emplace(6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 6, c61, c62, c63, c64, c65);
    EXPECT_EQ(6, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 106, a61, a62, a63, a64, a65);
    EXPECT_EQ(106, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, r->first);
    EXPECT_EQ(441, r->second.v);
    C::iterator r2 = c.emplace(7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 7, c71, c72, c73, c74, c75, c76);
    EXPECT_EQ(7, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 107, a71, a72, a73, a74, a75, a76);
    EXPECT_EQ(107, nh->first);
  }
  {
    C c;
    C::iterator r = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, r->first);
    EXPECT_EQ(588, r->second.v);
    C::iterator r2 = c.emplace(8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, r2->first);
    EXPECT_EQ(static_cast<std::size_t>(2), c.size());
    C::iterator h = c.emplace_hint(c.begin(), 8, c81, c82, c83, c84, c85, c86, c87);
    EXPECT_EQ(8, h->first);
    C::iterator nh = c.emplace_hint(c.begin(), 108, a81, a82, a83, a84, a85, a86, a87);
    EXPECT_EQ(108, nh->first);
  }
}
