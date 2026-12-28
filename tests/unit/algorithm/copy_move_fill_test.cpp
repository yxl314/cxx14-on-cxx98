// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <sstream>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::copy_failure;
using algorithm_test_support::is_even;
using algorithm_test_support::move_only;
using algorithm_test_support::throwing_copy;
using algorithm_test_support::tracked_int;

struct counter_generator
{
  int* calls;
  int next;
  explicit counter_generator(int* counter) : calls(counter), next(0) { }
  int operator()() { ++(*calls); return ++next; }
};

struct square
{
  int operator()(int value) const { return value * value; }
};

struct add
{
  int operator()(int lhs, int rhs) const { return lhs + rhs; }
};

}

TEST(AlgorithmCopyMoveFill, CopyReturnsEndAndCopiesElements)
{
  int source_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> source(source_values, source_values + 4);
  int target_values[4] = { 0, 0, 0, 0 };

  int* target_end = cxx14::copy(source.begin(), source.end(), target_values);
  EXPECT_EQ(4, static_cast<int>(target_end - target_values));
  EXPECT_EQ(1, target_values[0]);
  EXPECT_EQ(4, target_values[3]);

  EXPECT_EQ(source.end(), cxx14::copy(source.begin(), source.end(),
                                      source.begin()));

  std::istringstream stream("5 6 7");
  cxx14::vector<int> from_stream;
  cxx14::copy(cxx14::istream_iterator<int>(stream),
              cxx14::istream_iterator<int>(),
              cxx14::back_inserter(from_stream));
  EXPECT_EQ(3u, from_stream.size());
  EXPECT_EQ(5, from_stream[0]);
  EXPECT_EQ(7, from_stream[2]);
}

TEST(AlgorithmCopyMoveFill, CopyBackwardSupportsOverlap)
{
  int values[] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::vector<int>::iterator result =
      cxx14::copy_backward(sequence.begin(), sequence.begin() + 3,
                           sequence.begin() + 5);
  EXPECT_EQ(sequence.begin() + 2, result);
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(1, sequence[2]);
  EXPECT_EQ(2, sequence[3]);
  EXPECT_EQ(3, sequence[4]);
  EXPECT_EQ(sequence.begin(), cxx14::copy_backward(sequence.begin(),
                                                   sequence.end(),
                                                   sequence.end()));
}

TEST(AlgorithmCopyMoveFill, CopyIfReturnsNewTail)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  int target[6] = { 0, 0, 0, 0, 0, 0 };
  int* tail = cxx14::copy_if(sequence.begin(), sequence.end(), target,
                             is_even());
  EXPECT_EQ(3, static_cast<int>(tail - target));
  EXPECT_EQ(2, target[0]);
  EXPECT_EQ(4, target[1]);
  EXPECT_EQ(6, target[2]);

  EXPECT_EQ(target, cxx14::copy_if(sequence.begin(), sequence.begin(), target,
                                   is_even()));

  cxx14::vector<int> sink;
  cxx14::copy_if(sequence.begin(), sequence.end(), cxx14::back_inserter(sink),
                 is_even());
  EXPECT_EQ(3u, sink.size());
}

TEST(AlgorithmCopyMoveFill, CopyNBoundariesAndIteratorCategories)
{
  int values[] = { 7, 8, 9, 10 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(target, cxx14::copy_n(sequence.begin(), 0, target));
  EXPECT_EQ(target + 1, cxx14::copy_n(sequence.begin(), 1, target));
  EXPECT_EQ(7, target[0]);
  EXPECT_EQ(target + 4, cxx14::copy_n(sequence.begin(), 4, target));
  EXPECT_EQ(10, target[3]);

  cxx14::vector<int> from_vector;
  cxx14::copy_n(sequence.begin(), 4, cxx14::back_inserter(from_vector));
  EXPECT_EQ(4u, from_vector.size());

  std::istringstream stream("11 12 13");
  cxx14::vector<int> from_stream;
  cxx14::copy_n(cxx14::istream_iterator<int>(stream), 3,
                cxx14::back_inserter(from_stream));
  EXPECT_EQ(3u, from_stream.size());
  EXPECT_EQ(13, from_stream[2]);
}

TEST(AlgorithmCopyMoveFill, MoveUsesTagCarrierForClassElements)
{
  move_only from[3];
  for (int i = 0; i < 3; ++i)
    {
      move_only value(i + 10);
      from[i] = cxx14::move(value);
    }

  move_only to[3];
  move_only* dest_end = cxx14::move(from, from + 3, to);
  EXPECT_EQ(to + 3, dest_end);
  EXPECT_EQ(10, to[0].value());
  EXPECT_EQ(11, to[1].value());
  EXPECT_EQ(12, to[2].value());
  EXPECT_NE(10, from[0].value());
  EXPECT_NE(12, from[2].value());

  int plain_source[] = { 1, 2, 3 };
  int plain_target[3] = { 0, 0, 0 };
  EXPECT_EQ(plain_target + 3, cxx14::move(plain_source, plain_source + 3,
                                           plain_target));
  EXPECT_EQ(1, plain_source[0]);
  EXPECT_EQ(3, plain_target[2]);
}

TEST(AlgorithmCopyMoveFill, MoveBackwardMovesOverlappingTail)
{
  move_only values[5];
  for (int i = 0; i < 5; ++i)
    {
      move_only value(i + 1);
      values[i] = cxx14::move(value);
    }

  move_only* result = cxx14::move_backward(values, values + 3, values + 5);
  EXPECT_EQ(values + 2, result);
  EXPECT_EQ(1, values[2].value());
  EXPECT_EQ(2, values[3].value());
  EXPECT_EQ(3, values[4].value());
  EXPECT_NE(1, values[0].value());
}

TEST(AlgorithmCopyMoveFill, SwapRangesReturnsSecondEnd)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 7, 8, 9 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);

  EXPECT_EQ(rhs.begin() + 3, cxx14::swap_ranges(lhs.begin(), lhs.end(),
                                                rhs.begin()));
  EXPECT_EQ(7, lhs[0]);
  EXPECT_EQ(1, rhs[0]);
  EXPECT_EQ(9, lhs[2]);
  EXPECT_EQ(3, rhs[2]);

  EXPECT_EQ(lhs.begin() + 3, cxx14::swap_ranges(lhs.begin(), lhs.end(),
                                                 lhs.begin()));
  EXPECT_EQ(7, lhs[0]);
  EXPECT_EQ(9, lhs[2]);

  EXPECT_EQ(rhs.begin(), cxx14::swap_ranges(rhs.begin(), rhs.begin(),
                                            rhs.begin()));
}

TEST(AlgorithmCopyMoveFill, TransformUnary)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);
  int target[4] = { 0, 0, 0, 0 };

  EXPECT_EQ(target + 4, cxx14::transform(sequence.begin(), sequence.end(),
                                         target, square()));
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(16, target[3]);
  EXPECT_EQ(target, cxx14::transform(sequence.begin(), sequence.begin(),
                                     target, square()));
}

TEST(AlgorithmCopyMoveFill, TransformBinary)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 10, 20, 30 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);
  int target[3] = { 0, 0, 0 };

  EXPECT_EQ(target + 3, cxx14::transform(lhs.begin(), lhs.end(), rhs.begin(),
                                         target, add()));
  EXPECT_EQ(11, target[0]);
  EXPECT_EQ(22, target[1]);
  EXPECT_EQ(33, target[2]);
  EXPECT_EQ(target, cxx14::transform(lhs.begin(), lhs.begin(), rhs.begin(),
                                     target, add()));
}

TEST(AlgorithmCopyMoveFill, FillAssignsEveryElement)
{
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  cxx14::fill(sequence.begin(), sequence.end(), 42);
  EXPECT_EQ(42, sequence[0]);
  EXPECT_EQ(42, sequence[2]);

  cxx14::fill(sequence.begin(), sequence.begin(), 7);
  EXPECT_EQ(42, sequence[0]);

  cxx14::fill(sequence.begin(), sequence.begin() + 1, 9);
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(42, sequence[1]);
}

TEST(AlgorithmCopyMoveFill, FillNReturnsEnd)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(sequence.begin(), cxx14::fill_n(sequence.begin(), 0, 5));
  EXPECT_EQ(1, sequence[0]);

  EXPECT_EQ(sequence.begin() + 1, cxx14::fill_n(sequence.begin(), 1, 5));
  EXPECT_EQ(5, sequence[0]);

  EXPECT_EQ(sequence.begin() + 4, cxx14::fill_n(sequence.begin(), 4, 8));
  EXPECT_EQ(8, sequence[3]);
}

TEST(AlgorithmCopyMoveFill, GenerateFillsOnEveryCall)
{
  int target[3] = { 0, 0, 0 };
  int calls = 0;
  counter_generator generator(&calls);

  cxx14::generate(target, target + 3, generator);
  EXPECT_EQ(3, calls);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(2, target[1]);
  EXPECT_EQ(3, target[2]);

  cxx14::generate(target, target, generator);
  EXPECT_EQ(3, calls);
}

TEST(AlgorithmCopyMoveFill, GenerateNReturnsEndAndCallsN)
{
  int target[3] = { 0, 0, 0 };
  int calls = 0;
  counter_generator generator(&calls);

  EXPECT_EQ(target, cxx14::generate_n(target, 0, generator));
  EXPECT_EQ(0, calls);
  EXPECT_EQ(target + 2, cxx14::generate_n(target, 2, generator));
  EXPECT_EQ(2, calls);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(2, target[1]);
  EXPECT_EQ(0, target[2]);
}

TEST(AlgorithmCopyMoveFill, IterSwapAndSwapUsePublicProtocol)
{
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  cxx14::iter_swap(sequence.begin(), sequence.begin() + 2);
  EXPECT_EQ(3, sequence[0]);
  EXPECT_EQ(1, sequence[2]);

  int lhs = 4;
  int rhs = 5;
  cxx14::iter_swap(&lhs, &rhs);
  EXPECT_EQ(5, lhs);
  EXPECT_EQ(4, rhs);

  move_only first(7);
  move_only second(8);
  (cxx14::swap)(first, second);
  EXPECT_EQ(8, first.value());
  EXPECT_EQ(7, second.value());

  int budget = 0;
  throwing_copy copy_lhs(1, &budget);
  throwing_copy copy_rhs(2, &budget);
  EXPECT_THROW((cxx14::swap)(copy_lhs, copy_rhs), copy_failure);

  algorithm_test_support::operation_counters counters;
  tracked_int tracked_lhs(1, &counters);
  tracked_int tracked_rhs(2, &counters);
  cxx14::iter_swap(&tracked_lhs, &tracked_rhs);
  EXPECT_EQ(2, tracked_lhs.value());
  EXPECT_EQ(1, tracked_rhs.value());
}
