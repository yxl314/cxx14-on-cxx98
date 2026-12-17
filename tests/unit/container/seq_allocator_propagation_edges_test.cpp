// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：分配器传播（POC-CA）边角单元测试 —— R2 覆盖率收口。
//
// 覆盖目标（R2 修复引入的 [container.requirements.general]/9 分派臂）：
//   * vector / vector<bool> / deque / list / forward_list 拷贝赋值在
//     propagate_on_container_copy_assignment=true 时：
//       - 有状态实例相等   → 跳过「整体替换」，直接传播实例后常规复制
//                            （_S_on_copy 执行行 + 实例比较的假臂）；
//       - 空类实例恒相等   → !is_always_equal 的假臂（编译期常量方向）；
//       - 有状态实例不等   → 旧存储由旧实例释放、按源实例重建（真臂）；
//       - 实例不等且源为空 → 「源长度非 0」守卫的假臂。
// 断言口径：元素/顺序、分配器实例 id 传播、按 id 分账配平（跨 allocator 释放
// 会破坏分账）、非平凡 allocator 析构被调用。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/allocator_edge_support.hpp"

namespace
{

typedef alloc_edge::PoccaAlloc<int> IntPocca;
typedef alloc_edge::StatelessPoccaAlloc<int> IntStateless;
typedef cxx14::vector<int, IntPocca> PoccaVector;
typedef cxx14::vector<int, IntStateless> StatelessVector;
typedef cxx14::deque<int, IntPocca> PoccaDeque;
typedef cxx14::deque<int, IntStateless> StatelessDeque;
typedef cxx14::list<int, IntPocca> PoccaList;
typedef cxx14::list<int, IntStateless> StatelessList;
typedef cxx14::forward_list<int, IntPocca> PoccaForwardList;
typedef cxx14::forward_list<int, IntStateless> StatelessForwardList;

typedef alloc_edge::PoccaAlloc<bool> BoolPocca;
typedef alloc_edge::StatelessPoccaAlloc<bool> BoolStateless;
typedef cxx14::vector<bool, BoolPocca> PoccaBoolVector;
typedef cxx14::vector<bool, BoolStateless> StatelessBoolVector;

template <typename ForwardContainer>
std::size_t element_count(const ForwardContainer& values)
{
  std::size_t count = 0;
  for (typename ForwardContainer::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}

// vector / deque 公共断言：实例不等时分配器实例必须传播为源实例。
void expect_vector_after_unequal_assign(const PoccaVector& target)
{
  EXPECT_EQ(2, target.get_allocator().id());
  ASSERT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(11, target[0]);
  EXPECT_EQ(12, target[1]);
}

} // namespace

// vector：拷贝赋值的四条 POC-CA 分派臂（相等 / 恒等 / 不等 / 不等且源空）。
TEST(SeqAllocatorPropagationEdges, VectorCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    // 有状态实例相等：不整体替换，传播实例后常规复制（_S_on_copy 执行行）。
    PoccaVector source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaVector target((IntPocca(1)));
    target.push_back(99);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, target[0]);
    EXPECT_EQ(12, target[1]);
    EXPECT_EQ(static_cast<std::size_t>(2), source.size()); // 源不变

    // 空类分配器（is_always_equal 为真）：跳过实例比较直接传播。
    StatelessVector stateless_source;
    stateless_source.push_back(21);
    StatelessVector stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, stateless_target[0]);
    EXPECT_EQ(static_cast<std::size_t>(1), stateless_source.size());

    // 有状态实例不等且源非空：按源实例整体重建。
    PoccaVector unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaVector unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    expect_vector_after_unequal_assign(unequal_target);
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    // 有状态实例不等且源为空：不分配副本，旧存储由旧实例释放后传播实例。
    PoccaVector empty_source((IntPocca(4)));
    PoccaVector empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
    EXPECT_TRUE(empty_source.empty());
  }
  // 旧存储由旧实例释放、新存储由传播后的实例释放：按 id 分账必须配平。
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  // 非平凡 allocator 析构函数被真实调用（范围退出处的清理路径存在）。
  EXPECT_GT(alloc_edge::Ledger::destructor_calls(), 0L);
}

// vector<bool>：位分配器的同型 POC-CA 分派（bits allocator 传播路径）。
TEST(SeqAllocatorPropagationEdges, VectorBoolCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    // 实例相等：传播位分配器实例后按位复制（_S_on_copy 执行行）。
    PoccaBoolVector source((BoolPocca(1)));
    source.push_back(true);
    source.push_back(false);
    PoccaBoolVector target((BoolPocca(1)));
    target.push_back(true);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);

    // 空类位分配器（is_always_equal 为真）。
    StatelessBoolVector stateless_source;
    stateless_source.push_back(true);
    StatelessBoolVector stateless_target;
    stateless_target.push_back(false);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_TRUE(stateless_target[0]);

    // 实例不等：旧位图由旧实例释放，按源实例重建。
    PoccaBoolVector unequal_source((BoolPocca(2)));
    unequal_source.push_back(false);
    unequal_source.push_back(true);
    PoccaBoolVector unequal_target((BoolPocca(3)));
    unequal_target.push_back(true);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_FALSE(unequal_target[0]);
    EXPECT_TRUE(unequal_target[1]);

    // 实例不等且源为空。
    PoccaBoolVector empty_source((BoolPocca(4)));
    PoccaBoolVector empty_target((BoolPocca(5)));
    empty_target.push_back(true);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

// deque：拷贝赋值的四条 POC-CA 分派臂。
TEST(SeqAllocatorPropagationEdges, DequeCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    // 实例相等：_S_on_copy 执行行 + 实例比较的假臂。
    PoccaDeque source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaDeque target((IntPocca(1)));
    target.push_back(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, target[0]);
    EXPECT_EQ(12, target[1]);

    // 空类分配器（is_always_equal 为真）。
    StatelessDeque stateless_source;
    stateless_source.push_back(21);
    StatelessDeque stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, stateless_target[0]);

    // 实例不等：整体替换（旧 map/节点由旧实例释放）。
    PoccaDeque unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaDeque unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(11, unequal_target[0]);
    EXPECT_EQ(12, unequal_target[1]);
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    // 实例不等且源为空。
    PoccaDeque empty_source((IntPocca(4)));
    PoccaDeque empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  EXPECT_GT(alloc_edge::Ledger::destructor_calls(), 0L);
}

// list：拷贝赋值的四条 POC-CA 分派臂（节点分配器判据）。
TEST(SeqAllocatorPropagationEdges, ListCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    // 实例相等：不 clear，传播实例后逐元素赋值/插入。
    PoccaList source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaList target((IntPocca(1)));
    target.push_back(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_EQ(11, *target.begin());
    EXPECT_EQ(12, *(++target.begin()));

    // 空类分配器（is_always_equal 为真）。
    StatelessList stateless_source;
    stateless_source.push_back(21);
    StatelessList stateless_target;
    stateless_target.push_back(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), stateless_target.size());
    EXPECT_EQ(21, *stateless_target.begin());

    // 实例不等：先 clear（旧节点由旧实例释放），再传播实例后重建节点。
    PoccaList unequal_source((IntPocca(2)));
    unequal_source.push_back(11);
    unequal_source.push_back(12);
    PoccaList unequal_target((IntPocca(3)));
    unequal_target.push_back(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), unequal_target.size());
    EXPECT_EQ(11, *unequal_target.begin());
    EXPECT_EQ(12, *(++unequal_target.begin()));
    EXPECT_EQ(static_cast<std::size_t>(2), unequal_source.size());

    // 实例不等且源为空。
    PoccaList empty_source((IntPocca(4)));
    PoccaList empty_target((IntPocca(5)));
    empty_target.push_back(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

// forward_list：拷贝赋值的四条 POC-CA 分派臂（节点分配器判据）。
TEST(SeqAllocatorPropagationEdges, ForwardListCopyAssignmentAllocatorBranches)
{
  alloc_edge::Ledger::reset();
  {
    // 实例相等：不 clear，传播实例后逐元素赋值/插入。
    PoccaForwardList source((IntPocca(1)));
    source.push_front(12);
    source.push_front(11);
    PoccaForwardList target((IntPocca(1)));
    target.push_front(90);
    target = source;
    EXPECT_EQ(1, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), element_count(target));
    EXPECT_EQ(11, *target.begin());
    EXPECT_EQ(12, *(++target.begin()));

    // 空类分配器（is_always_equal 为真）。
    StatelessForwardList stateless_source;
    stateless_source.push_front(21);
    StatelessForwardList stateless_target;
    stateless_target.push_front(22);
    stateless_target = stateless_source;
    ASSERT_EQ(static_cast<std::size_t>(1), element_count(stateless_target));
    EXPECT_EQ(21, *stateless_target.begin());

    // 实例不等：先 clear（旧节点由旧实例释放），再传播实例后重建节点。
    PoccaForwardList unequal_source((IntPocca(2)));
    unequal_source.push_front(12);
    unequal_source.push_front(11);
    PoccaForwardList unequal_target((IntPocca(3)));
    unequal_target.push_front(90);
    unequal_target = unequal_source;
    EXPECT_EQ(2, unequal_target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), element_count(unequal_target));
    EXPECT_EQ(11, *unequal_target.begin());
    EXPECT_EQ(12, *(++unequal_target.begin()));

    // 实例不等且源为空。
    PoccaForwardList empty_source((IntPocca(4)));
    PoccaForwardList empty_target((IntPocca(5)));
    empty_target.push_front(50);
    empty_target = empty_source;
    EXPECT_EQ(4, empty_target.get_allocator().id());
    EXPECT_TRUE(empty_target.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}
