// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列半区：容器适配器 stack / queue / priority_queue 单元测试。
//
// 契约来源：docs/test-contract/container-associative.md §1.3（行 27–30；适配器
// 并入本任务序列半区）。A 类（B：tag 载体 / 0~8 元 emplace / 比较器口径）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/container/seq_support_types.hpp"

namespace
{
struct GreaterInt
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct MultiLess
{
  bool operator()(const seq_support::Multi& lhs,
                  const seq_support::Multi& rhs) const
  {
    return lhs.v0 < rhs.v0;
  }
};
} // namespace

// CONTRACT: container-associative:27
// queue 基础面：类型别名、默认/底层容器构造、front/back、empty/size、push/emplace/
// pop、tag 移动构造与赋值。
TEST(SeqAdapters, QueueBasics)
{
  typedef cxx14::queue<int> IntQueue;
  EXPECT_TRUE((cxx14::is_same<IntQueue::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntQueue::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntQueue::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntQueue::container_type,
                              cxx14::deque<int> >::value));

  IntQueue empty;
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(static_cast<IntQueue::size_type>(0), empty.size());

  empty.push(1);
  empty.push(2);
  empty.push(3);
  EXPECT_FALSE(empty.empty());
  EXPECT_EQ(static_cast<IntQueue::size_type>(3), empty.size());
  EXPECT_EQ(1, empty.front()); // FIFO
  EXPECT_EQ(3, empty.back());

  empty.pop();
  EXPECT_EQ(2, empty.front());
  EXPECT_EQ(static_cast<IntQueue::size_type>(2), empty.size());

  // 底层容器可替换：list 也提供 front/back/push_back/pop_front。
  cxx14::list<int> storage;
  storage.push_back(7);
  storage.push_back(8);
  cxx14::queue<int, cxx14::list<int> > from_container(storage);
  EXPECT_EQ(static_cast<std::size_t>(2), from_container.size());
  EXPECT_EQ(7, from_container.front());
  EXPECT_EQ(8, from_container.back());

  // tag 移动构造 / 赋值：源被搬空（底层容器 tag 移动）。
  IntQueue source;
  source.push(4);
  source.push(5);
  IntQueue moved(cxx14::move(source));
  EXPECT_EQ(static_cast<IntQueue::size_type>(2), moved.size());
  EXPECT_EQ(4, moved.front());
  EXPECT_EQ(5, moved.back());
  EXPECT_TRUE(source.empty());

  IntQueue assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<IntQueue::size_type>(2), assigned.size());
  EXPECT_EQ(4, assigned.front());
  EXPECT_TRUE(moved.empty());

  // emplace 0~8 元。
  cxx14::queue<seq_support::Multi> emplace_queue;
  emplace_queue.emplace();
  emplace_queue.emplace(1);
  emplace_queue.emplace(1, 2);
  emplace_queue.emplace(1, 2, 3);
  emplace_queue.emplace(1, 2, 3, 4);
  emplace_queue.emplace(1, 2, 3, 4, 5);
  emplace_queue.emplace(1, 2, 3, 4, 5, 6);
  emplace_queue.emplace(1, 2, 3, 4, 5, 6, 7);
  emplace_queue.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), emplace_queue.size());
  EXPECT_EQ(8, emplace_queue.back().argc);
  EXPECT_EQ(0, emplace_queue.front().argc);
}

// CONTRACT: container-associative:27
// CONTRACT: container-associative:30
// queue 六个比较运算符（== != < <= > >=）：按底层序列字典序。
TEST(SeqAdapters, QueueComparisons)
{
  typedef cxx14::queue<int> IntQueue;
  IntQueue abc;
  abc.push(1);
  abc.push(2);
  abc.push(3);
  IntQueue abc_again(abc);
  IntQueue abd(abc);
  abd.pop();
  abd.push(4); // 1 2 4

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_FALSE(abd < abc);
  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(abc <= abd);
  EXPECT_TRUE(abd > abc);
  EXPECT_TRUE(abd >= abc);
  EXPECT_FALSE(abc >= abd);
}

// CONTRACT: container-associative:28
// stack 基础面：类型别名、默认/底层容器构造、top、empty/size、push/emplace/pop、
// tag 移动构造与赋值。
TEST(SeqAdapters, StackBasics)
{
  typedef cxx14::stack<int> IntStack;
  EXPECT_TRUE((cxx14::is_same<IntStack::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntStack::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntStack::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntStack::container_type,
                              cxx14::deque<int> >::value));

  IntStack empty;
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(static_cast<IntStack::size_type>(0), empty.size());

  empty.push(1);
  empty.push(2);
  empty.push(3);
  EXPECT_FALSE(empty.empty());
  EXPECT_EQ(static_cast<IntStack::size_type>(3), empty.size());
  EXPECT_EQ(3, empty.top()); // LIFO

  empty.pop();
  EXPECT_EQ(2, empty.top());
  EXPECT_EQ(static_cast<IntStack::size_type>(2), empty.size());

  // 底层容器可替换：vector / list 都提供 back/push_back/pop_back。
  cxx14::vector<int> storage;
  storage.push_back(7);
  storage.push_back(8);
  cxx14::stack<int, cxx14::vector<int> > from_vector(storage);
  EXPECT_EQ(static_cast<std::size_t>(2), from_vector.size());
  EXPECT_EQ(8, from_vector.top());

  // tag 移动构造 / 赋值。
  IntStack source;
  source.push(4);
  source.push(5);
  IntStack moved(cxx14::move(source));
  EXPECT_EQ(static_cast<IntStack::size_type>(2), moved.size());
  EXPECT_EQ(5, moved.top());
  EXPECT_TRUE(source.empty());

  IntStack assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<IntStack::size_type>(2), assigned.size());
  EXPECT_EQ(5, assigned.top());
  EXPECT_TRUE(moved.empty());

  // emplace 0~8 元。
  cxx14::stack<seq_support::Multi> emplace_stack;
  emplace_stack.emplace();
  emplace_stack.emplace(1);
  emplace_stack.emplace(1, 2);
  emplace_stack.emplace(1, 2, 3);
  emplace_stack.emplace(1, 2, 3, 4);
  emplace_stack.emplace(1, 2, 3, 4, 5);
  emplace_stack.emplace(1, 2, 3, 4, 5, 6);
  emplace_stack.emplace(1, 2, 3, 4, 5, 6, 7);
  emplace_stack.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), emplace_stack.size());
  EXPECT_EQ(8, emplace_stack.top().argc);
}

// CONTRACT: container-associative:28
// CONTRACT: container-associative:30
// stack 六个比较运算符：按底层序列字典序。
TEST(SeqAdapters, StackComparisons)
{
  typedef cxx14::stack<int> IntStack;
  IntStack abc;
  abc.push(1);
  abc.push(2);
  abc.push(3);
  IntStack abc_again(abc);
  IntStack abd(abc);
  abd.pop();
  abd.push(4);

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_TRUE(abc <= abd);
  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(abd > abc);
  EXPECT_TRUE(abd >= abc);
  EXPECT_FALSE(abc >= abd);
}

// CONTRACT: container-associative:29
// priority_queue：默认大顶堆、比较器/比较器+容器/区间构造、top/empty/size、
// push/emplace/pop、tag 移动构造与赋值。
TEST(SeqAdapters, PriorityQueueBasics)
{
  typedef cxx14::priority_queue<int> IntPriorityQueue;
  EXPECT_TRUE((cxx14::is_same<IntPriorityQueue::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntPriorityQueue::container_type,
                              cxx14::vector<int> >::value));
  // value_compare 是公开类型别名：默认比较器可用（B：具体类型属实现口径）。
  IntPriorityQueue::value_compare default_compare;
  EXPECT_TRUE(default_compare(1, 2));
  EXPECT_FALSE(default_compare(2, 1));

  IntPriorityQueue max_heap;
  EXPECT_TRUE(max_heap.empty());
  EXPECT_EQ(static_cast<IntPriorityQueue::size_type>(0), max_heap.size());

  max_heap.push(3);
  max_heap.push(1);
  max_heap.push(4);
  max_heap.push(2);
  EXPECT_EQ(static_cast<IntPriorityQueue::size_type>(4), max_heap.size());
  EXPECT_EQ(4, max_heap.top()); // 默认大顶堆

  IntPriorityQueue::size_type popped = 0;
  int previous = max_heap.top();
  while (!max_heap.empty())
    {
      EXPECT_TRUE(previous >= max_heap.top());
      previous = max_heap.top();
      max_heap.pop();
      ++popped;
    }
  EXPECT_EQ(static_cast<IntPriorityQueue::size_type>(4), popped);

  // 定制比较器：greater -> 小顶堆（Compare 是模板实参）。
  typedef cxx14::priority_queue<int, cxx14::vector<int>, GreaterInt> MinQueue;
  GreaterInt greater;
  MinQueue min_heap(greater);
  min_heap.push(3);
  min_heap.push(1);
  min_heap.push(4);
  min_heap.push(2);
  EXPECT_EQ(1, min_heap.top());
  min_heap.pop();
  EXPECT_EQ(2, min_heap.top());

  // 比较器 + 底层容器构造。
  cxx14::vector<int> storage;
  storage.push_back(5);
  storage.push_back(1);
  storage.push_back(9);
  MinQueue from_container(greater, storage);
  EXPECT_EQ(static_cast<std::size_t>(3), from_container.size());
  EXPECT_EQ(1, from_container.top());

  // 区间构造 / 区间 + 比较器。
  const int raw[] = {6, 2, 8, 4};
  IntPriorityQueue from_range(raw, raw + 4);
  EXPECT_EQ(8, from_range.top());
  MinQueue from_range_comp(raw, raw + 4, greater);
  EXPECT_EQ(2, from_range_comp.top());

  // tag 移动构造 / 赋值。
  IntPriorityQueue source;
  source.push(10);
  source.push(7);
  IntPriorityQueue moved(cxx14::move(source));
  EXPECT_EQ(static_cast<IntPriorityQueue::size_type>(2), moved.size());
  EXPECT_EQ(10, moved.top());
  EXPECT_TRUE(source.empty());

  IntPriorityQueue assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(10, assigned.top());
  EXPECT_TRUE(moved.empty());

  // emplace 0~8 元（按 v0 比较）。
  cxx14::priority_queue<seq_support::Multi, cxx14::vector<seq_support::Multi>,
                        MultiLess>
      multi_heap;
  multi_heap.emplace();
  multi_heap.emplace(1);
  multi_heap.emplace(2, 2);
  multi_heap.emplace(3, 3, 3);
  multi_heap.emplace(4, 4, 4, 4);
  multi_heap.emplace(5, 5, 5, 5, 5);
  multi_heap.emplace(6, 6, 6, 6, 6, 6);
  multi_heap.emplace(7, 7, 7, 7, 7, 7, 7);
  multi_heap.emplace(8, 8, 8, 8, 8, 8, 8, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), multi_heap.size());
  EXPECT_EQ(8, multi_heap.top().argc);
  EXPECT_EQ(8, multi_heap.top().v0);
}

// CONTRACT: container-associative:29
// priority_queue 的 swap（成员/非成员）与底层容器可替换（deque）。
TEST(SeqAdapters, PriorityQueueSwapAndContainerReplacement)
{
  typedef cxx14::priority_queue<int> IntPriorityQueue;
  IntPriorityQueue lhs;
  lhs.push(1);
  lhs.push(3);
  IntPriorityQueue rhs;
  rhs.push(9);

  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(9, lhs.top());
  EXPECT_EQ(static_cast<std::size_t>(2), rhs.size());
  EXPECT_EQ(3, rhs.top());

  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(2), lhs.size());
  EXPECT_EQ(3, lhs.top());
  EXPECT_EQ(static_cast<std::size_t>(1), rhs.size());

  // 底层容器替换：deque。
  cxx14::priority_queue<int, cxx14::deque<int> > deque_backed;
  deque_backed.push(2);
  deque_backed.push(5);
  deque_backed.push(1);
  EXPECT_EQ(5, deque_backed.top());
  EXPECT_EQ(static_cast<std::size_t>(3), deque_backed.size());

  // queue / stack 的 swap 也走成员与非成员两条入口。
  cxx14::queue<int> queue_lhs;
  queue_lhs.push(1);
  cxx14::queue<int> queue_rhs;
  queue_rhs.push(2);
  cxx14::swap(queue_lhs, queue_rhs);
  EXPECT_EQ(2, queue_lhs.front());
  EXPECT_EQ(1, queue_rhs.front());

  cxx14::stack<int> stack_lhs;
  stack_lhs.push(1);
  cxx14::stack<int> stack_rhs;
  stack_rhs.push(2);
  cxx14::swap(stack_lhs, stack_rhs);
  EXPECT_EQ(2, stack_lhs.top());
  EXPECT_EQ(1, stack_rhs.top());
}
