// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：partial_sort 的堆选择内核替换臂（docs/test-contract/
// algorithm.md 第 57 行）。
//
// 契约驱动：middle..last 中「小于堆顶」的元素会被替换进前 middle-first 个
// 位置（循环体真臂），另有「不小于堆顶」的元素走不替换臂（假臂）。本用例用
// 确定性输入同时命中两臂，并断言契约承诺的可观察量：前 middle-first 个为
// 最小且有序、多重集不变。元素类型用 shared_ptr（公开可观察的复制/交换载体），
// 比较器同时覆盖函数指针与函数对象两种公开 comp 形态。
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

// {9,1,8} 建成堆后堆顶为 9：先 2/7/3 依次小于堆顶（替换臂），随后 6/4/5
// 不小于收缩后的堆顶（不替换臂）——两臂都确定性执行。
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
  // 前 3 个是整体最小的 3 个且有序，后半区顺序不作承诺。
  EXPECT_EQ(1, *values[0]);
  EXPECT_EQ(2, *values[1]);
  EXPECT_EQ(3, *values[2]);

  // 多重集不变。
  cxx14::vector<int> sorted;
  for (std::size_t i = 0; i < values.size(); ++i)
    sorted.push_back(*values[i]);
  cxx14::sort(sorted.begin(), sorted.end());
  for (int i = 0; i < 9; ++i) EXPECT_EQ(i + 1, sorted[i]);
}

} // namespace

// CONTRACT: algorithm:57
// 函数指针 comp：堆选择循环的两条替换臂都执行。
TEST(AlgorithmSort, PartialSortHeapSelectFunctionPointerComparator)
{
  expect_partial_sort_prefix(referent_less_pointer);
}

// CONTRACT: algorithm:57
// 函数对象 comp：同一输入路径。
TEST(AlgorithmSort, PartialSortHeapSelectFunctionObjectComparator)
{
  expect_partial_sort_prefix(referent_less());
}

// CONTRACT: algorithm:57
// 值类型元素（默认 less 比较）：同一替换/不替换形态。
TEST(AlgorithmSort, PartialSortHeapSelectValueTypeComparator)
{
  int values[] = { 9, 1, 8, 2, 7, 3, 6, 4, 5 };
  cxx14::partial_sort(values, values + 3, values + 9);
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(3, values[2]);
  // 后半区（未承诺顺序）的每个元素都不小于前 3 个的最大者。
  for (int i = 3; i < 9; ++i) EXPECT_LE(values[2], values[i]);
}
