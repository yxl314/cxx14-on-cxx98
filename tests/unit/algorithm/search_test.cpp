// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：非修改序列算法（docs/test-contract/algorithm.md 第 1–20 行）。
//
// 契约驱动：断言对象全部是公开接口的可观察量（返回值、区间内容、谓词调用次数、
// 异常是否透传）；不读实现细节、不做平台/编译器分支。
#include <gtest/gtest.h>

#include <sstream>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_predicate;
using algorithm_test_support::is_even;
using algorithm_test_support::is_odd;
using algorithm_test_support::is_positive;
using algorithm_test_support::make_forward_list;
using algorithm_test_support::make_list;
using algorithm_test_support::make_vector;
using algorithm_test_support::operation_counters;

struct sum_functor
{
  int sum;
  int calls;
  sum_functor() : sum(0), calls(0) { }
  void operator()(int value) { sum += value; ++calls; }
};

struct same_parity
{
  bool operator()(int lhs, int rhs) const { return (lhs % 2) == (rhs % 2); }
};

struct at_least
{
  bool operator()(int value, int threshold) const { return value >= threshold; }
};

int position(const cxx14::vector<int>& sequence,
             const cxx14::vector<int>::const_iterator it)
{
  return static_cast<int>(it - sequence.begin());
}

} // namespace

// CONTRACT: algorithm:1
TEST(AlgorithmSearch, AllOfEmptyAndShortCircuit)
{
  operation_counters counters;
  counting_predicate positive(&counters);

  int values[] = { 2, 4, 6, 8, 10 };
  cxx14::vector<int> sequence(values, values + 5);

  EXPECT_TRUE(cxx14::all_of(sequence.begin(), sequence.begin(), positive));
  EXPECT_EQ(0, counters.predicate_calls);       // 空区间不调用谓词

  EXPECT_TRUE(cxx14::all_of(sequence.begin(), sequence.end(), positive));
  EXPECT_EQ(5, counters.predicate_calls);       // 全满足需检查每个元素

  counters.reset();
  int mixed[] = { 1, 2, 3 };
  cxx14::vector<int> mixed_sequence(mixed, mixed + 3);
  EXPECT_FALSE(cxx14::all_of(mixed_sequence.begin(), mixed_sequence.end(),
                             positive));
  EXPECT_EQ(1, counters.predicate_calls);       // 首元素即假 → 短路

  counters.reset();
  int tail_bad[] = { 2, 4, 5 };
  cxx14::vector<int> tail_sequence(tail_bad, tail_bad + 3);
  EXPECT_FALSE(cxx14::all_of(tail_sequence.begin(), tail_sequence.end(),
                             positive));
  EXPECT_EQ(3, counters.predicate_calls);       // 尾部才假
}

// CONTRACT: algorithm:2
TEST(AlgorithmSearch, AnyOfEmptyAndShortCircuit)
{
  operation_counters counters;
  counting_predicate even(&counters);

  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  EXPECT_FALSE(cxx14::any_of(sequence.begin(), sequence.begin(), even));
  EXPECT_EQ(0, counters.predicate_calls);

  EXPECT_TRUE(cxx14::any_of(sequence.begin(), sequence.end(), even));
  EXPECT_EQ(2, counters.predicate_calls);       // 命中在第二个元素

  counters.reset();
  int none_even[] = { 1, 3, 5 };
  cxx14::vector<int> odd_sequence(none_even, none_even + 3);
  EXPECT_FALSE(cxx14::any_of(odd_sequence.begin(), odd_sequence.end(), even));
  EXPECT_EQ(3, counters.predicate_calls);

  counters.reset();
  int last_even[] = { 1, 3, 4 };
  cxx14::vector<int> last_sequence(last_even, last_even + 3);
  EXPECT_TRUE(cxx14::any_of(last_sequence.begin(), last_sequence.end(), even));
  EXPECT_EQ(3, counters.predicate_calls);       // 命中在尾部
}

// CONTRACT: algorithm:3
TEST(AlgorithmSearch, NoneOfEmptyAndMatches)
{
  operation_counters counters;
  counting_predicate even(&counters);

  int values[] = { 1, 3, 5 };
  cxx14::vector<int> sequence(values, values + 3);

  EXPECT_TRUE(cxx14::none_of(sequence.begin(), sequence.begin(), even));
  EXPECT_EQ(0, counters.predicate_calls);

  EXPECT_TRUE(cxx14::none_of(sequence.begin(), sequence.end(), even));
  EXPECT_EQ(3, counters.predicate_calls);

  counters.reset();
  int mixed[] = { 1, 2, 3 };
  cxx14::vector<int> mixed_sequence(mixed, mixed + 3);
  EXPECT_FALSE(cxx14::none_of(mixed_sequence.begin(), mixed_sequence.end(),
                              even));
  EXPECT_EQ(2, counters.predicate_calls);       // 命中即假 → 短路
}

// CONTRACT: algorithm:4
TEST(AlgorithmSearch, ForEachVisitsEveryElementAndReturnsFunctor)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  sum_functor visitor = cxx14::for_each(sequence.begin(), sequence.end(),
                                        sum_functor());
  EXPECT_EQ(10, visitor.sum);
  EXPECT_EQ(4, visitor.calls);

  sum_functor empty_visitor = cxx14::for_each(sequence.begin(),
                                              sequence.begin(), sum_functor());
  EXPECT_EQ(0, empty_visitor.sum);
  EXPECT_EQ(0, empty_visitor.calls);            // 空区间不调用 f

  // 输入迭代器形态：单遍读取全部元素。
  std::istringstream stream("7 8 9");
  sum_functor stream_visitor = cxx14::for_each(
      cxx14::istream_iterator<int>(stream), cxx14::istream_iterator<int>(),
      sum_functor());
  EXPECT_EQ(24, stream_visitor.sum);
  EXPECT_EQ(3, stream_visitor.calls);
}

// CONTRACT: algorithm:5
TEST(AlgorithmSearch, FindPositionsAndMissing)
{
  int values[] = { 4, 5, 6, 5 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(0, position(sequence,
      cxx14::find(sequence.begin(), sequence.end(), 4)));
  EXPECT_EQ(1, position(sequence,
      cxx14::find(sequence.begin(), sequence.end(), 5)));   // 重复值取首个
  EXPECT_TRUE(cxx14::find(sequence.begin(), sequence.end(), 99)
              == sequence.end());
  EXPECT_TRUE(cxx14::find(sequence.begin(), sequence.begin(), 4)
              == sequence.begin());

  std::istringstream stream("11 12 13");
  EXPECT_EQ(12, *cxx14::find(cxx14::istream_iterator<int>(stream),
                             cxx14::istream_iterator<int>(), 12));
}

// CONTRACT: algorithm:6
TEST(AlgorithmSearch, FindIfMatchesPredicate)
{
  int values[] = { 1, 3, 4, 6 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(2, position(sequence,
      cxx14::find_if(sequence.begin(), sequence.end(), is_even())));
  EXPECT_EQ(0, position(sequence,
      cxx14::find_if(sequence.begin(), sequence.end(), is_odd())));
  EXPECT_TRUE(cxx14::find_if(sequence.begin(), sequence.begin(), is_even())
              == sequence.begin());
  EXPECT_TRUE(cxx14::find_if(sequence.begin(), sequence.end(), is_positive())
              != sequence.end());
  EXPECT_TRUE(cxx14::find_if(sequence.begin(), sequence.end(), is_positive())
              == sequence.begin());
}

// CONTRACT: algorithm:7
TEST(AlgorithmSearch, FindIfNotMatchesNegatedPredicate)
{
  int values[] = { 2, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(2, position(sequence,
      cxx14::find_if_not(sequence.begin(), sequence.end(), is_even())));
  EXPECT_TRUE(cxx14::find_if_not(sequence.begin(), sequence.begin(), is_even())
              == sequence.begin());
  EXPECT_TRUE(cxx14::find_if_not(sequence.begin(), sequence.end(),
                                algorithm_test_support::is_positive())
              == sequence.end());   // 全部满足 pred → 返回 last
}

// CONTRACT: algorithm:8
TEST(AlgorithmSearch, FindEndLastOccurrenceAndEmptyNeedle)
{
  int haystack_values[] = { 1, 2, 1, 2, 3 };
  cxx14::vector<int> haystack(haystack_values, haystack_values + 5);
  int needle_values[] = { 1, 2 };
  cxx14::vector<int> needle(needle_values, needle_values + 2);

  EXPECT_EQ(2, position(haystack,
      cxx14::find_end(haystack.begin(), haystack.end(),
                      needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              needle.begin(), needle.begin())
              == haystack.end());                    // 空 needle = last1
  int absent_values[] = { 9 };
  cxx14::vector<int> absent(absent_values, absent_values + 1);
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.end(),
                              absent.begin(), absent.end())
              == haystack.end());
  EXPECT_TRUE(cxx14::find_end(haystack.begin(), haystack.begin(),
                              needle.begin(), needle.end())
              == haystack.begin());

  // 谓词版：同奇偶之子序列的最后一次出现。
  int pred_haystack_values[] = { 1, 3, 2, 4 };
  cxx14::vector<int> pred_haystack(pred_haystack_values,
                                   pred_haystack_values + 4);
  EXPECT_EQ(1, position(pred_haystack,
      cxx14::find_end(pred_haystack.begin(), pred_haystack.end(),
                      needle.begin(), needle.end(), same_parity())));

  // 三类迭代器分派都要被实例化：forward / bidirectional / random access。
  cxx14::forward_list<int> forward_haystack = make_forward_list(
      haystack_values, haystack_values + 5);
  cxx14::forward_list<int> forward_needle = make_forward_list(
      needle_values, needle_values + 2);
  EXPECT_EQ(2, static_cast<int>(cxx14::distance(
      forward_haystack.begin(),
      cxx14::find_end(forward_haystack.begin(), forward_haystack.end(),
                      forward_needle.begin(), forward_needle.end()))));

  cxx14::list<int> list_haystack = make_list(haystack_values,
                                             haystack_values + 5);
  cxx14::list<int> list_needle = make_list(needle_values, needle_values + 2);
  EXPECT_EQ(2, static_cast<int>(cxx14::distance(
      list_haystack.begin(),
      cxx14::find_end(list_haystack.begin(), list_haystack.end(),
                      list_needle.begin(), list_needle.end()))));
}

// CONTRACT: algorithm:9
TEST(AlgorithmSearch, FindFirstOfMatchesSecondRange)
{
  int first_values[] = { 4, 5, 6, 7 };
  cxx14::vector<int> first(first_values, first_values + 4);
  int second_values[] = { 6, 8 };
  cxx14::vector<int> second(second_values, second_values + 2);

  EXPECT_EQ(2, position(first,
      cxx14::find_first_of(first.begin(), first.end(),
                           second.begin(), second.end())));
  EXPECT_TRUE(cxx14::find_first_of(first.begin(), first.end(),
                                   second.begin(), second.begin())
              == first.end());                       // 空第二区间
  EXPECT_TRUE(cxx14::find_first_of(first.begin(), first.begin(),
                                   second.begin(), second.end())
              == first.begin());
  int absent_values[] = { 42 };
  cxx14::vector<int> absent(absent_values, absent_values + 1);
  EXPECT_TRUE(cxx14::find_first_of(first.begin(), first.end(),
                                   absent.begin(), absent.end())
              == first.end());

  int parity_values[] = { 5, 7 };
  cxx14::vector<int> parity(parity_values, parity_values + 2);
  EXPECT_EQ(1, position(first,
      cxx14::find_first_of(first.begin(), first.end(),
                           parity.begin(), parity.end(), same_parity())));
}

// CONTRACT: algorithm:10
TEST(AlgorithmSearch, AdjacentFindBoundariesAndPredicate)
{
  int values[] = { 1, 2, 2, 3 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(1, position(sequence,
      cxx14::adjacent_find(sequence.begin(), sequence.end())));
  EXPECT_TRUE(cxx14::adjacent_find(sequence.begin(), sequence.begin())
              == sequence.begin());                  // 空区间
  EXPECT_TRUE(cxx14::adjacent_find(sequence.begin(), sequence.begin() + 1)
              == sequence.begin() + 1);              // 单元素

  EXPECT_EQ(1, position(sequence,
      cxx14::adjacent_find(sequence.begin(), sequence.end(), same_parity())));

  int no_adjacent_values[] = { 1, 2, 5 };
  cxx14::vector<int> no_adjacent(no_adjacent_values, no_adjacent_values + 3);
  EXPECT_TRUE(cxx14::adjacent_find(no_adjacent.begin(), no_adjacent.end(),
                                   same_parity())
              == no_adjacent.end());
}

// CONTRACT: algorithm:11
TEST(AlgorithmSearch, CountOccurrences)
{
  int values[] = { 2, 3, 2, 2, 4 };
  cxx14::vector<int> sequence(values, values + 5);

  EXPECT_EQ(3, cxx14::count(sequence.begin(), sequence.end(), 2));
  EXPECT_EQ(0, cxx14::count(sequence.begin(), sequence.begin(), 2));
  EXPECT_EQ(0, cxx14::count(sequence.begin(), sequence.end(), 99));
  EXPECT_EQ(5, cxx14::count(sequence.begin(), sequence.end(), 2) +
               cxx14::count(sequence.begin(), sequence.end(), 3) +
               cxx14::count(sequence.begin(), sequence.end(), 4));
}

// CONTRACT: algorithm:12
TEST(AlgorithmSearch, CountIfPredicate)
{
  int values[] = { 2, 3, 4, 5 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(2, cxx14::count_if(sequence.begin(), sequence.end(), is_even()));
  EXPECT_EQ(2, cxx14::count_if(sequence.begin(), sequence.end(), is_odd()));
  EXPECT_EQ(0, cxx14::count_if(sequence.begin(), sequence.begin(), is_even()));
}

// CONTRACT: algorithm:13
TEST(AlgorithmSearch, MismatchThreeIteratorForm)
{
  int lhs_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  int rhs_values[] = { 1, 2, 9, 4 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 4);

  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      result = cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin());
  EXPECT_EQ(2, position(lhs, result.first));
  EXPECT_EQ(2, static_cast<int>(result.second - rhs.begin()));

  EXPECT_TRUE(cxx14::mismatch(lhs.begin(), lhs.begin(), rhs.begin()).first
              == lhs.begin());

  int equal_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> equal_lhs(equal_values, equal_values + 4);
  int same_values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> same(same_values, same_values + 5);
  EXPECT_TRUE(cxx14::mismatch(equal_lhs.begin(), equal_lhs.end(),
                              same.begin()).first
              == equal_lhs.end());                 // 第一区间先耗尽

  // 谓词版：只按谓词（同奇偶）判定等价。
  int parity_values[] = { 1, 2, 4, 4 };
  cxx14::vector<int> parity_rhs(parity_values, parity_values + 4);
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      pred_result = cxx14::mismatch(lhs.begin(), lhs.end(),
                                    parity_rhs.begin(), same_parity());
  EXPECT_EQ(2, position(lhs, pred_result.first));  // 3 与 4 异奇偶
  EXPECT_EQ(2, static_cast<int>(pred_result.second - parity_rhs.begin()));
}

// CONTRACT: algorithm:14
TEST(AlgorithmSearch, MismatchFourIteratorForm)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 1, 2, 9 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);

  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      result = cxx14::mismatch(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
  EXPECT_EQ(2, position(lhs, result.first));
  EXPECT_EQ(2, static_cast<int>(result.second - rhs.begin()));

  int longer_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> longer(longer_values, longer_values + 4);
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      shorter = cxx14::mismatch(lhs.begin(), lhs.end(),
                                longer.begin(), longer.end());
  EXPECT_TRUE(shorter.first == lhs.end());        // 第一区间先耗尽
  EXPECT_EQ(3, static_cast<int>(shorter.second - longer.begin()));

  int parity_values[] = { 1, 2, 4 };
  cxx14::vector<int> parity_rhs(parity_values, parity_values + 3);
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      pred_result = cxx14::mismatch(lhs.begin(), lhs.end(),
                                    parity_rhs.begin(), parity_rhs.end(),
                                    same_parity());
  EXPECT_EQ(2, position(lhs, pred_result.first));  // 3 与 4 异奇偶
  EXPECT_TRUE(cxx14::mismatch(lhs.begin(), lhs.begin(),
                              rhs.begin(), rhs.begin()).first == lhs.begin());
}

// CONTRACT: algorithm:15
TEST(AlgorithmSearch, EqualThreeIteratorForm)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 4);

  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(), rhs.begin()));
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.begin(), rhs.begin()));
  int different_values[] = { 1, 9, 3 };
  cxx14::vector<int> different(different_values, different_values + 3);
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(), different.begin()));

  // 谓词版：三迭代器只比较第一区间长度。
  int parity_values[] = { 3, 4, 5 };
  cxx14::vector<int> parity(parity_values, parity_values + 3);
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(), parity.begin(),
                          same_parity()));
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(), different.begin(),
                            same_parity()));
}

// CONTRACT: algorithm:16
TEST(AlgorithmSearch, EqualFourIteratorFormChecksLength)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);
  int longer_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> longer(longer_values, longer_values + 4);

  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end()));
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(),
                            longer.begin(), longer.end()));
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.begin(), rhs.begin(), rhs.begin()));
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.begin()));

  int parity_values[] = { 3, 4, 5 };
  cxx14::vector<int> parity(parity_values, parity_values + 3);
  EXPECT_TRUE(cxx14::equal(lhs.begin(), lhs.end(),
                          parity.begin(), parity.end(), same_parity()));
  EXPECT_FALSE(cxx14::equal(lhs.begin(), lhs.end(),
                            longer.begin(), longer.end(), same_parity()));
}

// CONTRACT: algorithm:17
TEST(AlgorithmSearch, IsPermutationThreeIteratorForm)
{
  int lhs_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  int permutation_values[] = { 4, 1, 3, 2, 9 };
  cxx14::vector<int> permutation(permutation_values, permutation_values + 5);
  int not_permutation_values[] = { 4, 1, 3, 3 };
  cxx14::vector<int> not_permutation(not_permutation_values,
                                     not_permutation_values + 4);

  // 三迭代器形态只比较第一区间长度内的第二区间元素。
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    permutation.begin()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     not_permutation.begin()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.begin(),
                                    not_permutation.begin()));

  // 谓词版：按同奇偶等价关系比较（要求谓词为等价关系）。
  int parity_permutation_values[] = { 3, 2, 5, 8 };
  cxx14::vector<int> parity_permutation(parity_permutation_values,
                                        parity_permutation_values + 4);
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    parity_permutation.begin(),
                                    same_parity()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     not_permutation.begin(), same_parity()));
}

// CONTRACT: algorithm:18
TEST(AlgorithmSearch, IsPermutationFourIteratorFormChecksLength)
{
  int lhs_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 4);
  int permutation_values[] = { 4, 3, 2, 1 };
  cxx14::vector<int> permutation(permutation_values, permutation_values + 4);
  int shorter_values[] = { 4, 3, 2 };
  cxx14::vector<int> shorter(shorter_values, shorter_values + 3);

  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    permutation.begin(), permutation.end()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     shorter.begin(), shorter.end()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.begin(),
                                    shorter.begin(), shorter.begin()));
  EXPECT_TRUE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                    permutation.begin(), permutation.end(),
                                    same_parity()));
  EXPECT_FALSE(cxx14::is_permutation(lhs.begin(), lhs.end(),
                                     shorter.begin(), shorter.end(),
                                     same_parity()));
}

// CONTRACT: algorithm:19
TEST(AlgorithmSearch, SearchSubsequence)
{
  int haystack_values[] = { 9, 1, 2, 3, 1, 2 };
  cxx14::vector<int> haystack(haystack_values, haystack_values + 6);
  int needle_values[] = { 1, 2 };
  cxx14::vector<int> needle(needle_values, needle_values + 2);

  EXPECT_EQ(1, position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    needle.begin(), needle.end())));
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            needle.begin(), needle.begin())
              == haystack.begin());                  // 空 needle = first1

  // 单元素 needle 走 find 快速路径。
  int single_values[] = { 3 };
  cxx14::vector<int> single(single_values, single_values + 1);
  EXPECT_EQ(3, position(haystack,
      cxx14::search(haystack.begin(), haystack.end(),
                    single.begin(), single.end())));

  // 匹配在末尾。
  int tail_haystack_values[] = { 9, 8, 7, 1, 2 };
  cxx14::vector<int> tail_haystack(tail_haystack_values,
                                   tail_haystack_values + 5);
  EXPECT_EQ(3, position(tail_haystack,
      cxx14::search(tail_haystack.begin(), tail_haystack.end(),
                    needle.begin(), needle.end())));

  int absent_values[] = { 7, 8 };
  cxx14::vector<int> absent(absent_values, absent_values + 2);
  EXPECT_TRUE(cxx14::search(haystack.begin(), haystack.end(),
                            absent.begin(), absent.end())
              == haystack.end());

  // 谓词版：同奇偶子序列。
  int parity_haystack_values[] = { 9, 1, 3, 5, 2, 4 };
  cxx14::vector<int> parity_haystack(parity_haystack_values,
                                     parity_haystack_values + 6);
  int parity_needle_values[] = { 2, 4 };
  cxx14::vector<int> parity_needle(parity_needle_values,
                                   parity_needle_values + 2);
  EXPECT_EQ(4, position(parity_haystack,
      cxx14::search(parity_haystack.begin(), parity_haystack.end(),
                    parity_needle.begin(), parity_needle.end(),
                    same_parity())));
  EXPECT_EQ(4, position(parity_haystack,
      cxx14::search(parity_haystack.begin() + 2, parity_haystack.end(),
                    parity_needle.begin(), parity_needle.end(),
                    same_parity())));
}

// CONTRACT: algorithm:20
TEST(AlgorithmSearch, SearchNCountBoundaries)
{
  int values[] = { 2, 1, 1, 1, 3 };
  cxx14::vector<int> sequence(values, values + 5);

  EXPECT_EQ(1, position(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 3, 1)));
  EXPECT_EQ(1, position(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 1, 1)));
  EXPECT_EQ(1, position(sequence,
      cxx14::search_n(sequence.begin(), sequence.end(), 2, 1)));
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), 0, 1)
              == sequence.begin());                  // count<=0 = first
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), -1, 1)
              == sequence.begin());
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), 4, 1)
              == sequence.end());                    // count > 长度 = last
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), 1, 7)
              == sequence.end());

  // 尾部截断：后面不足 count 个。
  EXPECT_TRUE(cxx14::search_n(sequence.begin(), sequence.end(), 3, 3)
              == sequence.end());
  EXPECT_EQ(1, position(sequence,
      cxx14::search_n(sequence.begin(), sequence.begin() + 4, 3, 1)));

  // 谓词版：连续 count 个 >= value。
  int pred_values[] = { 1, 5, 6, 2, 7, 8 };
  cxx14::vector<int> pred_sequence(pred_values, pred_values + 6);
  EXPECT_EQ(4, position(pred_sequence,
      cxx14::search_n(pred_sequence.begin(), pred_sequence.end(), 2, 6,
                      at_least())));
  EXPECT_TRUE(cxx14::search_n(pred_sequence.begin(), pred_sequence.end(),
                              3, 6, at_least())
              == pred_sequence.end());
}
