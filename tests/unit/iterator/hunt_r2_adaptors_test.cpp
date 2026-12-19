// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 模块 bughunt round2 探针 1：reverse_iterator / insert / move / range access
#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

#include <cxx14/move/move.hpp>

#include <cstdio>
#include <cstddef>
#include <vector>
#include <list>
#include <string>
#include <sstream>
#include <valarray>


// 宿主类型仅用于输入数据与类型转发观察；断言只出现以下别名与 cxx14 类型。
typedef ::std::vector<int> host_int_vector;
typedef ::std::vector<int>::iterator host_vector_iterator;
typedef ::std::random_access_iterator_tag host_random_access_category;


// 带重载 operator& 的类型（DR2188 探针）
struct Amp {
  int v;
  Amp() : v(0) {}
  explicit Amp(int x) : v(x) {}
  Amp* operator&() { return 0; }
  const Amp* operator&() const { return 0; }
};
static std::istream& operator>>(std::istream& is, Amp& a) { return is >> a.v; }

// 成员-only range（无 iterator typedef）
struct MemberOnly {
  int a[4];
  MemberOnly() { for (int i = 0; i < 4; ++i) a[i] = i + 1; }
  int* begin() { return a; }
  int* end() { return a + 4; }
};
struct ConstMemberOnly {
  int a[3];
  ConstMemberOnly() { a[0] = 7; a[1] = 8; a[2] = 9; }
  const int* begin() const { return a; }
  const int* end() const { return a + 3; }
};
// 成员 begin 返回引用（B 类边界：__typeof__ 剥引用）
struct RefMemberRange {
  int a[2];
  typedef int* iter;
  RefMemberRange() { a[0] = 4; a[1] = 5; }
  iter& begin() { static iter it; it = a; return it; }
  iter& end() { static iter it; it = a + 2; return it; }
};

TEST(HuntR2IteratorAdaptors, ReverseIterator) {
  int a[5] = {10, 20, 30, 40, 50};
  typedef cxx14::reverse_iterator<int*> RI;
  RI r(a + 5);
  EXPECT_TRUE(*r == 50);
  EXPECT_TRUE(r.base() == a + 5);
  ++r; EXPECT_TRUE(*r == 40);
  r++; EXPECT_TRUE(*r == 30);
  --r; EXPECT_TRUE(*r == 40);
  r--; EXPECT_TRUE(*r == 50);
  EXPECT_TRUE(*(r + 2) == 30);
  EXPECT_TRUE(*(2 + r) == 30);
  EXPECT_TRUE(r[1] == 40);
  EXPECT_TRUE(r[4] == 10);
  r += 3; EXPECT_TRUE(*r == 20);          // base a+2 -> a[1]
  r -= 1; EXPECT_TRUE(*r == 30);          // base a+3 -> a[2]
  RI r2(a + 1);                     // base a+1 -> a[0]
  EXPECT_TRUE(r - r2 == -2);
  EXPECT_TRUE(r2 - r == 2);
  EXPECT_TRUE(r < r2);                    // reverse 方向：r2 在 r 之后
  EXPECT_TRUE(r2 > r);
  EXPECT_TRUE(r != r2);
  EXPECT_TRUE(!(r == r2));
  EXPECT_TRUE(r2 >= r);
  EXPECT_TRUE(r <= r2);

  // 跨 const 比较/差/构造
  typedef cxx14::reverse_iterator<const int*> CRI;
  CRI cr(a + 4);                    // -> a[3]
  EXPECT_TRUE(*cr == 40);
  RI ri(a + 4);
  EXPECT_TRUE(ri == cr);
  EXPECT_TRUE(cr == ri);
  EXPECT_TRUE(ri - cr == 0);
  EXPECT_TRUE(cr - ri == 0);
  RI ri2(a + 5);                    // -> a[4]
  EXPECT_TRUE(ri2 - cr == -1);
  EXPECT_TRUE(cr - ri2 == 1);
  EXPECT_TRUE(!(cr < ri2));               // cr.base a+4 > ri2.base a+5 才成立
  EXPECT_TRUE(!(ri2 > cr));
  EXPECT_TRUE(ri2 != cr);

  // 默认构造
  RI rd;
  EXPECT_TRUE(rd.base() == 0);

  // make_reverse_iterator
  EXPECT_TRUE(*cxx14::make_reverse_iterator(a + 5) == 50);

  // 宿主 std 迭代器
  host_int_vector v;
  for (int i = 0; i < 5; ++i) v.push_back(i * 10);
  typedef cxx14::reverse_iterator<host_vector_iterator> VRI;
  VRI vr(v.end());
  EXPECT_TRUE(*vr == 40);
  ++vr; EXPECT_TRUE(*vr == 30);
  EXPECT_TRUE(vr[1] == 20);
  VRI vr3(v.end());
  EXPECT_TRUE(vr3 - VRI(v.begin()) == -5);
  EXPECT_TRUE(VRI(v.begin()) - vr3 == 5);
  // 宿主 reverse_iterator 跨 const 形态
  typedef cxx14::reverse_iterator<host_int_vector::const_iterator> VCRI;
  VCRI vcr(v.end());
  VRI vr2(v.end());
  EXPECT_TRUE(vcr == vr2);
  EXPECT_TRUE(vr2 - vcr == 0);

  // operator-> 必须绕过重载 operator&
  Amp aa[2];
  aa[1].v = 33;
  cxx14::reverse_iterator<Amp*> ar(aa + 2);
  EXPECT_TRUE(ar->v == 33);
  EXPECT_TRUE((ar.operator->()) == aa + 1);

  // vector<bool> 代理
  std::vector<bool> vb(3, false);
  cxx14::reverse_iterator<std::vector<bool>::iterator> vbr(vb.end());
  *vbr = true;
  EXPECT_TRUE(vb[2]);
}

TEST(HuntR2IteratorAdaptors, InsertIterators) {
  host_int_vector v;
  cxx14::back_insert_iterator<host_int_vector > bi(v);
  *bi = 1;
  *bi++ = 2;
  ++bi; bi = 3;
  EXPECT_TRUE(v.size() == 3 && v[0] == 1 && v[1] == 2 && v[2] == 3);

  std::list<int> l;
  cxx14::front_insert_iterator<std::list<int> > fi(l);
  *fi = 1; *fi = 2; *fi = 3;
  EXPECT_TRUE(l.size() == 3 && l.front() == 3 && l.back() == 1);

  host_int_vector w(2, 0);
  cxx14::insert_iterator<host_int_vector > ii(w, w.begin() + 1);
  *ii = 7; *ii = 8;
  EXPECT_TRUE(w.size() == 4 && w[0] == 0 && w[1] == 7 && w[2] == 8 && w[3] == 0);

  // 用 cxx14 算法 + 插入迭代器
  int src[3] = {4, 5, 6};
  host_int_vector out;
  cxx14::copy(src, src + 3, cxx14::back_inserter(out));
  EXPECT_TRUE(out.size() == 3 && out[0] == 4 && out[2] == 6);

  // cxx14 容器 + tag 移动赋值
  cxx14::vector<int> cv;
  cxx14::back_insert_iterator<cxx14::vector<int> > cbi(cv);
  *cbi = 9;
  int ten = 10;
  *cbi = cxx14::move(ten);
  EXPECT_TRUE(cv.size() == 2 && cv[0] == 9 && cv[1] == 10);
}

struct MoveSrc {
  int v;
  MoveSrc() : v(0) {}
  explicit MoveSrc(int x) : v(x) {}
  MoveSrc(const MoveSrc& o) : v(o.v) {}
  MoveSrc& operator=(const MoveSrc& o) { v = o.v; return *this; }
};

TEST(HuntR2IteratorAdaptors, MoveIterator) {
  MoveSrc a[3];
  a[0].v = 1; a[1].v = 2; a[2].v = 3;
  cxx14::move_iterator<MoveSrc*> mi(a);
  cxx14::tag<MoveSrc> t = *mi;
  EXPECT_TRUE(t.get().v == 1);
  EXPECT_TRUE(mi.base() == a);
  ++mi; EXPECT_TRUE(mi->v == 2);
  EXPECT_TRUE(mi[1].get().v == 3);
  EXPECT_TRUE((mi + 1).base() == a + 2);
  EXPECT_TRUE(mi - cxx14::move_iterator<MoveSrc*>(a) == 1);
  EXPECT_TRUE(cxx14::make_move_iterator(a + 3).base() == a + 3);

  // int（非类）解引用返回 int
  int ia[2] = {7, 8};
  cxx14::move_iterator<int*> mii(ia);
  EXPECT_TRUE(*mii == 7);
  EXPECT_TRUE(mii[1] == 8);

  // 跨 const 比较
  cxx14::move_iterator<MoveSrc*> m1(a);
  cxx14::move_iterator<const MoveSrc*> m2(a);
  EXPECT_TRUE(m1 == m2);
  EXPECT_TRUE(m1 - m2 == 0);
  EXPECT_TRUE(!(m1 < m2));

  // vector<bool> 代理
  std::vector<bool> vb(2, false);
  cxx14::move_iterator<std::vector<bool>::iterator> mvb(vb.begin());
  *mvb = true;
  EXPECT_TRUE(vb[0]);
}

TEST(HuntR2IteratorAdaptors, StreamIterators) {
  std::istringstream in("11 22 33");
  cxx14::istream_iterator<int> first(in), last;
  EXPECT_TRUE(first != last);
  EXPECT_TRUE(*first == 11);
  ++first; EXPECT_TRUE(*first == 22);
  first++; EXPECT_TRUE(*first == 33);
  ++first; EXPECT_TRUE(first == last);

  // operator-> addressof（用户重载 operator& 的类型）
  std::istringstream ain("5");
  cxx14::istream_iterator<Amp> afirst(ain), alast;
  EXPECT_TRUE(afirst != alast);
  EXPECT_TRUE(afirst->v == 5);
  EXPECT_TRUE(afirst.operator->() != 0);

  // 空流
  std::istringstream empty("");
  cxx14::istream_iterator<int> e1(empty), e2;
  EXPECT_TRUE(e1 == e2);

  // istreambuf_iterator 含空白
  std::istringstream sin(" a b");
  cxx14::istreambuf_iterator<char> sb(sin), sbe;
  EXPECT_TRUE(sb != sbe);
  EXPECT_TRUE(*sb == ' ');
  ++sb; EXPECT_TRUE(*sb == 'a');
  ++sb; EXPECT_TRUE(*sb == ' ');
  ++sb; EXPECT_TRUE(*sb == 'b');
  ++sb; EXPECT_TRUE(sb == sbe);

  // ostream_iterator
  std::ostringstream os;
  cxx14::ostream_iterator<int> oi(os, ",");
  *oi = 1;
  *oi++ = 2;
  ++oi; oi = 3;
  EXPECT_TRUE(os.str() == "1,2,3,");

  // ostreambuf_iterator
  std::ostringstream os2;
  cxx14::ostreambuf_iterator<char> ob(os2.rdbuf());
  *ob = 'x';
  *ob++ = 'y';
  EXPECT_TRUE(os2.str() == "xy");
  // 失败 streambuf：sputc 返回 eof
  struct FailBuf : std::streambuf {
    virtual int_type overflow(int_type) { return traits_type::eof(); }
  } fb;
  cxx14::ostreambuf_iterator<char> obf(&fb);
  *obf = 'z';
  EXPECT_TRUE(obf.failed());
}

TEST(HuntR2IteratorAdaptors, RangeAccess) {
  int a[4] = {1, 2, 3, 4};
  EXPECT_TRUE(cxx14::begin(a) == a);
  EXPECT_TRUE(cxx14::end(a) == a + 4);
  EXPECT_TRUE(cxx14::begin(a) + 4 == cxx14::end(a));
  const int ca[3] = {5, 6, 7};
  EXPECT_TRUE(cxx14::begin(ca) == ca);
  EXPECT_TRUE(cxx14::end(ca) == ca + 3);
  EXPECT_TRUE(cxx14::cbegin(ca) == ca);
  EXPECT_TRUE(cxx14::cend(ca) == ca + 3);
  EXPECT_TRUE(*cxx14::rbegin(a) == 4);
  EXPECT_TRUE(cxx14::rbegin(a).base() == a + 4);
  EXPECT_TRUE(cxx14::rend(a).base() == a);
  EXPECT_TRUE(*cxx14::crbegin(ca) == 7);
  EXPECT_TRUE(cxx14::crbegin(ca).base() == ca + 3);
  EXPECT_TRUE(cxx14::crend(ca).base() == ca);

  // 多维数组：begin 返回行指针
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  EXPECT_TRUE(cxx14::begin(m) == m);
  EXPECT_TRUE(cxx14::end(m) == m + 2);
  EXPECT_TRUE(cxx14::begin(*cxx14::begin(m)) == m[0]);

  // std 容器
  host_int_vector v(3, 8);
  EXPECT_TRUE(cxx14::begin(v) == v.begin());
  EXPECT_TRUE(cxx14::end(v) == v.end());
  EXPECT_TRUE(cxx14::cbegin(v) == v.begin());
  EXPECT_TRUE(cxx14::rbegin(v) == v.rbegin());
  EXPECT_TRUE(cxx14::rend(v) == v.rend());
  const host_int_vector& cv = v;
  EXPECT_TRUE(cxx14::begin(cv) == cv.begin());
  EXPECT_TRUE(cxx14::end(cv) == cv.end());
  EXPECT_TRUE(cxx14::cbegin(cv) == cv.begin());
  EXPECT_TRUE(cxx14::crbegin(cv) == cv.rbegin());
  EXPECT_TRUE(cxx14::crend(cv) == cv.rend());

  // std::string
  std::string s("abc");
  EXPECT_TRUE(cxx14::begin(s) == s.begin());
  EXPECT_TRUE(cxx14::end(s) - cxx14::begin(s) == 3);
  EXPECT_TRUE(cxx14::cbegin(s) == s.begin());
  EXPECT_TRUE(*cxx14::rbegin(s) == 'c');

  // valarray
  std::valarray<int> va(3);
  va[0] = 10; va[1] = 20; va[2] = 30;
  EXPECT_TRUE(cxx14::begin(va) == &va[0]);
  EXPECT_TRUE(cxx14::end(va) == &va[0] + 3);
  EXPECT_TRUE(*cxx14::begin(va) == 10);
  const std::valarray<int>& cva = va;
  EXPECT_TRUE(cxx14::begin(cva) == &va[0]);
  EXPECT_TRUE(cxx14::end(cva) == &va[0] + 3);
  EXPECT_TRUE(cxx14::cbegin(cva) == &va[0]);
  EXPECT_TRUE(cxx14::cend(cva) == &va[0] + 3);

  // 成员-only range（B9）
  MemberOnly mo;
  EXPECT_TRUE(cxx14::begin(mo) == mo.a);
  EXPECT_TRUE(cxx14::end(mo) == mo.a + 4);
  ConstMemberOnly cmo;
  EXPECT_TRUE(cxx14::begin(cmo) == cmo.a);
  EXPECT_TRUE(cxx14::end(cmo) == cmo.a + 3);
  EXPECT_TRUE(cxx14::cbegin(cmo) == cmo.a);

  // 成员 begin 返回引用（B 边界：值返回，仍可用）
  RefMemberRange rm;
  EXPECT_TRUE(cxx14::begin(rm) == rm.a);
  EXPECT_TRUE(cxx14::end(rm) == rm.a + 2);
}

static int* a0() { static int x; return &x; }

TEST(HuntR2IteratorAdaptors, IteratorTraits) {
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<const int*>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<const int*>::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::iterator_category,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::reverse_iterator<int*> >::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<cxx14::back_insert_iterator<host_int_vector > >::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<host_vector_iterator>::iterator_category,
                        host_random_access_category>::value));
  // 归一入口
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<host_random_access_category>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<int*>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<host_vector_iterator>::type,
                        cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_category_t<cxx14::reverse_iterator<int*> >::type,
                        cxx14::random_access_iterator_tag>::value));
  cxx14::random_access_iterator_tag t = cxx14::normalize_iterator_category(a0());
  (void)t;
}

