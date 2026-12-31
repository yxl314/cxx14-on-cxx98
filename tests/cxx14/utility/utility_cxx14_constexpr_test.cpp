// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

typedef cx::pair<int, long> pair_il;
typedef std::pair<int, long> std_pair_il;

const pair_il default_pair;
constexpr std_pair_il std_default_pair;
const pair_il p_il(1, 2L);
constexpr std_pair_il std_p_il(1, 2L);
const pair_il copy_pair(p_il);
const cx::pair<long, long> wide_pair(p_il);
const std::pair<long, long> std_wide_pair(std_p_il);
const pair_il made_pair = cx::make_pair(3, 4L);
constexpr std_pair_il std_made_pair = std::make_pair(3, 4L);
const pair_il ord_lo(1, 2L);
const pair_il ord_eq(1, 2L);
const pair_il ord_hi(1, 3L);
const pair_il ord_first_lt(2, 0L);
constexpr std_pair_il std_ord_lo(1, 2L);
constexpr std_pair_il std_ord_eq(1, 2L);
constexpr std_pair_il std_ord_hi(1, 3L);
constexpr std_pair_il std_ord_first_lt(2, 0L);
const cx::pair<const int &, const long &> cref_pair(p_il.first, p_il.second);
const cx::piecewise_construct_t pw_flag = cx::piecewise_construct_t();
const cx::piecewise_construct_t pw_default;
const cx::piecewise_construct_t &pw_ref = cx::piecewise_construct;
typedef cx::make_integer_sequence<int, 3>::type int_enc3;
typedef cx::make_index_sequence<4>::type index_enc4;
typedef cx::index_sequence<index_enc4> index_seq4;
TEST(UtilityConstexpr, PairRuntimeAndGets)
{
  pair_il p(10, 20L);
  std_pair_il sp(10, 20L);

  int &first = cx::get<0>(p);
  long &second = cx::get<1>(p);
  EXPECT_EQ(std::get<0>(sp), first);
  EXPECT_EQ(std::get<1>(sp), second);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);

  first = 11;
  EXPECT_EQ(std::get<0>(sp) + 1, p.first);
  p.second = 21L;
  EXPECT_EQ(std::get<1>(sp) + 1, cx::get<1>(p));

  long &by_type_second = cx::get<long>(p);
  EXPECT_EQ(&p.second, &by_type_second);
  int &by_type_first = cx::get<int>(p);
  EXPECT_EQ(&p.first, &by_type_first);

  const pair_il &cp = p;
  const int &cfirst = cx::get<0>(cp);
  const long &csecond = cx::get<long>(cp);
  EXPECT_EQ(&p.first, &cfirst);
  EXPECT_EQ(&p.second, &csecond);
  EXPECT_EQ(11, cfirst);
  EXPECT_EQ(21L, csecond);

  pair_il copy(p);
  pair_il assigned;
  assigned = p;
  EXPECT_EQ(cfirst, copy.first);
  EXPECT_EQ(csecond, assigned.second);
  cx::pair<long, long> wide(p);
  std_pair_il sp_now(p.first, p.second);
  std::pair<long, long> std_wide(sp_now);
  EXPECT_EQ(std_wide.first, wide.first);
  EXPECT_EQ(std_wide.second, wide.second);

  pair_il mk = cx::make_pair(5, 6L);
  std_pair_il std_mk = std::make_pair(5, 6L);
  EXPECT_EQ(std::get<0>(std_mk), mk.first);
  EXPECT_EQ(std::get<1>(std_mk), mk.second);

  pair_il a(1, 2L);
  pair_il b(3, 4L);
  pair_il sa(1, 2L);
  pair_il sb(3, 4L);
  std::swap(sa, sb);
  cx::swap(a, b);
  EXPECT_EQ(sa.first, a.first);
  EXPECT_EQ(sa.second, a.second);
  EXPECT_EQ(sb.first, b.first);
  EXPECT_EQ(sb.second, b.second);
  EXPECT_EQ((sa < sb), (a < b));
  EXPECT_EQ((sa == sb), (a == b));
}

TEST(UtilityConstexpr, RvalueCarrierRuntime)
{
  pair_il p(11, 12L);

  auto tag_first = cx::get<0>(cx::move(p));
  EXPECT_EQ(11, tag_first.get());
  auto tag_second = cx::get<long>(cx::move(p));
  EXPECT_EQ(12L, tag_second.get());

  pair_il tag_moved(cx::move(p));
  EXPECT_EQ(11, tag_moved.first);
  EXPECT_EQ(12L, tag_moved.second);

  int x = 7;
  long y = 8L;
  cx::pair<int &, long &> r(x, y);
  int &rx = cx::get<0>(cx::move(r));
  long &ry = cx::get<1>(cx::move(r));
  EXPECT_EQ(&x, &rx);
  EXPECT_EQ(&y, &ry);
  rx = 70;
  ry = 80L;
  EXPECT_EQ(70, x);
  EXPECT_EQ(80L, y);
}

TEST(UtilityConstexpr, PiecewiseAndSequenceRuntime)
{
  const cx::piecewise_construct_t &ref = cx::piecewise_construct;
  EXPECT_EQ(&cx::piecewise_construct, &ref);
cx::piecewise_construct_t copy(ref);
  (void)copy;

  typedef cx::make_index_sequence<4>::type enc;
  typedef cx::index_sequence<enc> seq;
  EXPECT_EQ(4u, seq::size);
  EXPECT_EQ(std::make_index_sequence<4>::size(), seq::size);
}

TEST(UtilityConstexpr, BoundaryExtremeValues)
{
  const int imin = std::numeric_limits<int>::min();
  const int imax = std::numeric_limits<int>::max();
  const long lmin = std::numeric_limits<long>::min();
  const long lmax = std::numeric_limits<long>::max();

  pair_il ext_lo(imin, lmax);
  pair_il ext_hi(imax, lmin);
  pair_il ext_eq(imin, lmax);
  pair_il zero;
  std_pair_il std_lo(imin, lmax);
  std_pair_il std_hi(imax, lmin);
  std_pair_il std_eq(imin, lmax);
  std_pair_il std_zero;

  EXPECT_EQ(std::get<0>(std_lo), cx::get<0>(ext_lo));
  EXPECT_EQ(std::get<1>(std_lo), cx::get<1>(ext_lo));
  EXPECT_EQ(std::get<0>(std_zero), cx::get<0>(zero));
  EXPECT_EQ(std::get<1>(std_zero), cx::get<1>(zero));

  EXPECT_EQ((std_lo == std_eq), (ext_lo == ext_eq));
  EXPECT_EQ((std_lo != std_hi), (ext_lo != ext_hi));
  EXPECT_EQ((std_lo < std_hi), (ext_lo < ext_hi));
  EXPECT_EQ((std_hi > std_lo), (ext_hi > ext_lo));
  EXPECT_EQ((std_lo <= std_eq), (ext_lo <= ext_eq));
  EXPECT_EQ((std_hi >= std_lo), (ext_hi >= ext_lo));
  EXPECT_EQ((std_zero < std_lo), (zero < ext_lo));
  EXPECT_EQ((std_zero > std_hi), (zero > ext_hi));
}

}
