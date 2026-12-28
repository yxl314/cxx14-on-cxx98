// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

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

TEST(ContainerRegression, HuntR1C301VectorBoolRemoveAndUnique)
{
  BoolVector values;
  fill_bits(values, "10110");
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

  fill_bits(values, "1100111");
  BoolVector::iterator unique_end = cxx14::unique(values.begin(), values.end());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(3),
            unique_end - values.begin());
  EXPECT_TRUE(static_cast<bool>(values[0]));
  EXPECT_FALSE(static_cast<bool>(values[1]));
  EXPECT_TRUE(static_cast<bool>(values[2]));
}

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

TEST(ContainerRegression, HuntR1C301VectorBoolStablePartition)
{
  BoolVector values;
  fill_bits(values, "10110");
  BoolVector::iterator middle =
      cxx14::stable_partition(values.begin(), values.end(), IsFalse());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(2),
            middle - values.begin());
  expect_bits(values, "00111");
}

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

TEST(ContainerRegression, HuntR1C301VectorBoolHeapAlgorithms)
{
  BoolVector values;
  fill_bits(values, "10110");
  cxx14::make_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[0]));

  cxx14::sort_heap(values.begin(), values.end());
  expect_bits(values, "00111");

  fill_bits(values, "10");
  values.push_back(true);
  cxx14::push_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[0]));

  cxx14::pop_heap(values.begin(), values.end());
  EXPECT_TRUE(static_cast<bool>(values[2]));
  EXPECT_TRUE(static_cast<bool>(values[0]));
}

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

TEST(ContainerRegression, HuntR1C301VectorBoolInplaceMerge)
{
  BoolVector values;
  fill_bits(values, "0101");
  cxx14::inplace_merge(values.begin(), values.begin() + 2, values.end());
  expect_bits(values, "0011");
}

TEST(ContainerRegression, HuntR1C301VectorBoolProxyViaReverseIterator)
{
  BoolVector values;
  fill_bits(values, "101");
  typedef cxx14::reverse_iterator<BoolVector::iterator> Reverse;
  cxx14::iter_swap(Reverse(values.end()), Reverse(values.end() - 1));
  expect_bits(values, "110");
}
