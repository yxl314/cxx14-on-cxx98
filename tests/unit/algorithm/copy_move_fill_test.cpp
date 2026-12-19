// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：复制 / 移动 / 填充 / 变换 / 交换（docs/test-contract/
// algorithm.md 第 21–33 行 + 第 101 行）。
//
// 契约驱动：断言返回值、目标区间内容、生成器/谓词调用次数与异常透传；
// move/move_backward 的 B 类边界（C++98 用 tag<T> 载体移动类元素）单独锁定。
#include <gtest/gtest.h>

#include <algorithm>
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

} // namespace

// CONTRACT: algorithm:21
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
                                      source.begin()));  // 空区间

  // 输入迭代器源 + 输出迭代器目标。
  std::istringstream stream("5 6 7");
  cxx14::vector<int> from_stream;
  cxx14::copy(cxx14::istream_iterator<int>(stream),
              cxx14::istream_iterator<int>(),
              cxx14::back_inserter(from_stream));
  EXPECT_EQ(3u, from_stream.size());
  EXPECT_EQ(5, from_stream[0]);
  EXPECT_EQ(7, from_stream[2]);
}

// CONTRACT: algorithm:22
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

// CONTRACT: algorithm:23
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

  // 空区间：一个都不复制，返回原 target。
  EXPECT_EQ(target, cxx14::copy_if(sequence.begin(), sequence.begin(), target,
                                   is_even()));

  cxx14::vector<int> sink;
  cxx14::copy_if(sequence.begin(), sequence.end(), cxx14::back_inserter(sink),
                 is_even());
  EXPECT_EQ(3u, sink.size());
}

// CONTRACT: algorithm:24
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

  // 随机访问快速路径（vector 迭代器）与输入迭代器路径都必须正确。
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

// CONTRACT: algorithm:25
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
  // 移动后源对象「有效但内容未指定」：只断言载体确实搬走（非原值）。
  EXPECT_NE(10, from[0].value());
  EXPECT_NE(12, from[2].value());

  // 平凡类型：move 退化为拷贝（值不变）。
  int plain_source[] = { 1, 2, 3 };
  int plain_target[3] = { 0, 0, 0 };
  EXPECT_EQ(plain_target + 3, cxx14::move(plain_source, plain_source + 3,
                                           plain_target));
  EXPECT_EQ(1, plain_source[0]);
  EXPECT_EQ(3, plain_target[2]);
}

// CONTRACT: algorithm:26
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
  EXPECT_NE(1, values[0].value());   // 源位置已被搬空
}

// CONTRACT: algorithm:27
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

  // 自交换：内容不变。
  EXPECT_EQ(lhs.begin() + 3, cxx14::swap_ranges(lhs.begin(), lhs.end(),
                                                 lhs.begin()));
  EXPECT_EQ(7, lhs[0]);
  EXPECT_EQ(9, lhs[2]);

  // 空区间不交换。
  EXPECT_EQ(rhs.begin(), cxx14::swap_ranges(rhs.begin(), rhs.begin(),
                                            rhs.begin()));
}

// CONTRACT: algorithm:28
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
                                     target, square()));   // 空区间
}

// CONTRACT: algorithm:29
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

// CONTRACT: algorithm:30
TEST(AlgorithmCopyMoveFill, FillAssignsEveryElement)
{
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  cxx14::fill(sequence.begin(), sequence.end(), 42);
  EXPECT_EQ(42, sequence[0]);
  EXPECT_EQ(42, sequence[2]);

  cxx14::fill(sequence.begin(), sequence.begin(), 7);   // 空区间
  EXPECT_EQ(42, sequence[0]);

  cxx14::fill(sequence.begin(), sequence.begin() + 1, 9);
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(42, sequence[1]);
}

// CONTRACT: algorithm:31
TEST(AlgorithmCopyMoveFill, FillNReturnsEnd)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(sequence.begin(), cxx14::fill_n(sequence.begin(), 0, 5));
  EXPECT_EQ(1, sequence[0]);                            // n=0 不写

  EXPECT_EQ(sequence.begin() + 1, cxx14::fill_n(sequence.begin(), 1, 5));
  EXPECT_EQ(5, sequence[0]);

  EXPECT_EQ(sequence.begin() + 4, cxx14::fill_n(sequence.begin(), 4, 8));
  EXPECT_EQ(8, sequence[3]);
}

// CONTRACT: algorithm:32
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
  EXPECT_EQ(3, calls);                                  // 空区间不再调用
}

// CONTRACT: algorithm:33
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

// CONTRACT: algorithm:101
TEST(AlgorithmCopyMoveFill, IterSwapAndSwapUsePublicProtocol)
{
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  cxx14::iter_swap(sequence.begin(), sequence.begin() + 2);
  EXPECT_EQ(3, sequence[0]);
  EXPECT_EQ(1, sequence[2]);

  // 标量/指针：iter_swap 走公开契约的 std::swap 回退（本库泛型 swap 只覆盖类类型）。
  int lhs = 4;
  int rhs = 5;
  cxx14::iter_swap(&lhs, &rhs);
  EXPECT_EQ(5, lhs);
  EXPECT_EQ(4, rhs);

  // 类类型 swap 走 tag 移动载体：move-only 元素可交换。
  move_only first(7);
  move_only second(8);
  (cxx14::swap)(first, second);
  EXPECT_EQ(8, first.value());
  EXPECT_EQ(7, second.value());

  // swap 的异常透传（拷贝构造抛出的异常不被吞掉）。
  int budget = 0;
  throwing_copy copy_lhs(1, &budget);
  throwing_copy copy_rhs(2, &budget);
  EXPECT_THROW((cxx14::swap)(copy_lhs, copy_rhs), copy_failure);

  // tracked_int 的 iter_swap 可观察写入次数（公开 iter_swap 语义）。
  algorithm_test_support::operation_counters counters;
  tracked_int tracked_lhs(1, &counters);
  tracked_int tracked_rhs(2, &counters);
  cxx14::iter_swap(&tracked_lhs, &tracked_rhs);
  EXPECT_EQ(2, tracked_lhs.value());
  EXPECT_EQ(1, tracked_rhs.value());
}
