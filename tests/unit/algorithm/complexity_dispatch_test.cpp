// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：复杂度契约与迭代器类别分派（docs/test-contract/
// algorithm.md 第 102 行 + 各行的「复杂度」承诺）。
//
// 契约驱动：只断言契约写明的同阶上界（比较/谓词/写入/引擎调用次数），以及
// 随机访问迭代器要求下的正向可观察行为；拒绝形态（forward iterator 编译失败）
// 由 tests/negative/algorithm/neg_sort_forward_iterator.cpp 锁定。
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

} // namespace

// CONTRACT: algorithm:55
// CONTRACT: algorithm:56
// CONTRACT: algorithm:57
// CONTRACT: algorithm:59
// 排序族复杂度：比较次数与 n log n 同阶（历史 O(n²) 逃逸已锁定）。
TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)
{
  const int n = 1024;
  const int log_n = 10;   // log2(1024)

  // sort：随机 / 已排序 / 逆序三种输入。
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

  // stable_sort：O(n log n) 比较。
  operation_counters stable_counters;
  counting_less stable_less(&stable_counters);
  cxx14::vector<int> stable_input = pseudo_random_vector(n, 20240102u);
  cxx14::stable_sort(stable_input.begin(), stable_input.end(), stable_less);
  EXPECT_LE(stable_counters.comparisons, 6 * n * log_n);

  // partial_sort：O(n log k)。
  operation_counters partial_counters;
  counting_less partial_less(&partial_counters);
  cxx14::vector<int> partial_input = pseudo_random_vector(n, 20240103u);
  cxx14::partial_sort(partial_input.begin(), partial_input.begin() + 32,
                      partial_input.end(), partial_less);
  EXPECT_LE(partial_counters.comparisons, 6 * n * log_n);
}

// CONTRACT: algorithm:59
// nth_element 平均 O(n)：n=2048 的比较次数显著低于完整排序。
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

// CONTRACT: algorithm:83
// minmax_element 的 3n/2 比较上界（n=1000）。
TEST(AlgorithmComplexity, MinMaxElementThreeHalvesBound)
{
  const int n = 1000;
  operation_counters counters;
  counting_less less(&counters);
  cxx14::vector<int> input = pseudo_random_vector(n, 20240203u);
  cxx14::minmax_element(input.begin(), input.end(), less);
  EXPECT_LE(counters.comparisons, (3 * (n - 1) + 1) / 2);
}

// CONTRACT: algorithm:50
// CONTRACT: algorithm:51
// 划分族：O(n) 谓词调用。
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

// CONTRACT: algorithm:66
// CONTRACT: algorithm:68
// CONTRACT: algorithm:69
// CONTRACT: algorithm:70
// CONTRACT: algorithm:71
// CONTRACT: algorithm:72
// 归并/集合族：O(n+m) 比较。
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

// CONTRACT: algorithm:101
// CONTRACT: algorithm:44
// 交换/旋转：O(n) 交换（以计次元素的写入次数上界观察）。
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

// CONTRACT: algorithm:34
// CONTRACT: algorithm:48
// 修改序列族：O(n) 谓词/移动。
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

  // unique 的相邻比较次数 ≤ n-1（默认 ==；这里用排序后的小区间观察移动）。
  int sorted_values[] = { 1, 1, 2, 2, 2, 3 };
  cxx14::vector<tracked_int> unique_target = tracked_vector(sorted_values, 6,
                                                            &counters);
  EXPECT_EQ(unique_target.begin() + 3,
            cxx14::unique(unique_target.begin(), unique_target.end()));
}

// CONTRACT: algorithm:21
// CONTRACT: algorithm:28
// 复制/变换：O(n) 写入/调用。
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

// CONTRACT: algorithm:102
// 排序族随机访问约束（正向可观察形态）：sort/partial_sort/nth_element 在
// 随机访问区间（raw pointer / cxx14::vector）上正确工作；forward 迭代器被拒绝
// 的编译期证据在 tests/negative/algorithm/neg_sort_forward_iterator.cpp。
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

  // 双向迭代器不能用于 sort（正向用例只覆盖随机访问；负向由 negative 用例锁）。
  cxx14::list<int> listed = make_list(array, array + 6);
  cxx14::list<int> sorted_list;
  for (cxx14::list<int>::const_iterator it = listed.begin();
       it != listed.end(); ++it)
    sorted_list.push_back(*it);
  sorted_list.sort();
  EXPECT_EQ(1, sorted_list.front());
}

// CONTRACT: algorithm:46
// shuffle 的 O(n) 引擎调用（B 类边界：接口是 gen(n) -> [0,n)）。
TEST(AlgorithmComplexity, ShuffleEngineCallsLinear)
{
  const int n = 256;
  cxx14::vector<int> input = pseudo_random_vector(n, 20240209u);
  counting_engine engine(20240209u);
  cxx14::shuffle(input.begin(), input.end(), engine);
  EXPECT_EQ(n - 1, engine.calls);
  EXPECT_FALSE(engine.range_violation);
}

// CONTRACT: algorithm:55
// 排序的最坏 O(n log n) 保证依赖「introsort 深度耗尽 → 堆排序兜底」路径。
// 该兜底只在对抗性分区递归深度超过 2*log2(n) 时触发；这里按契约文档（§4）的
// 做法，用与 sort 相同的公开头内部入口 __introsort_loop(depth_limit=0) 确定性地
// 走到兜底体，再断言其可观察结果（区间有序）。
TEST(AlgorithmComplexity, IntrosortDepthFallbackSortsRange)
{
  const int n = 100;
  int values[100];
  for (int i = 0; i < n; ++i) values[i] = (i * 37 + 11) % 101;
  cxx14::__introsort_loop(values, values + n, 0, plain_less());
  // depth_limit==0 时 __introsort_loop 对整个区间调用 __partial_sort（整段排序）。
  for (int i = 1; i < n; ++i) EXPECT_LE(values[i - 1], values[i]);
}

// CONTRACT: algorithm:59
// nth_element 的最坏 O(n log n) 保证依赖「introselect 深度耗尽 → 堆选择兜底」。
// 同样以内部入口 depth_limit=0 确定性覆盖兜底体，断言第 k 小与划分不变量。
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
