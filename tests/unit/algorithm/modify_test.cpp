// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::copy_failure;
using algorithm_test_support::counting_engine;
using algorithm_test_support::is_even;
using algorithm_test_support::make_forward_list;
using algorithm_test_support::make_list;
using algorithm_test_support::move_only;
using algorithm_test_support::throwing_copy;

struct keep_value
{
  int value;
  explicit keep_value(int v) : value(v) { }
  bool operator()(int candidate) const { return candidate == value; }
};

struct zero_engine
{
  unsigned long operator()(unsigned long) { return 0; }
};

struct move_only_even
{
  bool operator()(const move_only& value) const
  { return value.value() % 2 == 0; }
};

}

TEST(AlgorithmModify, RemoveStableCompaction)
{
  int values[] = { 1, 2, 1, 3, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::vector<int>::iterator tail = cxx14::remove(sequence.begin(),
                                                    sequence.end(), 1);
  EXPECT_EQ(sequence.begin() + 2, tail);
  EXPECT_EQ(2, sequence[0]);
  EXPECT_EQ(3, sequence[1]);

  int none_values[] = { 2, 3, 4 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.end(), cxx14::remove(none.begin(), none.end(), 1));
  EXPECT_EQ(2, none[0]);

  int all_values[] = { 5, 5, 5 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.begin(), cxx14::remove(all.begin(), all.end(), 5));

  EXPECT_EQ(sequence.begin(), cxx14::remove(sequence.begin(), sequence.begin(),
                                            3));

  move_only elements[5];
  const int element_values[] = { 1, 2, 1, 3, 1 };
  for (int i = 0; i < 5; ++i)
    {
      move_only value(element_values[i]);
      elements[i] = cxx14::move(value);
    }
  const move_only removed_value(1);
  move_only* move_tail = cxx14::remove(elements, elements + 5,
                                       removed_value);
  EXPECT_EQ(2, static_cast<int>(move_tail - elements));
  EXPECT_EQ(2, elements[0].value());
  EXPECT_EQ(3, elements[1].value());
}

TEST(AlgorithmModify, RemoveIfPredicateAndStability)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  cxx14::vector<int>::iterator tail = cxx14::remove_if(sequence.begin(),
                                                       sequence.end(),
                                                       is_even());
  EXPECT_EQ(sequence.begin() + 3, tail);
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(3, sequence[1]);
  EXPECT_EQ(5, sequence[2]);

  int all_values[] = { 2, 4, 6 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.begin(), cxx14::remove_if(all.begin(), all.end(), is_even()));
  int none_values[] = { 1, 3, 5 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.end(), cxx14::remove_if(none.begin(), none.end(), is_even()));

  int repeated_values[] = { 2, 1, 4, 3, 6, 5 };
  cxx14::vector<int> repeated(repeated_values, repeated_values + 6);
  cxx14::remove_if(repeated.begin(), repeated.end(), is_even());
  EXPECT_EQ(1, repeated[0]);
  EXPECT_EQ(3, repeated[1]);
  EXPECT_EQ(5, repeated[2]);

  cxx14::vector<move_only> elements;
  const int element_values[] = { 10, 11, 12, 13 };
  for (int i = 0; i < 4; ++i)
    {
      move_only value(element_values[i]);
      elements.push_back(cxx14::move(value));
    }
  cxx14::vector<move_only>::iterator move_tail = cxx14::remove_if(
      elements.begin(), elements.end(), move_only_even());
  EXPECT_EQ(elements.begin() + 2, move_tail);
  EXPECT_EQ(11, elements[0].value());
  EXPECT_EQ(13, elements[1].value());
}

TEST(AlgorithmModify, RemoveCopyKeepsNonMatchingValues)
{
  int values[] = { 1, 2, 1, 3, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  int target[5] = { 0, 0, 0, 0, 0 };
  int* tail = cxx14::remove_copy(sequence.begin(), sequence.end(), target, 1);
  EXPECT_EQ(target + 2, tail);
  EXPECT_EQ(2, target[0]);
  EXPECT_EQ(3, target[1]);

  int all_values[] = { 7, 7 };
  cxx14::vector<int> all(all_values, all_values + 2);
  EXPECT_EQ(target, cxx14::remove_copy(all.begin(), all.end(), target, 7));
  EXPECT_EQ(target, cxx14::remove_copy(sequence.begin(), sequence.begin(),
                                       target, 1));
}

TEST(AlgorithmModify, RemoveCopyIfKeepsFalsePredicate)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::remove_copy_if(sequence.begin(), sequence.end(), target,
                                    is_even());
  EXPECT_EQ(target + 2, tail);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(3, target[1]);

  int positives[] = { 1, 2, 3, 4 };
  cxx14::vector<int> all_true(positives, positives + 4);
  EXPECT_EQ(target, cxx14::remove_copy_if(all_true.begin(), all_true.end(),
                                          target, algorithm_test_support::
                                          is_positive()));
  EXPECT_EQ(target, cxx14::remove_copy_if(sequence.begin(), sequence.begin(),
                                          target, is_even()));
}

TEST(AlgorithmModify, ReplaceEqualValue)
{
  int values[] = { 1, 2, 1, 3 };
  cxx14::vector<int> sequence(values, values + 4);

  cxx14::replace(sequence.begin(), sequence.end(), 1, 9);
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(2, sequence[1]);
  EXPECT_EQ(9, sequence[2]);
  EXPECT_EQ(3, sequence[3]);

  cxx14::replace(sequence.begin(), sequence.end(), 42, 7);
  EXPECT_EQ(9, sequence[0]);

  cxx14::replace(sequence.begin(), sequence.end(), 9, 5);
  EXPECT_EQ(5, sequence[0]);
  EXPECT_EQ(5, sequence[2]);
}

TEST(AlgorithmModify, ReplaceIfPredicate)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  cxx14::replace_if(sequence.begin(), sequence.end(), is_even(), 0);
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(0, sequence[1]);
  EXPECT_EQ(3, sequence[2]);
  EXPECT_EQ(0, sequence[3]);

  cxx14::replace_if(sequence.begin(), sequence.end(),
                    algorithm_test_support::is_positive(), 8);
  EXPECT_EQ(8, sequence[0]);
  cxx14::replace_if(sequence.begin(), sequence.begin(),
                    algorithm_test_support::is_positive(), 1);
  EXPECT_EQ(8, sequence[0]);
}

TEST(AlgorithmModify, ReplaceCopyEqualValue)
{
  int values[] = { 1, 2, 1, 3 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::replace_copy(sequence.begin(), sequence.end(), target, 1,
                                  9);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(9, target[0]);
  EXPECT_EQ(2, target[1]);
  EXPECT_EQ(9, target[2]);
  EXPECT_EQ(3, target[3]);

  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::replace_copy(sequence.begin(), sequence.begin(),
                                           untouched, 1, 9));
  EXPECT_EQ(0, untouched[0]);
}

TEST(AlgorithmModify, ReplaceCopyIfPredicate)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::replace_copy_if(sequence.begin(), sequence.end(), target,
                                     is_even(), 0);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(0, target[1]);
  EXPECT_EQ(3, target[2]);
  EXPECT_EQ(0, target[3]);

  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::replace_copy_if(sequence.begin(),
                                              sequence.begin(), untouched,
                                              is_even(), 5));
  EXPECT_EQ(0, untouched[0]);
}

TEST(AlgorithmModify, ReverseBoundariesAndIteratorCategories)
{
  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::reverse(sequence.begin(), sequence.end());
  EXPECT_EQ(5, sequence[0]);
  EXPECT_EQ(1, sequence[4]);

  cxx14::reverse(sequence.begin(), sequence.begin());
  cxx14::reverse(sequence.begin(), sequence.begin() + 1);
  EXPECT_EQ(5, sequence[0]);

  int even_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> even(even_values, even_values + 4);
  cxx14::reverse(even.begin(), even.end());
  EXPECT_EQ(4, even[0]);
  EXPECT_EQ(1, even[3]);

  cxx14::list<int> listed = make_list(values, values + 5);
  cxx14::reverse(listed.begin(), listed.end());
  EXPECT_EQ(5, listed.front());
  EXPECT_EQ(1, listed.back());

  int budget = 4;
  throwing_copy thrown[2] = { throwing_copy(1, &budget),
                              throwing_copy(2, &budget) };
  budget = 0;
  EXPECT_THROW(cxx14::reverse(thrown, thrown + 2), copy_failure);
}

TEST(AlgorithmModify, ReverseCopy)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::reverse_copy(sequence.begin(), sequence.end(), target);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(4, target[0]);
  EXPECT_EQ(1, target[3]);

  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::reverse_copy(sequence.begin(), sequence.begin(),
                                           untouched));
  EXPECT_EQ(0, untouched[0]);

  int single_values[] = { 7 };
  int single_target[1] = { 0 };
  EXPECT_EQ(single_target + 1, cxx14::reverse_copy(single_values,
                                                   single_values + 1,
                                                   single_target));
  EXPECT_EQ(7, single_target[0]);
}

TEST(AlgorithmModify, RotateAllSplitsAndIteratorCategories)
{
  for (int n = 1; n <= 6; ++n)
    {
      for (int k = 0; k <= n; ++k)
        {
          cxx14::vector<int> sequence = algorithm_test_support::iota_vector(n,
                                                                           1);
          cxx14::vector<int>::iterator result = cxx14::rotate(
              sequence.begin(), sequence.begin() + k, sequence.end());
          EXPECT_EQ(sequence.begin() + (n - k), result);
          for (int i = 0; i < n; ++i)
            EXPECT_EQ(((i + k) % n) + 1, sequence[i]);
        }
    }

  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::list<int> listed = make_list(values, values + 5);
  cxx14::list<int>::iterator list_middle = listed.begin();
  ++list_middle;
  ++list_middle;
  cxx14::list<int>::iterator list_result = cxx14::rotate(
      listed.begin(), list_middle, listed.end());
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(listed.begin(), list_result)));
  EXPECT_EQ(1, *list_result);
  EXPECT_EQ(3, listed.front());
  EXPECT_EQ(2, listed.back());

  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 5);
  cxx14::forward_list<int>::iterator forward_middle = forwarded.begin();
  ++forward_middle;
  cxx14::rotate(forwarded.begin(), forward_middle, forwarded.end());
  cxx14::forward_list<int>::const_iterator it = forwarded.begin();
  EXPECT_EQ(2, *it);
  ++it;
  EXPECT_EQ(3, *it);

  cxx14::vector<int> endpoints = algorithm_test_support::iota_vector(4, 1);
  EXPECT_EQ(endpoints.end(), cxx14::rotate(endpoints.begin(), endpoints.begin(),
                                           endpoints.end()));
  EXPECT_EQ(1, endpoints[0]);
  EXPECT_EQ(endpoints.begin(), cxx14::rotate(endpoints.begin(), endpoints.end(),
                                             endpoints.end()));
}

TEST(AlgorithmModify, RotateCopy)
{
  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> sequence(values, values + 5);

  int target[5] = { 0, 0, 0, 0, 0 };
  int* tail = cxx14::rotate_copy(sequence.begin(), sequence.begin() + 2,
                                 sequence.end(), target);
  EXPECT_EQ(target + 5, tail);
  EXPECT_EQ(3, target[0]);
  EXPECT_EQ(2, target[4]);

  int first_target[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(first_target + 5, cxx14::rotate_copy(sequence.begin(),
                                                 sequence.begin(),
                                                 sequence.end(),
                                                 first_target));
  EXPECT_EQ(1, first_target[0]);

  int last_target[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(last_target + 5, cxx14::rotate_copy(sequence.begin(),
                                                sequence.end(),
                                                sequence.end(),
                                                last_target));
  EXPECT_EQ(1, last_target[0]);

  int untouched[1] = { 0 };
  EXPECT_EQ(untouched, cxx14::rotate_copy(sequence.begin(), sequence.begin(),
                                          sequence.begin(), untouched));
  EXPECT_EQ(0, untouched[0]);
}

TEST(AlgorithmModify, ShuffleEngineContractAndDeterminism)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> first(values, values + 6);
  cxx14::vector<int> second(values, values + 6);

  counting_engine first_engine(12345u);
  counting_engine second_engine(12345u);
  cxx14::shuffle(first.begin(), first.end(), first_engine);
  cxx14::shuffle(second.begin(), second.end(), second_engine);

  EXPECT_EQ(first, second);
  EXPECT_EQ(5, first_engine.calls);
  EXPECT_EQ(2u, first_engine.smallest_n);
  EXPECT_EQ(6u, first_engine.largest_n);
  EXPECT_FALSE(first_engine.range_violation);

  cxx14::vector<int> sorted = first;
  cxx14::sort(sorted.begin(), sorted.end());
  EXPECT_EQ(1, sorted[0]);
  EXPECT_EQ(6, sorted[5]);

  int none[1] = { 0 };
  counting_engine empty_engine(7u);
  cxx14::shuffle(none, none, empty_engine);
  EXPECT_EQ(0, empty_engine.calls);
  cxx14::shuffle(none, none + 1, empty_engine);
  EXPECT_EQ(0, empty_engine.calls);

  int zero_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> zero(zero_values, zero_values + 4);
  zero_engine engine;
  cxx14::shuffle(zero.begin(), zero.end(), engine);
  EXPECT_EQ(4, zero[0]);
  EXPECT_EQ(1, zero[1]);
  EXPECT_EQ(2, zero[2]);
  EXPECT_EQ(3, zero[3]);
}
