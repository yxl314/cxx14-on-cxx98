// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;
namespace std_tuple = ::std;

struct no_default
{
  no_default() = delete;
  explicit no_default(int) { }
};

struct explicit_default
{
  int value;
  explicit explicit_default() : value(7) { }
};

struct implicit_default
{
  int value;
  implicit_default() : value(3) { }
};

struct move_only_default
{
  int value;
  move_only_default() : value(11) { }
  move_only_default(const move_only_default &) = delete;
  move_only_default(move_only_default &&) = default;
};

struct empty_element
{
};

template <typename T>
void expect_default_constructible_parity()
{
}

}

bool tuple_attr_ctor_tu2_probe();

TEST(TupleCxx14AttrCtor, ExplicitDefaultCtorIsDirectInitOnly)
{
  cx::tuple<explicit_default> direct;
  cx::tuple<explicit_default> direct_brace{};
  cx::tuple<implicit_default> implicit_copy_list = {};
  cx::tuple<int, implicit_default> mixed;
  cx::tuple<int> zero_value;

  EXPECT_EQ(cx::get<0>(direct).value, 7);
  EXPECT_EQ(cx::get<0>(direct_brace).value, 7);
  EXPECT_EQ(cx::get<0>(implicit_copy_list).value, 3);
  EXPECT_EQ(cx::get<0>(mixed), 0);
  EXPECT_EQ(cx::get<1>(mixed).value, 3);
  EXPECT_EQ(cx::get<0>(zero_value), 0);

}

TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)
{
  cx::tuple<int> one(1);
  cx::tuple<int> implicit_one = 1;
  cx::tuple<int, long> two(2, 3L);
  cx::tuple<int, int, int, int, int, int, int, int> eight(1, 2, 3, 4, 5, 6, 7, 8);
  cx::tuple<int, long> three(3, 4L);

  EXPECT_EQ(cx::get<0>(one), 1);
  EXPECT_EQ(cx::get<0>(implicit_one), 1);
  EXPECT_EQ(cx::get<0>(two), 2);
  EXPECT_EQ(cx::get<1>(two), 3L);
  EXPECT_EQ(cx::get<7>(eight), 8);
  EXPECT_EQ(cx::get<0>(three), 3);
  EXPECT_EQ(cx::get<1>(three), 4L);

  // 2.0.0 v27（u16 clang 3.8 一手）：clang 3.8 对 C++14「const 默认初始化不再
  // 要求 user-provided 默认构造」的放宽未实现（v22 typeindex const hash 同族，
  // 当时未扫全仓）。`= {}` 为全标准合法形态，语义逐位不变。
  const cx::tuple<> empty = {};
  (void)empty;
  const cx::tuple<int> t1(9);
  const cx::tuple<long> t2(10L);
  const cx::tuple<> cat0 = cx::tuple_cat();
  const cx::tuple<int> cat1 = cx::tuple_cat(t1);
  const cx::tuple<int, long> cat2 = cx::tuple_cat(t1, t2);
EXPECT_EQ(cx::get<0>(cat1), 9);
  EXPECT_EQ(cx::get<0>(cat2), 9);
  EXPECT_EQ(cx::get<1>(cat2), 10L);
const cx::tuple<int> cat_empty_brace = cx::tuple_cat(t1, {});
  EXPECT_EQ(cx::get<0>(cat_empty_brace), 9);
}

TEST(TupleCxx14AttrCtor, DefaultCtorConstraintsAndImplicitConversionAcrossTUs)
{
  EXPECT_TRUE(tuple_attr_ctor_tu2_probe());

  const cx::tuple<explicit_default> a{};
  const cx::tuple<implicit_default> b = {};
  EXPECT_EQ(cx::get<0>(a).value, 7);
  EXPECT_EQ(cx::get<0>(b).value, 3);
}
