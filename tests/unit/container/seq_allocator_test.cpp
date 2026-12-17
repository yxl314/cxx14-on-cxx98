// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：allocator 相关 tag 移动语义（相等/不等运行期分派）。
//
// 契约来源：docs/test-contract/container-sequences.md
//   * 行 20/23：vector（含 vector<bool>）(tag, alloc) 构造 / (tag) 赋值按
//     **运行期 allocator 相等性**分派；禁止跨 allocator deallocate；
//   * 行 54/55（deque）、70/71（list）、93/94（forward_list）同族契约。
// 断言方式：按 allocator id 分账的分配/释放配平（跨 allocator 释放会失衡）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"

namespace
{
template <typename Container>
void fill_sequence(Container& values, int count)
{
  for (int i = 0; i < count; ++i)
    values.push_back(i + 1);
}

template <typename Container>
void fill_front_sequence(Container& values, int count)
{
  for (int i = count; i > 0; --i)
    values.push_front(i);
}

template <typename Container>
long element_count(const Container& values)
{
  long count = 0;
  for (typename Container::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}
} // namespace

// CONTRACT: container-sequences:20
// CONTRACT: container-sequences:23
// vector / vector<bool>：tag + allocator 构造与 tag 赋值（相等 → O(1) 接管并清空源；
// 不等 → 目标 allocator 重建后清空源；各自 allocator 释放自己的存储）。
TEST(SeqAllocator, VectorTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::vector<int, Alloc> IdVector;

  // (tag, alloc) 构造：allocator 相等 -> O(1) 接管存储，源变空。
  seq_support::AllocStats::reset();
  {
    IdVector source(Alloc(1));
    fill_sequence(source, 4);
    const int* storage = source.data();
    const long allocations_before = seq_support::AllocStats::total_allocations();

    IdVector moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
    EXPECT_EQ(1, moved[0]);
    EXPECT_EQ(4, moved[3]);
    EXPECT_EQ(storage, moved.data()); // 原存储易主
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
    EXPECT_EQ(allocations_before, seq_support::AllocStats::total_allocations());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // (tag, alloc) 构造：allocator 不等 -> 目标 allocator 重建，源清空。
  seq_support::AllocStats::reset();
  {
    IdVector source(Alloc(1));
    fill_sequence(source, 3);
    IdVector moved(cxx14::move(source), Alloc(2));

    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved[0]);
    EXPECT_EQ(3, moved[2]);
    EXPECT_EQ(2, moved.get_allocator().id());
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(seq_support::AllocStats::allocation_count()[2] > 0);
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // tag 赋值：allocator 相等 -> 接管并清空源；源存储按自身 allocator 释放。
  seq_support::AllocStats::reset();
  {
    IdVector target(Alloc(3));
    fill_sequence(target, 2);
    IdVector source(Alloc(3));
    fill_sequence(source, 5);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(5), target.size());
    EXPECT_EQ(5, target[4]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // tag 赋值：allocator 不等 -> 逐元素搬到目标 allocator 的存储后清空源。
  seq_support::AllocStats::reset();
  {
    IdVector target(Alloc(4));
    fill_sequence(target, 2);
    IdVector source(Alloc(5));
    fill_sequence(source, 3);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target[2]);
    EXPECT_EQ(4, target.get_allocator().id()); // 目标 allocator 不传播
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(seq_support::AllocStats::allocation_count()[4] > 0);
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 自 tag 赋值：不改变内容，也不破坏 allocator 分账。
  seq_support::AllocStats::reset();
  {
    IdVector self(Alloc(6));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(2, self[1]);
    EXPECT_EQ(6, self.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // vector<bool>：位图整体转移/重建，源变空。
  typedef seq_support::IdAlloc<bool> BoolAlloc;
  typedef cxx14::vector<bool, BoolAlloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector source(BoolAlloc(7));
    source.push_back(true);
    source.push_back(false);
    source.push_back(true);
    const long allocations_before = seq_support::AllocStats::total_allocations();

    IdBoolVector moved(cxx14::move(source), BoolAlloc(7));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_TRUE(moved[0]);
    EXPECT_FALSE(moved[1]);
    EXPECT_TRUE(moved[2]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(7, moved.get_allocator().id());
    EXPECT_EQ(allocations_before, seq_support::AllocStats::total_allocations());

    IdBoolVector unequal_source(BoolAlloc(7));
    unequal_source.push_back(true);
    unequal_source.push_back(true);
    IdBoolVector unequal(cxx14::move(unequal_source), BoolAlloc(2));
    EXPECT_EQ(static_cast<std::size_t>(2), unequal.size());
    EXPECT_TRUE(unequal[1]);
    EXPECT_TRUE(unequal_source.empty());
    EXPECT_EQ(2, unequal.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-sequences:54
// CONTRACT: container-sequences:55
// deque：(tag, alloc) 构造 / tag 赋值按运行期 allocator 相等性分派。
TEST(SeqAllocator, DequeTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::deque<int, Alloc> IdDeque;

  seq_support::AllocStats::reset();
  {
    IdDeque source(Alloc(1));
    fill_sequence(source, 4);
    IdDeque moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(4), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(4, moved.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdDeque source(Alloc(1));
    fill_sequence(source, 3);
    IdDeque moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(3, moved.back());
    EXPECT_EQ(2, moved.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdDeque target(Alloc(3));
    fill_sequence(target, 2);
    IdDeque source(Alloc(4));
    fill_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target.back());
    EXPECT_EQ(3, target.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 自 tag 赋值。
  seq_support::AllocStats::reset();
  {
    IdDeque self(Alloc(5));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-sequences:70
// CONTRACT: container-sequences:71
// list：(tag, alloc) 构造 / tag 赋值；不等分支逐元素搬运，节点各自由所属
// allocator 释放（分账配平）。
TEST(SeqAllocator, ListTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::list<int, Alloc> IdList;

  seq_support::AllocStats::reset();
  {
    IdList source(Alloc(1));
    fill_sequence(source, 3);
    IdList moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(3, moved.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList source(Alloc(1));
    fill_sequence(source, 3);
    IdList moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), moved.size());
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(2, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdList target(Alloc(3));
    fill_sequence(target, 2);
    IdList source(Alloc(3));
    fill_sequence(source, 4);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(4), target.size());
    EXPECT_EQ(4, target.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 不等 allocator 的 tag 移动赋值：目标拿到源内容，源处于有效未指定状态
  // （标准不承诺清空），只断言目标可观察语义与分账配平。
  seq_support::AllocStats::reset();
  {
    IdList target(Alloc(4));
    fill_sequence(target, 1);
    IdList source(Alloc(5));
    fill_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_EQ(3, target.back());
    EXPECT_EQ(4, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 自 tag 赋值。
  seq_support::AllocStats::reset();
  {
    IdList self(Alloc(6));
    fill_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), self.size());
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// CONTRACT: container-sequences:93
// CONTRACT: container-sequences:94
// forward_list：(tag, alloc) 构造 / tag 赋值；不等分支逐元素 tag 移动。
TEST(SeqAllocator, ForwardListTagMovesDispatchOnRuntimeAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::forward_list<int, Alloc> IdForwardList;

  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    fill_front_sequence(source, 3);
    IdForwardList moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(moved));
    EXPECT_EQ(1, moved.front());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    fill_front_sequence(source, 3);
    IdForwardList moved(cxx14::move(source), Alloc(2));
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(moved));
    EXPECT_EQ(1, moved.front());
    EXPECT_EQ(2, moved.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdForwardList target(Alloc(3));
    fill_front_sequence(target, 2);
    IdForwardList source(Alloc(3));
    fill_front_sequence(source, 4);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(4), element_count(target));
    EXPECT_EQ(1, target.front());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 不等 allocator 的 tag 移动赋值：目标拿到源内容；源有效未指定（不断言清空）。
  seq_support::AllocStats::reset();
  {
    IdForwardList target(Alloc(4));
    fill_front_sequence(target, 1);
    IdForwardList source(Alloc(5));
    fill_front_sequence(source, 3);
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), element_count(target));
    EXPECT_EQ(1, target.front());
    EXPECT_EQ(4, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 自 tag 赋值。
  seq_support::AllocStats::reset();
  {
    IdForwardList self(Alloc(6));
    fill_front_sequence(self, 2);
    self = cxx14::move(self);
    EXPECT_EQ(static_cast<std::size_t>(2), element_count(self));
    EXPECT_EQ(1, self.front());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}
