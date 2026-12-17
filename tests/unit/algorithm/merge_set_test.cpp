// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：归并 / 原地归并 / 集合操作（docs/test-contract/algorithm.md
// 第 66–72 行）。
//
// 契约驱动：小尺寸长度矩阵（0..3）逐项对拍「多重集语义」的独立期望；
// 归并的稳定性、inplace_merge 的双向迭代器形态（历史 BUG-ALGO-001 回归）、
// move-only 元素的最小用例单独锁定。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_greater;
using algorithm_test_support::make_list;
using algorithm_test_support::move_only;

const int kAlphabet = 4;   // 小字母表：0..3，便于逐值统计重数

int value_count(const cxx14::vector<int>& sequence, int value)
{
  int count = 0;
  for (cxx14::vector<int>::size_type i = 0; i < sequence.size(); ++i)
    if (sequence[i] == value) ++count;
  return count;
}

void push_repeated(cxx14::vector<int>* out, int value, int count)
{
  for (int i = 0; i < count; ++i) out->push_back(value);
}

cxx14::vector<int> expected_union(const cxx14::vector<int>& lhs,
                                  const cxx14::vector<int>& rhs)
{
  cxx14::vector<int> out;
  for (int value = 0; value < kAlphabet; ++value)
    push_repeated(&out, value,
                  value_count(lhs, value) > value_count(rhs, value)
                      ? value_count(lhs, value) : value_count(rhs, value));
  return out;
}

cxx14::vector<int> expected_intersection(const cxx14::vector<int>& lhs,
                                         const cxx14::vector<int>& rhs)
{
  cxx14::vector<int> out;
  for (int value = 0; value < kAlphabet; ++value)
    push_repeated(&out, value,
                  value_count(lhs, value) < value_count(rhs, value)
                      ? value_count(lhs, value) : value_count(rhs, value));
  return out;
}

cxx14::vector<int> expected_difference(const cxx14::vector<int>& lhs,
                                       const cxx14::vector<int>& rhs)
{
  cxx14::vector<int> out;
  for (int value = 0; value < kAlphabet; ++value)
    {
      const int remaining = value_count(lhs, value) - value_count(rhs, value);
      if (remaining > 0) push_repeated(&out, value, remaining);
    }
  return out;
}

cxx14::vector<int> expected_symmetric_difference(const cxx14::vector<int>& lhs,
                                                 const cxx14::vector<int>& rhs)
{
  cxx14::vector<int> out;
  for (int value = 0; value < kAlphabet; ++value)
    {
      const int delta = value_count(lhs, value) - value_count(rhs, value);
      push_repeated(&out, value, delta > 0 ? delta : -delta);
    }
  return out;
}

cxx14::vector<int> make_sorted(int count, bool second)
{
  static const int first_pattern[] = { 0, 0, 1, 2 };
  static const int second_pattern[] = { 0, 1, 1, 3 };
  cxx14::vector<int> out;
  for (int i = 0; i < count; ++i)
    out.push_back(second ? second_pattern[i] : first_pattern[i]);
  return out;
}

struct keyed
{
  int key;
  int id;
  keyed() : key(0), id(0) { }
  keyed(int key_value, int id_value) : key(key_value), id(id_value) { }
};

struct keyed_less
{
  bool operator()(const keyed& lhs, const keyed& rhs) const
  { return lhs.key < rhs.key; }
};

} // namespace

// CONTRACT: algorithm:66
TEST(AlgorithmMergeSet, MergeMatrixAndLeftFirstStability)
{
  // 两区间长度 0..3 矩阵：结果按升序、内容为两输入的有序合并。
  for (int lhs_size = 0; lhs_size <= 3; ++lhs_size)
    {
      for (int rhs_size = 0; rhs_size <= 3; ++rhs_size)
        {
          cxx14::vector<int> lhs = make_sorted(lhs_size, false);
          cxx14::vector<int> rhs = make_sorted(rhs_size, true);
          int output[6] = { 9, 9, 9, 9, 9, 9 };
          cxx14::vector<int> expected = lhs;
          for (int i = 0; i < rhs_size; ++i) expected.push_back(rhs[i]);
          cxx14::sort(expected.begin(), expected.end());

          int* end = cxx14::merge(lhs.begin(), lhs.end(), rhs.begin(),
                                  rhs.end(), output);
          EXPECT_EQ(output + lhs_size + rhs_size, end);
          for (int i = 0; i < lhs_size + rhs_size; ++i)
            EXPECT_EQ(expected[i], output[i]);
        }
    }

  // 相等元素左侧区间优先（稳定归并的可观察顺序）。
  keyed lhs_values[2] = { keyed(1, 0), keyed(1, 1) };
  keyed rhs_values[1] = { keyed(1, 2) };
  keyed output[3];
  cxx14::merge(lhs_values, lhs_values + 2, rhs_values, rhs_values + 1, output,
               keyed_less());
  EXPECT_EQ(0, output[0].id);
  EXPECT_EQ(1, output[1].id);
  EXPECT_EQ(2, output[2].id);

  // 谓词版：降序合并。
  int descending_lhs[] = { 5, 3 };
  int descending_rhs[] = { 4, 1 };
  int descending_output[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(descending_output + 4,
            cxx14::merge(descending_lhs, descending_lhs + 2,
                         descending_rhs, descending_rhs + 2,
                         descending_output, counting_greater()));
  EXPECT_EQ(5, descending_output[0]);
  EXPECT_EQ(1, descending_output[3]);
}

// CONTRACT: algorithm:67
TEST(AlgorithmMergeSet, InplaceMergeVariantsAndBidirectionalIterators)
{
  // len1 > len2 / len2 > len1 / 相等长度 / 已排序 / 空半区。
  int first_values[] = { 1, 4, 6, 2, 3 };
  cxx14::vector<int> first(first_values, first_values + 5);
  cxx14::inplace_merge(first.begin(), first.begin() + 3, first.end());
  EXPECT_EQ(1, first[0]);
  EXPECT_EQ(2, first[1]);
  EXPECT_EQ(3, first[2]);
  EXPECT_EQ(4, first[3]);
  EXPECT_EQ(6, first[4]);

  int second_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> second(second_values, second_values + 4);
  cxx14::inplace_merge(second.begin(), second.begin() + 1, second.end());
  EXPECT_EQ(1, second[0]);
  EXPECT_EQ(4, second[3]);

  int sorted_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sorted(sorted_values, sorted_values + 4);
  cxx14::inplace_merge(sorted.begin(), sorted.begin() + 2, sorted.end());
  EXPECT_EQ(1, sorted[0]);
  EXPECT_EQ(4, sorted[3]);

  // 空半区提前返回（内容不变）。
  int empty_half_values[] = { 3, 1, 2 };
  cxx14::vector<int> empty_half(empty_half_values, empty_half_values + 3);
  cxx14::inplace_merge(empty_half.begin(), empty_half.begin(),
                       empty_half.end());
  EXPECT_EQ(3, empty_half[0]);
  cxx14::inplace_merge(empty_half.begin(), empty_half.end(),
                       empty_half.end());
  EXPECT_EQ(3, empty_half[0]);

  // 1+1 界限。
  int boundary_values[] = { 2, 1 };
  cxx14::vector<int> boundary(boundary_values, boundary_values + 2);
  cxx14::inplace_merge(boundary.begin(), boundary.begin() + 1, boundary.end());
  EXPECT_EQ(1, boundary[0]);
  EXPECT_EQ(2, boundary[1]);

  // 双向迭代器（cxx14::list）编译 + 运行（BUG-ALGO-001 回归）。
  cxx14::list<int> listed = make_list(first_values, first_values + 5);
  cxx14::list<int>::iterator middle = listed.begin();
  ++middle;
  ++middle;
  ++middle;
  cxx14::inplace_merge(listed.begin(), middle, listed.end());
  cxx14::list<int>::const_iterator it = listed.begin();
  EXPECT_EQ(1, *it);
  ++it; EXPECT_EQ(2, *it);
  ++it; EXPECT_EQ(3, *it);
  ++it; EXPECT_EQ(4, *it);
  ++it; EXPECT_EQ(6, *it);

  // move-only 元素：1+1 与 2+2 最小用例。
  move_only single_pair[2];
  {
    move_only value(2);
    single_pair[0] = cxx14::move(value);
    move_only value2(1);
    single_pair[1] = cxx14::move(value2);
  }
  cxx14::inplace_merge(single_pair, single_pair + 1, single_pair + 2);
  EXPECT_EQ(1, single_pair[0].value());
  EXPECT_EQ(2, single_pair[1].value());

  move_only two_pairs[4];
  {
    const int source[] = { 2, 4, 1, 3 };
    for (int i = 0; i < 4; ++i)
      {
        move_only value(source[i]);
        two_pairs[i] = cxx14::move(value);
      }
  }
  cxx14::inplace_merge(two_pairs, two_pairs + 2, two_pairs + 4);
  EXPECT_EQ(1, two_pairs[0].value());
  EXPECT_EQ(2, two_pairs[1].value());
  EXPECT_EQ(3, two_pairs[2].value());
  EXPECT_EQ(4, two_pairs[3].value());
}

// CONTRACT: algorithm:68
TEST(AlgorithmMergeSet, SetUnionMultisetSemantics)
{
  for (int lhs_size = 0; lhs_size <= 3; ++lhs_size)
    {
      for (int rhs_size = 0; rhs_size <= 3; ++rhs_size)
        {
          cxx14::vector<int> lhs = make_sorted(lhs_size, false);
          cxx14::vector<int> rhs = make_sorted(rhs_size, true);
          cxx14::vector<int> expected = expected_union(lhs, rhs);
          int output[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };
          int* end = cxx14::set_union(lhs.begin(), lhs.end(), rhs.begin(),
                                      rhs.end(), output);
          EXPECT_EQ(output + static_cast<int>(expected.size()), end);
          for (int i = 0; i < static_cast<int>(expected.size()); ++i)
            EXPECT_EQ(expected[i], output[i]);
        }
    }

  // 谓词版：降序集合的并集（多重集取最大重数）。
  int lhs_values[] = { 5, 3, 3, 1 };
  int rhs_values[] = { 4, 3, 2 };
  int output[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  int* end = cxx14::set_union(lhs_values, lhs_values + 4, rhs_values,
                              rhs_values + 3, output, counting_greater());
  EXPECT_EQ(output + 6, end);
  EXPECT_EQ(5, output[0]);
  EXPECT_EQ(4, output[1]);
  EXPECT_EQ(3, output[2]);
  EXPECT_EQ(3, output[3]);
  EXPECT_EQ(2, output[4]);
  EXPECT_EQ(1, output[5]);
}

// CONTRACT: algorithm:69
TEST(AlgorithmMergeSet, SetIntersectionMultisetSemantics)
{
  for (int lhs_size = 0; lhs_size <= 3; ++lhs_size)
    {
      for (int rhs_size = 0; rhs_size <= 3; ++rhs_size)
        {
          cxx14::vector<int> lhs = make_sorted(lhs_size, false);
          cxx14::vector<int> rhs = make_sorted(rhs_size, true);
          cxx14::vector<int> expected = expected_intersection(lhs, rhs);
          int output[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };
          int* end = cxx14::set_intersection(lhs.begin(), lhs.end(),
                                             rhs.begin(), rhs.end(), output);
          EXPECT_EQ(output + static_cast<int>(expected.size()), end);
          for (int i = 0; i < static_cast<int>(expected.size()); ++i)
            EXPECT_EQ(expected[i], output[i]);
        }
    }

  // 无交集 → 空输出。
  int lhs_values[] = { 1, 3 };
  int rhs_values[] = { 2, 4 };
  int output[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(output, cxx14::set_intersection(lhs_values, lhs_values + 2,
                                            rhs_values, rhs_values + 2,
                                            output));
}

// CONTRACT: algorithm:70
TEST(AlgorithmMergeSet, SetDifferenceMultisetSemantics)
{
  for (int lhs_size = 0; lhs_size <= 3; ++lhs_size)
    {
      for (int rhs_size = 0; rhs_size <= 3; ++rhs_size)
        {
          cxx14::vector<int> lhs = make_sorted(lhs_size, false);
          cxx14::vector<int> rhs = make_sorted(rhs_size, true);
          cxx14::vector<int> expected = expected_difference(lhs, rhs);
          int output[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };
          int* end = cxx14::set_difference(lhs.begin(), lhs.end(),
                                           rhs.begin(), rhs.end(), output);
          EXPECT_EQ(output + static_cast<int>(expected.size()), end);
          for (int i = 0; i < static_cast<int>(expected.size()); ++i)
            EXPECT_EQ(expected[i], output[i]);
        }
    }

  // 全包含 → 空输出。
  int lhs_values[] = { 1, 2, 2 };
  int rhs_values[] = { 1, 2, 2 };
  int output[3] = { 0, 0, 0 };
  EXPECT_EQ(output, cxx14::set_difference(lhs_values, lhs_values + 3,
                                          rhs_values, rhs_values + 3, output));
}

// CONTRACT: algorithm:71
TEST(AlgorithmMergeSet, SetSymmetricDifferenceMultisetSemantics)
{
  for (int lhs_size = 0; lhs_size <= 3; ++lhs_size)
    {
      for (int rhs_size = 0; rhs_size <= 3; ++rhs_size)
        {
          cxx14::vector<int> lhs = make_sorted(lhs_size, false);
          cxx14::vector<int> rhs = make_sorted(rhs_size, true);
          cxx14::vector<int> expected = expected_symmetric_difference(lhs, rhs);
          int output[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };
          int* end = cxx14::set_symmetric_difference(
              lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), output);
          EXPECT_EQ(output + static_cast<int>(expected.size()), end);
          for (int i = 0; i < static_cast<int>(expected.size()); ++i)
            EXPECT_EQ(expected[i], output[i]);
        }
    }

  // 相等集合 → 空输出；无交集 → 两区间拼接。
  int lhs_values[] = { 1, 2, 3 };
  int rhs_values[] = { 1, 2, 3 };
  int output[6] = { 0, 0, 0, 0, 0, 0 };
  EXPECT_EQ(output, cxx14::set_symmetric_difference(lhs_values,
                                                    lhs_values + 3,
                                                    rhs_values, rhs_values + 3,
                                                    output));
  int disjoint_values[] = { 4, 6 };
  int merged[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(merged + 5, cxx14::set_symmetric_difference(
      lhs_values, lhs_values + 3, disjoint_values, disjoint_values + 2,
      merged));
  EXPECT_EQ(1, merged[0]);
  EXPECT_EQ(6, merged[4]);
}

// CONTRACT: algorithm:72
TEST(AlgorithmMergeSet, IncludesSubMultiset)
{
  int lhs_values[] = { 0, 0, 1, 2 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);

  int subset_values[] = { 0, 1 };
  cxx14::vector<int> subset(subset_values, subset_values + 2);
  EXPECT_TRUE(cxx14::includes(lhs.begin(), lhs.end(), subset.begin(),
                              subset.end()));
  int duplicate_subset_values[] = { 0, 0 };
  cxx14::vector<int> duplicate_subset(duplicate_subset_values,
                                      duplicate_subset_values + 2);
  EXPECT_TRUE(cxx14::includes(lhs.begin(), lhs.end(), duplicate_subset.begin(),
                              duplicate_subset.end()));

  // 空第二区间=true；空第一区间+非空第二区间=false。
  EXPECT_TRUE(cxx14::includes(lhs.begin(), lhs.end(), lhs.begin(),
                              lhs.begin()));
  cxx14::vector<int> empty;
  EXPECT_FALSE(cxx14::includes(empty.begin(), empty.end(), subset.begin(),
                               subset.end()));

  // 重数不足 / 元素缺失。
  int too_many_values[] = { 0, 0, 0 };
  cxx14::vector<int> too_many(too_many_values, too_many_values + 3);
  EXPECT_FALSE(cxx14::includes(lhs.begin(), lhs.end(), too_many.begin(),
                               too_many.end()));
  int missing_values[] = { 3 };
  cxx14::vector<int> missing(missing_values, missing_values + 1);
  EXPECT_FALSE(cxx14::includes(lhs.begin(), lhs.end(), missing.begin(),
                               missing.end()));

  // 谓词版：降序区间。
  int descending_lhs[] = { 5, 3, 1 };
  int descending_sub[] = { 5, 1 };
  EXPECT_TRUE(cxx14::includes(descending_lhs, descending_lhs + 3,
                              descending_sub, descending_sub + 2,
                              counting_greater()));
  int descending_missing[] = { 4 };
  EXPECT_FALSE(cxx14::includes(descending_lhs, descending_lhs + 3,
                               descending_missing, descending_missing + 1,
                               counting_greater()));
}
