// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>

namespace
{

typedef cxx14::shared_ptr<int> IntPtr;

bool referent_less_pointer(const IntPtr& lhs, const IntPtr& rhs)
{ return *lhs < *rhs; }

struct referent_less
{
  bool operator()(const IntPtr& lhs, const IntPtr& rhs) const
  { return *lhs < *rhs; }
};

cxx14::vector<IntPtr> make_pointer_sequence()
{
  const int raw[] = { 9, 1, 8, 2, 7, 3, 6, 4, 5 };
  const std::size_t count = sizeof(raw) / sizeof(raw[0]);
  cxx14::vector<IntPtr> values;
  for (std::size_t i = 0; i < count; ++i)
    values.push_back(cxx14::make_shared<int>(raw[i]));
  return values;
}

template<typename _Compare>
void expect_partial_sort_prefix(const _Compare& compare)
{
  cxx14::vector<IntPtr> values = make_pointer_sequence();
  cxx14::partial_sort(values.begin(), values.begin() + 3, values.end(),
                     compare);
  ASSERT_EQ(static_cast<cxx14::size_t>(9), values.size());
  EXPECT_EQ(1, *values[0]);
  EXPECT_EQ(2, *values[1]);
  EXPECT_EQ(3, *values[2]);

  cxx14::vector<int> sorted;
  for (std::size_t i = 0; i < values.size(); ++i)
    sorted.push_back(*values[i]);
  cxx14::sort(sorted.begin(), sorted.end());
  for (int i = 0; i < 9; ++i) EXPECT_EQ(i + 1, sorted[i]);
}

}

TEST(AlgorithmSort, PartialSortHeapSelectFunctionPointerComparator)
{
  expect_partial_sort_prefix(referent_less_pointer);
}

TEST(AlgorithmSort, PartialSortHeapSelectFunctionObjectComparator)
{
  expect_partial_sort_prefix(referent_less());
}

TEST(AlgorithmSort, PartialSortHeapSelectValueTypeComparator)
{
  int values[] = { 9, 1, 8, 2, 7, 3, 6, 4, 5 };
  cxx14::partial_sort(values, values + 3, values + 9);
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(3, values[2]);
  for (int i = 3; i < 9; ++i) EXPECT_LE(values[2], values[i]);
}
