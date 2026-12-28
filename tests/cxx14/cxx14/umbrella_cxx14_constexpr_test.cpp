// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
#include <cxx14/cxx14.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <ratio>
#include <type_traits>
#include <utility>

namespace
{

const cxx14::pair<int, long> g_pair(1, 2L);
const cxx14::pair<int, int> g_made = cxx14::make_pair(3, 4);
const std::pair<int, long> g_std_pair(1, 2L);
const std::pair<int, int> g_std_made = std::make_pair(3, 4);
const cxx14::ratio<2, 4> g_ratio = cxx14::ratio<2, 4>();
const cxx14::chrono::duration<int> g_duration(7);
const cxx14::less<void> g_less = cxx14::less<void>();
const std::less<void> g_std_less = std::less<void>();

const int MoveProbe()
{
  int value = 3;
  return cxx14::move(value);
}

const int ForwardProbe()
{
  const int value = 5;
  return cxx14::forward(value);
}

constexpr int g_array[3] = {1, 2, 3};
constexpr int g_const_array[2] = {4, 5};

const cxx14::array<int, 3> g_cxx_array = {{4, 5, 6}};
constexpr std::array<int, 3> g_std_array = {{4, 5, 6}};

const int MutateArrayProbe()
{
  cxx14::array<int, 3> values = {{1, 2, 3}};
  cxx14::get<1>(values) = 9;
  const cxx14::array<int, 3> &view = values;
  return view[1];
}

const cxx14::default_delete<int> g_delete =
    cxx14::default_delete<int>();
}

TEST(UmbrellaConstexpr, PreWindowModulesConstantEvaluable)
{
  EXPECT_EQ(cxx14::get<0>(g_pair), 1);
  EXPECT_EQ(cxx14::get<1>(g_pair), 2L);
  EXPECT_EQ(cxx14::get<0>(g_pair), std::get<0>(g_std_pair));
  EXPECT_EQ(g_made.first, g_std_made.first);
  EXPECT_EQ(g_made.second, g_std_made.second);
  EXPECT_EQ(g_ratio.num, 1);
  EXPECT_EQ(g_ratio.den, 2);
  EXPECT_EQ(g_duration.count(), 7);
  EXPECT_EQ(g_duration.count(), std::chrono::duration<int>(7).count());
  EXPECT_TRUE(g_less(1, 2));
  EXPECT_FALSE(g_less(2, 1));
  EXPECT_EQ(g_less(1, 2), g_std_less(1, 2));
  EXPECT_EQ(MoveProbe(), 3);
  EXPECT_EQ(ForwardProbe(), 5);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 5));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(99, 0, 0));
}

TEST(UmbrellaConstexpr, IteratorRangeAccessConstantEvaluable)
{
  int runtime_array[3] = {1, 2, 3};
  EXPECT_EQ(cxx14::end(runtime_array) - cxx14::begin(runtime_array),
            std::end(runtime_array) - std::begin(runtime_array));
  EXPECT_EQ(*cxx14::begin(runtime_array), *std::begin(runtime_array));
  EXPECT_EQ(*cxx14::cbegin(runtime_array), *std::cbegin(runtime_array));
  EXPECT_EQ(*(cxx14::cend(runtime_array) - 1),
            *(std::cend(runtime_array) - 1));
  *cxx14::begin(runtime_array) = 8;
  EXPECT_EQ(runtime_array[0], 8);
  EXPECT_EQ(*cxx14::cbegin(g_const_array), 4);
  EXPECT_EQ(*(cxx14::cend(g_const_array) - 1), 5);
}

TEST(UmbrellaConstexpr, ContainerArrayConstantEvaluable)
{
  cxx14::array<int, 3> values = {{4, 5, 6}};
  EXPECT_EQ(values.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(values.max_size(), static_cast<std::size_t>(3));
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(values[1], 5);
  EXPECT_EQ(values.at(2), 6);
  EXPECT_EQ(values.front(), 4);
  EXPECT_EQ(values.back(), 6);
  EXPECT_EQ(cxx14::get<0>(values), 4);
  values[0] = 10;
  values.at(1) = 20;
  values.front() = 30;
  values.back() = 40;
  cxx14::get<2>(values) = 50;
  EXPECT_EQ(values[0], 30);
  EXPECT_EQ(values[1], 20);
  EXPECT_EQ(values[2], 50);
  EXPECT_EQ(values.front(), 30);
  EXPECT_EQ(values.back(), 50);
  EXPECT_EQ(g_cxx_array[1], g_std_array[1]);
  EXPECT_EQ(cxx14::get<1>(g_cxx_array), std::get<1>(g_std_array));
}

TEST(UmbrellaConstexpr, SmartPtrAndAlgorithmConstantEvaluable)
{
  cxx14::default_delete<int> deleter;
  int *heap_value = new int(0);
  deleter(heap_value);
  EXPECT_EQ(cxx14::min(3, 5), std::min(3, 5));
  EXPECT_EQ(cxx14::max(3, 5), std::max(3, 5));
  EXPECT_EQ(cxx14::min(5, 3), 3);
  EXPECT_EQ(cxx14::max(5, 3), 5);
  int moved_from = 11;
  int &&moved = cxx14::move(moved_from);
  EXPECT_EQ(moved, 11);
  const int forwarded_from = 12;
  const int &forwarded = cxx14::forward(forwarded_from);
  EXPECT_EQ(forwarded, 12);
}
