// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：修改序列算法（docs/test-contract/algorithm.md 第 34–46 行）。
//
// 契约驱动：断言返回的新尾/交换结果、稳定性（等价元素相对顺序）、迭代器类别
// 分派的可观察结果、shuffle 的确定性引擎契约（B 类边界）。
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

// 恒返回 0 的引擎：验证 shuffle 对 `gen(n) -> [0,n)` 契约的确定性行为。
struct zero_engine
{
  unsigned long operator()(unsigned long) { return 0; }
};

struct move_only_even
{
  bool operator()(const move_only& value) const
  { return value.value() % 2 == 0; }
};

} // namespace

// CONTRACT: algorithm:34
TEST(AlgorithmModify, RemoveStableCompaction)
{
  int values[] = { 1, 2, 1, 3, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::vector<int>::iterator tail = cxx14::remove(sequence.begin(),
                                                    sequence.end(), 1);
  EXPECT_EQ(sequence.begin() + 2, tail);
  EXPECT_EQ(2, sequence[0]);
  EXPECT_EQ(3, sequence[1]);

  // 全不等：原样，返回 last。
  int none_values[] = { 2, 3, 4 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.end(), cxx14::remove(none.begin(), none.end(), 1));
  EXPECT_EQ(2, none[0]);

  // 全等：返回 first。
  int all_values[] = { 5, 5, 5 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.begin(), cxx14::remove(all.begin(), all.end(), 5));

  EXPECT_EQ(sequence.begin(), cxx14::remove(sequence.begin(), sequence.begin(),
                                            3));

  // move-only 元素：stable 物理压缩（tag 移动赋值）。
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

// CONTRACT: algorithm:35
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

  // 全真 / 全假。
  int all_values[] = { 2, 4, 6 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.begin(), cxx14::remove_if(all.begin(), all.end(), is_even()));
  int none_values[] = { 1, 3, 5 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.end(), cxx14::remove_if(none.begin(), none.end(), is_even()));

  // 稳定性：等价（同一个删除条件）不改变保留元素的相对顺序。
  int repeated_values[] = { 2, 1, 4, 3, 6, 5 };
  cxx14::vector<int> repeated(repeated_values, repeated_values + 6);
  cxx14::remove_if(repeated.begin(), repeated.end(), is_even());
  EXPECT_EQ(1, repeated[0]);
  EXPECT_EQ(3, repeated[1]);
  EXPECT_EQ(5, repeated[2]);

  // move-only 元素 + 谓词。用 cxx14::vector 持有 tag 移动元素：元素在堆上，
  // 旧 GCC（4.4.7 -O2 -m32）不会把 remove_if 的写入误判为局部数组越界
  //（-Warray-bounds 假阳性，见 support_algorithm_fixtures.hpp 的 move_only）。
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

// CONTRACT: algorithm:36
TEST(AlgorithmModify, RemoveCopyKeepsNonMatchingValues)
{
  int values[] = { 1, 2, 1, 3, 1 };
  cxx14::vector<int> sequence(values, values + 5);

  int target[5] = { 0, 0, 0, 0, 0 };
  int* tail = cxx14::remove_copy(sequence.begin(), sequence.end(), target, 1);
  EXPECT_EQ(target + 2, tail);
  EXPECT_EQ(2, target[0]);
  EXPECT_EQ(3, target[1]);

  // 全等：不复制任何元素。
  int all_values[] = { 7, 7 };
  cxx14::vector<int> all(all_values, all_values + 2);
  EXPECT_EQ(target, cxx14::remove_copy(all.begin(), all.end(), target, 7));
  EXPECT_EQ(target, cxx14::remove_copy(sequence.begin(), sequence.begin(),
                                       target, 1));
}

// CONTRACT: algorithm:37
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

// CONTRACT: algorithm:38
TEST(AlgorithmModify, ReplaceEqualValue)
{
  int values[] = { 1, 2, 1, 3 };
  cxx14::vector<int> sequence(values, values + 4);

  cxx14::replace(sequence.begin(), sequence.end(), 1, 9);
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(2, sequence[1]);
  EXPECT_EQ(9, sequence[2]);
  EXPECT_EQ(3, sequence[3]);

  // 无匹配：内容不变。
  cxx14::replace(sequence.begin(), sequence.end(), 42, 7);
  EXPECT_EQ(9, sequence[0]);

  // 全匹配。
  cxx14::replace(sequence.begin(), sequence.end(), 9, 5);
  EXPECT_EQ(5, sequence[0]);
  EXPECT_EQ(5, sequence[2]);
}

// CONTRACT: algorithm:39
TEST(AlgorithmModify, ReplaceIfPredicate)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  cxx14::replace_if(sequence.begin(), sequence.end(), is_even(), 0);
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(0, sequence[1]);
  EXPECT_EQ(3, sequence[2]);
  EXPECT_EQ(0, sequence[3]);

  // 全真 / 空区间。
  cxx14::replace_if(sequence.begin(), sequence.end(),
                    algorithm_test_support::is_positive(), 8);
  EXPECT_EQ(8, sequence[0]);
  cxx14::replace_if(sequence.begin(), sequence.begin(),
                    algorithm_test_support::is_positive(), 1);
  EXPECT_EQ(8, sequence[0]);
}

// CONTRACT: algorithm:40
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

  // 空区间：返回 result。
  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::replace_copy(sequence.begin(), sequence.begin(),
                                           untouched, 1, 9));
  EXPECT_EQ(0, untouched[0]);
}

// CONTRACT: algorithm:41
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

// CONTRACT: algorithm:42
TEST(AlgorithmModify, ReverseBoundariesAndIteratorCategories)
{
  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::reverse(sequence.begin(), sequence.end());
  EXPECT_EQ(5, sequence[0]);
  EXPECT_EQ(1, sequence[4]);

  cxx14::reverse(sequence.begin(), sequence.begin());       // 空区间
  cxx14::reverse(sequence.begin(), sequence.begin() + 1);   // 单元素
  EXPECT_EQ(5, sequence[0]);

  int even_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> even(even_values, even_values + 4);
  cxx14::reverse(even.begin(), even.end());
  EXPECT_EQ(4, even[0]);
  EXPECT_EQ(1, even[3]);

  // 双向迭代器分派（list）。
  cxx14::list<int> listed = make_list(values, values + 5);
  cxx14::reverse(listed.begin(), listed.end());
  EXPECT_EQ(5, listed.front());
  EXPECT_EQ(1, listed.back());

  // 交换异常透传（不吞异常）：构造后把预算清零，reverse 的首次拷贝即抛。
  int budget = 4;
  throwing_copy thrown[2] = { throwing_copy(1, &budget),
                              throwing_copy(2, &budget) };
  budget = 0;
  EXPECT_THROW(cxx14::reverse(thrown, thrown + 2), copy_failure);
}

// CONTRACT: algorithm:43
TEST(AlgorithmModify, ReverseCopy)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::reverse_copy(sequence.begin(), sequence.end(), target);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(4, target[0]);
  EXPECT_EQ(1, target[3]);

  // 空区间：返回 result。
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

// CONTRACT: algorithm:44
TEST(AlgorithmModify, RotateAllSplitsAndIteratorCategories)
{
  // n=1..6 全 k：返回 first+(n-k)，区间内容循环左移 k 位。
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

  // 双向迭代器分派（list）。
  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::list<int> listed = make_list(values, values + 5);
  cxx14::list<int>::iterator list_middle = listed.begin();
  ++list_middle;
  ++list_middle;                                   // middle 指向 3
  cxx14::list<int>::iterator list_result = cxx14::rotate(
      listed.begin(), list_middle, listed.end());
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(listed.begin(), list_result)));
  EXPECT_EQ(1, *list_result);
  EXPECT_EQ(3, listed.front());
  EXPECT_EQ(2, listed.back());

  // 正向迭代器分派（forward_list）。
  cxx14::forward_list<int> forwarded = make_forward_list(values, values + 5);
  cxx14::forward_list<int>::iterator forward_middle = forwarded.begin();
  ++forward_middle;
  cxx14::rotate(forwarded.begin(), forward_middle, forwarded.end());
  cxx14::forward_list<int>::const_iterator it = forwarded.begin();
  EXPECT_EQ(2, *it);
  ++it;
  EXPECT_EQ(3, *it);

  // 端点：middle==first 返回 last；middle==last 返回 first。
  cxx14::vector<int> endpoints = algorithm_test_support::iota_vector(4, 1);
  EXPECT_EQ(endpoints.end(), cxx14::rotate(endpoints.begin(), endpoints.begin(),
                                           endpoints.end()));
  EXPECT_EQ(1, endpoints[0]);                     // 旋转 0 位内容不变
  EXPECT_EQ(endpoints.begin(), cxx14::rotate(endpoints.begin(), endpoints.end(),
                                             endpoints.end()));
}

// CONTRACT: algorithm:45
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

  // 端点 middle==first / middle==last。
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

// CONTRACT: algorithm:46
TEST(AlgorithmModify, ShuffleEngineContractAndDeterminism)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> first(values, values + 6);
  cxx14::vector<int> second(values, values + 6);

  counting_engine first_engine(12345u);
  counting_engine second_engine(12345u);
  cxx14::shuffle(first.begin(), first.end(), first_engine);
  cxx14::shuffle(second.begin(), second.end(), second_engine);

  // 确定性引擎 → 可复现的同一置换。
  EXPECT_EQ(first, second);
  // 每元素都用引擎：n-1 次调用，参数 n 依次为 2..n。
  EXPECT_EQ(5, first_engine.calls);
  EXPECT_EQ(2u, first_engine.smallest_n);
  EXPECT_EQ(6u, first_engine.largest_n);
  EXPECT_FALSE(first_engine.range_violation);

  // 结果仍是原多重集的一个排列。
  cxx14::vector<int> sorted = first;
  cxx14::sort(sorted.begin(), sorted.end());
  EXPECT_EQ(1, sorted[0]);
  EXPECT_EQ(6, sorted[5]);

  // 空区间 / 单元素不调用引擎。
  int none[1] = { 0 };
  counting_engine empty_engine(7u);
  cxx14::shuffle(none, none, empty_engine);
  EXPECT_EQ(0, empty_engine.calls);
  cxx14::shuffle(none, none + 1, empty_engine);
  EXPECT_EQ(0, empty_engine.calls);

  // B 类边界：引擎接口是 gen(n) 返回 [0,n)；恒 0 引擎给出确定的置换。
  int zero_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> zero(zero_values, zero_values + 4);
  zero_engine engine;
  cxx14::shuffle(zero.begin(), zero.end(), engine);
  EXPECT_EQ(4, zero[0]);
  EXPECT_EQ(1, zero[1]);
  EXPECT_EQ(2, zero[2]);
  EXPECT_EQ(3, zero[3]);
}
