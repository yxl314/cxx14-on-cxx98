// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

typedef cxx14::queue<int> Queue;
typedef cxx14::stack<int> Stack;
typedef cxx14::priority_queue<int> Pq;
typedef cxx14::allocator<int> Alloc;
typedef cxx14::deque<int> SeqDeque;
typedef cxx14::vector<int> SeqVector;
typedef cxx14::less<int> Less;

struct ScaledCmp
{
  int scale;
  explicit ScaledCmp(int s = 1) : scale(s) { }
  bool operator()(int a, int b) const { return a * scale < b * scale; }
};

typedef cxx14::priority_queue<int, cxx14::vector<int>, ScaledCmp> ScaledPq;
typedef cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > MinPq;

struct AdlOnlyCmp
{
  AdlOnlyCmp() { }
  AdlOnlyCmp(const AdlOnlyCmp &) { }
  bool operator()(int a, int b) const { return a < b; }

private:
  AdlOnlyCmp &operator=(const AdlOnlyCmp &);
  friend void swap(AdlOnlyCmp &, AdlOnlyCmp &) { }
};
typedef cxx14::priority_queue<int, cxx14::vector<int>, AdlOnlyCmp> AdlOnlyPq;

struct AdlCountCmp
{
  static int swaps;
  AdlCountCmp() { }
  AdlCountCmp(const AdlCountCmp &) { }
  AdlCountCmp &operator=(const AdlCountCmp &) { return *this; }
  bool operator()(int a, int b) const { return a < b; }
  friend void swap(AdlCountCmp &, AdlCountCmp &) { ++swaps; }
};
int AdlCountCmp::swaps = 0;
typedef cxx14::priority_queue<int, cxx14::vector<int>, AdlCountCmp> AdlCountPq;

typedef cxx14::tag<SeqDeque> TagDeque;
typedef cxx14::tag<SeqVector> TagVector;
typedef cxx14::tag<Queue> TagQueue;
typedef cxx14::tag<Stack> TagStack;
typedef cxx14::tag<Pq> TagPq;

struct CopyCounted
{
  static int copies;
  int value;
  explicit CopyCounted(int v = 0) : value(v) { }
  CopyCounted(const CopyCounted &o) : value(o.value) { ++copies; }
  CopyCounted &operator=(const CopyCounted &o)
  {
    value = o.value;
    ++copies;
    return *this;
  }
};
int CopyCounted::copies = 0;
typedef cxx14::deque<CopyCounted> CopyDeque;
typedef cxx14::queue<CopyCounted> CopyQueue;
typedef cxx14::stack<CopyCounted> CopyStack;

}

TEST(AdaptersCtorConstraints, QueueAllocatorCtorsRejectPassArgument)
{
  Alloc a;
  Queue q1(a);
  SeqDeque d;
  Queue q2(d, a);
  Queue q0;
  Queue q3(q0, a);
  EXPECT_EQ(0u, q1.size());
  EXPECT_EQ(0u, q2.size());
  EXPECT_EQ(0u, q3.size());

  EXPECT_FALSE((cxx14::is_constructible<Queue, Alloc, void *>::value));
  EXPECT_FALSE(
      (cxx14::is_constructible<Queue, const SeqDeque &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Queue, const Queue &, Alloc, void *>::value));
}

TEST(AdaptersCtorConstraints, StackAllocatorCtorsRejectPassArgument)
{
  Alloc a;
  Stack s1(a);
  SeqDeque d;
  Stack s2(d, a);
  Stack s0;
  Stack s3(s0, a);
  EXPECT_EQ(0u, s1.size());
  EXPECT_EQ(0u, s2.size());
  EXPECT_EQ(0u, s3.size());

  EXPECT_FALSE((cxx14::is_constructible<Stack, Alloc, void *>::value));
  EXPECT_FALSE(
      (cxx14::is_constructible<Stack, const SeqDeque &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Stack, const Stack &, Alloc, void *>::value));
}

TEST(AdaptersCtorConstraints, PriorityQueueAllocatorCtorsRejectPassArgument)
{
  Alloc a;
  Pq p1(a);
  Pq p2(Less(), a);
  Pq p3(Less(), SeqVector(), a);
  Pq p0;
  Pq p4(p0, a);
  EXPECT_EQ(0u, p1.size());
  EXPECT_EQ(0u, p2.size());
  EXPECT_EQ(0u, p3.size());
  EXPECT_EQ(0u, p4.size());

  EXPECT_FALSE((cxx14::is_constructible<Pq, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Less &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Less &, const SeqVector &, Alloc,
                                         void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Pq &, Alloc, void *>::value));
}

TEST(AdaptersCtorConstraints, DefaultCompareIsPublicLessType)
{
  typedef cxx14::map<int, int> Map;
  typedef cxx14::multimap<int, int> Multimap;
  typedef cxx14::set<int> Set;
  typedef cxx14::multiset<int> Multiset;

  EXPECT_TRUE((cxx14::is_same<Map::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Multimap::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Set::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Multiset::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Pq::value_compare, cxx14::less<int> >::value));
  EXPECT_TRUE(
      (cxx14::is_same<Pq::value_compare, cxx14::container::less<int> >::value));
  EXPECT_TRUE(
      (cxx14::is_same<cxx14::container::less<int>, cxx14::less<int> >::value));

  EXPECT_TRUE((cxx14::is_same<MinPq::value_compare, cxx14::greater<int> >::value));
  EXPECT_TRUE((cxx14::is_same<ScaledPq::value_compare, ScaledCmp>::value));

  Less less_cmp;
  Map m(less_cmp);
  m[2] = 20;
  m[1] = 10;
  m[3] = 30;
  EXPECT_EQ(3u, m.size());
  EXPECT_EQ(1, m.begin()->first);
  EXPECT_EQ(10, m.begin()->second);

  Set s(less_cmp);
  s.insert(3);
  s.insert(1);
  EXPECT_EQ(2u, s.size());
  EXPECT_EQ(1, *s.begin());

  Map md;
  md[2] = 20;
  md[1] = 10;
  EXPECT_EQ(1, md.begin()->first);

  Pq pq;
  pq.push(3);
  pq.push(1);
  pq.push(2);
  EXPECT_EQ(3, pq.top());
  EXPECT_EQ(3u, pq.size());

  MinPq min_pq;
  min_pq.push(3);
  min_pq.push(1);
  min_pq.push(2);
  EXPECT_EQ(1, min_pq.top());
  EXPECT_EQ(3u, min_pq.size());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapWithDefaultLess)
{
  Pq a;
  a.push(5);
  a.push(1);
  Pq b;
  b.push(7);
  b.push(2);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());

  a.swap(b);
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());
  EXPECT_EQ(7, a.top());
  EXPECT_EQ(5, b.top());

  cxx14::swap(a, b);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapWithExplicitPublicLess)
{
  typedef cxx14::priority_queue<int, cxx14::vector<int>, cxx14::less<int> > ExplicitPq;
  Less less_cmp;
  ExplicitPq a(less_cmp);
  a.push(9);
  a.push(4);
  ExplicitPq b(less_cmp);
  b.push(8);
  b.push(6);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(8, b.top());

  a.swap(b);
  EXPECT_EQ(8, a.top());
  EXPECT_EQ(9, b.top());

  a.push(10);
  EXPECT_EQ(10, a.top());
  b.push(11);
  EXPECT_EQ(11, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapExchangesStatefulComparator)
{
  ScaledPq a(ScaledCmp(1));
  a.push(3);
  a.push(1);
  ScaledPq b(ScaledCmp(-1));
  b.push(1);
  b.push(3);
  EXPECT_EQ(3, a.top());
  EXPECT_EQ(1, b.top());

  a.swap(b);
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());
  EXPECT_EQ(1, a.top());
  EXPECT_EQ(3, b.top());

  a.push(2);
  b.push(2);
  EXPECT_EQ(1, a.top());
  EXPECT_EQ(3, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapCallsAdlComparatorSwap)
{
  AdlCountCmp::swaps = 0;
  AdlCountPq a;
  a.push(5);
  a.push(1);
  AdlCountPq b;
  b.push(7);
  b.push(2);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());

  a.swap(b);
  EXPECT_EQ(7, a.top());
  EXPECT_EQ(5, b.top());
  EXPECT_EQ(1, AdlCountCmp::swaps);

  cxx14::swap(a, b);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());
  EXPECT_EQ(2, AdlCountCmp::swaps);
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapWorksForAdlSwappableOnlyComparator)
{
  AdlOnlyPq a;
  a.push(4);
  a.push(9);
  AdlOnlyPq b;
  b.push(1);
  b.push(6);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(6, b.top());

  a.swap(b);
  EXPECT_EQ(6, a.top());
  EXPECT_EQ(9, b.top());
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());

  cxx14::swap(a, b);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(6, b.top());
}

TEST(AdaptersCtorConstraints, RvalueSequenceCtorUsesCopyFallbackBoundary)
{
  Queue qa;
  TagQueue tq(qa);
  Queue qb(tq);
  Stack sa;
  TagStack ts(sa);
  Stack sb(ts);
  Pq pa;
  TagPq tp(pa);
  Pq pb(tp);
  EXPECT_EQ(0u, qb.size());
  EXPECT_EQ(0u, sb.size());
  EXPECT_EQ(0u, pb.size());

  SeqDeque td;
  TagDeque ttd(td);
  Queue q2(ttd);
  Stack s2(ttd);
  SeqVector tv;
  TagVector ttv(tv);
  Pq p2(Less(), ttv);
  EXPECT_EQ(0u, q2.size());
  EXPECT_EQ(0u, s2.size());
  EXPECT_EQ(0u, p2.size());

  SeqDeque ld;
  Queue q4(ld);
  Stack s4(ld);
  SeqVector lv;
  Pq p4(Less(), lv);
  EXPECT_EQ(0u, q4.size());
  EXPECT_EQ(0u, s4.size());
  EXPECT_EQ(0u, p4.size());

  SeqDeque d;
  d.push_back(1);
  d.push_back(2);
  Queue q(cxx14::move(d));
  EXPECT_EQ(2u, q.size());
  EXPECT_EQ(1, q.front());
  EXPECT_EQ(2, q.back());
  EXPECT_EQ(0u, d.size());

  SeqVector v;
  v.push_back(3);
  v.push_back(1);
  Pq pq(Less(), cxx14::move(v));
  EXPECT_EQ(2u, pq.size());
  EXPECT_EQ(3, pq.top());
  EXPECT_EQ(0u, v.size());
}

TEST(AdaptersCtorConstraints, RvalueSequenceCtorCopiesElementsAtBoundary)
{
  CopyDeque dq;
  dq.push_back(CopyCounted(1));
  dq.push_back(CopyCounted(2));
  dq.push_back(CopyCounted(3));
  CopyCounted::copies = 0;
  CopyQueue q(cxx14::move(dq));
  EXPECT_EQ(3u, q.size());
  EXPECT_EQ(3, CopyCounted::copies);
  EXPECT_EQ(0u, dq.size());

  CopyDeque ds;
  ds.push_back(CopyCounted(4));
  ds.push_back(CopyCounted(5));
  CopyCounted::copies = 0;
  CopyStack s(cxx14::move(ds));
  EXPECT_EQ(2u, s.size());
  EXPECT_EQ(2, CopyCounted::copies);
  EXPECT_EQ(0u, ds.size());
}

TEST(AdaptersCtorConstraints, PublicLessIsCallableAndUsableAsComparator)
{
  Less cmp;
  EXPECT_TRUE(cmp(1, 2));
  EXPECT_FALSE(cmp(2, 1));
  EXPECT_FALSE(cmp(1, 1));

  cxx14::map<int, int, cxx14::less<int> > m(cmp);
  m[5] = 50;
  m[2] = 20;
  EXPECT_EQ(2, m.begin()->first);
  EXPECT_EQ(50, m.rbegin()->second);

  ScaledPq pq(ScaledCmp(1));
  pq.push(4);
  pq.push(6);
  EXPECT_EQ(6, pq.top());
}
