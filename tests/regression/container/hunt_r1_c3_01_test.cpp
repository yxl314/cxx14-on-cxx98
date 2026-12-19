// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/container/hunt_r1_c3_01_test.cpp
//
// HUNT-R1-C3-01（高，编译级）：`vector<bool>` 位代理迭代器被 24 个算法入口
// 拒绝实例化。
//
// 缺陷：`cxx14::vector<bool>::iterator` 解引用返回按值代理
// `cxx14::_Bit_reference`（`iterator_traits<It>::reference` 不是引用类型），
// 绑不上算法原语的 `T&` 形参：
//   * `__move_assign(_Tp&, _Tp&)`、`__construct_move(_Tp*, _Tp&)`、
//     `cxx14::move_if_noexcept(T&)` 的实参是 prvalue 代理；
//   * `iter_swap` 用 value_type 临时对象 + 上述原语；
//   * 公开 `move` / `move_backward` 直接 `cxx14::move(*__first)`。
// 于是 iter_swap/swap_ranges/remove/remove_if/unique/reverse/rotate/partition/
// stable_partition/sort/stable_sort/partial_sort/partial_sort_copy/
// nth_element/make_heap/sort_heap/push_heap/pop_heap/next_permutation/
// prev_permutation/shuffle/move/move_backward/inplace_merge 全部编译失败。
// std 对照：C++14 std::vector<bool> 的代理引用支持按值 `swap`，上述算法对
// std::vector<bool> 全部合法。
//
// 修复：搬移/交换/取值原语按 `iterator_traits<It>::reference` 是否为引用类型
// 分派——代理走按值路径（赋值经代理写回真实位），真实引用保持原有 tag 移动
// 语义。
//
// 回归判据：24 个入口必须对 cxx14::vector<bool> 编译通过（修复前直接编译
// 失败），且语义结果与 std 一致。本文件每个 TEST 至少实例化一组入口；全部
// 24 个入口都在本文件中被实例化并断言结果。
//
// 纯 C++98、只用 gtest 断言。

#include <gtest/gtest.h>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstring>

namespace
{

typedef cxx14::vector<bool> BoolVector;

struct IsFalse
{
  bool operator()(bool value) const { return !value; }
};

struct Descending
{
  bool operator()(bool lhs, bool rhs) const { return lhs && !rhs; }
};

// 确定性伪随机引擎（[0,n) 均匀整数接口，shuffle 的 C++98 适配形态）。
struct Lcg
{
  unsigned int state;
  Lcg() : state(12345u) {}
  unsigned int operator()(unsigned int n)
  {
    state = state * 1103515245u + 12345u;
    return (state >> 16) % n;
  }
};

void fill_bits(BoolVector& values, const char* pattern)
{
  values.clear();
  for (const char* p = pattern; *p; ++p)
    values.push_back(*p == '1');
}

void expect_bits(const BoolVector& values, const char* pattern)
{
  std::size_t expected = 0;
  while (pattern[expected])
    ++expected;
  ASSERT_EQ(expected, values.size());
  for (std::size_t i = 0; i < values.size(); ++i)
    EXPECT_EQ(pattern[i] == '1', static_cast<bool>(values[i]));
}

}  // namespace

// 入口 1–2：iter_swap / swap_ranges。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolIterSwapAndSwapRanges)
{
  BoolVector values;
  fill_bits(values, "101");
  cxx14::iter_swap(values.begin(), values.begin() + 1);
  expect_bits(values, "011");

  BoolVector lhs;
  BoolVector rhs;
  fill_bits(lhs, "1010");
  fill_bits(rhs, "0101");
  cxx14::swap_ranges(lhs.begin(), lhs.end(), rhs.begin());
  expect_bits(lhs, "0101");
  expect_bits(rhs, "1010");
}

// 入口 3–5：remove / remove_if / unique。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolRemoveAndUnique)
{
  BoolVector values;
  fill_bits(values, "10110");  // 1 0 1 1 0
  BoolVector::iterator removed = cxx14::remove(values.begin(), values.end(), true);
  EXPECT_EQ(static_cast<BoolVector::difference_type>(2), removed - values.begin());
  EXPECT_FALSE(static_cast<bool>(values[0]));
  EXPECT_FALSE(static_cast<bool>(values[1]));

  fill_bits(values, "10110");
  BoolVector::iterator removed_if =
      cxx14::remove_if(values.begin(), values.end(), IsFalse());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(3),
            removed_if - values.begin());
  EXPECT_TRUE(static_cast<bool>(values[0]));
  EXPECT_TRUE(static_cast<bool>(values[1]));
  EXPECT_TRUE(static_cast<bool>(values[2]));

  fill_bits(values, "1100111");  // 1 1 0 0 1 1 1
  BoolVector::iterator unique_end = cxx14::unique(values.begin(), values.end());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(3),
            unique_end - values.begin());
  EXPECT_TRUE(static_cast<bool>(values[0]));
  EXPECT_FALSE(static_cast<bool>(values[1]));
  EXPECT_TRUE(static_cast<bool>(values[2]));
}

// 入口 6–8：reverse / rotate / partition。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolReverseRotatePartition)
{
  BoolVector values;
  fill_bits(values, "10110");
  cxx14::reverse(values.begin(), values.end());
  expect_bits(values, "01101");

  fill_bits(values, "10110");
  cxx14::rotate(values.begin(), values.begin() + 2, values.end());
  expect_bits(values, "11010");

  fill_bits(values, "10110");
  BoolVector::iterator middle =
      cxx14::partition(values.begin(), values.end(), IsFalse());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(2),
            middle - values.begin());
  for (BoolVector::iterator it = values.begin(); it != middle; ++it)
    EXPECT_FALSE(static_cast<bool>(*it));
  for (BoolVector::iterator it = middle; it != values.end(); ++it)
    EXPECT_TRUE(static_cast<bool>(*it));
}

// 入口 9：stable_partition。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolStablePartition)
{
  BoolVector values;
  fill_bits(values, "10110");  // false 元素在位置 1、3
  BoolVector::iterator middle =
      cxx14::stable_partition(values.begin(), values.end(), IsFalse());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(2),
            middle - values.begin());
  expect_bits(values, "00111");
}

// 入口 10–11：sort / stable_sort（默认与自定义比较器入口）。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolSortAndStableSort)
{
  BoolVector values;
  fill_bits(values, "10110");
  cxx14::sort(values.begin(), values.end());
  expect_bits(values, "00111");

  fill_bits(values, "10110");
  cxx14::stable_sort(values.begin(), values.end());
  expect_bits(values, "00111");

  fill_bits(values, "10110");
  cxx14::sort(values.begin(), values.end(), Descending());
  expect_bits(values, "11100");

  fill_bits(values, "10110");
  cxx14::stable_sort(values.begin(), values.end(), Descending());
  expect_bits(values, "11100");
}

// 入口 12–14：partial_sort / partial_sort_copy / nth_element。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolPartialSortAndNthElement)
{
  BoolVector values;
  fill_bits(values, "10110");
  cxx14::partial_sort(values.begin(), values.begin() + 2, values.end());
  EXPECT_FALSE(static_cast<bool>(values[0]));
  EXPECT_FALSE(static_cast<bool>(values[1]));

  fill_bits(values, "10110");
  BoolVector output(5);
  cxx14::partial_sort_copy(values.begin(), values.end(), output.begin(),
                           output.end());
  expect_bits(output, "00111");

  fill_bits(values, "10110");
  cxx14::nth_element(values.begin(), values.begin() + 2, values.end());
  EXPECT_FALSE(static_cast<bool>(values[0]));
  EXPECT_FALSE(static_cast<bool>(values[1]));
  EXPECT_TRUE(static_cast<bool>(values[2]));
}

// 入口 15–18：make_heap / sort_heap / push_heap / pop_heap。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolHeapAlgorithms)
{
  BoolVector values;
  fill_bits(values, "10110");
  cxx14::make_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[0]));  // 大根堆堆顶 = true

  cxx14::sort_heap(values.begin(), values.end());
  expect_bits(values, "00111");

  // push_heap：[1,0] 已是合法堆，追加 true 后恢复堆序。
  fill_bits(values, "10");
  values.push_back(true);
  cxx14::push_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[0]));

  // pop_heap：最大值移到区间末尾，剩余区间仍是堆。
  cxx14::pop_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[2]));
  EXPECT_TRUE(static_cast<bool>(values[0]));
}

// 入口 19–21：next_permutation / prev_permutation / shuffle。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolPermutationAndShuffle)
{
  BoolVector values;
  fill_bits(values, "011");
  EXPECT_TRUE(cxx14::next_permutation(values.begin(), values.end()));
  expect_bits(values, "101");
  EXPECT_TRUE(cxx14::prev_permutation(values.begin(), values.end()));
  expect_bits(values, "011");

  fill_bits(values, "10110");
  Lcg engine;
  cxx14::shuffle(values.begin(), values.end(), engine);
  std::size_t ones = 0;
  for (BoolVector::const_iterator it = values.begin(); it != values.end(); ++it)
    if (*it)
      ++ones;
  EXPECT_EQ(static_cast<std::size_t>(3), ones);
}

// 入口 22–23：move / move_backward。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolMoveAndMoveBackward)
{
  BoolVector source;
  BoolVector target;
  fill_bits(source, "101");
  fill_bits(target, "000");
  cxx14::move(source.begin(), source.end(), target.begin());
  expect_bits(target, "101");

  BoolVector values;
  fill_bits(values, "101");
  cxx14::move_backward(values.begin(), values.end() - 1, values.end());
  expect_bits(values, "110");
}

// 入口 24：inplace_merge。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolInplaceMerge)
{
  BoolVector values;
  fill_bits(values, "0101");  // 两半 {0,1} 与 {0,1} 均已排序
  cxx14::inplace_merge(values.begin(), values.begin() + 2, values.end());
  expect_bits(values, "0011");
}

// 代理迭代器的 reverse_iterator 形态同样可交换（同一根因的入口）。
// REGRESSION: HUNT-R1-C3-01
TEST(ContainerRegression, HuntR1C301VectorBoolProxyViaReverseIterator)
{
  BoolVector values;
  fill_bits(values, "101");  // v = 1 0 1
  typedef cxx14::reverse_iterator<BoolVector::iterator> Reverse;
  cxx14::iter_swap(Reverse(values.end()), Reverse(values.end() - 1));
  // 交换 v[2] 与 v[1] → 1 1 0
  expect_bits(values, "110");
}
