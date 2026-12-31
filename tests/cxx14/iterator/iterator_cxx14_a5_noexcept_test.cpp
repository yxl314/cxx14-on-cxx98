// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <type_traits>
#include <utility>
#include <valarray>
#include <vector>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::istreambuf_iterator<char> a5_istreambuf;
typedef cxx14::ostreambuf_iterator<char> a5_ostreambuf;

typedef cxx14::reverse_iterator<int*> a5_rev;
typedef cxx14::move_iterator<int*> a5_move;
TEST(IteratorCxx14A5Noexcept, StreambufIteratorsNoexceptAndBehavior)
{
  std::istringstream is("hi");
  cxx14::istreambuf_iterator<char> it(is);
  cxx14::istreambuf_iterator<char> end;
EXPECT_EQ('h', *it);
  ++it;
  EXPECT_EQ('i', *it);
  ++it;
  EXPECT_TRUE(it.equal(end));

  std::ostringstream os;
  cxx14::ostreambuf_iterator<char> oit(os);
EXPECT_FALSE(oit.failed());
  *oit = 'o';
  ++oit;
  *oit = 'k';
  EXPECT_FALSE(oit.failed());
  EXPECT_EQ("ok", os.str());
}

TEST(IteratorCxx14A5Noexcept, ArrayRangeNoexceptAndBehavior)
{
  int arr[3] = {1, 2, 3};
  const int carr[2] = {4, 5};

EXPECT_EQ(arr, cxx14::begin(arr));
  EXPECT_EQ(arr + 3, cxx14::end(arr));
  EXPECT_EQ(arr, cxx14::cbegin(arr));
  EXPECT_EQ(arr + 3, cxx14::cend(arr));
  EXPECT_EQ(3, *cxx14::rbegin(arr));
  EXPECT_EQ(arr, cxx14::rend(arr).base());
  EXPECT_EQ(arr + 3, cxx14::crbegin(arr).base());
  EXPECT_EQ(arr, cxx14::crend(arr).base());

  EXPECT_EQ(carr, cxx14::begin(carr));
  EXPECT_EQ(carr + 2, cxx14::end(carr));
  EXPECT_EQ(carr, cxx14::cbegin(carr));
  EXPECT_EQ(carr + 2, cxx14::cend(carr));
  EXPECT_EQ(5, *cxx14::rbegin(carr));
  EXPECT_EQ(carr, cxx14::rend(carr).base());
}

TEST(IteratorCxx14A5Noexcept, ContainerRangeNoexceptAndBehavior)
{
  std::vector<int> v(2, 7);
  const std::vector<int>& cv = v;

EXPECT_EQ(v.begin(), cxx14::begin(v));
  EXPECT_EQ(v.end(), cxx14::end(v));
  EXPECT_EQ(v.begin(), cxx14::cbegin(cv));
  EXPECT_EQ(v.end(), cxx14::cend(cv));
  EXPECT_EQ(v.rbegin(), cxx14::rbegin(v));
  EXPECT_EQ(v.rend(), cxx14::rend(v));
  EXPECT_EQ(v.rbegin(), cxx14::crbegin(cv));
  EXPECT_EQ(v.rend(), cxx14::crend(cv));
  EXPECT_EQ(7, *cxx14::crbegin(cv));
}

}
