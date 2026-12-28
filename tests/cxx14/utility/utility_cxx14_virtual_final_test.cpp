// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct mid_poly : poly_base
{
  int id() const override { return 3; }
};

struct final_poly final : poly_base
{
  int id() const override { return 7; }
};

struct final_value final
{
  int value;
  explicit final_value(int v) : value(v) {}
};

struct final_empty final {};

typedef cx::pair<int, long> int_pair;
typedef std::pair<int, long> std_int_pair;
typedef cx::pair<final_value, final_poly> final_pair;
typedef std::pair<final_value, final_poly> std_final_pair;
typedef cx::pair<final_value, final_value> final_value_pair;
typedef std::pair<final_value, final_value> std_final_value_pair;
typedef cx::pair<final_value, int> final_int_pair;
typedef std::pair<final_value, int> std_final_int_pair;

typedef cx::piecewise_construct_t pwc;
typedef std::piecewise_construct_t std_pwc;

typedef cx::make_integer_sequence<int, 3>::type int_encoding;
typedef cx::integer_sequence<int, int_encoding> int_seq;
typedef std::integer_sequence<int, 0, 1, 2> std_int_seq;
typedef cx::make_index_sequence<3>::type index_encoding;
typedef cx::index_sequence<index_encoding> index_seq;
typedef std::index_sequence<0, 1, 2> std_index_seq;

typedef cx::tuple_size<int_pair> ts_pair;
typedef std::tuple_size<std_int_pair> std_ts_pair;

typedef cx::typelist<
    final_value,
    cx::typelist<final_poly,
                 cx::typelist<final_empty, cx::null_type> > > final_type_list;
typedef cx::index_sequence_for<final_type_list>::type final_index_encoding;
typedef cx::index_sequence<final_index_encoding> final_index_seq;
typedef cx::tuple_size<final_index_encoding> final_ts;

typedef cx::tuple<final_poly, final_value> final_tuple;
typedef std::tuple<final_poly, final_value> std_final_tuple;

struct derived_pair : int_pair
{
  derived_pair() : int_pair(4, 5L), extra(9) {}
  virtual ~derived_pair() {}
  virtual int kind() const { return 1; }
  int extra;
};

struct final_derived_pair final : derived_pair
{
  int kind() const override { return 2; }
  int tag() const { return extra; }
};

struct derived_pwc : pwc {};
struct derived_int_seq : int_seq {};
struct derived_index_seq : index_seq {};
struct derived_ts_pair : ts_pair {};

TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)
{
  poly_base base;
  mid_poly mid;
  final_poly fin;
  EXPECT_EQ(1, base.id());
  EXPECT_EQ(3, dynamic_cast<mid_poly *>(&mid)->id());
  EXPECT_EQ(7, dynamic_cast<final_poly *>(&fin)->id());
}

TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)
{
  final_pair fp(final_value(1), final_poly());
  EXPECT_EQ(1, cx::get<0>(fp).value);
  EXPECT_EQ(7, cx::get<1>(fp).id());
const final_pair &cfp = fp;
  EXPECT_EQ(1, cx::get<0>(cfp).value);
  EXPECT_EQ(7, cx::get<1>(cfp).id());
EXPECT_EQ(1, cx::get<final_value>(cfp).value);
  EXPECT_EQ(7, cx::get<final_poly>(cfp).id());

  cx::get<0>(fp).value = 2;
  EXPECT_EQ(2, cx::get<0>(fp).value);

  final_pair copy(fp);
  EXPECT_EQ(2, cx::get<0>(copy).value);
  EXPECT_EQ(7, cx::get<1>(copy).id());

  final_pair moved(cx::move(fp));
  EXPECT_EQ(2, cx::get<0>(moved).value);
  EXPECT_EQ(7, cx::get<1>(moved).id());

  final_pair other(final_value(10), final_poly());
  moved.swap(other);
  EXPECT_EQ(10, cx::get<0>(moved).value);
  EXPECT_EQ(2, cx::get<0>(other).value);
  cx::swap(moved, other);
  EXPECT_EQ(2, cx::get<0>(moved).value);
  EXPECT_EQ(10, cx::get<0>(other).value);

  final_int_pair made = cx::make_pair(final_value(5), 6);
  EXPECT_EQ(5, cx::get<0>(made).value);
  EXPECT_EQ(6, cx::get<1>(made));
std_final_int_pair host(final_value(8), 9);
  final_int_pair converted(host);
  EXPECT_EQ(8, cx::get<0>(converted).value);
  EXPECT_EQ(9, cx::get<1>(converted));

  poly_base &base_ref = cx::get<1>(moved);
  EXPECT_EQ(7, base_ref.id());
  EXPECT_EQ(7, dynamic_cast<final_poly *>(&base_ref)->id());

  final_value a(20);
  final_value b(21);
  final_value old = cx::exchange(a, b);
  EXPECT_EQ(20, old.value);
  EXPECT_EQ(21, a.value);
}

TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)
{
  final_tuple ft(final_poly(), final_value(11));
  EXPECT_EQ(7, cx::get<0>(ft).id());
  EXPECT_EQ(11, cx::get<1>(ft).value);
cx::tuple<int_pair, final_value> mixed(int_pair(1, 2L), final_value(12));
  EXPECT_EQ(1, cx::get<0>(mixed).first);
  EXPECT_EQ(2L, cx::get<0>(mixed).second);
  EXPECT_EQ(12, cx::get<1>(mixed).value);
cx::pair<cx::tuple<final_value>, int> nested(cx::tuple<final_value>(final_value(13)), 14);
  EXPECT_EQ(13, cx::get<0>(cx::get<0>(nested)).value);
  EXPECT_EQ(14, cx::get<1>(nested));

  cx::tuple<final_empty> empty_tuple;
  (void)empty_tuple;
  cx::tuple<final_empty, int_pair> empty_mixed(final_empty(), int_pair(15, 16L));
  EXPECT_EQ(15, cx::get<1>(empty_mixed).first);
  EXPECT_EQ(16L, cx::get<1>(empty_mixed).second);

  std_final_tuple st(final_poly(), final_value(11));
  EXPECT_EQ(std::get<0>(st).id(), cx::get<0>(ft).id());
  EXPECT_EQ(std::get<1>(st).value, cx::get<1>(ft).value);

  poly_base *elem = &cx::get<0>(ft);
  EXPECT_EQ(7, dynamic_cast<final_poly *>(elem)->id());
}

TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)
{
pwc tag;
  const pwc &ctag = tag;
  EXPECT_EQ(&tag, &ctag);
  pwc copied(tag);
  EXPECT_EQ(&tag, &ctag);
  (void)copied;

EXPECT_EQ(3u, final_index_seq::size);
EXPECT_EQ(3u, int_seq::size);
}

TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)
{
  derived_pair dp;
  int_pair *pair_ptr = &dp;
  EXPECT_EQ(4, cx::get<0>(*pair_ptr));
  EXPECT_EQ(5L, cx::get<1>(*pair_ptr));
  EXPECT_EQ(9, dp.extra);
  EXPECT_EQ(1, dp.kind());

  final_derived_pair fdp;
  derived_pair *dp_base = &fdp;
  EXPECT_EQ(2, dp_base->kind());
  EXPECT_EQ(9, fdp.tag());
  EXPECT_EQ(4, cx::get<0>(fdp));

  derived_pwc dpwc;
  EXPECT_EQ(&dpwc, static_cast<pwc *>(&dpwc));
  derived_int_seq dseq;
  EXPECT_EQ(3u, derived_int_seq::size);
  (void)dseq;
  derived_index_seq didx;
  EXPECT_EQ(3u, derived_index_seq::size);
  (void)didx;
  derived_ts_pair dts;
(void)dts;

}

}
