// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

namespace
{

struct member_void_range
{
  int begin_calls;
  int end_calls;
  int rbegin_calls;
  int rend_calls;
  mutable int cbegin_calls;
  mutable int cend_calls;
  mutable int crbegin_calls;
  mutable int crend_calls;

  member_void_range()
    : begin_calls(0), end_calls(0), rbegin_calls(0), rend_calls(0),
      cbegin_calls(0), cend_calls(0), crbegin_calls(0), crend_calls(0)
  {
  }

  void begin() { ++begin_calls; }
  void end() { ++end_calls; }
  void begin() const { ++cbegin_calls; }
  void end() const { ++cend_calls; }
  void rbegin() { ++rbegin_calls; }
  void rend() { ++rend_calls; }
  void rbegin() const { ++crbegin_calls; }
  void rend() const { ++crend_calls; }
};

struct member_ref_range
{
  int *first;
  int *last;

  int *&begin() { return first; }
  int *&end() { return last; }
  int *const &begin() const { return first; }
  int *const &end() const { return last; }
  int *&rbegin() { return first; }
  int *&rend() { return last; }
  int *const &rbegin() const { return first; }
  int *const &rend() const { return last; }
};

}

TEST(RangeAccessMemberVoidRef, VoidMemberReturnsAreCallableInCxx98)
{
  member_void_range range;

  cxx14::begin(range);
  cxx14::end(range);
  cxx14::rbegin(range);
  cxx14::rend(range);
  cxx14::cbegin(range);
  cxx14::cend(range);
  cxx14::crbegin(range);
  cxx14::crend(range);

  EXPECT_EQ(1, range.begin_calls);
  EXPECT_EQ(1, range.end_calls);
  EXPECT_EQ(1, range.rbegin_calls);
  EXPECT_EQ(1, range.rend_calls);
  EXPECT_EQ(1, range.cbegin_calls);
  EXPECT_EQ(1, range.cend_calls);
  EXPECT_EQ(1, range.crbegin_calls);
  EXPECT_EQ(1, range.crend_calls);

  const member_void_range const_range = member_void_range();
  cxx14::begin(const_range);
  cxx14::end(const_range);
  cxx14::rbegin(const_range);
  cxx14::rend(const_range);
  cxx14::cbegin(const_range);
  cxx14::cend(const_range);
  cxx14::crbegin(const_range);
  cxx14::crend(const_range);
  EXPECT_EQ(2, const_range.cbegin_calls);
  EXPECT_EQ(2, const_range.cend_calls);
  EXPECT_EQ(2, const_range.crbegin_calls);
  EXPECT_EQ(2, const_range.crend_calls);
}

TEST(RangeAccessMemberVoidRef, ReferenceMemberReturnsAreValueUsableInCxx98)
{
  int values[3] = {7, 8, 9};
  member_ref_range range;
  range.first = values;
  range.last = values + 3;

  int *first = cxx14::begin(range);
  int *last = cxx14::end(range);
  int *rfirst = cxx14::rbegin(range);
  int *rlast = cxx14::rend(range);
  int *cfirst = cxx14::cbegin(range);
  int *clast = cxx14::cend(range);
  int *crfirst = cxx14::crbegin(range);
  int *crlast = cxx14::crend(range);

  EXPECT_EQ(values, first);
  EXPECT_EQ(values + 3, last);
  EXPECT_EQ(values, rfirst);
  EXPECT_EQ(values + 3, rlast);
  EXPECT_EQ(values, cfirst);
  EXPECT_EQ(values + 3, clast);
  EXPECT_EQ(values, crfirst);
  EXPECT_EQ(values + 3, crlast);
  EXPECT_EQ(3, cxx14::distance(first, last));
  EXPECT_EQ(7, *first);
}
