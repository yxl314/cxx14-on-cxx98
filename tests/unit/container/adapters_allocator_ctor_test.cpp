// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"

namespace
{

typedef seq_support::IdAlloc<int> Alloc;
typedef cxx14::deque<int, Alloc> AllocDeque;
typedef cxx14::vector<int, Alloc> AllocVector;
typedef cxx14::list<int, Alloc> AllocList;

struct NoAllocSequence
{
  typedef int value_type;
  typedef int& reference;
  typedef const int& const_reference;
  typedef std::size_t size_type;
};

bool allocated_on(int id)
{
  return seq_support::AllocStats::allocation_count()[id] > 0;
}

}

TEST(AdaptersAllocatorCtor, QueueAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();

  {
    cxx14::queue<int, AllocDeque> q((Alloc(2)));
    EXPECT_TRUE(q.empty());
    q.push(1);
    q.push(2);
    EXPECT_EQ(static_cast<std::size_t>(2), q.size());
    EXPECT_EQ(1, q.front());
    EXPECT_EQ(2, q.back());
    EXPECT_TRUE(allocated_on(2));
  }

  {
    AllocDeque storage((Alloc(3)));
    storage.push_back(7);
    storage.push_back(8);
    cxx14::queue<int, AllocDeque> copied(storage, Alloc(4));
    EXPECT_EQ(static_cast<std::size_t>(2), copied.size());
    EXPECT_EQ(7, copied.front());
    EXPECT_EQ(8, copied.back());
    EXPECT_EQ(static_cast<std::size_t>(2), storage.size());
    EXPECT_TRUE(allocated_on(4));
  }

  {
    cxx14::queue<int, AllocDeque> source((Alloc(5)));
    source.push(9);
    source.push(10);
    cxx14::queue<int, AllocDeque> copied(source, Alloc(6));
    EXPECT_EQ(static_cast<std::size_t>(2), copied.size());
    EXPECT_EQ(9, copied.front());
    EXPECT_EQ(10, copied.back());
    EXPECT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_TRUE(allocated_on(6));
  }

  {
    cxx14::queue<int, AllocList> q((Alloc(7)));
    q.push(3);
    EXPECT_EQ(3, q.front());
    EXPECT_TRUE(allocated_on(7));
  }

  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(AdaptersAllocatorCtor, StackAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();

  {
    cxx14::stack<int, AllocDeque> s((Alloc(2)));
    EXPECT_TRUE(s.empty());
    s.push(1);
    s.push(2);
    EXPECT_EQ(static_cast<std::size_t>(2), s.size());
    EXPECT_EQ(2, s.top());
    EXPECT_TRUE(allocated_on(2));
  }

  {
    AllocDeque storage((Alloc(3)));
    storage.push_back(7);
    cxx14::stack<int, AllocDeque> copied(storage, Alloc(4));
    EXPECT_EQ(static_cast<std::size_t>(1), copied.size());
    EXPECT_EQ(7, copied.top());
    EXPECT_EQ(static_cast<std::size_t>(1), storage.size());
    EXPECT_TRUE(allocated_on(4));
  }

  {
    cxx14::stack<int, AllocDeque> source((Alloc(5)));
    source.push(9);
    cxx14::stack<int, AllocDeque> copied(source, Alloc(6));
    EXPECT_EQ(static_cast<std::size_t>(1), copied.size());
    EXPECT_EQ(9, copied.top());
    EXPECT_EQ(static_cast<std::size_t>(1), source.size());
    EXPECT_TRUE(allocated_on(6));
  }

  {
    cxx14::stack<int, AllocVector> s((Alloc(7)));
    s.push(3);
    EXPECT_EQ(3, s.top());
    EXPECT_TRUE(allocated_on(7));
  }

  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(AdaptersAllocatorCtor, PriorityQueueAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();
  const cxx14::container::less<int> less = cxx14::container::less<int>();

  {
    cxx14::priority_queue<int, AllocVector> pq((Alloc(2)));
    EXPECT_TRUE(pq.empty());
    pq.push(1);
    pq.push(2);
    EXPECT_EQ(2, pq.top());
    EXPECT_TRUE(allocated_on(2));
  }

  {
    cxx14::priority_queue<int, AllocVector> pq(less, Alloc(3));
    EXPECT_TRUE(pq.empty());
    pq.push(2);
    pq.push(5);
    EXPECT_EQ(5, pq.top());
    EXPECT_TRUE(allocated_on(3));
  }

  {
    AllocVector storage((Alloc(4)));
    storage.push_back(1);
    storage.push_back(3);
    storage.push_back(2);
    cxx14::priority_queue<int, AllocVector> pq(less, storage, Alloc(5));
    EXPECT_EQ(static_cast<std::size_t>(3), pq.size());
    EXPECT_EQ(3, pq.top());
    pq.pop();
    EXPECT_EQ(2, pq.top());
    pq.pop();
    EXPECT_EQ(1, pq.top());
    EXPECT_EQ(static_cast<std::size_t>(3), storage.size());
    EXPECT_TRUE(allocated_on(5));
  }

  {
    cxx14::priority_queue<int, AllocVector> source((Alloc(6)));
    source.push(4);
    source.push(6);
    cxx14::priority_queue<int, AllocVector> copied(source, Alloc(7));
    EXPECT_EQ(static_cast<std::size_t>(2), copied.size());
    EXPECT_EQ(6, copied.top());
    EXPECT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_TRUE(allocated_on(7));
  }

  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(AdaptersAllocatorCtor, UsesAllocatorTraitForAdaptors)
{
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::queue<int>,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::stack<int>,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::priority_queue<int>,
                                     cxx14::allocator<int> >::value));

  EXPECT_TRUE((cxx14::uses_allocator<cxx14::queue<int, AllocDeque>,
                                     Alloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::queue<int>,
                                      Alloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::stack<int, AllocVector>,
                                     Alloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<AllocDeque, Alloc>::value));

  EXPECT_FALSE((cxx14::uses_allocator<cxx14::queue<int, NoAllocSequence>,
                                      Alloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::stack<int, NoAllocSequence>,
                                      Alloc>::value));

  typedef cxx14::uses_allocator<cxx14::queue<int>,
                                cxx14::allocator<int> > QueueTrait;
  typedef cxx14::uses_allocator<cxx14::queue<int, NoAllocSequence>,
                                Alloc> QueueNoAllocTrait;
  EXPECT_TRUE((cxx14::is_same<QueueTrait::type, cxx14::true_type>::value));
  EXPECT_TRUE(
      (cxx14::is_same<QueueNoAllocTrait::type, cxx14::false_type>::value));
  EXPECT_TRUE((cxx14::is_same<QueueTrait::value_type, bool>::value));
}
