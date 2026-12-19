// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 模块 bughunt round2 探针 2：distance/advance/next/prev + 归一入口 + traits
#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/container/container.hpp>


#include <cstdio>
#include <cstddef>
#include <vector>
#include <list>
#include <deque>
#include <sstream>
#include <iterator>


typedef ::std::vector<int> host_int_vector;
typedef ::std::vector<int>::iterator host_vector_iterator;
typedef ::std::list<int>::iterator host_list_iterator;
typedef ::std::input_iterator_tag host_input_category;
typedef ::std::forward_iterator_tag host_forward_category;
typedef ::std::bidirectional_iterator_tag host_bidirectional_category;
typedef ::std::random_access_iterator_tag host_random_access_category;
typedef ::std::output_iterator_tag host_output_category;

// 计次迭代器：各档类别，记录 ++/--/+=/- 调用次数
struct Counters { int inc; int dec; int adv; int sub; Counters() : inc(0), dec(0), adv(0), sub(0) {} };
static Counters g_c;

struct InIt {
  typedef host_input_category iterator_category;
  typedef int value_type;
  typedef cxx14::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;
  int* p;
  InIt() : p(0) {}
  explicit InIt(int* x) : p(x) {}
  int& operator*() const { return *p; }
  int* operator->() const { return p; }
  InIt& operator++() { ++p; ++g_c.inc; return *this; }
  InIt operator++(int) { InIt t(*this); ++*this; return t; }
  bool operator==(const InIt& o) const { return p == o.p; }
  bool operator!=(const InIt& o) const { return p != o.p; }
};
struct FwIt : InIt {
  typedef host_forward_category iterator_category;
  FwIt() {}
  explicit FwIt(int* x) : InIt(x) {}
};
struct BiIt : InIt {
  typedef host_bidirectional_category iterator_category;
  BiIt() {}
  explicit BiIt(int* x) : InIt(x) {}
  BiIt& operator--() { --p; ++g_c.dec; return *this; }
  BiIt operator--(int) { BiIt t(*this); --*this; return t; }
};
struct RaIt : InIt {
  typedef host_random_access_category iterator_category;
  RaIt() {}
  explicit RaIt(int* x) : InIt(x) {}
  RaIt& operator+=(cxx14::ptrdiff_t n) { p += n; ++g_c.adv; return *this; }
  RaIt& operator-=(cxx14::ptrdiff_t n) { p -= n; ++g_c.adv; return *this; }
  RaIt operator+(cxx14::ptrdiff_t n) const { RaIt t(*this); t += n; return t; }
  RaIt operator-(cxx14::ptrdiff_t n) const { RaIt t(*this); t -= n; return t; }
  cxx14::ptrdiff_t operator-(const RaIt& o) const { ++g_c.sub; return p - o.p; }
  RaIt& operator--() { --p; ++g_c.dec; return *this; }
  RaIt operator--(int) { RaIt t(*this); --*this; return t; }
  bool operator<(const RaIt& o) const { return p < o.p; }
  bool operator>(const RaIt& o) const { return p > o.p; }
  bool operator<=(const RaIt& o) const { return p <= o.p; }
  bool operator>=(const RaIt& o) const { return p >= o.p; }
  int& operator[](cxx14::ptrdiff_t n) const { return p[n]; }
};
// 派生自 std tag 的宿主 tag（HUNT-R2-B-01）
struct MyRaTag : host_random_access_category {};
struct DerivedTagIt {
  typedef MyRaTag iterator_category;
  typedef int value_type;
  typedef cxx14::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;
  int* p;
  DerivedTagIt() : p(0) {}
  explicit DerivedTagIt(int* x) : p(x) {}
  int& operator*() const { return *p; }
  int* operator->() const { return p; }
  DerivedTagIt& operator++() { ++p; return *this; }
  DerivedTagIt operator++(int) { DerivedTagIt t(*this); ++*this; return t; }
  DerivedTagIt& operator--() { --p; return *this; }
  DerivedTagIt operator--(int) { DerivedTagIt t(*this); --*this; return t; }
  DerivedTagIt& operator+=(cxx14::ptrdiff_t n) { p += n; return *this; }
  DerivedTagIt operator+(cxx14::ptrdiff_t n) const { DerivedTagIt t(*this); t += n; return t; }
  DerivedTagIt operator-(cxx14::ptrdiff_t n) const { DerivedTagIt t(*this); t.p -= n; return t; }
  cxx14::ptrdiff_t operator-(const DerivedTagIt& o) const { return p - o.p; }
  bool operator==(const DerivedTagIt& o) const { return p == o.p; }
  bool operator!=(const DerivedTagIt& o) const { return p != o.p; }
  bool operator<(const DerivedTagIt& o) const { return p < o.p; }
};
// 本库 tag 派生用户 tag（应原样保留）
struct MyCxxTag : cxx14::random_access_iterator_tag {};
struct DerivedCxxTagIt : RaIt {
  typedef MyCxxTag iterator_category;
};

TEST(HuntR2IteratorOps, DistanceAdvance) {
  int a[6] = {0, 1, 2, 3, 4, 5};
  g_c = Counters();
  InIt in1(a), in2(a + 5);
  EXPECT_TRUE(cxx14::distance(in1, in2) == 5);
  EXPECT_TRUE(g_c.inc == 5);
  g_c = Counters();
  cxx14::advance(in1, 3);
  EXPECT_TRUE(in1 == InIt(a + 3));
  EXPECT_TRUE(g_c.inc == 3);
  g_c = Counters();
  cxx14::advance(in1, 0);
  EXPECT_TRUE(g_c.inc == 0);

  g_c = Counters();
  FwIt f1(a), f2(a + 4);
  EXPECT_TRUE(cxx14::distance(f1, f2) == 4);
  EXPECT_TRUE(g_c.inc == 4);

  g_c = Counters();
  BiIt b1(a + 5), b2(a + 1);
  EXPECT_TRUE(cxx14::distance(b2, b1) == 4);
  EXPECT_TRUE(g_c.inc == 4);
  g_c = Counters();
  cxx14::advance(b1, -3);
  EXPECT_TRUE(b1 == BiIt(a + 2));
  EXPECT_TRUE(g_c.dec == 3);
  g_c = Counters();
  cxx14::advance(b1, 0);
  EXPECT_TRUE(g_c.inc == 0 && g_c.dec == 0);

  g_c = Counters();
  RaIt r1(a), r2(a + 5);
  EXPECT_TRUE(cxx14::distance(r1, r2) == 5);
  EXPECT_TRUE(g_c.sub == 1);
  EXPECT_TRUE(g_c.inc == 0);
  g_c = Counters();
  cxx14::advance(r1, 4);
  EXPECT_TRUE(r1 == RaIt(a + 4));
  EXPECT_TRUE(g_c.adv == 1);
  g_c = Counters();
  cxx14::advance(r1, -2);
  EXPECT_TRUE(r1 == RaIt(a + 2));

  // next/prev 默认 n=1
  EXPECT_TRUE(*cxx14::next(r1) == *RaIt(a + 3));
  EXPECT_TRUE(*cxx14::next(r1, 2) == *RaIt(a + 4));
  EXPECT_TRUE(*cxx14::prev(r1) == *RaIt(a + 1));
  EXPECT_TRUE(*cxx14::prev(r1, 2) == *RaIt(a + 0));
  EXPECT_TRUE(*cxx14::next(b1) == *BiIt(a + 3));
  EXPECT_TRUE(*cxx14::prev(b1) == *BiIt(a + 1));
  EXPECT_TRUE(*cxx14::next(f1) == *FwIt(a + 1));

  // 空区间/单元素
  EXPECT_TRUE(cxx14::distance(r1, r1) == 0);
  EXPECT_TRUE(cxx14::distance(f1, f1) == 0);
  EXPECT_TRUE(cxx14::distance(b1, b1) == 0);
  EXPECT_TRUE(cxx14::distance(in1, in1) == 0);

  // 宿主 std 迭代器
  host_int_vector v(6, 1);
  EXPECT_TRUE(cxx14::distance(v.begin(), v.end()) == 6);
  std::list<int> l(4, 2);
  EXPECT_TRUE(cxx14::distance(l.begin(), l.end()) == 4);
  std::deque<int> dq(3, 3);
  EXPECT_TRUE(cxx14::distance(dq.begin(), dq.end()) == 3);
  std::istringstream in("1 2 3 4");
  std::istream_iterator<int> ii(in), ie;
  EXPECT_TRUE(cxx14::distance(ii, ie) == 4);
  std::istringstream sin("xyz");
  std::istreambuf_iterator<char> sb(sin), sbe;
  EXPECT_TRUE(cxx14::distance(sb, sbe) == 3);
  // 宿主 bidi 负向 advance
  host_list_iterator li = l.end();
  cxx14::advance(li, -2);
  EXPECT_TRUE(*li == 2);
  host_vector_iterator vi = v.begin();
  cxx14::advance(vi, 5);
  EXPECT_TRUE(vi == v.begin() + 5);

  // 派生宿主 tag（HUNT-R2-B-01）
  DerivedTagIt d1(a), d2(a + 5);
  EXPECT_TRUE(cxx14::distance(d1, d2) == 5);
  cxx14::advance(d1, 2);
  EXPECT_TRUE(d1 == DerivedTagIt(a + 2));
  EXPECT_TRUE(*cxx14::next(d1) == 3);

  // 派生本库 tag
  DerivedCxxTagIt c1;
  c1.p = a;
  DerivedCxxTagIt c2;
  c2.p = a + 3;
  EXPECT_TRUE(cxx14::distance(c1, c2) == 3);
  cxx14::advance(c1, 2);
  EXPECT_TRUE(c1.p == a + 2);
}

TEST(HuntR2IteratorOps, NormalizeEntries) {
  // exact 宿主 tag → 本库 tag
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_input_category>::type,
                        cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_forward_category>::type,
                        cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_bidirectional_category>::type,
                        cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_random_access_category>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_output_category>::type,
                        cxx14::output_iterator_tag>::value));
  // 派生宿主 tag → 最派生类别
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<MyRaTag>::type,
                        cxx14::random_access_iterator_tag>::value));
  // 本库 tag / 派生本库 tag 原样
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<cxx14::random_access_iterator_tag>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<MyCxxTag>::type, MyCxxTag>::value));
  // 非类 tag 原样
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<int>::type, int>::value));

  // iterator_category_t
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<int*>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<const int*>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<InIt>::type,
                        cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<DerivedTagIt>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<host_vector_iterator>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<cxx14::vector<int>::iterator>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<DerivedCxxTagIt>::type,
                        MyCxxTag>::value));

  // 值入口
  int a[2];
  RaIt r(a);
  cxx14::random_access_iterator_tag t1 = cxx14::normalize_iterator_category(r);
  (void)t1;
  host_int_vector v;
  cxx14::random_access_iterator_tag t2 = cxx14::normalize_iterator_category(v.begin());
  (void)t2;
  DerivedTagIt d(a);
  cxx14::random_access_iterator_tag t3 = cxx14::normalize_iterator_category(d);
  (void)t3;
}

TEST(HuntR2IteratorOps, TraitsMatrix) {
  // 指针
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::difference_type, cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<const int*>::reference, const int&>::value));
  // 适配器五件套
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::reverse_iterator<int*> >::iterator_category,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::reverse_iterator<int*> >::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::move_iterator<int*> >::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::back_insert_iterator<host_int_vector > >::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::istream_iterator<int> >::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::ostream_iterator<int> >::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::istreambuf_iterator<char> >::value_type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::ostreambuf_iterator<char> >::value_type, void>::value));
  // 宿主转发
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<host_list_iterator>::iterator_category,
                        host_bidirectional_category>::value));
}

TEST(HuntR2IteratorOps, MixedAdapters) {
  // cxx14 容器迭代器（iterator 与 const_iterator 不同型）上的 reverse_iterator 跨 const 操作
  cxx14::vector<int> v;
  for (int i = 0; i < 5; ++i) v.push_back(i);
  typedef cxx14::reverse_iterator<cxx14::vector<int>::iterator> RI;
  typedef cxx14::reverse_iterator<cxx14::vector<int>::const_iterator> CRI;
  RI r(v.end());
  CRI cr(v.cend());
  EXPECT_TRUE(*r == 4);
  EXPECT_TRUE(*cr == 4);
  EXPECT_TRUE(r == cr);
  EXPECT_TRUE(cr == r);
  EXPECT_TRUE(r - cr == 0);
  EXPECT_TRUE(cr - r == 0);
  EXPECT_TRUE(!(r < cr));
  EXPECT_TRUE(!(cr < r));
  RI r2(v.begin() + 2);
  EXPECT_TRUE(r - r2 == -3);
  EXPECT_TRUE(r2 - r == 3);
  EXPECT_TRUE(r < r2);
  EXPECT_TRUE(r2 > r);

  // reverse_iterator 套 reverse_iterator
  typedef cxx14::reverse_iterator<int*> PRI;
  int a[3] = {1, 2, 3};
  PRI pr(a + 3);
  cxx14::reverse_iterator<PRI> rr(pr);
  EXPECT_TRUE(rr.base() == pr);

  // cxx14 容器迭代器的 move_iterator
  cxx14::move_iterator<cxx14::vector<int>::iterator> mi(v.begin());
  EXPECT_TRUE(*mi == 0);
  EXPECT_TRUE(mi.base() == v.begin());
  ++mi;
  EXPECT_TRUE(mi.base() == v.begin() + 1);
}

