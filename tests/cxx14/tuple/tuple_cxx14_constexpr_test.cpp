// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr decltype(auto) selfcheck_ref(int &value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
}

namespace cx = cxx14;

struct empty_a
{
};
struct empty_b
{
};
constexpr bool operator==(const empty_a &, const empty_a &) { return true; }
constexpr bool operator==(const empty_b &, const empty_b &) { return true; }
struct non_literal_elem
{
  non_literal_elem() { }
};

int g_mut_i = 0;
long g_mut_l = 0L;
cx::tuple<int, long> g_mut_tuple(0, 0L);

// v31（u16 clang3.8 语法扫一手：attr_ctor 的 tuple<>（v30 修）同族移身位点；
// k_default2/8 不报=本库 tuple 非空特化默认构造系用户显式，唯空 tuple 走
// 隐式形。`= {}` 全标准合法零语义漂移）
const cx::tuple<> k_empty = {};
const cx::tuple<int, long> k_default2;
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_default8;

const cx::tuple<int> k_e1(1);
const cx::tuple<int, long> k_e2(1, 2L);
const cx::tuple<int, long, char> k_e3(1, 2L, '3');
const cx::tuple<int, long, char, short> k_e4(1, 2L, '3', short(4));
const cx::tuple<int, long, char, short, unsigned> k_e5(1, 2L, '3', short(4), 5u);
const cx::tuple<int, long, char, short, unsigned, unsigned long> k_e6(
    1, 2L, '3', short(4), 5u, 6ul);
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char> k_e7(
    1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_e8(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);

const cx::tuple<empty_a, int, empty_b> k_ebo(empty_a(), 7, empty_b());
const cx::tuple<cx::tuple<int, char>, long> k_nested(
    cx::tuple<int, char>(8, 'z'), 9L);

constexpr int k_ci = 5;
const cx::tuple<> k_mt0 = cx::make_tuple();
const cx::tuple<int> k_mt1 = cx::make_tuple(1);
const cx::tuple<int, long> k_mt2 = cx::make_tuple(1, 2L);
const cx::tuple<int, long, char> k_mt3 = cx::make_tuple(1, 2L, '3');
const cx::tuple<int, long, char, short> k_mt4 = cx::make_tuple(1, 2L, '3', short(4));
const cx::tuple<int, long, char, short, unsigned> k_mt5 =
    cx::make_tuple(1, 2L, '3', short(4), 5u);
const cx::tuple<int, long, char, short, unsigned, unsigned long> k_mt6 =
    cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul);
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char> k_mt7 =
    cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_mt8 = cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                           static_cast<signed char>(7), true);
const cx::tuple<int> k_mt_const = cx::make_tuple(k_ci);

const cx::tuple<int, long> k_src(9, 10L);
const cx::tuple<long, long> k_conv(k_src);
const cx::tuple<int, long> k_copy_init = k_e2;
const cx::pair<int, long> k_pair(11, 12L);
const cx::pair<int, long> k_pair2 = cx::make_pair(13, 14L);
const cx::tuple<int, long> k_from_pair(k_pair);
const cx::tuple<long, long> k_from_pair_conv(k_pair2);

const cx::piecewise_construct_t k_piecewise = cx::piecewise_construct;

const cx::tuple<> k_tie0 = cx::tie();
const cx::tuple<> k_fat0 = cx::forward_as_tuple();

const bool tie_check()
{
  int a = 1;
  long b = 2L;
  char c = '3';
  short d = 4;
  unsigned e = 5u;
  unsigned long f = 6ul;
  signed char g = static_cast<signed char>(7);
  bool h = true;
  cx::tuple<int &, long &, char &, short &, unsigned &, unsigned long &, signed char &,
            bool &>
      t = cx::tie(a, b, c, d, e, f, g, h);
  return cx::get<0>(t) == 1 && cx::get<1>(t) == 2L && cx::get<2>(t) == '3'
         && cx::get<3>(t) == short(4) && cx::get<4>(t) == 5u && cx::get<5>(t) == 6ul
         && cx::get<6>(t) == static_cast<signed char>(7) && cx::get<7>(t) == true;
}
const bool fat_check()
{
  int a = 1;
  long b = 2L;
  cx::tuple<int &, long &> t = cx::forward_as_tuple(a, b);
  return cx::get<0>(t) == 1 && cx::get<1>(t) == 2L;
}
const cx::tuple<int, long> k_cat_a(1, 2L);
const cx::tuple<char, short> k_cat_b('3', short(4));
const cx::tuple<int, long, char, short> k_cat_ab = cx::tuple_cat(k_cat_a, k_cat_b);
const cx::tuple<int, long> k_cat_single = cx::tuple_cat(k_cat_a);
const cx::tuple<int, long> k_cat_with_empty = cx::tuple_cat(k_cat_a, cx::tuple<>());
const cx::tuple<int, long> k_cat_empty_left = cx::tuple_cat(cx::tuple<>(), k_cat_a);
const cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_cat8 = cx::tuple_cat(k_mt4, cx::make_tuple(5u, 6ul, static_cast<signed char>(7), true));

const bool cat_ref_check()
{
  int a = 3;
  long b = 4L;
  cx::tuple<int &, long &> r = cx::tuple_cat(cx::tie(a), cx::forward_as_tuple(b));
  cx::get<0>(r) = 30;
  cx::get<1>(r) = 40L;
  return a == 30 && b == 40L;
}
const cx::tuple<int, long> k_cmp_lo(1, 2L);
const cx::tuple<int, long> k_cmp_mid(1, 9L);
const cx::tuple<int, long> k_cmp_hi(2, 0L);

const bool cx_ignore_assign_constexpr()
{
  return (cx::ignore = 1, true);
}
const auto k_ignore_copy = cx::ignore;
TEST(TupleCxx14Constexpr, LiteralAndEmptyTupleMatchStd)
{
  EXPECT_TRUE(k_empty == cx::tuple<>());
  EXPECT_TRUE(std::tuple<>() == std::tuple<>());
  EXPECT_EQ(cx::get<1>(k_ebo), std::get<1>(std::make_tuple(empty_a(), 7, empty_b())));
  const std::tuple<int, long> std_default2;
  EXPECT_EQ(cx::get<0>(k_default2), std::get<0>(std_default2));
  EXPECT_EQ(cx::get<1>(k_default2), std::get<1>(std_default2));
  EXPECT_EQ(cx::get<bool>(k_default8), false);
  EXPECT_EQ(cx::get<int>(k_default8), 0);
}

TEST(TupleCxx14Constexpr, ConstructionAndGetMatchStd)
{
  const std::tuple<int> std1 = std::make_tuple(1);
  EXPECT_EQ(cx::get<0>(k_e1), std::get<0>(std1));
  const std::tuple<int, long> std2 = std::make_tuple(1, 2L);
  EXPECT_EQ(cx::get<0>(k_e2), std::get<0>(std2));
  EXPECT_EQ(cx::get<1>(k_e2), std::get<1>(std2));
  EXPECT_EQ(cx::get<int>(k_e2), std::get<int>(std2));
  const std::tuple<int, long, char> std3 = std::make_tuple(1, 2L, '3');
  EXPECT_EQ(cx::get<0>(k_e3), std::get<0>(std3));
  EXPECT_EQ(cx::get<1>(k_e3), std::get<1>(std3));
  EXPECT_EQ(cx::get<2>(k_e3), std::get<2>(std3));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std8 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);
  EXPECT_EQ(cx::get<0>(k_e8), std::get<0>(std8));
  EXPECT_EQ(cx::get<1>(k_e8), std::get<1>(std8));
  EXPECT_EQ(cx::get<2>(k_e8), std::get<2>(std8));
  EXPECT_EQ(cx::get<3>(k_e8), std::get<3>(std8));
  EXPECT_EQ(cx::get<4>(k_e8), std::get<4>(std8));
  EXPECT_EQ(cx::get<5>(k_e8), std::get<5>(std8));
  EXPECT_EQ(cx::get<6>(k_e8), std::get<6>(std8));
  EXPECT_EQ(cx::get<7>(k_e8), std::get<7>(std8));

  EXPECT_EQ(cx::get<0>(cx::get<0>(k_nested)), 8);
  EXPECT_EQ(cx::get<1>(cx::get<0>(k_nested)), 'z');
  EXPECT_EQ(cx::get<1>(k_nested), 9L);
  EXPECT_EQ(cx::get<1>(k_ebo), 7);

  EXPECT_EQ(cx::get<0>(g_mut_tuple), 0);
  EXPECT_EQ(cx::get<1>(g_mut_tuple), 0L);

  cx::tuple<int, long> mutable_cxx14(0, 0L);
  std::tuple<int, long> mutable_std(0, 0L);
  decltype(auto) cxx14_ref = cx::get<0>(mutable_cxx14);
  decltype(auto) std_ref = std::get<0>(mutable_std);
  cxx14_ref = 33;
  std_ref = 33;
  EXPECT_EQ(cx::get<0>(mutable_cxx14), std::get<0>(mutable_std));
  EXPECT_EQ(cx::get<0>(mutable_cxx14), 33);
  EXPECT_EQ(mutable_cxx14 == cx::make_tuple(33, 0L), mutable_std == std::make_tuple(33, 0L));

  cx::tuple<int &> ref_cxx14(g_mut_i);
  std::tuple<int &> ref_std(g_mut_i);
  g_mut_i = 41;
  EXPECT_EQ(cx::get<0>(ref_cxx14), std::get<0>(ref_std));
  cx::get<0>(ref_cxx14) = 42;
  EXPECT_EQ(g_mut_i, 42);
  EXPECT_EQ(std::get<0>(ref_std), 42);
}

TEST(TupleCxx14Constexpr, MakeTieForwardAsTupleMatchStd)
{
  const std::tuple<int> std1 = std::make_tuple(1);
  EXPECT_EQ(cx::get<0>(k_mt1), std::get<0>(std1));
  const std::tuple<int, long> std2 = std::make_tuple(1, 2L);
  EXPECT_EQ(cx::get<0>(k_mt2), std::get<0>(std2));
  EXPECT_EQ(cx::get<1>(k_mt2), std::get<1>(std2));
  const std::tuple<int, long, char> std3 = std::make_tuple(1, 2L, '3');
  EXPECT_EQ(cx::get<0>(k_mt3), std::get<0>(std3));
  EXPECT_EQ(cx::get<1>(k_mt3), std::get<1>(std3));
  EXPECT_EQ(cx::get<2>(k_mt3), std::get<2>(std3));
  const std::tuple<int, long, char, short> std4 = std::make_tuple(1, 2L, '3', short(4));
  EXPECT_EQ(cx::get<0>(k_mt4), std::get<0>(std4));
  EXPECT_EQ(cx::get<1>(k_mt4), std::get<1>(std4));
  EXPECT_EQ(cx::get<2>(k_mt4), std::get<2>(std4));
  EXPECT_EQ(cx::get<3>(k_mt4), std::get<3>(std4));
  const std::tuple<int, long, char, short, unsigned> std5 =
      std::make_tuple(1, 2L, '3', short(4), 5u);
  EXPECT_EQ(cx::get<0>(k_mt5), std::get<0>(std5));
  EXPECT_EQ(cx::get<1>(k_mt5), std::get<1>(std5));
  EXPECT_EQ(cx::get<2>(k_mt5), std::get<2>(std5));
  EXPECT_EQ(cx::get<3>(k_mt5), std::get<3>(std5));
  EXPECT_EQ(cx::get<4>(k_mt5), std::get<4>(std5));
  const std::tuple<int, long, char, short, unsigned, unsigned long> std6 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul);
  EXPECT_EQ(cx::get<0>(k_mt6), std::get<0>(std6));
  EXPECT_EQ(cx::get<1>(k_mt6), std::get<1>(std6));
  EXPECT_EQ(cx::get<2>(k_mt6), std::get<2>(std6));
  EXPECT_EQ(cx::get<3>(k_mt6), std::get<3>(std6));
  EXPECT_EQ(cx::get<4>(k_mt6), std::get<4>(std6));
  EXPECT_EQ(cx::get<5>(k_mt6), std::get<5>(std6));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char> std7 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
  EXPECT_EQ(cx::get<0>(k_mt7), std::get<0>(std7));
  EXPECT_EQ(cx::get<1>(k_mt7), std::get<1>(std7));
  EXPECT_EQ(cx::get<2>(k_mt7), std::get<2>(std7));
  EXPECT_EQ(cx::get<3>(k_mt7), std::get<3>(std7));
  EXPECT_EQ(cx::get<4>(k_mt7), std::get<4>(std7));
  EXPECT_EQ(cx::get<5>(k_mt7), std::get<5>(std7));
  EXPECT_EQ(cx::get<6>(k_mt7), std::get<6>(std7));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std8 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);
  EXPECT_EQ(cx::get<0>(k_mt8), std::get<0>(std8));
  EXPECT_EQ(cx::get<1>(k_mt8), std::get<1>(std8));
  EXPECT_EQ(cx::get<2>(k_mt8), std::get<2>(std8));
  EXPECT_EQ(cx::get<3>(k_mt8), std::get<3>(std8));
  EXPECT_EQ(cx::get<4>(k_mt8), std::get<4>(std8));
  EXPECT_EQ(cx::get<5>(k_mt8), std::get<5>(std8));
  EXPECT_EQ(cx::get<6>(k_mt8), std::get<6>(std8));
  EXPECT_EQ(cx::get<7>(k_mt8), std::get<7>(std8));
  EXPECT_EQ(cx::get<0>(k_mt_const), std::get<0>(std::make_tuple(k_ci)));

  int lv = 7;
  cx::tuple<int> mt_lv = cx::make_tuple(lv);
  std::tuple<int> std_mt_lv = std::make_tuple(lv);
  lv = 8;
  EXPECT_EQ(cx::get<0>(mt_lv), std::get<0>(std_mt_lv));
  EXPECT_EQ(cx::get<0>(mt_lv), 7);
  EXPECT_TRUE(k_mt0 == cx::tuple<>());

  int a = 1;
  long b = 2L;
  cx::tuple<int &, long &> t = cx::tie(a, b);
  std::tuple<int &, long &> st = std::tie(a, b);
  EXPECT_EQ(cx::get<0>(t), std::get<0>(st));
  EXPECT_EQ(cx::get<1>(t), std::get<1>(st));
  a = 30;
  EXPECT_EQ(cx::get<0>(t), 30);
  EXPECT_EQ(std::get<0>(st), 30);
  cx::tie(a, b) = cx::make_tuple(40, 50L);
  std::tie(a, b) = std::make_tuple(40, 50L);
  EXPECT_EQ(a, 40);
  EXPECT_EQ(b, 50L);
  EXPECT_TRUE(k_tie0 == k_empty);

  int ig_keep = 0;
  cx::tie(cx::ignore, ig_keep) = cx::make_tuple(11, 12);
  EXPECT_EQ(ig_keep, 12);
g_mut_i = 1;
  g_mut_l = 2L;
  cx::tuple<int &, long &> ft = cx::forward_as_tuple(g_mut_i, g_mut_l);
  std::tuple<int &, long &> sft = std::forward_as_tuple(g_mut_i, g_mut_l);
  EXPECT_EQ(cx::get<0>(ft), std::get<0>(sft));
  EXPECT_EQ(cx::get<1>(ft), std::get<1>(sft));
  cx::get<0>(ft) = 60;
  EXPECT_EQ(g_mut_i, 60);
  EXPECT_EQ(std::get<0>(sft), 60);
  EXPECT_TRUE(k_fat0 == k_empty);
}

TEST(TupleCxx14Constexpr, TupleCatAndCompareMatchStd)
{
  const std::tuple<int, long, char, short> std_ab =
      std::tuple_cat(std::make_tuple(1, 2L), std::make_tuple('3', short(4)));
  EXPECT_EQ(cx::get<0>(k_cat_ab), std::get<0>(std_ab));
  EXPECT_EQ(cx::get<1>(k_cat_ab), std::get<1>(std_ab));
  EXPECT_EQ(cx::get<2>(k_cat_ab), std::get<2>(std_ab));
  EXPECT_EQ(cx::get<3>(k_cat_ab), std::get<3>(std_ab));
  EXPECT_TRUE(k_cat_single == cx::make_tuple(1, 2L));
  EXPECT_TRUE(k_cat_with_empty == cx::make_tuple(1, 2L));
  EXPECT_TRUE(k_cat_empty_left == cx::make_tuple(1, 2L));

  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std_cat8 =
      std::tuple_cat(std::make_tuple(1, 2L, '3', short(4)),
                     std::make_tuple(5u, 6ul, static_cast<signed char>(7), true));
  EXPECT_EQ(cx::get<0>(k_cat8), std::get<0>(std_cat8));
  EXPECT_EQ(cx::get<1>(k_cat8), std::get<1>(std_cat8));
  EXPECT_EQ(cx::get<2>(k_cat8), std::get<2>(std_cat8));
  EXPECT_EQ(cx::get<3>(k_cat8), std::get<3>(std_cat8));
  EXPECT_EQ(cx::get<4>(k_cat8), std::get<4>(std_cat8));
  EXPECT_EQ(cx::get<5>(k_cat8), std::get<5>(std_cat8));
  EXPECT_EQ(cx::get<6>(k_cat8), std::get<6>(std_cat8));
  EXPECT_EQ(cx::get<7>(k_cat8), std::get<7>(std_cat8));

  int ca = 1;
  long cb = 2L;
  cx::tuple<int &, long &> ccref = cx::tuple_cat(cx::tie(ca), cx::forward_as_tuple(cb));
  std::tuple<int &, long &> scref = std::tuple_cat(std::tie(ca), std::forward_as_tuple(cb));
  cx::get<0>(ccref) = 70;
  EXPECT_EQ(ca, 70);
  EXPECT_EQ(std::get<0>(scref), 70);
  std::get<1>(scref) = 80L;
  EXPECT_EQ(cb, 80L);
  EXPECT_EQ(cx::get<1>(ccref), 80L);

  const cx::tuple<int, long> c_lo(1, 2L);
  const cx::tuple<int, long> c_mid(1, 9L);
  const cx::tuple<int, long> c_hi(2, 0L);
  const std::tuple<int, long> s_lo = std::make_tuple(1, 2L);
  const std::tuple<int, long> s_mid = std::make_tuple(1, 9L);
  const std::tuple<int, long> s_hi = std::make_tuple(2, 0L);
  EXPECT_EQ(c_lo == c_lo, s_lo == s_lo);
  EXPECT_EQ(c_lo != c_lo, s_lo != s_lo);
  EXPECT_EQ(c_lo < c_lo, s_lo < s_lo);
  EXPECT_EQ(c_lo <= c_lo, s_lo <= s_lo);
  EXPECT_EQ(c_lo > c_lo, s_lo > s_lo);
  EXPECT_EQ(c_lo >= c_lo, s_lo >= s_lo);
  EXPECT_EQ(c_lo == c_mid, s_lo == s_mid);
  EXPECT_EQ(c_lo != c_mid, s_lo != s_mid);
  EXPECT_EQ(c_lo < c_mid, s_lo < s_mid);
  EXPECT_EQ(c_lo <= c_mid, s_lo <= s_mid);
  EXPECT_EQ(c_lo > c_mid, s_lo > s_mid);
  EXPECT_EQ(c_lo >= c_mid, s_lo >= s_mid);
  EXPECT_EQ(c_mid < c_hi, s_mid < s_hi);
  EXPECT_EQ(c_mid > c_hi, s_mid > s_hi);
  EXPECT_EQ(c_hi == c_lo, s_hi == s_lo);
  EXPECT_EQ(c_hi != c_lo, s_hi != s_lo);
  EXPECT_EQ(c_hi < c_lo, s_hi < s_lo);
  EXPECT_EQ(c_hi <= c_lo, s_hi <= s_lo);
  EXPECT_EQ(c_hi > c_lo, s_hi > s_lo);
  EXPECT_EQ(c_hi >= c_lo, s_hi >= s_lo);
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
      std8_a = std::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                               static_cast<signed char>(7), true);
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
      std8_b = std::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                               static_cast<signed char>(7), true);
  EXPECT_EQ(k_e8 == k_mt8, std8_a == std8_b);
  EXPECT_EQ(k_e8 != k_mt8, std8_a != std8_b);
  EXPECT_EQ(k_e8 < k_mt8, std8_a < std8_b);
  EXPECT_EQ(cx::tuple<>() == cx::tuple<>(), std::tuple<>() == std::tuple<>());
  EXPECT_EQ(cx::tuple<>() < cx::tuple<>(), std::tuple<>() < std::tuple<>());
  EXPECT_EQ(k_nested < cx::make_tuple(cx::make_tuple(9, 'a'), 0L),
            std::make_tuple(std::make_tuple(8, 'z'), 9L)
                < std::make_tuple(std::make_tuple(9, 'a'), 0L));
}

TEST(TupleCxx14Constexpr, ConversionPairAndPiecewiseMatchStd)
{
  const std::tuple<int, long> std_src = std::make_tuple(9, 10L);
  const std::tuple<long, long> std_conv = std::make_tuple(9L, 10L);
  EXPECT_EQ(cx::get<0>(k_conv), std::get<0>(std_conv));
  EXPECT_EQ(cx::get<1>(k_conv), std::get<1>(std_conv));
  EXPECT_EQ(cx::get<0>(k_src), std::get<0>(std_src));
  EXPECT_EQ(cx::get<1>(k_src), std::get<1>(std_src));

  const std::tuple<int, long> std_from_pair = std::make_tuple(11, 12L);
  EXPECT_EQ(cx::get<0>(k_from_pair), std::get<0>(std_from_pair));
  EXPECT_EQ(cx::get<1>(k_from_pair), std::get<1>(std_from_pair));
  const std::tuple<long, long> std_from_mp = std::make_tuple(13L, 14L);
  EXPECT_EQ(cx::get<0>(k_from_pair_conv), std::get<0>(std_from_mp));
  EXPECT_EQ(cx::get<1>(k_from_pair_conv), std::get<1>(std_from_mp));

  cx::pair<int, long> cxx14_pair(21, 22L);
  cx::tuple<int, long> cxx14_from_pair(cxx14_pair);
  const std::tuple<int, long> std_from_pair_rt = std::make_tuple(21, 22L);
  EXPECT_EQ(cx::get<0>(cxx14_from_pair), std::get<0>(std_from_pair_rt));
  EXPECT_EQ(cx::get<1>(cxx14_from_pair), std::get<1>(std_from_pair_rt));
  cx::tuple<int, long> cxx14_from_mp(cx::make_pair(23, 24L));
  const std::tuple<int, long> std_from_mp_rt = std::make_tuple(23, 24L);
  EXPECT_EQ(cx::get<0>(cxx14_from_mp), std::get<0>(std_from_mp_rt));
  EXPECT_EQ(cx::get<1>(cxx14_from_mp), std::get<1>(std_from_mp_rt));
}

}
