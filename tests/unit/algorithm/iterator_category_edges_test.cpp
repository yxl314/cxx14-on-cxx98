// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：迭代器类别分派与边界形态（补充 forward / bidirectional /
// input 三类迭代器的实例化路径，以及算法内部的边界分支）。
//
// 契约驱动：这些用例的断言仍是公开接口的可观察结果（返回值/区间内容/位置），
// 只是把同一契约在「非随机访问」迭代器类别上再验证一遍——契约正文对多类算
// 法明确要求 forward/bidirectional/random 三分派可用。
#include <gtest/gtest.h>

#include <sstream>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_greater;
using algorithm_test_support::counting_less;
using algorithm_test_support::is_even;
using algorithm_test_support::is_odd;
using algorithm_test_support::is_positive;
using algorithm_test_support::make_forward_list;
using algorithm_test_support::make_list;
using algorithm_test_support::make_vector;

struct same_parity
{
  bool operator()(int lhs, int rhs) const { return (lhs % 2) == (rhs % 2); }
};

template<typename _Sequence>
int list_position(const _Sequence& sequence,
                  typename _Sequence::const_iterator it)
{
  int position = 0;
  for (typename _Sequence::const_iterator current = sequence.begin();
       current != sequence.end() && current != it; ++current)
    ++position;
  return position;
}

cxx14::vector<int> random_sequence(int count, unsigned long seed)
{
  cxx14::vector<int> out;
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      out.push_back(static_cast<int>((state >> 16) % 101));
    }
  return out;
}

template<typename _Sequence>
cxx14::vector<int> sequence_values(const _Sequence& sequence)
{
  cxx14::vector<int> out;
  for (typename _Sequence::const_iterator it = sequence.begin();
       it != sequence.end(); ++it)
    out.push_back(*it);
  return out;
}

struct late_throwing_pred
{
  mutable int remaining;
  explicit late_throwing_pred(int count = 3) : remaining(count) { }
  bool operator()(int value) const
  {
    if (remaining-- <= 0) throw algorithm_test_support::predicate_failure();
    return value % 2 == 0;
  }
};

struct late_throwing_binary_pred
{
  mutable int remaining;
  explicit late_throwing_binary_pred(int count = 2) : remaining(count) { }
  bool operator()(int lhs, int rhs) const
  {
    if (remaining-- <= 0) throw algorithm_test_support::predicate_failure();
    return (lhs % 2) == (rhs % 2);
  }
};

struct late_throwing_less
{
  mutable int remaining;
  explicit late_throwing_less(int count = 8) : remaining(count) { }
  bool operator()(int lhs, int rhs) const
  {
    if (remaining-- <= 0) throw algorithm_test_support::comparison_failure();
    return lhs < rhs;
  }
};

struct throwing_after_one
{
  mutable int remaining;
  throwing_after_one() : remaining(1) { }
  bool operator()(int lhs, int rhs) const
  {
    if (remaining-- <= 0) throw algorithm_test_support::comparison_failure();
    return lhs < rhs;
  }
};

} // namespace

// CONTRACT: algorithm:5
// CONTRACT: algorithm:6
// CONTRACT: algorithm:7
TEST(AlgorithmIteratorEdges, FindIfRandomAccessUnrolledSlots)
{
  // 随机访问 __find_if 的 4 槽展开 + switch 剩余槽：长度为 4..7 且无命中，
  // 以及命中点覆盖每个展开槽。
  for (int length = 4; length <= 7; ++length)
    {
      cxx14::vector<int> sequence;
      for (int i = 0; i < length; ++i) sequence.push_back(1);
      EXPECT_TRUE(cxx14::find_if(sequence.begin(), sequence.end(), is_even())
                  == sequence.end());
      EXPECT_TRUE(cxx14::find_if_not(sequence.begin(), sequence.end(),
                                     is_positive())
                  == sequence.end());
      EXPECT_FALSE(cxx14::any_of(sequence.begin(), sequence.end(), is_even()));
      EXPECT_TRUE(cxx14::none_of(sequence.begin(), sequence.end(), is_even()));
      EXPECT_FALSE(cxx14::all_of(sequence.begin(), sequence.end(), is_even()));
      for (int hit = 0; hit < length; ++hit)
        {
          sequence[hit] = 2;
          EXPECT_EQ(hit, static_cast<int>(cxx14::find_if(sequence.begin(),
                                                         sequence.end(),
                                                         is_even())
                                          - sequence.begin()));
          EXPECT_EQ(hit, static_cast<int>(cxx14::find_if_not(
              sequence.begin(), sequence.end(), is_odd()) - sequence.begin()));
          sequence[hit] = 1;
        }
    }
}

// CONTRACT: algorithm:1
// CONTRACT: algorithm:5
// forward / bidirectional 迭代器上的线性查找。
TEST(AlgorithmIteratorEdges, FindOnForwardAndBidirectionalRanges)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 4);
  EXPECT_EQ(3, *cxx14::find(forwarded.begin(), forwarded.end(), 3));
  EXPECT_TRUE(cxx14::find(forwarded.begin(), forwarded.end(), 9)
              == forwarded.end());
  EXPECT_EQ(2, *cxx14::find_if(forwarded.begin(), forwarded.end(), is_even()));
  EXPECT_TRUE(cxx14::all_of(forwarded.begin(), forwarded.end(),
                            algorithm_test_support::is_positive()));

  cxx14::list<int> listed = make_list(values, values + 4);
  EXPECT_EQ(4, *cxx14::find(listed.begin(), listed.end(), 4));
  EXPECT_TRUE(cxx14::find(listed.begin(), listed.end(), 9) == listed.end());
  EXPECT_EQ(1, list_position(listed, cxx14::find_if(listed.begin(),
                                                    listed.end(), is_even())));
}

// CONTRACT: algorithm:8
TEST(AlgorithmIteratorEdges, FindEndForwardEmptyNeedleAndNoMatch)
{
  int haystack_values[] = { 1, 2, 1, 2 };
  cxx14::forward_list<int> haystack = make_forward_list(haystack_values,
                                                        haystack_values + 4);
  int needle_values[] = { 1, 2 };
  cxx14::forward_list<int> needle = make_forward_list(needle_values,
                                                      needle_values + 2);
  int absent_values[] = { 7, 9 };   // 同奇偶谓词下也不在 haystack 中出现
  cxx14::forward_list<int> absent = make_forward_list(absent_values,
                                                      absent_values + 2);

  EXPECT_EQ(2, list_position(haystack,
      cxx14::find_end(haystack.begin(), haystack.end(),
                      needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              needle.begin(), needle.begin())
              == haystack.end());
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              absent.begin(), absent.end())
              == haystack.end());
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              absent.begin(), absent.end(), same_parity())
              == haystack.end());
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              needle.begin(), needle.begin(), same_parity())
              == haystack.end());
  EXPECT_EQ(2, list_position(haystack,
      cxx14::find_end(haystack.begin(), haystack.end(),
                      needle.begin(), needle.end(), same_parity())));
}

// CONTRACT: algorithm:9
TEST(AlgorithmIteratorEdges, FindFirstOfForwardPredicateNoMatch)
{
  int values[] = { 1, 3, 5 };
  cxx14::forward_list<int> sequence = make_forward_list(values, values + 3);
  int needle_values[] = { 2, 4 };
  cxx14::forward_list<int> needle = make_forward_list(needle_values,
                                                      needle_values + 2);
  EXPECT_TRUE(cxx14::find_first_of(sequence.begin(), sequence.end(),
                                   needle.begin(), needle.end(),
                                   same_parity())
              == sequence.end());
  EXPECT_TRUE(cxx14::find_first_of(sequence.begin(), sequence.end(),
                                   needle.begin(), needle.end())
              == sequence.end());
}

// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, AdjacentFindBidirectionalEdges)
{
  int empty_values[] = { 0 };
  cxx14::list<int> empty = make_list(empty_values, empty_values);
  EXPECT_TRUE(cxx14::adjacent_find(empty.begin(), empty.end()) == empty.end());
  EXPECT_TRUE(cxx14::adjacent_find(empty.begin(), empty.end(), same_parity())
              == empty.end());

  int single_values[] = { 1 };
  cxx14::list<int> single = make_list(single_values, single_values + 1);
  EXPECT_TRUE(cxx14::adjacent_find(single.begin(), single.end())
              == single.end());
  EXPECT_TRUE(cxx14::adjacent_find(single.begin(), single.end(),
                                   same_parity())
              == single.end());

  int no_adjacent_values[] = { 1, 2, 3 };
  cxx14::forward_list<int> no_adjacent = make_forward_list(
      no_adjacent_values, no_adjacent_values + 3);
  EXPECT_TRUE(cxx14::adjacent_find(no_adjacent.begin(), no_adjacent.end(),
                                   same_parity())
              == no_adjacent.end());   // 同奇偶谓词下也不相邻

  int adjacent_values[] = { 1, 2, 2, 3 };
  cxx14::forward_list<int> adjacent = make_forward_list(adjacent_values,
                                                        adjacent_values + 4);
  EXPECT_EQ(1, list_position(adjacent,
      cxx14::adjacent_find(adjacent.begin(), adjacent.end(), same_parity())));
}

// CONTRACT: algorithm:14
// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, MismatchAndEqualInputIterators)
{
  std::istringstream first_stream("1 2 3 4");
  std::istringstream second_stream("1 2 3 4");
  cxx14::pair<cxx14::istream_iterator<int>, cxx14::istream_iterator<int> >
      equal_result = cxx14::mismatch(
          cxx14::istream_iterator<int>(first_stream),
          cxx14::istream_iterator<int>(),
          cxx14::istream_iterator<int>(second_stream),
          cxx14::istream_iterator<int>(),
          same_parity());
  EXPECT_TRUE(equal_result.first == cxx14::istream_iterator<int>());

  std::istringstream third_stream("1 2 9 4");
  std::istringstream fourth_stream("1 2 9 4");
  cxx14::pair<cxx14::istream_iterator<int>, cxx14::istream_iterator<int> >
      differing = cxx14::mismatch(
          cxx14::istream_iterator<int>(third_stream),
          cxx14::istream_iterator<int>(),
          cxx14::istream_iterator<int>(fourth_stream),
          cxx14::istream_iterator<int>(),
          same_parity());
  EXPECT_TRUE(differing.first == cxx14::istream_iterator<int>());

  std::istringstream fifth_stream("1 2 3");
  std::istringstream sixth_stream("1 2 4");
  EXPECT_FALSE(cxx14::equal(
      cxx14::istream_iterator<int>(fifth_stream),
      cxx14::istream_iterator<int>(),
      cxx14::istream_iterator<int>(sixth_stream),
      cxx14::istream_iterator<int>(),
      same_parity()));
}

// CONTRACT: algorithm:15
// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, EqualFourIteratorPredicateBranches)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int parity_ok_values[] = { 3, 4, 5 };
  cxx14::vector<int> parity_ok(parity_ok_values, parity_ok_values + 3);
  int parity_bad_values[] = { 3, 4, 6 };
  cxx14::vector<int> parity_bad(parity_bad_values, parity_bad_values + 3);

  // 谓词在某元素返回 false → 循环内提前 false。
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(), parity_bad.begin(),
                            parity_bad.end(), same_parity()));
  // 循环走完两区间同时耗尽 → true。
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(), parity_ok.begin(),
                           parity_ok.end(), same_parity()));
}

// CONTRACT: algorithm:19
TEST(AlgorithmIteratorEdges, SearchForwardPartialMatchAndPredicate)
{
  int haystack_values[] = { 1, 1, 2, 1, 2, 3 };
  cxx14::forward_list<int> haystack = make_forward_list(haystack_values,
                                                        haystack_values + 6);
  int needle_values[] = { 1, 2, 3 };
  cxx14::forward_list<int> needle = make_forward_list(needle_values,
                                                      needle_values + 3);
  int single_values[] = { 3 };
  cxx14::forward_list<int> single = make_forward_list(single_values,
                                                      single_values + 1);

  EXPECT_EQ(3, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    needle.begin(), needle.end())));
  EXPECT_EQ(5, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    single.begin(), single.end())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            needle.begin(), needle.begin())
              == haystack.begin());

  int absent_values[] = { 4, 6 };   // 同奇偶谓词下 haystack 无连续两个偶数
  cxx14::forward_list<int> absent = make_forward_list(absent_values,
                                                      absent_values + 2);
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end())
              == haystack.end());

  // 谓词版（含单元素快速路径与部分匹配回退）。
  int parity_needle_values[] = { 2, 3 };
  cxx14::forward_list<int> parity_needle = make_forward_list(
      parity_needle_values, parity_needle_values + 2);
  EXPECT_EQ(2, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    parity_needle.begin(), parity_needle.end(),
                    same_parity())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            parity_needle.begin(), parity_needle.begin(),
                            same_parity())
              == haystack.begin());
  int parity_single_values[] = { 4 };
  cxx14::forward_list<int> parity_single = make_forward_list(
      parity_single_values, parity_single_values + 1);
  EXPECT_EQ(2, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    parity_single.begin(), parity_single.end(),
                    same_parity())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end(), same_parity())
              == haystack.end());
}

// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchNForwardAndPredicateRuns)
{
  int values[] = { 2, 1, 1, 2, 1, 1, 1 };
  cxx14::forward_list<int> sequence = make_forward_list(values, values + 7);

  EXPECT_EQ(4, list_position(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 3, 1)));
  EXPECT_EQ(1, list_position(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 2, 1)));
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), 5, 1)
              == sequence.end());

  // 谓词版：命中后扫描到非匹配再继续找下一段。
  int pred_values[] = { 1, 5, 6, 2, 7, 8, 9 };
  cxx14::vector<int> pred_sequence(pred_values, pred_values + 7);
  EXPECT_EQ(4, static_cast<int>(cxx14::search_n(pred_sequence.begin(),
                                                pred_sequence.end(), 3, 6,
                                                counting_greater())
                                - pred_sequence.begin()));
  EXPECT_TRUE(cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                              4, 6, counting_greater())
              == pred_sequence.end());
}

// CONTRACT: algorithm:17
// CONTRACT: algorithm:18
TEST(AlgorithmIteratorEdges, IsPermutationDuplicateSkip)
{
  int lhs_values[] = { 1, 1, 2, 2 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  int same_values[] = { 2, 1, 2, 1 };
  cxx14::vector<int> same(same_values, same_values + 4);
  int different_values[] = { 2, 2, 2, 2 };
  cxx14::vector<int> different(different_values, different_values + 4);

  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(), same.begin()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     different.begin()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    same.begin(), same.end()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     different.begin(), different.end()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(), same.begin(),
                                    same.end(), same_parity()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(), different.begin(),
                                     different.end(), same_parity()));
}

// CONTRACT: algorithm:44
TEST(AlgorithmIteratorEdges, RotateForwardAllSplits)
{
  for (int n = 1; n <= 6; ++n)
    {
      for (int k = 0; k <= n; ++k)
        {
          cxx14::vector<int> values = algorithm_test_support::iota_vector(n, 1);
          cxx14::forward_list<int> sequence = make_forward_list(&values[0],
                                                                &values[0] + n);
          cxx14::forward_list<int>::iterator middle = sequence.begin();
          for (int i = 0; i < k; ++i) ++middle;
          cxx14::forward_list<int>::iterator result = cxx14::rotate(
              sequence.begin(), middle, sequence.end());
          EXPECT_EQ(n - k, list_position(sequence, result));
          int expected = ((0 + k) % n) + 1;
          EXPECT_EQ(expected, *sequence.begin());
        }
    }
}

// CONTRACT: algorithm:44
TEST(AlgorithmIteratorEdges, RotateBidirectionalAllSplits)
{
  for (int n = 1; n <= 6; ++n)
    {
      for (int k = 0; k <= n; ++k)
        {
          cxx14::vector<int> values = algorithm_test_support::iota_vector(n, 1);
          cxx14::list<int> sequence = make_list(&values[0], &values[0] + n);
          cxx14::list<int>::iterator middle = sequence.begin();
          for (int i = 0; i < k; ++i) ++middle;
          cxx14::list<int>::iterator result = cxx14::rotate(
              sequence.begin(), middle, sequence.end());
          EXPECT_EQ(n - k, list_position(sequence, result));
          EXPECT_EQ(((0 + k) % n) + 1, *sequence.begin());
        }
    }
}

// CONTRACT: algorithm:48
// CONTRACT: algorithm:49
TEST(AlgorithmIteratorEdges, UniquePredicateEmptyForwardRanges)
{
  int values[] = { 1, 1, 2, 2, 3 };
  cxx14::forward_list<int> sequence = make_forward_list(values, values + 5);
  cxx14::forward_list<int>::iterator tail = cxx14::unique(
      sequence.begin(), sequence.end());
  EXPECT_EQ(3, list_position(sequence, tail));

  cxx14::list<int> empty;
  EXPECT_TRUE(cxx14::unique(empty.begin(), empty.end(), same_parity())
              == empty.end());

  int target[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(target, cxx14::unique_copy(empty.begin(), empty.end(), target,
                                       same_parity()));
}

// CONTRACT: algorithm:51
TEST(AlgorithmIteratorEdges, StablePartitionForwardIteratorFastPath)
{
  int values[] = { 2, 1, 4, 3, 6, 5 };
  cxx14::list<int> sequence = make_list(values, values + 6);
  cxx14::list<int>::iterator point = cxx14::stable_partition(
      sequence.begin(), sequence.end(), is_even());
  EXPECT_EQ(3, list_position(sequence, point));
  EXPECT_TRUE(is_even()(*sequence.begin()));

  // 全真 → 返回 last（__find_if_not 后 first==last 分支）。
  int all_values[] = { 2, 4, 6 };
  cxx14::forward_list<int> all = make_forward_list(all_values,
                                                   all_values + 3);
  EXPECT_TRUE(cxx14::stable_partition(all.begin(), all.end(), is_even())
              == all.end());

  int mixed_values[] = { 1, 2, 3, 4 };
  cxx14::forward_list<int> mixed = make_forward_list(mixed_values,
                                                     mixed_values + 4);
  cxx14::forward_list<int>::iterator mixed_point = cxx14::stable_partition(
      mixed.begin(), mixed.end(), is_even());
  EXPECT_EQ(2, list_position(mixed, mixed_point));
}

// CONTRACT: algorithm:55
TEST(AlgorithmIteratorEdges, SortInsertionSortPatterns)
{
  // 更大的随机/有序/逆序输入覆盖 __unguarded_linear_insert 的两个出口。
  const int n = 64;
  cxx14::vector<int> random_input = random_sequence(n, 20240401u);
  cxx14::sort(random_input.begin(), random_input.end());
  for (int i = 1; i < n; ++i) EXPECT_LE(random_input[i - 1], random_input[i]);

  cxx14::vector<int> sorted_input;
  for (int i = 0; i < n; ++i) sorted_input.push_back(i);
  cxx14::sort(sorted_input.begin(), sorted_input.end());
  EXPECT_EQ(0, sorted_input[0]);

  cxx14::vector<int> reversed_input;
  for (int i = n; i > 0; --i) reversed_input.push_back(i);
  cxx14::sort(reversed_input.begin(), reversed_input.end());
  EXPECT_EQ(1, reversed_input[0]);

  cxx14::vector<int> equal_input(n, 7);
  cxx14::sort(equal_input.begin(), equal_input.end());
  EXPECT_EQ(7, equal_input[n - 1]);

  // 小输入（≤ 插入排序阈值）与恰好阈值边界。
  for (int size = 1; size <= 17; ++size)
    {
      cxx14::vector<int> input = random_sequence(size, 20240402u + size);
      cxx14::sort(input.begin(), input.end());
      for (int i = 1; i < size; ++i) EXPECT_LE(input[i - 1], input[i]);
    }
}

// CONTRACT: algorithm:60
// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, IsSortedForwardBidirectionalEdges)
{
  cxx14::list<int> empty;
  EXPECT_TRUE(cxx14::is_sorted(empty.begin(), empty.end()));
  EXPECT_TRUE(cxx14::is_sorted_until(empty.begin(), empty.end())
              == empty.end());

  int single_values[] = { 1 };
  cxx14::forward_list<int> single = make_forward_list(single_values,
                                                      single_values + 1);
  EXPECT_TRUE(cxx14::is_sorted(single.begin(), single.end()));
  EXPECT_TRUE(cxx14::is_sorted_until(single.begin(), single.end())
              == single.end());

  int break_values[] = { 1, 3, 2 };
  cxx14::list<int> breaking = make_list(break_values, break_values + 3);
  EXPECT_FALSE(cxx14::is_sorted(breaking.begin(), breaking.end()));
  EXPECT_EQ(2, list_position(breaking,
                             cxx14::is_sorted_until(breaking.begin(),
                                                    breaking.end())));
}

// CONTRACT: algorithm:66
// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergeAdaptiveBranches)
{
  // len1 <= len2（前向缓冲区路径）。
  int forward_values[] = { 1, 2, 5, 3, 4, 6, 7, 8 };
  cxx14::vector<int> forward_merge(forward_values, forward_values + 8);
  cxx14::inplace_merge(forward_merge.begin(), forward_merge.begin() + 3,
                       forward_merge.end());
  for (int i = 1; i < 8; ++i) EXPECT_LE(forward_merge[i - 1],
                                        forward_merge[i]);

  // len1 > len2 且左半区先耗尽（backward 合并早退分支）。
  int backward_values[] = { 3, 4, 5, 1, 2 };
  cxx14::vector<int> backward_merge(backward_values, backward_values + 5);
  cxx14::inplace_merge(backward_merge.begin(), backward_merge.begin() + 3,
                       backward_merge.end());
  for (int i = 1; i < 5; ++i) EXPECT_LE(backward_merge[i - 1],
                                        backward_merge[i]);

  // 双向迭代器版本（list）：len1 > len2 / len1 < len2 / 空半区。
  int list_values[] = { 1, 4, 5, 2, 3, 6 };
  cxx14::list<int> listed = make_list(list_values, list_values + 6);
  cxx14::list<int>::iterator middle = listed.begin();
  for (int i = 0; i < 3; ++i) ++middle;
  cxx14::inplace_merge(listed.begin(), middle, listed.end());
  cxx14::vector<int> listed_values = sequence_values(listed);
  for (int i = 1; i < 6; ++i) EXPECT_LE(listed_values[i - 1], listed_values[i]);

  cxx14::list<int> empty_half = make_list(list_values, list_values + 6);
  cxx14::inplace_merge(empty_half.begin(), empty_half.begin(), empty_half.end());
  cxx14::inplace_merge(empty_half.begin(), empty_half.begin(), empty_half.end());
  EXPECT_EQ(6u, empty_half.size());
}

// CONTRACT: algorithm:68
// CONTRACT: algorithm:69
// CONTRACT: algorithm:70
// CONTRACT: algorithm:71
TEST(AlgorithmIteratorEdges, SetOperationsSecondRangeSmaller)
{
  int lhs_values[] = { 2, 4, 6 };
  int rhs_values[] = { 1, 3, 5, 7 };
  int output[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

  int* difference_end = cxx14::set_difference(lhs_values, lhs_values + 3,
                                              rhs_values, rhs_values + 4,
                                              output);
  EXPECT_EQ(output + 3, difference_end);   // 第二区间的 1,3,5 只推进不输出
  EXPECT_EQ(2, output[0]);

  int* symmetric_end = cxx14::set_symmetric_difference(
      lhs_values, lhs_values + 3, rhs_values, rhs_values + 4, output);
  EXPECT_EQ(output + 7, symmetric_end);
  EXPECT_EQ(1, output[0]);
  EXPECT_EQ(7, output[6]);

  int* union_end = cxx14::set_union(lhs_values, lhs_values + 3,
                                    rhs_values, rhs_values + 4, output);
  EXPECT_EQ(output + 7, union_end);

  int* intersection_end = cxx14::set_intersection(
      lhs_values, lhs_values + 3, rhs_values, rhs_values + 4, output);
  EXPECT_EQ(output, intersection_end);
}

// CONTRACT: algorithm:9
TEST(AlgorithmIteratorEdges, FindFirstOfNonPredicateEdges)
{
  int values[] = { 4, 5, 6, 7 };
  cxx14::list<int> list_values = make_list(values, values + 4);
  int needle_values[] = { 6, 8 };
  cxx14::list<int> needle = make_list(needle_values, needle_values + 2);
  EXPECT_EQ(2, list_position(list_values,
      cxx14::find_first_of(list_values.begin(), list_values.end(),
                           needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::find_first_of(list_values.begin(), list_values.end(),
                                   needle.begin(), needle.begin())
              == list_values.end());
  int absent_values[] = { 42 };
  cxx14::list<int> absent = make_list(absent_values, absent_values + 1);
  EXPECT_TRUE(cxx14::find_first_of(list_values.begin(), list_values.end(),
                                   absent.begin(), absent.end())
              == list_values.end());

  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 4);
  EXPECT_TRUE(cxx14::find_first_of(forwarded.begin(), forwarded.end(),
                                   absent.begin(), absent.end())
              == forwarded.end());
}

// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, AdjacentFindNonPredicateEdges)
{
  int values[] = { 1, 2, 2, 3 };
  cxx14::list<int> listed = make_list(values, values + 4);
  EXPECT_EQ(1, list_position(listed,
      cxx14::adjacent_find(listed.begin(), listed.end())));
  int none_values[] = { 1, 2, 3 };
  cxx14::list<int> none = make_list(none_values, none_values + 3);
  EXPECT_TRUE(cxx14::adjacent_find(none.begin(), none.end()) == none.end());

  cxx14::forward_list<int> forwarded = make_forward_list(none_values,
                                                         none_values + 3);
  EXPECT_TRUE(cxx14::adjacent_find(forwarded.begin(), forwarded.end())
              == forwarded.end());
  cxx14::forward_list<int> adjacent = make_forward_list(values, values + 4);
  EXPECT_EQ(1, list_position(adjacent,
      cxx14::adjacent_find(adjacent.begin(), adjacent.end())));
}

// CONTRACT: algorithm:13
TEST(AlgorithmIteratorEdges, MismatchThirdFormInputPredicate)
{
  std::istringstream first_stream("1 2 3 4");
  std::istringstream second_stream("1 2 3 4 5");
  cxx14::pair<cxx14::istream_iterator<int>, cxx14::istream_iterator<int> >
      result = cxx14::mismatch(
          cxx14::istream_iterator<int>(first_stream),
          cxx14::istream_iterator<int>(),
          cxx14::istream_iterator<int>(second_stream), same_parity());
  EXPECT_TRUE(result.first == cxx14::istream_iterator<int>());

  std::istringstream third_stream("1 2 9");
  std::istringstream fourth_stream("1 2 3");
  cxx14::pair<cxx14::istream_iterator<int>, cxx14::istream_iterator<int> >
      differing = cxx14::mismatch(
          cxx14::istream_iterator<int>(third_stream),
          cxx14::istream_iterator<int>(),
          cxx14::istream_iterator<int>(fourth_stream), same_parity());
  EXPECT_TRUE(differing.first == cxx14::istream_iterator<int>());
}

// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, EqualFourIteratorInputPredicate)
{
  std::istringstream first_stream("1 2 3");
  std::istringstream second_stream("1 2 3");
  EXPECT_TRUE(cxx14::equal(
      cxx14::istream_iterator<int>(first_stream),
      cxx14::istream_iterator<int>(),
      cxx14::istream_iterator<int>(second_stream),
      cxx14::istream_iterator<int>(),
      same_parity()));

  std::istringstream third_stream("1 2 3");
  std::istringstream fourth_stream("1 2 4");
  EXPECT_FALSE(cxx14::equal(
      cxx14::istream_iterator<int>(third_stream),
      cxx14::istream_iterator<int>(),
      cxx14::istream_iterator<int>(fourth_stream),
      cxx14::istream_iterator<int>(),
      same_parity()));
}

// CONTRACT: algorithm:19
TEST(AlgorithmIteratorEdges, SearchBidirectionalEdges)
{
  int haystack_values[] = { 9, 1, 2, 1, 2, 3 };
  cxx14::list<int> haystack = make_list(haystack_values, haystack_values + 6);
  int needle_values[] = { 1, 2, 3 };
  cxx14::list<int> needle = make_list(needle_values, needle_values + 3);
  int absent_values[] = { 4, 6 };
  cxx14::list<int> absent = make_list(absent_values, absent_values + 2);

  EXPECT_EQ(3, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            needle.begin(), needle.begin())
              == haystack.begin());
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end())
              == haystack.end());
  // 谓词版：单元素快速路径 + 无命中 + 多元素命中。
  int even_values[] = { 4 };
  cxx14::list<int> even = make_list(even_values, even_values + 1);
  EXPECT_EQ(2, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(), even.begin(),
                    even.end(), same_parity())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end(), same_parity())
              == haystack.end());
  int parity_values[] = { 2, 3 };
  cxx14::list<int> parity = make_list(parity_values, parity_values + 2);
  EXPECT_EQ(2, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(), parity.begin(),
                    parity.end(), same_parity())));
}

// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchNBidirectionalAndPredicateMiss)
{
  int values[] = { 2, 1, 1, 1, 3 };
  cxx14::list<int> listed = make_list(values, values + 5);
  EXPECT_EQ(1, list_position(listed,
      cxx14::search_n(listed.begin(), listed.end(), 3, 1)));
  EXPECT_TRUE(cxx14::search_n(listed.begin(), listed.end(), 4, 1)
              == listed.end());
  EXPECT_TRUE(cxx14::search_n(listed.begin(), listed.end(), 2, 7)
              == listed.end());

  int pred_values[] = { 1, 5, 6, 2, 7, 8 };
  cxx14::vector<int> pred_sequence(pred_values, pred_values + 6);
  EXPECT_TRUE(cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                              2, 9, counting_greater())
              == pred_sequence.end());   // 谓词版无命中
}

// CONTRACT: algorithm:48
TEST(AlgorithmIteratorEdges, UniqueNonPredicateEmptyAndFindPath)
{
  int empty_values[] = { 0 };
  cxx14::list<int> empty = make_list(empty_values, empty_values);
  EXPECT_TRUE(cxx14::unique(empty.begin(), empty.end()) == empty.end());

  int all_same_values[] = { 4, 4, 4 };
  cxx14::forward_list<int> all_same = make_forward_list(all_same_values,
                                                        all_same_values + 3);
  EXPECT_EQ(1, list_position(all_same,
      cxx14::unique(all_same.begin(), all_same.end())));
}

// CONTRACT: algorithm:55
TEST(AlgorithmIteratorEdges, SortPointerIteratorPatterns)
{
  const int n = 64;
  int random_values[64];
  unsigned long state = 20240501u;
  for (int i = 0; i < n; ++i)
    {
      state = state * 1103515245u + 12345u;
      random_values[i] = static_cast<int>((state >> 16) % 137);
    }
  cxx14::sort(random_values, random_values + n);
  for (int i = 1; i < n; ++i) EXPECT_LE(random_values[i - 1], random_values[i]);

  int sorted_values[64];
  for (int i = 0; i < n; ++i) sorted_values[i] = i;
  cxx14::sort(sorted_values, sorted_values + n);
  EXPECT_EQ(0, sorted_values[0]);

  int reversed_values[64];
  for (int i = 0; i < n; ++i) reversed_values[i] = n - i;
  cxx14::sort(reversed_values, reversed_values + n);
  EXPECT_EQ(1, reversed_values[0]);

  int equal_values[64];
  for (int i = 0; i < n; ++i) equal_values[i] = 9;
  cxx14::sort(equal_values, equal_values + n);
  EXPECT_EQ(9, equal_values[n - 1]);
}

// CONTRACT: algorithm:59
TEST(AlgorithmIteratorEdges, NthElementPointerAndBothCutArms)
{
  int values[64];
  for (int i = 0; i < 64; ++i) values[i] = (i * 29 + 5) % 67;
  cxx14::nth_element(values, values + 20, values + 64);
  for (int i = 0; i < 20; ++i) EXPECT_LE(values[i], values[20]);
  for (int i = 21; i < 64; ++i) EXPECT_GE(values[i], values[20]);

  // 已降序的区间上取靠前/靠后的 nth，覆盖 introselect 的两种切分分支。
  for (int nth = 1; nth < 64; nth += 31)
    {
      int descending[64];
      for (int i = 0; i < 64; ++i) descending[i] = 64 - i;
      cxx14::nth_element(descending, descending + nth, descending + 64);
      EXPECT_EQ(nth + 1, descending[nth]);
      for (int i = 0; i < nth; ++i) EXPECT_LE(descending[i], descending[nth]);
      for (int i = nth + 1; i < 64; ++i)
        EXPECT_GE(descending[i], descending[nth]);
    }
}

// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, IsSortedUntilComparatorEmptyEdges)
{
  int empty_values[] = { 0 };
  EXPECT_EQ(empty_values + 0, cxx14::is_sorted_until(empty_values,
                                                     empty_values,
                                                     counting_less()));
  int single_values[] = { 1 };
  EXPECT_EQ(single_values + 1, cxx14::is_sorted_until(single_values,
                                                      single_values + 1,
                                                      counting_less()));

  int descending_values[] = { 5, 4, 3 };
  cxx14::list<int> listed = make_list(descending_values,
                                      descending_values + 3);
  EXPECT_EQ(3, list_position(listed,
      cxx14::is_sorted_until(listed.begin(), listed.end(),
                             counting_greater())));
  cxx14::list<int> empty;
  EXPECT_TRUE(cxx14::is_sorted_until(empty.begin(), empty.end(),
                                     counting_greater())
              == empty.end());
}

// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergeEndpointAndBidirectional)
{
  int first_values[] = { 1, 3, 2, 4 };
  cxx14::vector<int> first(first_values, first_values + 4);
  cxx14::inplace_merge(first.begin(), first.begin(), first.end());  // 空左半
  cxx14::inplace_merge(first.begin(), first.end(), first.end());    // 空右半
  EXPECT_EQ(1, first[0]);

  cxx14::list<int> listed = make_list(first_values, first_values + 4);
  cxx14::list<int>::iterator middle = listed.begin();
  ++middle;
  ++middle;
  cxx14::inplace_merge(listed.begin(), middle, listed.end());
  cxx14::inplace_merge(listed.begin(), listed.begin(), listed.end());
  cxx14::inplace_merge(listed.begin(), listed.end(), listed.end());
  EXPECT_EQ(4u, listed.size());

  // list 上 len1 < len2 与 len1 > len2。
  int longer_values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::list<int> left_short = make_list(longer_values, longer_values + 6);
  cxx14::list<int>::iterator short_middle = left_short.begin();
  ++short_middle;
  ++short_middle;
  cxx14::inplace_merge(left_short.begin(), short_middle, left_short.end());
  EXPECT_EQ(6u, left_short.size());
  cxx14::vector<int> short_values = sequence_values(left_short);
  for (int i = 1; i < 6; ++i) EXPECT_LE(short_values[i - 1], short_values[i]);

  cxx14::list<int> left_long = make_list(longer_values, longer_values + 6);
  cxx14::list<int>::iterator long_middle = left_long.begin();
  for (int i = 0; i < 4; ++i) ++long_middle;
  cxx14::inplace_merge(left_long.begin(), long_middle, left_long.end());
  EXPECT_EQ(6u, left_long.size());
}

// CONTRACT: algorithm:68
// CONTRACT: algorithm:69
// CONTRACT: algorithm:70
// CONTRACT: algorithm:71
// CONTRACT: algorithm:72
TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)
{
  int lhs_values[] = { 6, 4, 2 };
  int rhs_values[] = { 5, 3, 1 };
  int output[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  EXPECT_EQ(output + 6, cxx14::set_union(lhs_values, lhs_values + 3,
                                         rhs_values, rhs_values + 3, output,
                                         counting_greater()));
  EXPECT_EQ(6, output[0]);
  EXPECT_EQ(1, output[5]);

  // {6,4,2} 与 {5,3,1} 无交集 → 空输出。
  EXPECT_EQ(output, cxx14::set_intersection(lhs_values, lhs_values + 3,
                                            rhs_values, rhs_values + 3,
                                            output, counting_greater()));

  int difference_lhs[] = { 6, 2 };
  int difference_rhs[] = { 5, 3, 1 };
  EXPECT_EQ(output + 2, cxx14::set_difference(difference_lhs,
                                              difference_lhs + 2,
                                              difference_rhs,
                                              difference_rhs + 3, output,
                                              counting_greater()));
  EXPECT_EQ(6, output[0]);

  EXPECT_EQ(output + 6, cxx14::set_symmetric_difference(
      lhs_values, lhs_values + 3, rhs_values, rhs_values + 3, output,
      counting_greater()));

  EXPECT_TRUE(cxx14::includes(lhs_values, lhs_values + 3, rhs_values,
                              rhs_values + 3, counting_greater()) == false);
  int subset_values[] = { 6, 2 };
  EXPECT_TRUE(cxx14::includes(lhs_values, lhs_values + 3, subset_values,
                              subset_values + 2, counting_greater()));
}

// CONTRACT: algorithm:79
// CONTRACT: algorithm:80
// CONTRACT: algorithm:84
TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)
{
  const int small = 1;
  const int large = 2;
  EXPECT_EQ(1, (cxx14::min)(large, small));    // b < a 分支
  EXPECT_EQ(2, (cxx14::max)(large, small));
  EXPECT_EQ(1, (cxx14::min)(large, small, counting_less()));
  EXPECT_EQ(2, (cxx14::max)(large, small, counting_less()));

  cxx14::pair<int, int> reversed = (cxx14::minmax)(large, small);
  EXPECT_EQ(1, reversed.first);
  EXPECT_EQ(2, reversed.second);
  cxx14::pair<int, int> reversed_comp = (cxx14::minmax)(large, small,
                                                        counting_less());
  EXPECT_EQ(1, reversed_comp.first);
  EXPECT_EQ(2, reversed_comp.second);
}

// CONTRACT: algorithm:86
// CONTRACT: algorithm:87
TEST(AlgorithmIteratorEdges, PermutationEmptyAndSingleVectorIterators)
{
  cxx14::vector<int> empty;
  EXPECT_FALSE(cxx14::next_permutation(empty.begin(), empty.end()));
  EXPECT_FALSE(cxx14::prev_permutation(empty.begin(), empty.end()));
  EXPECT_FALSE(cxx14::next_permutation(empty.begin(), empty.end(),
                                       counting_less()));
  EXPECT_FALSE(cxx14::prev_permutation(empty.begin(), empty.end(),
                                       counting_less()));

  cxx14::vector<int> single;
  single.push_back(7);
  EXPECT_FALSE(cxx14::next_permutation(single.begin(), single.end()));
  EXPECT_FALSE(cxx14::prev_permutation(single.begin(), single.end()));
  EXPECT_EQ(7, single[0]);
}

// CONTRACT: algorithm:81
// CONTRACT: algorithm:82
TEST(AlgorithmIteratorEdges, MinMaxElementComparatorUpdates)
{
  int values[] = { 2, 3, 5, 1 };
  cxx14::vector<int> sequence(values, values + 4);
  // greater 语义下"最小" = 最大值：3>2、5>3 时更新结果。
  EXPECT_EQ(5, *cxx14::min_element(sequence.begin(), sequence.end(),
                                   counting_greater()));
  // less 语义下"最大" = 最大值：同样在 UPDATE 分支更新。
  EXPECT_EQ(5, *cxx14::max_element(sequence.begin(), sequence.end(),
                                   counting_less()));
}

// CONTRACT: algorithm:8
TEST(AlgorithmIteratorEdges, FindEndPredicateBidirectionalEmptyNeedle)
{
  int haystack_values[] = { 1, 2, 1, 2 };
  int needle_values[] = { 1, 2 };
  cxx14::list<int> haystack = make_list(haystack_values, haystack_values + 4);
  cxx14::list<int> needle = make_list(needle_values, needle_values + 2);
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              needle.begin(), needle.begin(), same_parity())
              == haystack.end());
  EXPECT_EQ(2, list_position(haystack,
      cxx14::find_end(haystack.begin(), haystack.end(),
                      needle.begin(), needle.end(), same_parity())));
}

// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, AdjacentFindBidirectionalEmpty)
{
  int empty_values[] = { 0 };
  cxx14::list<int> list_empty = make_list(empty_values, empty_values);
  EXPECT_TRUE(cxx14::adjacent_find(list_empty.begin(), list_empty.end())
              == list_empty.end());

  int single_values[] = { 1 };
  cxx14::forward_list<int> forward_single = make_forward_list(
      single_values, single_values + 1);
  EXPECT_TRUE(cxx14::adjacent_find(forward_single.begin(),
                                   forward_single.end())
              == forward_single.end());
}

// CONTRACT: algorithm:13
// CONTRACT: algorithm:14
TEST(AlgorithmIteratorEdges, MismatchPredicateBidirectional)
{
  int lhs_values[] = { 1, 2, 3 };
  int rhs_values[] = { 1, 2, 4 };
  cxx14::list<int> lhs = make_list(lhs_values, lhs_values + 3);
  cxx14::list<int> rhs = make_list(rhs_values, rhs_values + 3);
  EXPECT_EQ(2, list_position(lhs,
      cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin(), same_parity())
          .first));
  cxx14::pair<cxx14::list<int>::iterator, cxx14::list<int>::iterator>
      four = cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                             same_parity());
  EXPECT_EQ(2, list_position(lhs, four.first));
  EXPECT_EQ(2, list_position(rhs, four.second));
}

// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, EqualFourIteratorPredicateBidirectional)
{
  int lhs_values[] = { 1, 2, 3 };
  int same_values[] = { 1, 2, 3 };
  int different_values[] = { 1, 2, 4 };
  cxx14::list<int> lhs = make_list(lhs_values, lhs_values + 3);
  cxx14::list<int> same = make_list(same_values, same_values + 3);
  cxx14::list<int> different = make_list(different_values,
                                         different_values + 3);
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(), same.begin(), same.end(),
                           same_parity()));
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(), different.begin(),
                            different.end(), same_parity()));
}

// CONTRACT: algorithm:19
TEST(AlgorithmIteratorEdges, SearchPointerAndPartialAtEnd)
{
  // 部分匹配直到第一区间末尾 → 谓词版以 return __last1 退出（737 行）。
  int haystack_values[] = { 9, 9, 1, 9 };
  int needle_values[] = { 1, 2 };
  int parity_haystack[] = { 1, 3, 2, 5, 7, 4 };
  int parity_needle[] = { 2, 4 };

  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values + 4,
                            needle_values, needle_values + 2)
              == haystack_values + 4);
  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values + 4,
                            needle_values, needle_values + 2, same_parity())
              == haystack_values + 4);
  // 同奇偶谓词下 {2,4} 需要连续两个偶数：该区间没有 → 返回 last1。
  EXPECT_TRUE(cxx14::search(parity_haystack, parity_haystack + 6,
                            parity_needle, parity_needle + 2, same_parity())
              == parity_haystack + 6);
  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values,
                            needle_values, needle_values + 2)
              == haystack_values);
  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values + 4,
                            needle_values, needle_values, same_parity())
              == haystack_values);
}

// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchNPredicateForwardAndList)
{
  int values[] = { 1, 5, 6, 2, 7, 8, 9 };
  int none_values[] = { 1, 2, 3 };
  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 7);
  EXPECT_EQ(4, list_position(forwarded,
      cxx14::search_n(forwarded.begin(), forwarded.end(), 3, 6,
                      counting_greater())));
  EXPECT_TRUE(cxx14::search_n(forwarded.begin(), forwarded.end(), 2, 20,
                              counting_greater())
              == forwarded.end());
  cxx14::forward_list<int> none = make_forward_list(none_values,
                                                    none_values + 3);
  EXPECT_EQ(0, list_position(none,
      cxx14::search_n(none.begin(), none.end(), 0, 6,
                      counting_greater())));

  cxx14::list<int> listed = make_list(values, values + 7);
  EXPECT_EQ(4, list_position(listed,
      cxx14::search_n(listed.begin(), listed.end(), 3, 6,
                      counting_greater())));
}

// CONTRACT: algorithm:34
// CONTRACT: algorithm:48
TEST(AlgorithmIteratorEdges, UniquePredicatePointerInstantiation)
{
  int values[] = { 1, 1, 2, 2, 3 };
  int* tail = cxx14::unique(values, values + 5, same_parity());
  EXPECT_EQ(3, static_cast<int>(tail - values));
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(3, values[2]);

  int empty_values[] = { 0 };
  EXPECT_TRUE(cxx14::unique(empty_values, empty_values, same_parity())
              == empty_values);
}

// CONTRACT: algorithm:55
// CONTRACT: algorithm:56
TEST(AlgorithmIteratorEdges, SortComparatorInstantiationMatrix)
{
  // 指针迭代器 + 计次/抛异常比较器：覆盖 __unguarded_linear_insert 调用点。
  int values[] = { 4, 3, 2, 1, 5 };
  cxx14::sort(values, values + 5, counting_less());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(5, values[4]);

  int stable_values[] = { 5, 4, 3, 2, 1 };
  cxx14::stable_sort(stable_values, stable_values + 5, counting_less());
  EXPECT_EQ(1, stable_values[0]);

  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::sort(throwing_values, throwing_values + 3,
                           algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);

  int throwing_stable[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::stable_sort(throwing_stable, throwing_stable + 3,
                                  algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);

  // 插入排序内部：第一次比较 false、第二次比较抛（覆盖 __unguarded_linear_insert）。
  int later_throwing[] = { 2, 3, 1 };
  EXPECT_THROW(cxx14::sort(later_throwing, later_throwing + 3,
                           throwing_after_one()),
               algorithm_test_support::comparison_failure);
}

// CONTRACT: algorithm:59
TEST(AlgorithmIteratorEdges, NthElementComparatorInstantiation)
{
  int values[] = { 5, 1, 4, 2, 3, 6 };
  cxx14::nth_element(values, values + 2, values + 6, counting_less());
  EXPECT_EQ(3, values[2]);
  int descending_values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::nth_element(descending_values, descending_values + 1,
                     descending_values + 6, counting_greater());
  EXPECT_EQ(5, descending_values[1]);
}

// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, IsSortedUntilComparatorForward)
{
  int empty_values[] = { 0 };
  cxx14::forward_list<int> empty = make_forward_list(empty_values,
                                                     empty_values);
  EXPECT_TRUE(cxx14::is_sorted_until(empty.begin(), empty.end(),
                                     counting_less())
              == empty.end());
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);
  EXPECT_EQ(sequence.end(), cxx14::is_sorted_until(sequence.begin(),
                                                   sequence.end(),
                                                   counting_less()));
}

// CONTRACT: algorithm:66
// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergePointerEarlyReturns)
{
  int values[] = { 1, 2, 3 };
  cxx14::inplace_merge(values, values, values + 3);
  cxx14::inplace_merge(values, values + 3, values + 3);
  EXPECT_EQ(1, values[0]);

  // 指针 + 谓词版。
  int merge_values[] = { 1, 3, 2, 4 };
  cxx14::inplace_merge(merge_values, merge_values + 2, merge_values + 4);
  EXPECT_EQ(1, merge_values[0]);
  EXPECT_EQ(4, merge_values[3]);

  int desc_values[] = { 5, 3, 4, 1 };
  cxx14::inplace_merge(desc_values, desc_values + 2, desc_values + 4,
                       counting_greater());
  EXPECT_EQ(5, desc_values[0]);
}

// CONTRACT: algorithm:68
// CONTRACT: algorithm:70
// CONTRACT: algorithm:71
// CONTRACT: algorithm:72
TEST(AlgorithmIteratorEdges, SetOperationsPointerAndComparatorArms)
{
  int lhs_values[] = { 6, 4 };
  int rhs_values[] = { 5, 3, 1 };
  int output[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

  // 指针迭代器 + 默认比较。
  EXPECT_EQ(output + 5, cxx14::set_union(lhs_values, lhs_values + 2,
                                         rhs_values, rhs_values + 3, output));
  EXPECT_EQ(output + 2, cxx14::set_difference(lhs_values, lhs_values + 2,
                                              rhs_values, rhs_values + 3,
                                              output));
  EXPECT_EQ(output + 5, cxx14::set_symmetric_difference(
      lhs_values, lhs_values + 2, rhs_values, rhs_values + 3, output));

  // 谓词版：第二区间先耗尽的差集路径。
  int comp_lhs[] = { 6, 2 };
  int comp_rhs[] = { 5, 3, 1 };
  EXPECT_EQ(output + 2, cxx14::set_difference(comp_lhs, comp_lhs + 2,
                                              comp_rhs, comp_rhs + 3, output,
                                              counting_greater()));
  EXPECT_EQ(6, output[0]);
  EXPECT_EQ(2, output[1]);
  EXPECT_TRUE(cxx14::includes(comp_lhs, comp_lhs + 2, comp_rhs,
                              comp_rhs + 3, counting_greater()) == false);
  int subset[] = { 6, 2 };
  EXPECT_TRUE(cxx14::includes(comp_lhs, comp_lhs + 2, subset, subset + 2,
                              counting_greater()));
}

// CONTRACT: algorithm:84
TEST(AlgorithmIteratorEdges, MinMaxComparatorBothArms)
{
  const int small = 1;
  const int large = 2;
  cxx14::pair<int, int> ascending = (cxx14::minmax)(small, large,
                                                    counting_less());
  EXPECT_EQ(1, ascending.first);
  EXPECT_EQ(2, ascending.second);
  cxx14::pair<int, int> descending = (cxx14::minmax)(large, small,
                                                     counting_less());
  EXPECT_EQ(1, descending.first);
  EXPECT_EQ(2, descending.second);
}

// CONTRACT: algorithm:5
// CONTRACT: algorithm:6
// CONTRACT: algorithm:7
TEST(AlgorithmIteratorEdges, FindIfPointerInstantiationAllSlots)
{
  for (int length = 4; length <= 7; ++length)
    {
      int values[8];
      for (int i = 0; i < length; ++i) values[i] = 1;
      EXPECT_TRUE(cxx14::find_if(values, values + length, is_even())
                  == values + length);
      EXPECT_TRUE(cxx14::find_if_not(values, values + length,
                                     algorithm_test_support::is_positive())
                  == values + length);
      for (int hit = 0; hit < length; ++hit)
        {
          values[hit] = 2;
          EXPECT_EQ(hit, static_cast<int>(cxx14::find_if(values, values + length,
                                                         is_even()) - values));
          EXPECT_EQ(hit, static_cast<int>(cxx14::find_if_not(values,
                                                             values + length,
                                                             is_odd())
                                          - values));
          values[hit] = 1;
        }
    }
}

// CONTRACT: algorithm:8
// CONTRACT: algorithm:9
// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, FindFamilyPointerAndVectorEmptyPredicate)
{
  int haystack_values[] = { 1, 2, 3 };
  int needle_values[] = { 1, 2 };
  cxx14::vector<int> haystack(haystack_values, haystack_values + 3);
  cxx14::vector<int> needle(needle_values, needle_values + 2);
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              needle.begin(), needle.begin(), same_parity())
              == haystack.end());
  EXPECT_TRUE(cxx14::find_end(haystack_values, haystack_values + 3,
                              needle_values, needle_values, same_parity())
              == haystack_values + 3);

  int empty_values[] = { 0 };
  EXPECT_TRUE(cxx14::adjacent_find(empty_values, empty_values)
              == empty_values);
  int single_values[] = { 1 };
  EXPECT_TRUE(cxx14::adjacent_find(single_values, single_values + 1)
              == single_values + 1);
  int adjacent_values[] = { 2, 2, 3 };
  EXPECT_EQ(0, static_cast<int>(cxx14::adjacent_find(adjacent_values,
                                                     adjacent_values + 3)
                                - adjacent_values));
  cxx14::forward_list<int> forwarded = make_forward_list(single_values,
                                                         single_values + 1);
  EXPECT_TRUE(cxx14::adjacent_find(forwarded.begin(), forwarded.end())
              == forwarded.end());
}

// CONTRACT: algorithm:13
// CONTRACT: algorithm:14
// CONTRACT: algorithm:15
// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, MismatchEqualPointerEmptyRanges)
{
  int values[] = { 1, 2, 3 };
  int other[] = { 1, 2, 3 };
  EXPECT_TRUE(cxx14::mismatch(values, values, other, same_parity()).first
              == values);
  EXPECT_TRUE(cxx14::mismatch(values, values, other, other + 3,
                              same_parity()).first == values);
  EXPECT_FALSE(cxx14::equal(values, values, other, other + 3, same_parity()));
  EXPECT_TRUE(cxx14::equal(values, values, other, other, same_parity()));
}

// CONTRACT: algorithm:19
// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchPointerPredicateFastPaths)
{
  int haystack_values[] = { 9, 1, 2, 3 };
  int single_values[] = { 3 };
  int needle_values[] = { 1, 2 };
  EXPECT_EQ(3, static_cast<int>(cxx14::search(haystack_values,
                                              haystack_values + 4,
                                              single_values, single_values + 1)
                                - haystack_values));
  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values + 4,
                            needle_values, needle_values, same_parity())
              == haystack_values);
  EXPECT_TRUE(cxx14::search(haystack_values, haystack_values + 4,
                            needle_values, needle_values + 2, same_parity())
              != haystack_values);   // 谓词版命中（1 与 1、2 与 2 同奇偶）
  EXPECT_TRUE(cxx14::search_n(haystack_values, haystack_values + 4, 0, 1,
                              counting_greater())
              == haystack_values);
  EXPECT_TRUE(cxx14::search_n(haystack_values, haystack_values + 4, 2, 9)
              == haystack_values + 4);

  int runs_values[] = { 1, 5, 6, 2, 7, 8, 9 };
  EXPECT_TRUE(cxx14::search_n(runs_values, runs_values + 7, 2, 20,
                              counting_greater())
              == runs_values + 7);
  EXPECT_EQ(4, static_cast<int>(cxx14::search_n(runs_values, runs_values + 7,
                                                3, 6, counting_greater())
                                - runs_values));
}

// CONTRACT: algorithm:48
TEST(AlgorithmIteratorEdges, UniquePredicateVectorEmpty)
{
  cxx14::vector<int> empty;
  EXPECT_TRUE(cxx14::unique(empty.begin(), empty.end(), same_parity())
              == empty.end());
  cxx14::vector<int> values;
  values.push_back(1);
  values.push_back(3);
  values.push_back(2);
  EXPECT_EQ(2, static_cast<int>(cxx14::unique(values.begin(), values.end(),
                                              same_parity())
                                - values.begin()));
}

// CONTRACT: algorithm:55
// CONTRACT: algorithm:56
TEST(AlgorithmIteratorEdges, SortReverseAndGreaterPointerPatterns)
{
  int values[32];
  for (int i = 0; i < 32; ++i) values[i] = 32 - i;
  cxx14::sort(values, values + 32, counting_greater());
  EXPECT_EQ(32, values[0]);
  EXPECT_EQ(1, values[31]);

  int stable_values[32];
  for (int i = 0; i < 32; ++i) stable_values[i] = (i * 13) % 32;
  cxx14::stable_sort(stable_values, stable_values + 32, counting_greater());
  for (int i = 1; i < 32; ++i) EXPECT_GE(stable_values[i - 1],
                                         stable_values[i]);

  int single_values[] = { 1 };
  cxx14::sort(single_values, single_values + 1, counting_less());
  EXPECT_EQ(1, single_values[0]);
}

// CONTRACT: algorithm:59
TEST(AlgorithmIteratorEdges, NthElementGreaterPointer)
{
  int values[16];
  for (int i = 0; i < 16; ++i) values[i] = i;
  cxx14::nth_element(values, values + 5, values + 16, counting_greater());
  EXPECT_EQ(10, values[5]);
  for (int i = 0; i < 5; ++i) EXPECT_GE(values[i], values[5]);
  for (int i = 6; i < 16; ++i) EXPECT_LE(values[i], values[5]);
}

// CONTRACT: algorithm:60
// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, IsSortedUntilPointerDefaultEdges)
{
  int empty_values[] = { 0 };
  EXPECT_EQ(empty_values, cxx14::is_sorted_until(empty_values, empty_values));
  int single_values[] = { 1 };
  EXPECT_EQ(single_values + 1,
            cxx14::is_sorted_until(single_values, single_values + 1));
  int break_values[] = { 2, 1 };
  EXPECT_EQ(break_values + 1,
            cxx14::is_sorted_until(break_values, break_values + 2));
}

// CONTRACT: algorithm:66
// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergePointerComparatorEndpoints)
{
  int values[] = { 1, 2 };
  cxx14::inplace_merge(values, values, values + 2, counting_greater());
  cxx14::inplace_merge(values, values + 2, values + 2, counting_greater());
  EXPECT_EQ(1, values[0]);

  int descending[] = { 4, 2, 3, 1 };
  cxx14::inplace_merge(descending, descending + 2, descending + 4,
                       counting_greater());
  EXPECT_EQ(4, descending[0]);
  EXPECT_EQ(1, descending[3]);
}

// CONTRACT: algorithm:68
// CONTRACT: algorithm:69
// CONTRACT: algorithm:70
// CONTRACT: algorithm:71
// CONTRACT: algorithm:72
TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)
{
  // 升序输入 + greater 比较器 → 请求降序结果；两侧长度不等覆盖三种推进。
  int lhs_values[] = { 9, 7, 5, 3 };
  int rhs_values[] = { 8, 6, 4, 2, 1 };
  int output[16] = { 0, 0, 0, 0, 0, 0, 0, 0,
                     0, 0, 0, 0, 0, 0, 0, 0 };
  EXPECT_EQ(output + 9, cxx14::set_union(lhs_values, lhs_values + 4,
                                         rhs_values, rhs_values + 5, output,
                                         counting_greater()));
  EXPECT_EQ(output, cxx14::set_intersection(lhs_values, lhs_values + 4,
                                            rhs_values, rhs_values + 5,
                                            output, counting_greater()));
  EXPECT_EQ(output + 4, cxx14::set_difference(lhs_values, lhs_values + 4,
                                              rhs_values, rhs_values + 5,
                                              output, counting_greater()));
  EXPECT_EQ(output + 9, cxx14::set_symmetric_difference(
      lhs_values, lhs_values + 4, rhs_values, rhs_values + 5, output,
      counting_greater()));
  EXPECT_TRUE(cxx14::includes(lhs_values, lhs_values + 4, rhs_values,
                              rhs_values + 5, counting_greater()) == false);
  int subset_values[] = { 9, 5 };
  EXPECT_TRUE(cxx14::includes(lhs_values, lhs_values + 4, subset_values,
                              subset_values + 2, counting_greater()));
}

// CONTRACT: algorithm:2
// CONTRACT: algorithm:3
TEST(AlgorithmIteratorEdges, AnyOfNoneOfRandomAccessAllSlots)
{
  // random_access __find_if 的 4 槽展开：any_of/none_of 在每个槽命中/未命中。
  for (int length = 4; length <= 7; ++length)
    {
      int values[8];
      for (int i = 0; i < length; ++i) values[i] = 1;
      EXPECT_FALSE(cxx14::any_of(values, values + length, is_even()));
      EXPECT_TRUE(cxx14::none_of(values, values + length, is_even()));
      for (int hit = 0; hit < length; ++hit)
        {
          values[hit] = 2;
          EXPECT_TRUE(cxx14::any_of(values, values + length, is_even()));
          EXPECT_FALSE(cxx14::none_of(values, values + length, is_even()));
          values[hit] = 1;
        }
    }
}

// CONTRACT: algorithm:8
// CONTRACT: algorithm:9
TEST(AlgorithmIteratorEdges, FindEndAndFirstOfMixedIteratorTypes)
{
  int haystack_values[] = { 1, 2, 1, 2 };
  int needle_values[] = { 1, 2 };
  cxx14::list<int> list_haystack = make_list(haystack_values,
                                             haystack_values + 4);
  cxx14::vector<int> vector_needle(needle_values, needle_values + 2);
  EXPECT_EQ(2, list_position(list_haystack,
      cxx14::find_end(list_haystack.begin(), list_haystack.end(),
                      vector_needle.begin(), vector_needle.end())));
  EXPECT_TRUE(cxx14::find_end(list_haystack.begin(), list_haystack.end(),
                              vector_needle.begin(), vector_needle.begin())
              == list_haystack.end());

  cxx14::forward_list<int> forward_haystack = make_forward_list(
      haystack_values, haystack_values + 4);
  EXPECT_EQ(0, list_position(forward_haystack,
      cxx14::find_first_of(forward_haystack.begin(), forward_haystack.end(),
                           vector_needle.begin(), vector_needle.end())));

  cxx14::vector<int> vector_haystack(haystack_values, haystack_values + 4);
  cxx14::list<int> list_needle = make_list(needle_values, needle_values + 2);
  EXPECT_EQ(0, static_cast<int>(cxx14::find_first_of(
      vector_haystack.begin(), vector_haystack.end(),
      list_needle.begin(), list_needle.end()) - vector_haystack.begin()));
}

// CONTRACT: algorithm:13
// CONTRACT: algorithm:14
// CONTRACT: algorithm:15
// CONTRACT: algorithm:16
TEST(AlgorithmIteratorEdges, MismatchEqualMixedIteratorExhaustion)
{
  int longer_values[] = { 1, 2, 3, 4 };
  int shorter_values[] = { 1, 2 };
  cxx14::list<int> longer = make_list(longer_values, longer_values + 4);
  cxx14::vector<int> shorter(shorter_values, shorter_values + 2);

  // 第二区间先耗尽：4 迭代器 mismatch 两形态。
  cxx14::pair<cxx14::list<int>::iterator, cxx14::vector<int>::iterator>
      no_pred = cxx14::mismatch(longer.begin(), longer.end(), shorter.begin(),
                                shorter.end());
  EXPECT_EQ(2, list_position(longer, no_pred.first));
  EXPECT_TRUE(no_pred.second == shorter.end());
  cxx14::pair<cxx14::list<int>::iterator, cxx14::vector<int>::iterator>
      with_pred = cxx14::mismatch(longer.begin(), longer.end(),
                                  shorter.begin(), shorter.end(),
                                  same_parity());
  EXPECT_EQ(2, list_position(longer, with_pred.first));
  EXPECT_TRUE(with_pred.second == shorter.end());

  // 3 迭代器版本按第一区间长度推进。
  cxx14::pair<cxx14::list<int>::iterator, cxx14::vector<int>::iterator>
      three = cxx14::mismatch(longer.begin(), longer.begin(),
                              shorter.begin(), same_parity());
  EXPECT_TRUE(three.first == longer.begin());

  cxx14::list<int>::iterator two_elements = longer.begin();
  cxx14::advance(two_elements, 2);
  cxx14::vector<int>::iterator one_element = shorter.begin();
  ++one_element;

  // equal 4 迭代器谓词版：两区间同时耗尽 = true；长度不等 = false。
  EXPECT_TRUE(cxx14::equal(longer.begin(), two_elements, shorter.begin(),
                           shorter.end(), same_parity()));
  EXPECT_FALSE(cxx14::equal(longer.begin(), longer.end(), shorter.begin(),
                            one_element, same_parity()));
}

// CONTRACT: algorithm:19
TEST(AlgorithmIteratorEdges, SearchMixedIteratorTypes)
{
  int haystack_values[] = { 9, 1, 2, 1, 2, 3 };
  int needle_values[] = { 1, 2, 3 };
  int absent_values[] = { 4, 6 };
  cxx14::list<int> haystack = make_list(haystack_values, haystack_values + 6);
  cxx14::vector<int> needle(needle_values, needle_values + 3);
  cxx14::vector<int> absent(absent_values, absent_values + 2);

  EXPECT_EQ(3, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end())
              == haystack.end());

  cxx14::forward_list<int> forward_haystack = make_forward_list(
      haystack_values, haystack_values + 6);
  cxx14::list<int> list_needle = make_list(needle_values, needle_values + 3);
  EXPECT_EQ(3, list_position(forward_haystack,
      cxx14::search(forward_haystack.begin(), forward_haystack.end(),
                    list_needle.begin(), list_needle.end())));
  EXPECT_TRUE(cxx14::search(forward_haystack.begin(), forward_haystack.end(),
                            absent.begin(), absent.end(), same_parity())
              == forward_haystack.end());
  EXPECT_EQ(1, list_position(forward_haystack,
      cxx14::search(forward_haystack.begin(), forward_haystack.end(),
                    list_needle.begin(), list_needle.end(), same_parity())));

  // 单元素 needle 的谓词快速路径（混合类型）。
  int single_values[] = { 5 };
  cxx14::vector<int> single(single_values, single_values + 1);
  EXPECT_EQ(0, list_position(haystack,
      cxx14::search(haystack.begin(), haystack.end(), single.begin(),
                    single.end(), same_parity())));
}

// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, AdjacentFindForwardEmpty)
{
  int empty_values[] = { 0 };
  cxx14::forward_list<int> empty = make_forward_list(empty_values,
                                                     empty_values);
  EXPECT_TRUE(cxx14::adjacent_find(empty.begin(), empty.end()) == empty.end());
}

// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchNPredicatePointerPartialRunContinues)
{
  int values[] = { 6, 7, 1, 8, 9, 10 };
  // pred(element, 5) = element > 5：6,7 之后被 1 打断，再找到 8,9,10。
  EXPECT_EQ(3, static_cast<int>(cxx14::search_n(values, values + 6, 3, 5,
                                                counting_greater())
                                - values));
  EXPECT_TRUE(cxx14::search_n(values, values + 6, 3, 5, counting_greater())
              != values);
  int none_values[] = { 1, 2, 3 };
  EXPECT_TRUE(cxx14::search_n(none_values, none_values + 3, 1, 5,
                              counting_greater())
              == none_values + 3);
}

// CONTRACT: algorithm:59
TEST(AlgorithmIteratorEdges, NthElementPointerMoreCutShapes)
{
  int values[33];
  for (int i = 0; i < 33; ++i) values[i] = (i * 17) % 33;
  for (int nth = 0; nth < 33; nth += 8)
    {
      int copy[33];
      for (int i = 0; i < 33; ++i) copy[i] = values[i];
      cxx14::nth_element(copy, copy + nth, copy + 33);
      for (int i = 0; i < nth; ++i) EXPECT_LE(copy[i], copy[nth]);
      for (int i = nth + 1; i < 33; ++i) EXPECT_GE(copy[i], copy[nth]);
    }
}

// CONTRACT: algorithm:9
TEST(AlgorithmIteratorEdges, FindFirstOfMixedExtraShapes)
{
  int haystack_values[] = { 5, 5, 7, 9 };
  int needle_values[] = { 7 };
  int empty_values[] = { 0 };
  cxx14::list<int> haystack = make_list(haystack_values, haystack_values + 4);
  cxx14::vector<int> needle(needle_values, needle_values + 1);
  EXPECT_EQ(2, list_position(haystack,
      cxx14::find_first_of(haystack.begin(), haystack.end(),
                           needle.begin(), needle.end())));
  cxx14::vector<int> empty(empty_values, empty_values);
  EXPECT_TRUE(cxx14::find_first_of(haystack.begin(), haystack.end(),
                                   empty.begin(), empty.end())
              == haystack.end());

  cxx14::vector<int> vector_haystack(haystack_values, haystack_values + 4);
  cxx14::list<int> list_needle = make_list(needle_values, needle_values + 1);
  EXPECT_EQ(2, static_cast<int>(cxx14::find_first_of(
      vector_haystack.begin(), vector_haystack.end(),
      list_needle.begin(), list_needle.end()) - vector_haystack.begin()));
  int* pointer_result = cxx14::find_first_of(haystack_values,
                                             haystack_values + 4,
                                             needle_values,
                                             needle_values + 1);
  EXPECT_EQ(2, static_cast<int>(pointer_result - haystack_values));
}

// CONTRACT: algorithm:10
TEST(AlgorithmIteratorEdges, AdjacentFindAtLastPosition)
{
  int values[] = { 1, 2, 3, 3 };
  EXPECT_EQ(2, static_cast<int>(cxx14::adjacent_find(values, values + 4)
                                - values));
  cxx14::list<int> listed = make_list(values, values + 4);
  EXPECT_EQ(2, list_position(listed, cxx14::adjacent_find(listed.begin(),
                                                          listed.end())));
  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 4);
  EXPECT_EQ(2, list_position(forwarded,
      cxx14::adjacent_find(forwarded.begin(), forwarded.end())));
}

// CONTRACT: algorithm:19
TEST(AlgorithmIteratorEdges, SearchPredicateMatchAtFirstAndExhausted)
{
  int haystack_values[] = { 1, 2, 3, 4 };
  int first_needle[] = { 1, 2 };
  cxx14::vector<int> haystack(haystack_values, haystack_values + 4);
  cxx14::list<int> needle = make_list(first_needle, first_needle + 2);
  EXPECT_EQ(0, static_cast<int>(cxx14::search(haystack.begin(),
                                              haystack.end(),
                                              needle.begin(), needle.end(),
                                              same_parity())
                                - haystack.begin()));
  int unmatched_needle[] = { 5, 5 };   // 同奇偶谓词下 {1,2} 不匹配 (odd,odd)
  cxx14::list<int> unmatched = make_list(unmatched_needle,
                                         unmatched_needle + 2);
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            unmatched.begin(), unmatched.end(),
                            same_parity())
              == haystack.end());
  // 单元素且命中第一个。
  int single_values[] = { 1 };
  cxx14::list<int> single = make_list(single_values, single_values + 1);
  EXPECT_EQ(0, static_cast<int>(cxx14::search(haystack.begin(),
                                              haystack.end(), single.begin(),
                                              single.end(), same_parity())
                                - haystack.begin()));
}

// CONTRACT: algorithm:20
TEST(AlgorithmIteratorEdges, SearchNPredicateShortRuns)
{
  int values[] = { 1, 6, 2, 7, 8, 9 };
  EXPECT_EQ(3, static_cast<int>(cxx14::search_n(values, values + 6, 1, 6,
                                                counting_greater())
                                - values));
  int ending_values[] = { 1, 2, 6, 7 };
  EXPECT_TRUE(cxx14::search_n(ending_values, ending_values + 4, 2, 6,
                              counting_greater())
              == ending_values + 4);   // 只有 7 一个 >6
  int run_values[] = { 1, 6, 7, 8, 2 };
  EXPECT_EQ(2, static_cast<int>(cxx14::search_n(run_values, run_values + 5,
                                                2, 6, counting_greater())
                                - run_values));
}

// CONTRACT: algorithm:59
TEST(AlgorithmIteratorEdges, NthElementDuplicateHeavy)
{
  for (int n = 17; n <= 40; n += 7)
    {
      int values[40];
      for (int i = 0; i < n; ++i) values[i] = (i / 2) % 5;
      for (int nth = 0; nth < n; nth += 3)
        {
          int copy[40];
          for (int i = 0; i < n; ++i) copy[i] = values[i];
          cxx14::nth_element(copy, copy + nth, copy + n);
          for (int i = 0; i < nth; ++i) EXPECT_LE(copy[i], copy[nth]);
          for (int i = nth + 1; i < n; ++i) EXPECT_GE(copy[i], copy[nth]);
        }
    }
}

// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, IsSortedUntilMoreInstantiations)
{
  cxx14::vector<int> empty;
  EXPECT_TRUE(cxx14::is_sorted_until(empty.begin(), empty.end(),
                                     counting_less())
              == empty.end());
  int single_values[] = { 1 };
  cxx14::vector<int> single(single_values, single_values + 1);
  EXPECT_EQ(single.end(), cxx14::is_sorted_until(single.begin(),
                                                 single.end(),
                                                 counting_less()));
  int break_values[] = { 2, 4, 3 };
  cxx14::deque<int> deque_values(break_values, break_values + 3);
  EXPECT_EQ(2, static_cast<int>(cxx14::is_sorted_until(deque_values.begin(),
                                                       deque_values.end(),
                                                       counting_less())
                                - deque_values.begin()));
}

// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergeMoveOnlyEndpoints)
{
  algorithm_test_support::move_only values[2];
  {
    algorithm_test_support::move_only first(2);
    values[0] = cxx14::move(first);
    algorithm_test_support::move_only second(1);
    values[1] = cxx14::move(second);
  }
  cxx14::inplace_merge(values, values, values + 2);
  cxx14::inplace_merge(values, values + 2, values + 2);
  cxx14::inplace_merge(values, values + 1, values + 2);
  EXPECT_EQ(1, values[0].value());
  EXPECT_EQ(2, values[1].value());
}

// CONTRACT: algorithm:19
// CONTRACT: algorithm:20
// CONTRACT: algorithm:55
// CONTRACT: algorithm:59
// CONTRACT: algorithm:61
TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)
{
  // 谓词/比较器在「若干次正常调用之后」才抛：先走完循环的两条边，再验证
  // 异常透传（锁定谓词/比较器异常透传契约，同时覆盖循环分支臂）。
  int values[8] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  EXPECT_THROW(cxx14::sort(values, values + 8, late_throwing_less()),
               algorithm_test_support::comparison_failure);

  int stable_values[8] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  EXPECT_THROW(cxx14::stable_sort(stable_values, stable_values + 8,
                                  late_throwing_less(3)),
               algorithm_test_support::comparison_failure);

  int nth_values[8] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  EXPECT_THROW(cxx14::nth_element(nth_values, nth_values + 4,
                                  nth_values + 8, late_throwing_less()),
               algorithm_test_support::comparison_failure);

  int sorted_values[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  EXPECT_THROW(cxx14::is_sorted_until(sorted_values, sorted_values + 8,
                                      late_throwing_less(3)),
               algorithm_test_support::comparison_failure);

  int haystack[] = { 9, 1, 2, 9, 1, 2 };
  int needle[] = { 1, 2 };
  EXPECT_THROW(cxx14::search(haystack, haystack + 6, needle, needle + 2,
                             late_throwing_binary_pred()),
               algorithm_test_support::predicate_failure);
  EXPECT_THROW(cxx14::search_n(haystack, haystack + 6, 2, 2,
                               late_throwing_binary_pred()),
               algorithm_test_support::predicate_failure);

  EXPECT_THROW(cxx14::find_end(haystack, haystack + 6, needle, needle + 2,
                               late_throwing_binary_pred()),
               algorithm_test_support::predicate_failure);
  EXPECT_THROW(cxx14::mismatch(haystack, haystack + 6, needle, needle + 2,
                               late_throwing_binary_pred(1)),
               algorithm_test_support::predicate_failure);
  EXPECT_THROW(cxx14::equal(haystack, haystack + 6, needle, needle + 2,
                            late_throwing_binary_pred(1)),
               algorithm_test_support::predicate_failure);

  int merge_values[] = { 1, 3, 5, 2, 4, 6 };
  EXPECT_THROW(cxx14::inplace_merge(merge_values, merge_values + 3,
                                    merge_values + 6, late_throwing_less(3)),
               algorithm_test_support::comparison_failure);
}

// CONTRACT: algorithm:67
TEST(AlgorithmIteratorEdges, InplaceMergeTotalEmptyRanges)
{
  int values[] = { 1, 2 };
  cxx14::inplace_merge(values, values, values);
  cxx14::inplace_merge(values, values, values + 2);
  cxx14::inplace_merge(values, values + 2, values + 2);
  EXPECT_EQ(1, values[0]);

  int throwing_values[] = { 1, 2 };
  algorithm_test_support::throwing_copy copies[2] = {
    algorithm_test_support::throwing_copy(1, 0),
    algorithm_test_support::throwing_copy(2, 0)
  };
  cxx14::inplace_merge(copies, copies, copies + 2);
  cxx14::inplace_merge(copies, copies + 2, copies + 2);
  (void)throwing_values;
  EXPECT_EQ(1, copies[0].value());
}
