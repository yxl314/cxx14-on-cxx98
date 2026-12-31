// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_engine;
using algorithm_test_support::counting_greater;
using algorithm_test_support::counting_less;
using algorithm_test_support::counting_predicate;
using algorithm_test_support::is_even;
using algorithm_test_support::make_list;
using algorithm_test_support::operation_counters;
using algorithm_test_support::tracked_int;

struct tracked_is_odd
{
  operation_counters* counters;
  explicit tracked_is_odd(operation_counters* c = 0) : counters(c) { }
  bool operator()(const tracked_int& value) const
  {
    if (counters) ++counters->predicate_calls;
    return value.value() % 2 != 0;
  }
};

struct plain_less
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

struct tracked_increment
{
  operation_counters* counters;
  explicit tracked_increment(operation_counters* c = 0) : counters(c) { }
  tracked_int operator()(const tracked_int& value) const
  {
    if (counters) ++counters->predicate_calls;
    tracked_int result(value.value() + 1, value.counters());
    return result;
  }
};

cxx14::vector<int> pseudo_random_vector(int count, unsigned long seed)
{
  cxx14::vector<int> out;
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      out.push_back(static_cast<int>((state >> 16) % 1000));
    }
  return out;
}

cxx14::vector<tracked_int> tracked_vector(const int* values, int count,
                                         operation_counters* counters)
{
  cxx14::vector<tracked_int> out;
  for (int i = 0; i < count; ++i)
    out.push_back(tracked_int(values[i], counters));
  return out;
}

}

TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)
{
  const int n = 1024;
  const int log_n = 10;

  operation_counters random_counters;
  counting_less random_less(&random_counters);
  cxx14::vector<int> random_input = pseudo_random_vector(n, 20240101u);
  cxx14::sort(random_input.begin(), random_input.end(), random_less);
  EXPECT_LE(random_counters.comparisons, 4 * n * log_n);
  EXPECT_GT(random_counters.comparisons, n / 2);

  operation_counters sorted_counters;
  counting_less sorted_less(&sorted_counters);
  cxx14::vector<int> sorted_input;
  for (int i = 0; i < n; ++i) sorted_input.push_back(i);
  cxx14::sort(sorted_input.begin(), sorted_input.end(), sorted_less);
  EXPECT_LE(sorted_counters.comparisons, 4 * n * log_n);

  operation_counters reverse_counters;
  counting_less reverse_less(&reverse_counters);
  cxx14::vector<int> reverse_input;
  for (int i = n; i > 0; --i) reverse_input.push_back(i);
  cxx14::sort(reverse_input.begin(), reverse_input.end(), reverse_less);
  EXPECT_LE(reverse_counters.comparisons, 4 * n * log_n);

  operation_counters stable_counters;
  counting_less stable_less(&stable_counters);
  cxx14::vector<int> stable_input = pseudo_random_vector(n, 20240102u);
  cxx14::stable_sort(stable_input.begin(), stable_input.end(), stable_less);
  EXPECT_LE(stable_counters.comparisons, 6 * n * log_n);

  operation_counters partial_counters;
  counting_less partial_less(&partial_counters);
  cxx14::vector<int> partial_input = pseudo_random_vector(n, 20240103u);
  cxx14::partial_sort(partial_input.begin(), partial_input.begin() + 32,
                      partial_input.end(), partial_less);
  EXPECT_LE(partial_counters.comparisons, 6 * n * log_n);
}

TEST(AlgorithmComplexity, NthElementAverageLinearComparisons)
{
  const int n = 2048;
  operation_counters counters;
  counting_less less(&counters);
  cxx14::vector<int> input = pseudo_random_vector(n, 20240202u);
  cxx14::nth_element(input.begin(), input.begin() + n / 2, input.end(), less);
  EXPECT_LE(counters.comparisons, 10 * n);
  EXPECT_GT(counters.comparisons, 0);
}

TEST(AlgorithmComplexity, MinMaxElementThreeHalvesBound)
{
  const int n = 1000;
  operation_counters counters;
  counting_less less(&counters);
  cxx14::vector<int> input = pseudo_random_vector(n, 20240203u);
  cxx14::minmax_element(input.begin(), input.end(), less);
  EXPECT_LE(counters.comparisons, (3 * (n - 1) + 1) / 2);
}

TEST(AlgorithmComplexity, PartitionPredicateCallsLinear)
{
  const int n = 512;
  cxx14::vector<int> input = pseudo_random_vector(n, 20240204u);

  operation_counters partition_counters;
  counting_predicate partition_predicate(&partition_counters);
  cxx14::vector<int> partitioned = input;
  cxx14::partition(partitioned.begin(), partitioned.end(),
                   partition_predicate);
  EXPECT_LE(partition_counters.predicate_calls, 2 * n);

  operation_counters stable_counters;
  counting_predicate stable_predicate(&stable_counters);
  cxx14::vector<int> stable_partitioned = input;
  cxx14::stable_partition(stable_partitioned.begin(), stable_partitioned.end(),
                          stable_predicate);
  EXPECT_LE(stable_counters.predicate_calls, 4 * n);
}

TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)
{
  const int n = 400;
  cxx14::vector<int> lhs = pseudo_random_vector(n, 20240205u);
  cxx14::vector<int> rhs = pseudo_random_vector(n, 20240206u);
  cxx14::sort(lhs.begin(), lhs.end());
  cxx14::sort(rhs.begin(), rhs.end());

  operation_counters merge_counters;
  counting_less merge_less(&merge_counters);
  cxx14::vector<int> merged(2 * n);
  cxx14::merge(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
               merged.begin(), merge_less);
  EXPECT_LE(merge_counters.comparisons, 3 * (2 * n));

  operation_counters set_counters;
  counting_less set_less(&set_counters);
  cxx14::vector<int> union_output(2 * n);
  cxx14::set_union(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                   union_output.begin(), set_less);
  EXPECT_LE(set_counters.comparisons, 3 * (2 * n));

  operation_counters includes_counters;
  counting_less includes_less(&includes_counters);
  cxx14::includes(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(),
                  includes_less);
  EXPECT_LE(includes_counters.comparisons, 3 * (2 * n));
}

TEST(AlgorithmComplexity, ReverseRotateWritesLinear)
{
  const int n = 200;
  int values[200];
  for (int i = 0; i < n; ++i) values[i] = (i * 37) % 101;

  operation_counters reverse_counters;
  cxx14::vector<tracked_int> reversed = tracked_vector(values, n,
                                                       &reverse_counters);
  cxx14::reverse(reversed.begin(), reversed.end());
  EXPECT_LE(reverse_counters.writes, 6 * n);

  operation_counters rotate_counters;
  cxx14::vector<tracked_int> rotated = tracked_vector(values, n,
                                                      &rotate_counters);
  cxx14::rotate(rotated.begin(), rotated.begin() + n / 3, rotated.end());
  EXPECT_LE(rotate_counters.writes, 12 * n);
}

TEST(AlgorithmComplexity, RemoveUniquePredicateCallsLinear)
{
  const int n = 256;
  operation_counters counters;
  tracked_is_odd predicate(&counters);
  int values[256];
  for (int i = 0; i < n; ++i) values[i] = i % 7;

  operation_counters remove_counters;
  tracked_is_odd remove_predicate(&remove_counters);
  cxx14::vector<tracked_int> removed = tracked_vector(values, n,
                                                      &remove_counters);
  cxx14::remove_if(removed.begin(), removed.end(), remove_predicate);
  EXPECT_LE(remove_counters.predicate_calls, 2 * n);

  int sorted_values[] = { 1, 1, 2, 2, 2, 3 };
  cxx14::vector<tracked_int> unique_target = tracked_vector(sorted_values, 6,
                                                            &counters);
  EXPECT_EQ(unique_target.begin() + 3,
            cxx14::unique(unique_target.begin(), unique_target.end()));
}

TEST(AlgorithmComplexity, CopyTransformLinearWrites)
{
  const int n = 300;
  int values[300];
  for (int i = 0; i < n; ++i) values[i] = i;
  operation_counters copy_counters;
  cxx14::vector<tracked_int> source = tracked_vector(values, n, &copy_counters);
  operation_counters target_counters;
  cxx14::vector<tracked_int> target = tracked_vector(values, n,
                                                     &target_counters);
  target_counters.reset();
  cxx14::copy(source.begin(), source.end(), target.begin());
  EXPECT_LE(target_counters.writes, n);

  operation_counters transform_counters;
  cxx14::vector<tracked_int> transformed = tracked_vector(values, n,
                                                          &transform_counters);
  cxx14::vector<tracked_int> output = tracked_vector(values, n,
                                                     &transform_counters);
  cxx14::transform(source.begin(), source.end(), output.begin(),
                   tracked_increment(&transform_counters));
  EXPECT_LE(transform_counters.predicate_calls, n);
}

TEST(AlgorithmComplexity, SortingRequiresRandomAccessIteratorPositiveForm)
{
  int array[] = { 5, 2, 8, 1, 9, 3 };
  cxx14::sort(array, array + 6);
  EXPECT_EQ(1, array[0]);
  EXPECT_EQ(9, array[5]);

  cxx14::vector<int> sequence = pseudo_random_vector(64, 20240207u);
  cxx14::partial_sort(sequence.begin(), sequence.begin() + 8, sequence.end());
  EXPECT_TRUE(cxx14::is_sorted(sequence.begin(), sequence.begin() + 8));

  cxx14::vector<int> nth = pseudo_random_vector(64, 20240208u);
  cxx14::nth_element(nth.begin(), nth.begin() + 32, nth.end());
  EXPECT_LE(nth[0], nth[32]);
  EXPECT_GE(nth[63], nth[32]);

  cxx14::list<int> listed = make_list(array, array + 6);
  cxx14::list<int> sorted_list;
  for (cxx14::list<int>::const_iterator it = listed.begin();
       it != listed.end(); ++it)
    sorted_list.push_back(*it);
  sorted_list.sort();
  EXPECT_EQ(1, sorted_list.front());
}

TEST(AlgorithmComplexity, ShuffleEngineCallsLinear)
{
  const int n = 256;
  cxx14::vector<int> input = pseudo_random_vector(n, 20240209u);
  counting_engine engine(20240209u);
  cxx14::shuffle(input.begin(), input.end(), engine);
  EXPECT_EQ(n - 1, engine.calls);
  EXPECT_FALSE(engine.range_violation);
}

TEST(AlgorithmComplexity, IntrosortDepthFallbackSortsRange)
{
  const int n = 100;
  int values[100];
  for (int i = 0; i < n; ++i) values[i] = (i * 37 + 11) % 101;
  cxx14::__introsort_loop(values, values + n, 0, plain_less());
  for (int i = 1; i < n; ++i) EXPECT_LE(values[i - 1], values[i]);
}

TEST(AlgorithmComplexity, IntroselectDepthFallbackHeapSelect)
{
  const int n = 100;
  const int nth = 37;
  int values[100];
  for (int i = 0; i < n; ++i) values[i] = (i * 53 + 7) % 97;
  int expected[100];
  for (int i = 0; i < n; ++i) expected[i] = values[i];
  cxx14::sort(expected, expected + n);

  cxx14::__introselect(values, values + nth, values + n, 0, plain_less());
  EXPECT_EQ(expected[nth], values[nth]);
  for (int i = 0; i < nth; ++i) EXPECT_LE(values[i], values[nth]);
  for (int i = nth + 1; i < n; ++i) EXPECT_GE(values[i], values[nth]);
}
