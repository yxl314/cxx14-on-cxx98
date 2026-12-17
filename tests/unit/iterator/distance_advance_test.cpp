// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：distance / advance / next / prev（契约驱动，从
// docs/test-contract/iterator.md 的 A/B 契约行出发）。
//
// 契约行：#9（distance）、#10（advance）、#11（next/prev）、#35（宿主 std 迭代器
//          tag 归一互操作）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp> 与宿主 C++98 标准库容器/流。
// 无平台/编译器分支：类别最优路径用“操作计次”动态断言；宿主互操作按契约行为断言。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{
const std::ptrdiff_t zero = 0;
}

// CONTRACT: iterator:9
TEST(DistanceAdvance, DistanceUsesOptimalPathPerCategory)
{
  const int data[6] = {0, 1, 2, 3, 4, 5};

  // input：逐次 ++（5 次），不走 --
  iterator_test_support::counters input_counter;
  const iterator_test_support::input_counting_iterator input_first(
    data, &input_counter);
  const iterator_test_support::input_counting_iterator input_last(
    data + 5, &input_counter);
  EXPECT_EQ(5, cxx14::distance(input_first, input_last));
  EXPECT_EQ(5, input_counter.increments);
  EXPECT_EQ(0, input_counter.decrements);

  // forward：派生自 input，同样走线性路径（5 次 ++）
  iterator_test_support::counters forward_counter;
  EXPECT_EQ(5, cxx14::distance(
    iterator_test_support::forward_counting_iterator(data, &forward_counter),
    iterator_test_support::forward_counting_iterator(data + 5, &forward_counter)));
  EXPECT_EQ(5, forward_counter.increments);

  // bidirectional：没有专用 distance 重载，派生到 input 线性路径（5 次 ++）
  iterator_test_support::counters bidi_counter;
  EXPECT_EQ(5, cxx14::distance(
    iterator_test_support::bidirectional_counting_iterator(data, &bidi_counter),
    iterator_test_support::bidirectional_counting_iterator(data + 5, &bidi_counter)));
  EXPECT_EQ(5, bidi_counter.increments);
  EXPECT_EQ(0, bidi_counter.decrements);

  // random_access：一次 operator-（O(1)），不做 ++
  iterator_test_support::counters random_counter;
  EXPECT_EQ(5, cxx14::distance(
    iterator_test_support::random_counting_iterator(data, &random_counter),
    iterator_test_support::random_counting_iterator(data + 5, &random_counter)));
  EXPECT_EQ(1, random_counter.subtractions);
  EXPECT_EQ(0, random_counter.increments);

  // 指针偏特化直接相减（random_access 路径）；n 允许为负。
  EXPECT_EQ(5, cxx14::distance(data, data + 5));
  EXPECT_EQ(-5, cxx14::distance(data + 5, data));
  EXPECT_EQ(0, cxx14::distance(data + 2, data + 2));
}

// CONTRACT: iterator:10
TEST(DistanceAdvance, AdvanceUsesOptimalPathPerCategory)
{
  const int data[6] = {0, 1, 2, 3, 4, 5};

  // input：4 次 ++（线性、无 --）
  iterator_test_support::counters input_counter;
  iterator_test_support::input_counting_iterator input_it(data, &input_counter);
  cxx14::advance(input_it, 4);
  EXPECT_EQ(data[4], *input_it);
  EXPECT_EQ(4, input_counter.increments);
  EXPECT_EQ(0, input_counter.decrements);

  // forward：派生到 input 路径
  iterator_test_support::counters forward_counter;
  iterator_test_support::forward_counting_iterator forward_it(
    data, &forward_counter);
  cxx14::advance(forward_it, 4);
  EXPECT_EQ(data[4], *forward_it);
  EXPECT_EQ(4, forward_counter.increments);

  // bidirectional 正向：3 次 ++、0 次 --
  iterator_test_support::counters bidi_counter;
  iterator_test_support::bidirectional_counting_iterator bidi_it(
    data, &bidi_counter);
  cxx14::advance(bidi_it, 3);
  EXPECT_EQ(data[3], *bidi_it);
  EXPECT_EQ(3, bidi_counter.increments);
  EXPECT_EQ(0, bidi_counter.decrements);

  // bidirectional 负向：3 次 --、0 次 ++
  iterator_test_support::counters bidi_back_counter;
  iterator_test_support::bidirectional_counting_iterator bidi_back(
    data + 5, &bidi_back_counter);
  cxx14::advance(bidi_back, -3);
  EXPECT_EQ(data[2], *bidi_back);
  EXPECT_EQ(3, bidi_back_counter.decrements);
  EXPECT_EQ(0, bidi_back_counter.increments);

  // bidirectional n=0：两个方向都不动（if 的 else 侧 + while 首次判定）
  iterator_test_support::counters bidi_zero_counter;
  iterator_test_support::bidirectional_counting_iterator bidi_zero(
    data + 2, &bidi_zero_counter);
  cxx14::advance(bidi_zero, zero);
  EXPECT_EQ(data[2], *bidi_zero);
  EXPECT_EQ(0, bidi_zero_counter.increments);
  EXPECT_EQ(0, bidi_zero_counter.decrements);

  // random_access：一次 operator+=（O(1)），不做 ++/--
  iterator_test_support::counters random_counter;
  iterator_test_support::random_counting_iterator random_it(
    data, &random_counter);
  cxx14::advance(random_it, 3);
  EXPECT_EQ(data[3], *random_it);
  EXPECT_EQ(1, random_counter.advances);
  EXPECT_EQ(0, random_counter.increments);

  // random_access 负向：同样一次 operator+=
  iterator_test_support::counters random_back_counter;
  iterator_test_support::random_counting_iterator random_back(
    data + 5, &random_back_counter);
  cxx14::advance(random_back, -2);
  EXPECT_EQ(data[3], *random_back);
  EXPECT_EQ(1, random_back_counter.advances);

  // 指针偏特化：直接应用 +=
  const int* pointer = data;
  cxx14::advance(pointer, 4);
  EXPECT_EQ(data[4], *pointer);
}

// CONTRACT: iterator:11
TEST(DistanceAdvance, NextPrevDefaultsAndExpressions)
{
  const int data[6] = {0, 1, 2, 3, 4, 5};

  // 默认 n=1，且不修改实参。
  const int* origin = data + 1;
  const int* next_one = cxx14::next(origin);
  const int* prev_one = cxx14::prev(origin);
  EXPECT_EQ(data + 2, next_one);
  EXPECT_EQ(data, prev_one);
  EXPECT_EQ(data + 1, origin);

  // 显式 n（正负均可）：返回新副本，内部走 advance。
  EXPECT_EQ(data + 4, cxx14::next(origin, 3));
  EXPECT_EQ(data, cxx14::prev(origin, 1));
  EXPECT_EQ(data + 5, cxx14::prev(origin, -4));
  EXPECT_EQ(data, cxx14::next(origin, -1));
  EXPECT_EQ(data + 1, cxx14::next(origin, zero));

  // 双向迭代器上同样可用。
  std::list<int> values;
  values.push_back(10);
  values.push_back(20);
  values.push_back(30);
  std::list<int>::iterator list_begin = values.begin();
  std::list<int>::iterator list_next = cxx14::next(list_begin);
  std::list<int>::iterator list_prev = cxx14::prev(values.end());
  EXPECT_EQ(20, *list_next);
  EXPECT_EQ(30, *list_prev);

  // 随机访问迭代器上负 n 等价于反方向前进。
  std::vector<int> numbers(5, 0);
  std::vector<int>::iterator middle = numbers.begin() + 2;
  EXPECT_EQ(numbers.begin() + 4, cxx14::next(middle, 2));
  EXPECT_EQ(numbers.begin(), cxx14::prev(middle, 2));
  EXPECT_EQ(numbers.begin() + 4, cxx14::prev(middle, -2));
}

// CONTRACT: iterator:35
TEST(DistanceAdvance, HostStdInputIteratorInterop)
{
  // 宿主随机访问容器：distance/advance 走 tag 归一后的 O(1) 路径。
  std::vector<int> numbers(6, 0);
  EXPECT_EQ(6, cxx14::distance(numbers.begin(), numbers.end()));
  std::vector<int>::iterator vector_it = numbers.begin();
  cxx14::advance(vector_it, 4);
  EXPECT_EQ(numbers.begin() + 4, vector_it);

  // 宿主双端队列（随机访问）：O(1) distance + tagged advance。
  std::deque<int> deque_values(4, 0);
  EXPECT_EQ(4, cxx14::distance(deque_values.begin(), deque_values.end()));
  std::deque<int>::iterator deque_it = deque_values.begin();
  cxx14::advance(deque_it, 3);
  EXPECT_TRUE(deque_values.begin() + 3 == deque_it);

  // 宿主双向容器：线性/双向路径。
  std::list<int> values;
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);
  values.push_back(4);
  EXPECT_EQ(4, cxx14::distance(values.begin(), values.end()));
  std::list<int>::iterator list_it = values.end();
  cxx14::advance(list_it, -2);
  EXPECT_EQ(3, *list_it);

  // 宿主 input 流迭代器：经 tag 归一可用（BUG-ITERATOR-001 修复面）。
  std::istringstream formatted("1 2 3 4");
  ::std::istream_iterator<int> stream_first(formatted);
  ::std::istream_iterator<int> stream_last;
  EXPECT_EQ(4, cxx14::distance(stream_first, stream_last));

  std::istringstream formatted_advance("7 8 9");
  ::std::istream_iterator<int> stream_it(formatted_advance);
  cxx14::advance(stream_it, 2);
  EXPECT_EQ(9, *stream_it);

  // 宿主 streambuf 迭代器（宿主 input tag）同样可进 cxx14::distance。
  std::istringstream raw("abcde");
  ::std::istreambuf_iterator<char> raw_first(raw);
  ::std::istreambuf_iterator<char> raw_last;
  EXPECT_EQ(5, cxx14::distance(raw_first, raw_last));

  // 自定义宿主 std tag 迭代器：input 与 forward（派生自 input）都归一可用。
  const int data[5] = {0, 1, 2, 3, 4};
  iterator_test_support::counters host_input_counter;
  EXPECT_EQ(5, cxx14::distance(
    iterator_test_support::host_input_counting_iterator(
      data, &host_input_counter),
    iterator_test_support::host_input_counting_iterator(
      data + 5, &host_input_counter)));
  EXPECT_EQ(5, host_input_counter.increments);

  iterator_test_support::counters host_forward_counter;
  iterator_test_support::host_forward_counting_iterator host_forward(
    data, &host_forward_counter);
  cxx14::advance(host_forward, 3);
  EXPECT_EQ(data[3], *host_forward);
  EXPECT_EQ(3, host_forward_counter.increments);

  iterator_test_support::counters host_forward_distance_counter;
  EXPECT_EQ(5, cxx14::distance(
    iterator_test_support::host_forward_counting_iterator(
      data, &host_forward_distance_counter),
    iterator_test_support::host_forward_counting_iterator(
      data + 5, &host_forward_distance_counter)));
  EXPECT_EQ(5, host_forward_distance_counter.increments);
}
