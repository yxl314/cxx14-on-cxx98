// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <utility>

namespace
{

namespace cx = cxx14;

struct Throwing
{
  Throwing() {}
  Throwing(const Throwing &) {}
  Throwing &operator=(const Throwing &) { return *this; }
  ~Throwing() {}
};

struct ThrowDef
{
  ThrowDef() {}
  ThrowDef(const ThrowDef &) {}
  ThrowDef &operator=(const ThrowDef &) { return *this; }
};

struct BothC
{
  BothC() {}
  BothC(const BothC &) throw() {}
  BothC(const cxx14::tag<BothC> &) throw() {}
  BothC &operator=(const BothC &) throw() { return *this; }
  BothC &operator=(const cxx14::tag<BothC> &) throw() { return *this; }
};

struct BothS
{
  BothS() {}
  BothS(const BothS &) noexcept {}
  BothS(BothS &&) noexcept {}
  BothS &operator=(const BothS &) noexcept { return *this; }
  BothS &operator=(BothS &&) noexcept { return *this; }
};

struct ThrowC
{
  ThrowC() {}
  ThrowC(const ThrowC &) {}
  ThrowC(const cxx14::tag<ThrowC> &) {}
  ThrowC &operator=(const ThrowC &) { return *this; }
  ThrowC &operator=(const cxx14::tag<ThrowC> &) { return *this; }
};

struct ThrowS
{
  ThrowS() {}
  ThrowS(const ThrowS &) {}
  ThrowS(ThrowS &&) {}
  ThrowS &operator=(const ThrowS &) { return *this; }
  ThrowS &operator=(ThrowS &&) { return *this; }
};

struct TMNCC
{
  TMNCC() {}
  TMNCC(const TMNCC &) throw() {}
  TMNCC(const cxx14::tag<TMNCC> &) {}
  TMNCC &operator=(const TMNCC &) throw() { return *this; }
  TMNCC &operator=(const cxx14::tag<TMNCC> &) { return *this; }
};

struct TMNCS
{
  TMNCS() {}
  TMNCS(const TMNCS &) noexcept {}
  TMNCS(TMNCS &&) {}
  TMNCS &operator=(const TMNCS &) noexcept { return *this; }
  TMNCS &operator=(TMNCS &&) { return *this; }
};

}

TEST(TupleNoexceptCxx14, GetTieForwardAsTupleAndEmptySwapAreNoexceptLikeStd)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  const cx::tuple<int, long> cct(1, 2L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  const std::tuple<int, long> cst(1, 2L);
  int a = 0, b = 0;
  long l = 0;
  cx::tuple<int &, long &> ctr(a, l);
  std::tuple<int &, long &> str(a, l);
  cx::tuple<> ct0a, ct0b;
  std::tuple<> st0a, st0b;

  cx::tag<cx::tuple<int, long> > ct_tag(ct);
  EXPECT_TRUE(noexcept(cx::get<0>(ct)));
  EXPECT_EQ(noexcept(cx::get<0>(ct)), noexcept(std::get<0>(st)));
  EXPECT_TRUE(noexcept(cx::get<0>(cct)));
  EXPECT_EQ(noexcept(cx::get<0>(cct)), noexcept(std::get<0>(cst)));
  EXPECT_TRUE(noexcept(cx::get<0>(ct_tag)));
  EXPECT_EQ(noexcept(cx::get<0>(ct_tag)), noexcept(std::get<0>(std::move(st))));
  EXPECT_TRUE(noexcept(cx::get<int>(ct)));
  EXPECT_EQ(noexcept(cx::get<int>(ct)), noexcept(std::get<int>(st)));
  EXPECT_TRUE(noexcept(cx::get<int>(cct)));
  EXPECT_EQ(noexcept(cx::get<int>(cct)), noexcept(std::get<int>(cst)));
  EXPECT_TRUE(noexcept(cx::get<0>(ctr)));
  EXPECT_EQ(noexcept(cx::get<0>(ctr)), noexcept(std::get<0>(str)));

  EXPECT_TRUE(noexcept(cx::tie()));
  EXPECT_EQ(noexcept(cx::tie()), noexcept(std::tie()));
  EXPECT_TRUE(noexcept(cx::tie(a)));
  EXPECT_EQ(noexcept(cx::tie(a)), noexcept(std::tie(a)));
  EXPECT_TRUE(noexcept(cx::tie(a, b)));
  EXPECT_EQ(noexcept(cx::tie(a, b)), noexcept(std::tie(a, b)));
  EXPECT_TRUE(noexcept(cx::tie(a, b, l, a, b, l, a, b)));
  EXPECT_EQ(noexcept(cx::tie(a, b, l, a, b, l, a, b)),
            noexcept(std::tie(a, b, l, a, b, l, a, b)));

  EXPECT_TRUE(noexcept(cx::forward_as_tuple()));
  EXPECT_EQ(noexcept(cx::forward_as_tuple()), noexcept(std::forward_as_tuple()));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a)), noexcept(std::forward_as_tuple(a)));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a, b)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a, b)), noexcept(std::forward_as_tuple(a, b)));
  EXPECT_TRUE(noexcept(cx::forward_as_tuple(a, b, l, a, b, l, a, b)));
  EXPECT_EQ(noexcept(cx::forward_as_tuple(a, b, l, a, b, l, a, b)),
            noexcept(std::forward_as_tuple(a, b, l, a, b, l, a, b)));

  EXPECT_TRUE(noexcept(ct0a.swap(ct0b)));
  EXPECT_EQ(noexcept(ct0a.swap(ct0b)), noexcept(st0a.swap(st0b)));

  (void)ct2;
  (void)st2;
}

TEST(TupleNoexceptCxx14, ConditionalNoexceptBoundariesStayNonThrowingFalse)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  int a = 0;
  long l = 0;
  cx::tuple<long, long> ctll(1, 2);
  cx::pair<int, long> cp(1, 2L);
  cx::tuple<int &, long &> ctr(a, l);
  cx::pair<int &, long &> cpr(a, l);
  cx::tuple<> ct0a, ct0b;

  EXPECT_FALSE(noexcept(ct.swap(ct2)));
  EXPECT_FALSE(noexcept(cx::swap(ct0a, ct0b)));
  EXPECT_FALSE(noexcept(cx::swap(ct, ct2)));

  EXPECT_FALSE(noexcept(cx::tuple<int, long>()));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(1, 2L)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(a, l)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cx::move(ct))));
  EXPECT_FALSE(noexcept(cx::tuple<long, long>(ct)));
  EXPECT_FALSE(noexcept(cx::tuple<long, long>(cx::move(ct))));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cp)));
  EXPECT_FALSE(noexcept(cx::tuple<int, long>(cx::move(cp))));
  EXPECT_FALSE(noexcept(cx::tuple<int &, long &>(cpr)));

  EXPECT_FALSE(noexcept(ct = ct2));
  EXPECT_FALSE(noexcept(ct = cx::move(ct2)));
  EXPECT_FALSE(noexcept(ct = cx::tuple<long, long>(1, 2)));
  EXPECT_FALSE(noexcept(ct = cx::move(ctll)));
  EXPECT_FALSE(noexcept(ct = cp));
  EXPECT_FALSE(noexcept(ct = cx::move(cp)));

  EXPECT_TRUE(noexcept(st.swap(st2)));
  EXPECT_TRUE(noexcept(std::tuple<int, long>()));
  EXPECT_TRUE(noexcept(std::tuple<int, long>(std::move(st))));
  (void)st2;
  (void)ct0a;
  (void)ct0b;
  (void)ctr;
}

TEST(TupleNoexceptCxx14, NonP0FacilitiesMatchStd)
{
  cx::tuple<int, long> ct(1, 2L), ct2(3, 4L);
  std::tuple<int, long> st(1, 2L), st2(3, 4L);
  cx::tuple<> ct0a, ct0b;
  std::tuple<> st0a, st0b;
  int a = 0;
  long l = 0;

  EXPECT_EQ(noexcept(cx::make_tuple()), noexcept(std::make_tuple()));
  EXPECT_EQ(noexcept(cx::make_tuple(a, l)), noexcept(std::make_tuple(a, l)));
  EXPECT_EQ(noexcept(cx::tuple_cat()), noexcept(std::tuple_cat()));
  EXPECT_EQ(noexcept(cx::tuple_cat(ct, ct2)), noexcept(std::tuple_cat(st, st2)));
  EXPECT_EQ(noexcept(cx::tuple_cat(ct0a, ct0b)), noexcept(std::tuple_cat(st0a, st0b)));
  EXPECT_EQ(noexcept(ct == ct2), noexcept(st == st2));
  EXPECT_EQ(noexcept(ct < ct2), noexcept(st < st2));
  EXPECT_FALSE(noexcept(cx::ignore = 1));
}

TEST(TupleNoexceptCxx14, ThrowingElementOperationsAreNotNoexcept)
{
  cx::tuple<Throwing> tc1, tc2;
  std::tuple<Throwing> ts1, ts2;
  EXPECT_FALSE(noexcept(cx::tuple<Throwing>(cx::move(tc1))));
  EXPECT_EQ(noexcept(cx::tuple<Throwing>(cx::move(tc1))),
            noexcept(std::tuple<Throwing>(std::move(ts1))));
  EXPECT_FALSE(noexcept(tc1.swap(tc2)));
  EXPECT_EQ(noexcept(tc1.swap(tc2)), noexcept(ts1.swap(ts2)));
  EXPECT_FALSE(noexcept(tc1 = tc2));
  EXPECT_EQ(noexcept(tc1 = tc2), noexcept(ts1 = ts2));
  EXPECT_FALSE(noexcept(tc1 = cx::move(tc2)));
  EXPECT_EQ(noexcept(tc1 = cx::move(tc2)), noexcept(ts1 = std::move(ts2)));
  EXPECT_FALSE(noexcept(cx::tuple<Throwing>()));
  EXPECT_EQ(noexcept(cx::tuple<Throwing>()), noexcept(std::tuple<Throwing>()));
}

TEST(TupleNoexceptCxx14, TraitLayerConsistency)
{
  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<int, long> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<int, long> >::value));
  EXPECT_TRUE((cx::is_nothrow_copy_constructible<cx::tuple<int, long> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<int, long> >::value),
            (std::is_nothrow_move_constructible<std::tuple<int, long> >::value));
  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<int, long> >::value));

  EXPECT_EQ((cx::is_nothrow_default_constructible<cx::tuple<> >::value),
            (std::is_nothrow_default_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<> >::value),
            (std::is_nothrow_move_constructible<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_copy_assignable<cx::tuple<> >::value),
            (std::is_nothrow_copy_assignable<std::tuple<> >::value));
  EXPECT_EQ((cx::is_nothrow_move_assignable<cx::tuple<> >::value),
            (std::is_nothrow_move_assignable<std::tuple<> >::value));
  EXPECT_TRUE((cx::is_nothrow_default_constructible<cx::tuple<> >::value));
  EXPECT_TRUE((cx::is_nothrow_copy_assignable<cx::tuple<> >::value));

  EXPECT_EQ((cx::is_nothrow_copy_constructible<cx::tuple<ThrowDef> >::value),
            (std::is_nothrow_copy_constructible<std::tuple<ThrowDef> >::value));
  EXPECT_FALSE((cx::is_nothrow_copy_constructible<cx::tuple<ThrowDef> >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<ThrowDef> >::value),
            (std::is_nothrow_move_constructible<std::tuple<ThrowDef> >::value));
  EXPECT_EQ((cx::is_nothrow_constructible<cx::tuple<ThrowC>, cx::tag<cx::tuple<ThrowC> > >::value),
            (std::is_nothrow_constructible<std::tuple<ThrowS>, std::tuple<ThrowS> &&>::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<ThrowC>, cx::tag<cx::tuple<ThrowC> > >::value));

  EXPECT_FALSE((cx::is_nothrow_default_constructible<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_copy_assignable<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_move_assignable<cx::tuple<int, long> >::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<int, long>, int, long>::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<long, long>,
                                             cx::tag<cx::tuple<long, long> > >::value));
  EXPECT_FALSE((cx::is_nothrow_constructible<cx::tuple<BothC>,
                                             cx::tag<cx::tuple<BothC> > >::value));
  EXPECT_EQ((cx::is_nothrow_move_constructible<cx::tuple<BothC> >::value),
            (std::is_nothrow_move_constructible<std::tuple<BothS> >::value));
  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<BothC> >::value));

  EXPECT_TRUE((cx::is_nothrow_move_constructible<cx::tuple<TMNCC> >::value));
  EXPECT_FALSE((std::is_nothrow_move_constructible<std::tuple<TMNCS> >::value));
}
