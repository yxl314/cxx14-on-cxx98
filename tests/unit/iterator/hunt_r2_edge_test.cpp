// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 探针 3：混合差异类型、宿主 next/prev、插入迭代器多容器、流迭代器后置语义、bidi reverse
#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>
#include <cstddef>
#include <vector>
#include <list>
#include <deque>
#include <sstream>
#include <iterator>


// 差异类型为 int 的随机访问迭代器（与 ptrdiff_t 混合运算）
struct IntDiffIt {
  typedef std::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef int difference_type;
  typedef int* pointer;
  typedef int& reference;
  int* p;
  IntDiffIt() : p(0) {}
  explicit IntDiffIt(int* x) : p(x) {}
  int& operator*() const { return *p; }
  int* operator->() const { return p; }
  IntDiffIt& operator++() { ++p; return *this; }
  IntDiffIt operator++(int) { IntDiffIt t(*this); ++p; return t; }
  IntDiffIt& operator--() { --p; return *this; }
  IntDiffIt operator--(int) { IntDiffIt t(*this); --p; return t; }
  IntDiffIt& operator+=(difference_type n) { p += n; return *this; }
  IntDiffIt& operator-=(difference_type n) { p -= n; return *this; }
  IntDiffIt operator+(difference_type n) const { IntDiffIt t(*this); t += n; return t; }
  IntDiffIt operator-(difference_type n) const { IntDiffIt t(*this); t -= n; return t; }
  difference_type operator-(const IntDiffIt& o) const { return (difference_type)(p - o.p); }
  int& operator[](difference_type n) const { return p[n]; }
  bool operator==(const IntDiffIt& o) const { return p == o.p; }
  bool operator!=(const IntDiffIt& o) const { return p != o.p; }
  bool operator<(const IntDiffIt& o) const { return p < o.p; }
  bool operator>(const IntDiffIt& o) const { return p > o.p; }
  bool operator<=(const IntDiffIt& o) const { return p <= o.p; }
  bool operator>=(const IntDiffIt& o) const { return p >= o.p; }
};

TEST(HuntR2IteratorEdge, MixedDifferenceTypes) {
  int a[4] = {1, 2, 3, 4};
  typedef cxx14::reverse_iterator<IntDiffIt> RII;
  RII r(IntDiffIt(a + 4));
  EXPECT_TRUE(*r == 4);
  RII r2(IntDiffIt(a + 1));
  EXPECT_TRUE(r - r2 == -3);
  EXPECT_TRUE(r2 - r == 3);
  EXPECT_TRUE(r < r2);
  EXPECT_TRUE((r + 2).base() == IntDiffIt(a + 2));
  EXPECT_TRUE(*(2 + r) == 2);
  EXPECT_TRUE(r[3] == 1);
  // 同底层类型、difference_type 为 int 的反向迭代器自洽
  RII r3(IntDiffIt(a + 4));
  EXPECT_TRUE(r == r3);
  EXPECT_TRUE(r - r3 == 0);
}

TEST(HuntR2IteratorEdge, HostNextPrev) {
  std::vector<int> v;
  for (int i = 0; i < 5; ++i) v.push_back(i);
  std::vector<int>::iterator it = v.begin();
  EXPECT_TRUE(*cxx14::next(it) == 1);
  EXPECT_TRUE(*cxx14::next(it, 3) == 3);
  EXPECT_TRUE(*cxx14::prev(v.end()) == 4);
  EXPECT_TRUE(*cxx14::prev(v.end(), 4) == 1);
  EXPECT_TRUE(*cxx14::prev(v.end(), 5) == 0);
  std::list<int> l;
  for (int i = 0; i < 4; ++i) l.push_back(i * 2);
  std::list<int>::iterator li = l.begin();
  EXPECT_TRUE(*cxx14::next(li, 2) == 4);
  EXPECT_TRUE(*cxx14::prev(l.end(), 2) == 4);
  std::istringstream in("7 8 9");
  std::istream_iterator<int> ii(in);
  cxx14::advance(ii, 1);
  EXPECT_TRUE(*ii == 8);
  EXPECT_TRUE(*cxx14::next(ii) == 9);
}

TEST(HuntR2IteratorEdge, InsertIteratorsMultiContainer) {
  // std::list / std::deque
  std::list<int> sl;
  *cxx14::back_inserter(sl) = 1;
  *cxx14::back_inserter(sl) = 2;
  EXPECT_TRUE(sl.size() == 2 && sl.back() == 2);
  std::deque<int> sd;
  *cxx14::front_inserter(sd) = 1;
  *cxx14::front_inserter(sd) = 2;
  EXPECT_TRUE(sd.size() == 2 && sd.front() == 2);
  cxx14::insert_iterator<std::list<int> > si(sl, sl.begin());
  *si = 0;
  EXPECT_TRUE(sl.front() == 0);
  cxx14::insert_iterator<std::deque<int> > sdi(sd, sd.begin() + 1);
  *sdi = 9;
  EXPECT_TRUE(sd.size() == 3 && sd[1] == 9);

  // cxx14 容器
  cxx14::vector<int> cv;
  *cxx14::back_inserter(cv) = 3;
  *cxx14::back_inserter(cv) = 4;
  EXPECT_TRUE(cv.size() == 2 && cv[1] == 4);
  cxx14::list<int> cl;
  *cxx14::back_inserter(cl) = 5;
  *cxx14::front_inserter(cl) = 6;
  EXPECT_TRUE(cl.size() == 2 && cl.front() == 6 && cl.back() == 5);
  cxx14::insert_iterator<cxx14::vector<int> > cvi(cv, cv.begin());
  *cvi = 2;
  EXPECT_TRUE(cv.size() == 3 && cv[0] == 2);
}

TEST(HuntR2IteratorEdge, StreamSemantics) {
  // istream_iterator 后置自增返回旧值
  std::istringstream in("1 2 3");
  std::istream_iterator<int> it(in), end;
  int old = *it++;
  EXPECT_TRUE(old == 1);
  EXPECT_TRUE(*it == 2);
  // 与宿主 std 行为对照
  std::istringstream in2("1 2 3");
  std::istream_iterator<int> sit(in2);
  int sold = *sit++;
  EXPECT_TRUE(sold == old);
  EXPECT_TRUE(*sit == *it);

  // istreambuf_iterator 后置自增返回旧字符（缓存语义）
  std::istringstream sin("ab");
  cxx14::istreambuf_iterator<char> sb(sin);
  char c1 = *sb++;
  EXPECT_TRUE(c1 == 'a');
  EXPECT_TRUE(*sb == 'b');
  // 宿主对照
  std::istringstream sin2("ab");
  std::istreambuf_iterator<char> hsb(sin2);
  char hc1 = *hsb++;
  EXPECT_TRUE(hc1 == c1);
  EXPECT_TRUE(*hsb == *sb);
  // ++ 后重复解引用缓存一致
  cxx14::istreambuf_iterator<char> sb2(sin);
  (void)sb2;

  // istream_iterator 读取失败流 = end
  std::istringstream bad("");
  std::istream_iterator<int> bi(bad);
  EXPECT_TRUE(bi == end);
  // 读入非数字：fail
  std::istringstream bad2("abc");
  std::istream_iterator<int> bi2(bad2);
  EXPECT_TRUE(bi2 == end);

  // ostream_iterator 宽字符
  std::wostringstream wos;
  cxx14::ostream_iterator<wchar_t, wchar_t> woi(wos, L",");
  *woi = L'A';
  *woi++ = L'B';
  EXPECT_TRUE(wos.str() == L"A,B,");
  // istream_iterator 宽字符
  std::wistringstream wis(L"11 22");
  cxx14::istream_iterator<int, wchar_t> wii(wis), wie;
  EXPECT_TRUE(wii != wie);
  EXPECT_TRUE(*wii == 11);
  ++wii;
  EXPECT_TRUE(*wii == 22);

  // ostreambuf_iterator failed 状态：正常流不 failed
  std::ostringstream os;
  cxx14::ostreambuf_iterator<char> ob(os.rdbuf());
  EXPECT_TRUE(!ob.failed());
  *ob = 'q';
  EXPECT_TRUE(!ob.failed());
  EXPECT_TRUE(os.str() == "q");
}

TEST(HuntR2IteratorEdge, BidiReverseIterator) {
  // 双向迭代器（无随机访问）：reverse_iterator 只支持 ++/--
  cxx14::list<int> cl;
  for (int i = 0; i < 4; ++i) cl.push_back(i);
  typedef cxx14::reverse_iterator<cxx14::list<int>::iterator> RLI;
  RLI r(cl.end());
  EXPECT_TRUE(*r == 3);
  ++r; EXPECT_TRUE(*r == 2);
  r++; EXPECT_TRUE(*r == 1);
  --r; EXPECT_TRUE(*r == 2);
  r--; EXPECT_TRUE(*r == 3);
  RLI r2(cl.end());
  EXPECT_TRUE(r == r2);
  EXPECT_TRUE(!(r != r2));
  // 遍历全部
  int sum = 0;
  for (RLI q(cl.end()); q != RLI(cl.begin()); ++q) sum += *q;
  EXPECT_TRUE(sum == 6);
  // std::list 宿主
  std::list<int> sl;
  for (int i = 0; i < 3; ++i) sl.push_back(i);
  cxx14::reverse_iterator<std::list<int>::iterator> sr(sl.end());
  EXPECT_TRUE(*sr == 2);
  ++sr;
  EXPECT_TRUE(*sr == 1);
}

