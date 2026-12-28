// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>

namespace
{

struct Less
{
  bool operator()(int a, int b) const { return a < b; }
};

struct Unary
{
  bool operator()(int a) const { return a != 0; }
};

struct BinOp
{
  int operator()(int a, int b) const { return a + b; }
};

struct Gen
{
  int operator()() const { return 1; }
};

struct EngineC
{
  unsigned long operator()(unsigned long n) const { return n ? 1ul % n : 0ul; }
};

struct ThrowingLess
{
  bool operator()(bool, bool) const { throw std::runtime_error("comparator"); }
};

}

TEST(AlgorithmCxx14ProxyIterators, SortAndThrowPropagation)
{
  cxx14::vector<bool> cv;
  const bool bits[7] = {true, false, true, true, false, false, true};
  const bool expected[7] = {false, false, false, true, true, true, true};
  for (int i = 0; i < 7; ++i)
    cv.push_back(bits[i]);
  cxx14::sort(cv.begin(), cv.end());
  ASSERT_EQ(static_cast<cxx14::size_t>(7), cv.size());
  EXPECT_TRUE(cxx14::is_sorted(cv.begin(), cv.end()));
  for (cxx14::size_t i = 0; i < cv.size(); ++i)
    EXPECT_EQ(expected[i], static_cast<bool>(cv[i])) << "i=" << i;

  cxx14::vector<bool> tv;
  tv.push_back(false);
  tv.push_back(true);
  EXPECT_THROW(cxx14::sort(tv.begin(), tv.end(), ThrowingLess()),
               std::runtime_error);
}
