// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>

namespace
{

struct same_value
{
  bool operator()(int lhs, int rhs) const { return lhs == rhs; }
};

struct never_same
{
  bool operator()(int, int) const { return false; }
};

struct always_same
{
  bool operator()(int, int) const { return true; }
};

struct is_even_value
{
  bool operator()(int value) const { return (value & 1) == 0; }
};

int vector_offset(const cxx14::vector<int>& values,
                  const cxx14::vector<int>::const_iterator it)
{
  return static_cast<int>(it - values.begin());
}

template <typename Container>
Container make_container(const int* values, int count)
{
  Container result;
  for (int i = count - 1; i >= 0; --i)
    result.push_front(values[i]);
  return result;
}

void check_adjacent_find_edges()
{
  cxx14::vector<int> empty;
  EXPECT_TRUE(cxx14::adjacent_find(empty.begin(), empty.end()) ==
              empty.end());
  EXPECT_TRUE(cxx14::adjacent_find(empty.begin(), empty.end(),
                                   same_value()) == empty.end());

  int single_values[] = { 5 };
  cxx14::vector<int> single(single_values, single_values + 1);
  EXPECT_TRUE(cxx14::adjacent_find(single.begin(), single.end()) ==
              single.end());
  EXPECT_TRUE(cxx14::adjacent_find(single.begin(), single.end(),
                                   same_value()) == single.end());

  int distinct_values[] = { 1, 2, 3 };
  cxx14::vector<int> distinct(distinct_values, distinct_values + 3);
  EXPECT_TRUE(cxx14::adjacent_find(distinct.begin(), distinct.end(),
                                   never_same()) == distinct.end());

  int repeated_values[] = { 1, 2, 2, 3 };
  cxx14::vector<int> repeated(repeated_values, repeated_values + 4);
  EXPECT_EQ(1, vector_offset(repeated,
      cxx14::adjacent_find(repeated.begin(), repeated.end())));
  EXPECT_EQ(0, vector_offset(repeated,
      cxx14::adjacent_find(repeated.begin(), repeated.end(),
                           always_same())));

  cxx14::forward_list<int> forward_values =
      make_container<cxx14::forward_list<int> >(repeated_values, 4);
  EXPECT_EQ(1, static_cast<int>(cxx14::distance(
      forward_values.begin(),
      cxx14::adjacent_find(forward_values.begin(), forward_values.end()))));
}

void check_mismatch_edges()
{
  int lhs_values[] = { 1, 2, 3, 4 };
  int rhs_values[] = { 1, 2, 9, 4 };
  int short_values[] = { 1, 2 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  cxx14::vector<int> rhs(rhs_values, rhs_values + 4);
  cxx14::vector<int> shorter(short_values, short_values + 2);

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> different =
      cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin());
  EXPECT_EQ(2, vector_offset(lhs, different.first));
  EXPECT_EQ(2, vector_offset(rhs, different.second));

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> all_equal =
      cxx14::mismatch(lhs.begin(), lhs.begin(), rhs.begin());
  EXPECT_TRUE(all_equal.first == lhs.begin());

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> bounded =
      cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
  EXPECT_EQ(2, vector_offset(lhs, bounded.first));

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> left_shorter =
      cxx14::mismatch(shorter.begin(), shorter.end(),
                      rhs.begin(), rhs.end());
  EXPECT_TRUE(left_shorter.first == shorter.end());

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> right_shorter =
      cxx14::mismatch(lhs.begin(), lhs.end(),
                      shorter.begin(), shorter.end());
  EXPECT_TRUE(right_shorter.second == shorter.end());

  cxx14::pair<cxx14::vector<int>::iterator,
              cxx14::vector<int>::iterator> predicate_result =
      cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                      same_value());
  EXPECT_EQ(2, vector_offset(lhs, predicate_result.first));
}

void check_search_predicate_edges()
{
  int haystack_values[] = { 1, 3, 2, 4, 2, 6, 1, 5 };
  cxx14::vector<int> haystack(haystack_values, haystack_values + 8);
  int empty_values[] = { 0 };
  cxx14::vector<int> empty(empty_values, empty_values);
  int single_values[] = { 2 };
  cxx14::vector<int> single(single_values, single_values + 1);
  int absent_values[] = { 7 };
  cxx14::vector<int> absent(absent_values, absent_values + 1);
  int pair_values[] = { 2, 6 };
  cxx14::vector<int> pair(pair_values, pair_values + 2);
  int missing_pair_values[] = { 2, 7 };
  cxx14::vector<int> missing_pair(missing_pair_values,
                                  missing_pair_values + 2);

  EXPECT_EQ(0, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    empty.begin(), empty.end(), same_value())));
  EXPECT_EQ(2, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    single.begin(), single.end(), same_value())));
  EXPECT_EQ(4, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    pair.begin(), pair.end(), same_value())));
  EXPECT_EQ(8, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    missing_pair.begin(), missing_pair.end(),
                    same_value())));
  EXPECT_EQ(8, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    absent.begin(), absent.end(), never_same())));

  cxx14::forward_list<int> forward_values =
      make_container<cxx14::forward_list<int> >(haystack_values, 8);
  EXPECT_EQ(4, static_cast<int>(cxx14::distance(
      forward_values.begin(),
      cxx14::search(forward_values.begin(), forward_values.end(),
                    pair.begin(), pair.end(), same_value()))));
  EXPECT_EQ(8, static_cast<int>(cxx14::distance(
      forward_values.begin(),
      cxx14::search(forward_values.begin(), forward_values.end(),
                    missing_pair.begin(), missing_pair.end(), same_value()))));
  int absent_same_values[] = { 9 };
  cxx14::vector<int> absent_same(absent_same_values,
                                 absent_same_values + 1);
  EXPECT_EQ(8, vector_offset(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    absent_same.begin(), absent_same.end(), same_value())));
  int short_hay_values[] = { 2 };
  cxx14::vector<int> short_hay(short_hay_values, short_hay_values + 1);
  EXPECT_EQ(1, vector_offset(short_hay,
      cxx14::search(short_hay.begin(), short_hay.end(),
                    pair.begin(), pair.end(), same_value())));
}

void check_search_n_edges()
{
  int values[] = { 2, 1, 1, 1, 3, 1, 1, 4 };
  cxx14::vector<int> sequence(values, values + 8);
  EXPECT_EQ(1, vector_offset(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 3, 1)));
  EXPECT_EQ(1, vector_offset(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 2, 1)));
  int broken_values[] = { 1, 2, 1, 1 };
  cxx14::vector<int> broken(broken_values, broken_values + 4);
  EXPECT_EQ(2, vector_offset(broken,
      cxx14::search_n(broken.begin(), broken.end(), 2, 1)));
  EXPECT_EQ(7, vector_offset(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 1, 4)));
  EXPECT_EQ(8, vector_offset(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 2, 9)));
  EXPECT_EQ(0, vector_offset(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 0, 1)));

  int pred_values[] = { 1, 2, 2, 3, 6, 6, 8, 2, 2, 5 };
  cxx14::vector<int> pred_sequence(pred_values, pred_values + 10);
  EXPECT_EQ(1, vector_offset(pred_sequence,
      cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                      2, 2, same_value())));
  EXPECT_EQ(4, vector_offset(pred_sequence,
      cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                      2, 6, same_value())));
  EXPECT_EQ(10, vector_offset(pred_sequence,
      cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                      3, 2, same_value())));
  EXPECT_EQ(0, vector_offset(pred_sequence,
      cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                      0, 2, same_value())));
}

void check_is_permutation_edges()
{
  int lhs_values[] = { 1, 1, 2, 2 };
  int rhs_values[] = { 2, 2, 1, 1 };
  int bad_values[] = { 1, 2, 2, 2 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  cxx14::vector<int> rhs(rhs_values, rhs_values + 4);
  cxx14::vector<int> bad(bad_values, bad_values + 4);

  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    rhs.begin(), rhs.end(), same_value()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     bad.begin(), bad.end(), same_value()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.begin(),
                                    rhs.begin(), same_value()));
  int empty_values[] = { 0 };
  cxx14::vector<int> empty(empty_values, empty_values);
  EXPECT_TRUE(cxx14::is_permutation(empty.begin(), empty.end(),
                                    empty.begin(), empty.end(), same_value()));
  EXPECT_FALSE(cxx14::is_permutation(empty.begin(), empty.end(),
                                     rhs.begin(), rhs.end(), same_value()));

  cxx14::forward_list<int> forward_lhs =
      make_container<cxx14::forward_list<int> >(lhs_values, 4);
  cxx14::forward_list<int> forward_rhs =
      make_container<cxx14::forward_list<int> >(rhs_values, 4);
  EXPECT_TRUE(cxx14::is_permutation(forward_lhs.begin(), forward_lhs.end(),
                                    forward_rhs.begin(), forward_rhs.end(),
                                    same_value()));
}

void check_remove_unique_partition_edges()
{
  cxx14::vector<int> empty;
  EXPECT_TRUE(cxx14::remove_if(empty.begin(), empty.end(), is_even_value()) ==
              empty.end());

  int values[] = { 2, 4, 6, 8 };
  cxx14::vector<int> all_even(values, values + 4);
  EXPECT_TRUE(cxx14::remove_if(all_even.begin(), all_even.end(),
                               is_even_value()) == all_even.begin());

  int odd_values[] = { 1, 3, 5 };
  cxx14::vector<int> all_odd(odd_values, odd_values + 3);
  EXPECT_EQ(3, vector_offset(all_odd,
      cxx14::remove_if(all_odd.begin(), all_odd.end(), is_even_value())));

  int mixed_values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> mixed(mixed_values, mixed_values + 5);
  cxx14::vector<int>::iterator tail =
      cxx14::remove_if(mixed.begin(), mixed.end(), is_even_value());
  EXPECT_EQ(3, vector_offset(mixed, tail));
  EXPECT_EQ(1, mixed[0]);
  EXPECT_EQ(3, mixed[1]);
  EXPECT_EQ(5, mixed[2]);

  EXPECT_TRUE(cxx14::unique(empty.begin(), empty.end(), same_value()) ==
              empty.end());
  int single_value[] = { 7 };
  cxx14::vector<int> single(single_value, single_value + 1);
  EXPECT_TRUE(cxx14::unique(single.begin(), single.end(), same_value()) ==
              single.begin() + 1);
  int repeated_values[] = { 1, 1, 1, 2, 2, 3 };
  cxx14::vector<int> repeated(repeated_values, repeated_values + 6);
  tail = cxx14::unique(repeated.begin(), repeated.end(), same_value());
  EXPECT_EQ(3, vector_offset(repeated, tail));
  EXPECT_EQ(1, repeated[0]);
  EXPECT_EQ(2, repeated[1]);
  EXPECT_EQ(3, repeated[2]);

  int part_values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> partitioned(part_values, part_values + 5);
  EXPECT_TRUE(cxx14::partition(all_odd.begin(), all_odd.end(),
                               is_even_value()) == all_odd.begin());
  EXPECT_TRUE(cxx14::partition(all_even.begin(), all_even.end(),
                               is_even_value()) == all_even.end());
  EXPECT_EQ(2, vector_offset(partitioned,
      cxx14::partition(partitioned.begin(), partitioned.end(),
                       is_even_value())));
  EXPECT_EQ(2, vector_offset(partitioned, cxx14::partition_point(
      partitioned.begin(), partitioned.end(), is_even_value())));
  EXPECT_EQ(0, vector_offset(partitioned, cxx14::partition_point(
      partitioned.begin(), partitioned.begin(), is_even_value())));
  EXPECT_EQ(0, vector_offset(all_odd, cxx14::partition_point(
      all_odd.begin(), all_odd.end(), is_even_value())));
  EXPECT_EQ(4, vector_offset(all_even, cxx14::partition_point(
      all_even.begin(), all_even.end(), is_even_value())));
}

void check_sort_edges()
{
  int values[33];
  for (int i = 0; i < 33; ++i) values[i] = (i * 11 + 5) % 37;
  cxx14::sort(values, values + 33);
  for (int i = 1; i < 33; ++i) EXPECT_LE(values[i - 1], values[i]);

  int descending[17];
  for (int i = 0; i < 17; ++i) descending[i] = i;
  cxx14::sort(descending, descending + 17, cxx14::greater<int>());
  for (int i = 1; i < 17; ++i) EXPECT_GE(descending[i - 1], descending[i]);

  cxx14::vector<bool> bits;
  const int pattern[] = { 1, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0 };
  for (int i = 0; i < 17; ++i) bits.push_back(pattern[i] != 0);
  cxx14::sort(bits.begin(), bits.end());
  for (int i = 0; i < 17; ++i)
    EXPECT_EQ(i >= 8, static_cast<bool>(bits[static_cast<cxx14::size_t>(i)]));
}

void check_partial_sort_nth_edges()
{
  int values[] = { 5, 1, 4, 2, 3 };
  cxx14::partial_sort(values, values, values + 5);
  EXPECT_EQ(5, values[0]);
  cxx14::partial_sort(values, values + 5, values + 5);
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(5, values[4]);
  cxx14::partial_sort(values, values + 2, values + 5);
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);

  int nth_values[] = { 5, 1, 4, 2, 3 };
  cxx14::nth_element(nth_values, nth_values, nth_values + 5);
  cxx14::nth_element(nth_values, nth_values + 5, nth_values + 5);
  cxx14::nth_element(nth_values, nth_values + 2, nth_values + 5);
  EXPECT_EQ(3, nth_values[2]);
  for (int i = 0; i < 2; ++i) EXPECT_LE(nth_values[i], nth_values[2]);
  for (int i = 3; i < 5; ++i) EXPECT_GE(nth_values[i], nth_values[2]);

  int empty_nth[1] = { 0 };
  cxx14::nth_element(empty_nth, empty_nth, empty_nth);
  cxx14::nth_element(empty_nth, empty_nth, empty_nth,
                     cxx14::greater<int>());

  int comp_nth_values[] = { 5, 1, 4, 2, 3 };
  cxx14::nth_element(comp_nth_values, comp_nth_values + 2,
                     comp_nth_values + 5, cxx14::greater<int>());
  EXPECT_EQ(3, comp_nth_values[2]);
  cxx14::nth_element(comp_nth_values, comp_nth_values + 5,
                     comp_nth_values + 5, cxx14::greater<int>());

  int small_values[] = { 3, 1, 2 };
  cxx14::nth_element(small_values, small_values + 1, small_values + 3);
  EXPECT_EQ(2, small_values[1]);

  int sorted_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sorted(sorted_values, sorted_values + 4);
  EXPECT_TRUE(cxx14::is_sorted_until(sorted.begin(), sorted.end()) ==
              sorted.end());
  int unsorted_values[] = { 1, 3, 2, 4 };
  cxx14::vector<int> unsorted(unsorted_values, unsorted_values + 4);
  EXPECT_EQ(2, vector_offset(unsorted, cxx14::is_sorted_until(
      unsorted.begin(), unsorted.end())));
  EXPECT_EQ(0, vector_offset(unsorted, cxx14::is_sorted_until(
      unsorted.begin(), unsorted.begin())));
}

void check_inplace_merge_edges()
{
  int pair_values[] = { 2, 1 };
  cxx14::inplace_merge(pair_values, pair_values + 1, pair_values + 2);
  EXPECT_EQ(1, pair_values[0]);
  EXPECT_EQ(2, pair_values[1]);

  int reverse_pair[] = { 1, 2 };
  cxx14::inplace_merge(reverse_pair, reverse_pair + 1, reverse_pair + 2);
  EXPECT_EQ(1, reverse_pair[0]);
  EXPECT_EQ(2, reverse_pair[1]);

  int empty_left[] = { 3, 1, 2 };
  cxx14::inplace_merge(empty_left, empty_left, empty_left + 3);
  EXPECT_EQ(3, empty_left[0]);
  cxx14::inplace_merge(empty_left, empty_left + 3, empty_left + 3);
  EXPECT_EQ(3, empty_left[0]);

  int merge_values[] = { 6, 4, 1, 5, 2 };
  cxx14::vector<int> merged(merge_values, merge_values + 5);
  cxx14::inplace_merge(merged.begin(), merged.begin() + 3, merged.end(),
                       cxx14::greater<int>());
  EXPECT_EQ(6, merged[0]);
  EXPECT_EQ(1, merged[4]);
}

void check_merge_set_edges()
{
  int lhs_values[] = { 1, 3, 5 };
  int rhs_values[] = { 2, 4 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  cxx14::vector<int> rhs(rhs_values, rhs_values + 2);
  int output[6] = { 0, 0, 0, 0, 0, 0 };
  int* end = cxx14::merge(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                          output);
  EXPECT_EQ(output + 5, end);
  EXPECT_EQ(1, output[0]);
  EXPECT_EQ(5, output[4]);

  int short_lhs[] = { 2 };
  int long_rhs[] = { 1, 3, 4 };
  int merge_out[5] = { 0, 0, 0, 0, 0 };
  end = cxx14::merge(short_lhs, short_lhs + 1, long_rhs, long_rhs + 3,
                     merge_out);
  EXPECT_EQ(merge_out + 4, end);
  EXPECT_EQ(1, merge_out[0]);
  EXPECT_EQ(4, merge_out[3]);

  int union_out[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  end = cxx14::set_union(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                         union_out);
  EXPECT_EQ(union_out + 5, end);
  EXPECT_EQ(1, union_out[0]);
  EXPECT_EQ(5, union_out[4]);

  int intersection_out[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  end = cxx14::set_intersection(lhs.begin(), lhs.end(), rhs.begin(),
                                rhs.end(), intersection_out);
  EXPECT_EQ(intersection_out, end);
}

void check_next_permutation_edges()
{
  int values[] = { 2, 3, 1 };
  EXPECT_TRUE(cxx14::next_permutation(values, values + 3));
  EXPECT_EQ(3, values[0]);
  EXPECT_EQ(1, values[1]);
  EXPECT_EQ(2, values[2]);

  int duplicate_values[] = { 1, 2, 2 };
  EXPECT_TRUE(cxx14::next_permutation(duplicate_values,
                                      duplicate_values + 3));
  EXPECT_EQ(2, duplicate_values[0]);
  EXPECT_EQ(1, duplicate_values[1]);
  EXPECT_EQ(2, duplicate_values[2]);
}

}

TEST(AlgorithmEdgeContract, AdjacentMismatchSearchEdges)
{
  check_adjacent_find_edges();
  check_mismatch_edges();
  check_search_predicate_edges();
}

TEST(AlgorithmEdgeContract, SearchNPermutationEdges)
{
  check_search_n_edges();
  check_is_permutation_edges();
}

TEST(AlgorithmEdgeContract, RemoveUniquePartitionEdges)
{
  check_remove_unique_partition_edges();
}

TEST(AlgorithmEdgeContract, SortHeapMergeEdges)
{
  check_sort_edges();
  check_partial_sort_nth_edges();
  check_inplace_merge_edges();
  check_merge_set_edges();
  check_next_permutation_edges();
}
