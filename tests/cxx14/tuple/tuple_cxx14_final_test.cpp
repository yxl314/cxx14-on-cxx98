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

namespace cx = cxx14;

struct final_empty_a final {};
struct final_empty_b final {};

struct final_empty_tuple final : cx::tuple<> {};

struct nonfinal_empty {};

struct final_data final
{
  int value;
};

struct final_no_default final
{
  explicit final_no_default(int v) : value(v) {}
  int value;
};

struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct final_poly final : poly_base
{
  int id() const override { return 2; }
};

inline bool operator==(final_empty_a, final_empty_a) { return true; }
inline bool operator<(final_empty_a, final_empty_a) { return false; }
inline bool operator==(final_empty_b, final_empty_b) { return true; }
inline bool operator<(final_empty_b, final_empty_b) { return false; }
inline bool operator==(final_empty_tuple, final_empty_tuple) { return true; }
inline bool operator<(final_empty_tuple, final_empty_tuple) { return false; }
inline bool operator==(const final_data &a, const final_data &b)
{
  return a.value == b.value;
}
inline bool operator<(const final_data &a, const final_data &b)
{
  return a.value < b.value;
}

TEST(TupleCxx14Final, FinalEmptyElementsDisableEbo)
{
cx::tuple<final_empty_a, int> t(final_empty_a(), 7);
  const std::tuple<final_empty_a, int> st(final_empty_a(), 7);
  EXPECT_EQ(cx::get<1>(t), std::get<1>(st));
  EXPECT_EQ(cx::get<1>(t), 7);
  EXPECT_EQ(&cx::get<0>(t), &cx::get<final_empty_a>(t));

  cx::tuple<final_empty_tuple, int> derived(final_empty_tuple(), 8);
  EXPECT_EQ(cx::get<1>(derived), 8);
  EXPECT_EQ(&cx::get<0>(derived), &cx::get<final_empty_tuple>(derived));
}

TEST(TupleCxx14Final, FinalElementPositionsCopyAndAssign)
{
  cx::tuple<final_empty_a, int, final_empty_b> t(final_empty_a(), 4, final_empty_b());
  EXPECT_EQ(cx::get<1>(t), 4);
  EXPECT_EQ(&cx::get<0>(t), &cx::get<final_empty_a>(t));
  EXPECT_EQ(&cx::get<2>(t), &cx::get<final_empty_b>(t));

  cx::tuple<final_empty_a, int, final_empty_b> copy(t);
  EXPECT_EQ(cx::get<1>(copy), 4);
  cx::tuple<final_empty_a, int, final_empty_b> assigned(final_empty_a(), 0, final_empty_b());
  assigned = t;
  EXPECT_EQ(cx::get<1>(assigned), 4);
  EXPECT_TRUE(assigned == copy);

  cx::tuple<int, int, int, int, int, int, int, final_empty_a> t8(
      1, 2, 3, 4, 5, 6, 7, final_empty_a());
  EXPECT_EQ(cx::get<6>(t8), 7);
  EXPECT_EQ(&cx::get<7>(t8), &cx::get<final_empty_a>(t8));
  cx::tuple<int, int, int, int, int, int, int, final_empty_a> t8_copy(t8);
  EXPECT_EQ(cx::get<6>(t8_copy), 7);

  cx::tuple<final_data, int> fd(final_data{3}, 9);
  EXPECT_EQ(cx::get<0>(fd).value, 3);
  EXPECT_EQ(cx::get<1>(fd), 9);
  cx::tuple<final_no_default> nd(final_no_default(3));
  EXPECT_EQ(cx::get<0>(nd).value, 3);
  cx::tuple<final_no_default, final_no_default> nd2(final_no_default(1),
                                                    final_no_default(2));
  EXPECT_EQ(cx::get<0>(nd2).value, 1);
  EXPECT_EQ(cx::get<1>(nd2).value, 2);
}

TEST(TupleCxx14Final, FinalElementComparisonAndFactory)
{
  cx::tuple<final_empty_a, int> a(final_empty_a(), 1);
  cx::tuple<final_empty_a, int> b(final_empty_a(), 2);
  cx::tuple<final_empty_a, int> c(final_empty_a(), 2);
  const std::tuple<final_empty_a, int> sa(final_empty_a(), 1);
  const std::tuple<final_empty_a, int> sb(final_empty_a(), 2);
  cx::tuple<final_empty_a, int> a_same(final_empty_a(), 1);
  EXPECT_TRUE(a == a_same);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(a < b);
  EXPECT_FALSE(b < a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b >= a);
  EXPECT_TRUE(b == c);
  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a < b, sa < sb);
  EXPECT_EQ(a != b, sa != sb);

  cx::tuple<final_data, int> d1(final_data{1}, 1);
  cx::tuple<final_data, int> d2(final_data{2}, 0);
  EXPECT_TRUE(d1 < d2);
  EXPECT_FALSE(d2 < d1);
  EXPECT_FALSE(d1 == d2);

  final_empty_a ea;
  final_empty_b eb;
  cx::tuple<final_empty_a, final_empty_b> ab1(ea, eb);
  cx::tuple<final_empty_a, final_empty_b> ab2(ea, eb);
  EXPECT_TRUE(ab1 == ab2);
  EXPECT_FALSE(ab1 < ab2);
  cx::tuple<final_empty_tuple> ft1;
  cx::tuple<final_empty_tuple> ft2;
  EXPECT_TRUE(ft1 == ft2);
  EXPECT_FALSE(ft1 < ft2);

  const cx::tuple<final_empty_a, int> made(cx::make_tuple(final_empty_a(), 11));
  const std::tuple<final_empty_a, int> std_made(std::make_tuple(final_empty_a(), 11));
  EXPECT_EQ(cx::get<1>(made), std::get<1>(std_made));
  EXPECT_EQ(cx::get<1>(made), 11);

  const cx::tuple<final_empty_a, final_empty_b> made2(
      cx::make_tuple(final_empty_a(), final_empty_b()));
  const std::tuple<final_empty_a, final_empty_b> std_made2(
      std::make_tuple(final_empty_a(), final_empty_b()));
EXPECT_EQ(&cx::get<0>(made2), &cx::get<final_empty_a>(made2));

  const cx::tuple<final_empty_a, int> cat(
      cx::tuple_cat(cx::tuple<final_empty_a>(), cx::tuple<int>(5)));
  const std::tuple<final_empty_a, int> std_cat(
      std::tuple_cat(std::tuple<final_empty_a>(), std::tuple<int>(5)));
  EXPECT_EQ(cx::get<1>(cat), std::get<1>(std_cat));
  EXPECT_EQ(cx::get<1>(cat), 5);
}

TEST(TupleCxx14Final, FinalPolymorphicAndReferenceElement)
{
  cx::tuple<final_poly> tp;
  const std::tuple<final_poly> stp;
  const poly_base *pb = &cx::get<0>(tp);
  EXPECT_EQ(pb->id(), std::get<0>(stp).id());
  EXPECT_EQ(pb->id(), 2);
  EXPECT_EQ(&cx::get<final_poly>(tp), &cx::get<0>(tp));

  cx::tuple<final_poly, int> tpi(final_poly(), 6);
  EXPECT_EQ(cx::get<1>(tpi), 6);
  EXPECT_EQ(cx::get<0>(tpi).id(), 2);

  final_empty_a fa;
  int gi = 0;
  const cx::tuple<final_empty_a &, int &> tr = cx::tie(fa, gi);
  EXPECT_EQ(&cx::get<0>(tr), &fa);
  cx::get<1>(tr) = 9;
  EXPECT_EQ(gi, 9);

  final_empty_a fb;
  int gi2 = 5;
  const cx::tuple<final_empty_a &, int &> fw = cx::forward_as_tuple(fb, gi2);
  EXPECT_EQ(&cx::get<0>(fw), &fb);
  EXPECT_EQ(cx::get<1>(fw), gi2);
}

}
