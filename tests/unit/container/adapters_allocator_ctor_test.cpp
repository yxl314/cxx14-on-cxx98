// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列半区：容器适配器（queue / stack / priority_queue）分配器扩展构造。
//
// 契约来源：docs/test-contract/container-associative.md §1.3
//   * 行 27/28：queue / stack 的 `(const Alloc&)`、`(const Container&, const Alloc&)`、
//     `(const queue|stack&, const Alloc&)`（C++14 [queue.defn]/[stack.defn]）；
//   * 行 29：priority_queue 的 `(const Alloc&)`、`(const Compare&, const Alloc&)`、
//     `(const Compare&, const Container&, const Alloc&)`、
//     `(const priority_queue&, const Alloc&)`（C++14 [priority.queue]；按 LWG 2537
//     的 (Compare, Container, Alloc) 必须建堆）；
//   * 行 39：`uses_allocator<queue/stack/priority_queue>` 偏特化（[allocator.uses.trait]）。
//
// 可观察口径（适配器不暴露 get_allocator）：
//   * 分配器扩展构造把传入分配器用于底层容器——构造后 push 的分配记在传入
//     allocator id 的账上；
//   * 源容器/源底层容器不被修改（无 alloc 的 tag 移动才转移所有权）；
//   * 每个 id 的分配/释放分账配平（跨 allocator 释放会破坏分账）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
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

// 没有 allocator_type 的“底层容器”占位类型：只用于 uses_allocator 判定，
// 不会被实例化（queue/stack/priority_queue 的 allocator 构造约束据此关闭）。
struct NoAllocSequence
{
  typedef int value_type;
  typedef int& reference;
  typedef const int& const_reference;
  typedef std::size_t size_type;
};

// 检查某个 allocator id 上发生了真实分配（证明传入分配器未被忽略）。
bool allocated_on(int id)
{
  return seq_support::AllocStats::allocation_count()[id] > 0;
}

} // namespace

// CONTRACT: container-associative:27
// queue 分配器扩展构造三形态：分配器传入底层 deque/list，源容器不被修改。
TEST(AdaptersAllocatorCtor, QueueAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();

  // (const Alloc&)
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

  // (const Container&, const Alloc&)：按传入分配器复制底层容器。
  {
    AllocDeque storage((Alloc(3)));
    storage.push_back(7);
    storage.push_back(8);
    cxx14::queue<int, AllocDeque> copied(storage, Alloc(4));
    EXPECT_EQ(static_cast<std::size_t>(2), copied.size());
    EXPECT_EQ(7, copied.front());
    EXPECT_EQ(8, copied.back());
    EXPECT_EQ(static_cast<std::size_t>(2), storage.size()); // 源不被修改
    EXPECT_TRUE(allocated_on(4));
  }

  // (const queue&, const Alloc&)。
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

  // 底层容器可替换：list 同样支持分配器扩展构造。
  {
    cxx14::queue<int, AllocList> q((Alloc(7)));
    q.push(3);
    EXPECT_EQ(3, q.front());
    EXPECT_TRUE(allocated_on(7));
  }

  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-associative:28
// stack 分配器扩展构造三形态：分配器传入底层 deque/vector，源容器不被修改。
TEST(AdaptersAllocatorCtor, StackAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();

  // (const Alloc&)
  {
    cxx14::stack<int, AllocDeque> s((Alloc(2)));
    EXPECT_TRUE(s.empty());
    s.push(1);
    s.push(2);
    EXPECT_EQ(static_cast<std::size_t>(2), s.size());
    EXPECT_EQ(2, s.top());
    EXPECT_TRUE(allocated_on(2));
  }

  // (const Container&, const Alloc&)。
  {
    AllocDeque storage((Alloc(3)));
    storage.push_back(7);
    cxx14::stack<int, AllocDeque> copied(storage, Alloc(4));
    EXPECT_EQ(static_cast<std::size_t>(1), copied.size());
    EXPECT_EQ(7, copied.top());
    EXPECT_EQ(static_cast<std::size_t>(1), storage.size());
    EXPECT_TRUE(allocated_on(4));
  }

  // (const stack&, const Alloc&)。
  {
    cxx14::stack<int, AllocDeque> source((Alloc(5)));
    source.push(9);
    cxx14::stack<int, AllocDeque> copied(source, Alloc(6));
    EXPECT_EQ(static_cast<std::size_t>(1), copied.size());
    EXPECT_EQ(9, copied.top());
    EXPECT_EQ(static_cast<std::size_t>(1), source.size());
    EXPECT_TRUE(allocated_on(6));
  }

  // 底层容器可替换：vector 同样支持分配器扩展构造。
  {
    cxx14::stack<int, AllocVector> s((Alloc(7)));
    s.push(3);
    EXPECT_EQ(3, s.top());
    EXPECT_TRUE(allocated_on(7));
  }

  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-associative:29
// priority_queue 分配器扩展构造四形态；`(Compare, Container, Alloc)` 必须建堆
// （LWG 2537：GCC 6.4 原文漏调 make_heap，语义以修正后的 C++14 为准）。
TEST(AdaptersAllocatorCtor, PriorityQueueAllocatorExtendedCtors)
{
  seq_support::AllocStats::reset();
  const cxx14::container::less<int> less = cxx14::container::less<int>();

  // (const Alloc&)
  {
    cxx14::priority_queue<int, AllocVector> pq((Alloc(2)));
    EXPECT_TRUE(pq.empty());
    pq.push(1);
    pq.push(2);
    EXPECT_EQ(2, pq.top());
    EXPECT_TRUE(allocated_on(2));
  }

  // (const Compare&, const Alloc&)
  {
    cxx14::priority_queue<int, AllocVector> pq(less, Alloc(3));
    EXPECT_TRUE(pq.empty());
    pq.push(2);
    pq.push(5);
    EXPECT_EQ(5, pq.top());
    EXPECT_TRUE(allocated_on(3));
  }

  // (const Compare&, const Container&, const Alloc&)：源序列非堆，构造后必须成堆。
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
    EXPECT_EQ(static_cast<std::size_t>(3), storage.size()); // 源序列不被修改
    EXPECT_TRUE(allocated_on(5));
  }

  // (const priority_queue&, const Alloc&)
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

// CONTRACT: container-associative:39
// uses_allocator 偏特化：queue/stack/priority_queue 的分配器感知性由底层容器决定；
// 继承形态与 C++14 原文一致（`: public uses_allocator<_Sequence, _Alloc>::type`）。
TEST(AdaptersAllocatorCtor, UsesAllocatorTraitForAdaptors)
{
  // 默认底层容器（deque/vector + cxx14::allocator）是分配器感知的。
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::queue<int>,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::stack<int>,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::priority_queue<int>,
                                     cxx14::allocator<int> >::value));

  // 自定义分配器只在底层容器采用它时传播（与 C++14 一致：默认 deque<int>
  // 的 allocator_type 是 cxx14::allocator<int>，不接受无关分配器）。
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::queue<int, AllocDeque>,
                                     Alloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::queue<int>,
                                      Alloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::stack<int, AllocVector>,
                                     Alloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<AllocDeque, Alloc>::value));

  // 底层容器无 allocator_type 时整体为假。
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::queue<int, NoAllocSequence>,
                                      Alloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::stack<int, NoAllocSequence>,
                                      Alloc>::value));

  // C++14 原文派生自 integral_constant<_Sequence 的 value>：::type 必须是
  // true_type / false_type 本身（调用方常写 `::type` 取布尔常量类型）。
  typedef cxx14::uses_allocator<cxx14::queue<int>,
                                cxx14::allocator<int> > QueueTrait;
  typedef cxx14::uses_allocator<cxx14::queue<int, NoAllocSequence>,
                                Alloc> QueueNoAllocTrait;
  EXPECT_TRUE((cxx14::is_same<QueueTrait::type, cxx14::true_type>::value));
  EXPECT_TRUE(
      (cxx14::is_same<QueueNoAllocTrait::type, cxx14::false_type>::value));
  EXPECT_TRUE((cxx14::is_same<QueueTrait::value_type, bool>::value));
}
