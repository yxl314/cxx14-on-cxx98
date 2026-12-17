// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：强异常保证/回滚路径单元测试 —— R2 覆盖率收口。
//
// 覆盖目标（R2 修复引入的异常回滚 catch 与守卫臂）：
//   * vector 拷贝赋值、POC-CA=true 且实例不等时「先按源实例构造完整副本」的
//     两条回滚 catch：
//       - 源元素拷贝构造抛异常 → 释放按源实例分配的暂存块后重抛（容器不变）；
//       - 分配器实例拷贝赋值（传播）抛异常 → 释放暂存块后重抛（目标为空但有效）。
//     allocator 拷贝赋值抛异常属 allocator 契约外的可构造形态，仅用于覆盖
//     实现侧已存在的回滚 catch（不承诺契约行为）。
//   * 源为空且实例不等时「源长度非 0」守卫的假臂（不分配暂存块）。
//   * vector tag 插入原地路径：tag 载体构造抛异常时的 catch 回滚（临时对象
//     销毁 + 重抛），容器保持有效、无泄漏。
//   * list::merge 自定义比较器为真的合并臂；list::splice 区间形式 pos==last
//     的合法边界（_M_transfer 的 this != __last 假臂）为 no-op。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/allocator_edge_support.hpp"

namespace
{

typedef alloc_edge::PoccaAlloc<alloc_edge::ThrowingCopy> ThrowingCopyPocca;
typedef cxx14::vector<alloc_edge::ThrowingCopy, ThrowingCopyPocca>
    ThrowingCopyVector;

typedef alloc_edge::PoccaAlloc<int> IntPocca;
typedef cxx14::vector<int, IntPocca> PoccaVector;

typedef cxx14::list<int> IntList;

struct MergeLess
{
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

} // namespace

// vector 拷贝赋值（POC-CA=true、实例不等）：源元素拷贝抛异常 → 暂存块回滚。
TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnElementThrow)
{
  alloc_edge::Ledger::reset();
  alloc_edge::ThrowingCopy::reset(-1);
  {
    ThrowingCopyVector source((ThrowingCopyPocca(1)));
    source.push_back(alloc_edge::ThrowingCopy(11));
    source.push_back(alloc_edge::ThrowingCopy(12));
    ThrowingCopyVector target((ThrowingCopyPocca(2)));
    target.push_back(alloc_edge::ThrowingCopy(90));
    ASSERT_EQ(static_cast<std::size_t>(3), static_cast<std::size_t>(
        alloc_edge::ThrowingCopy::alive()));

    // 按源实例构造副本时的第一次元素拷贝抛异常（预算 0）。
    alloc_edge::ThrowingCopy::budget() = 0;
    EXPECT_THROW(target = source, std::runtime_error);
    alloc_edge::ThrowingCopy::budget() = -1;

    // 容器不变：目标原元素/容量/分配器实例保持，源不变。
    EXPECT_EQ(2, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(1), target.size());
    EXPECT_EQ(90, target[0].value);
    ASSERT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_EQ(11, source[0].value);
    // 抛异常的元素未构造成功：存活对象 = 源 2 + 目标 1（无泄漏、无多构造）。
    EXPECT_EQ(3, alloc_edge::ThrowingCopy::alive());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
  EXPECT_EQ(0, alloc_edge::ThrowingCopy::alive());
}

// vector 拷贝赋值（POC-CA=true、实例不等、源非空）：分配器传播拷贝赋值抛
// 异常 → 暂存块回滚；目标旧存储已按旧实例释放，目标变为有效空容器。
TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnAllocatorThrow)
{
  alloc_edge::Ledger::reset();
  {
    PoccaVector source((IntPocca(1)));
    source.push_back(11);
    source.push_back(12);
    PoccaVector target((IntPocca(2)));
    target.push_back(90);

    IntPocca::throwing_copy_assignment() = true;
    EXPECT_THROW(target = source, std::runtime_error);
    IntPocca::throwing_copy_assignment() = false;

    // 传播调用抛异常：目标保持有效空状态、分配器实例未被改写（旧实例）。
    EXPECT_TRUE(target.empty());
    EXPECT_EQ(2, target.get_allocator().id());
    ASSERT_EQ(static_cast<std::size_t>(2), source.size());
    EXPECT_EQ(11, source[0]);
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

// vector 拷贝赋值（POC-CA=true、实例不等、源为空）：不分配暂存块，
// 「源长度非 0」守卫走假臂；传播拷贝赋值抛异常时同样只重抛、无泄漏。
TEST(SeqStrongGuaranteePaths, VectorCopyAssignmentRollsBackOnAllocatorThrowEmptySource)
{
  alloc_edge::Ledger::reset();
  {
    PoccaVector source((IntPocca(1)));
    PoccaVector target((IntPocca(2)));
    target.push_back(90);

    IntPocca::throwing_copy_assignment() = true;
    EXPECT_THROW(target = source, std::runtime_error);
    IntPocca::throwing_copy_assignment() = false;

    EXPECT_TRUE(target.empty());
    EXPECT_EQ(2, target.get_allocator().id());
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

// vector tag 插入（有备容量、非末尾）：tag 载体构造抛异常 → 临时对象销毁、
// 异常重抛；容器保持有效且无泄漏（存活元素数 == size）。
TEST(SeqStrongGuaranteePaths, VectorTagInsertConstructionThrowKeepsContainerUsable)
{
  alloc_edge::PoisonAssign::reset();
  {
    cxx14::vector<alloc_edge::PoisonAssign> values;
    values.reserve(8);
    values.push_back(alloc_edge::PoisonAssign(1));
    values.push_back(alloc_edge::PoisonAssign(2));
    values.push_back(alloc_edge::PoisonAssign(3));

    // 毒值 42 的拷贝赋值抛异常：原地插入的最后一步赋值失败 → catch 回滚。
    alloc_edge::PoisonAssign::poison() = 42;
    bool threw = false;
    {
      alloc_edge::PoisonAssign poisoned(42);
      try
        {
          values.insert(values.begin() + 1,
                        cxx14::tag<alloc_edge::PoisonAssign>(poisoned));
        }
      catch (const std::runtime_error&)
        {
          threw = true;
        }
    }
    alloc_edge::PoisonAssign::poison() = -1000;

    EXPECT_TRUE(threw);
    // 容器仍有效：容量不变、元素存活数与 size 一致（临时对象已销毁）。
    EXPECT_EQ(static_cast<std::size_t>(8), values.capacity());
    ASSERT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(static_cast<int>(values.size()),
              alloc_edge::PoisonAssign::alive());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(3, values[3].value);

    // 回滚后容器可继续使用。
    values.push_back(alloc_edge::PoisonAssign(7));
    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    EXPECT_EQ(7, values[4].value);
  }
  EXPECT_EQ(0, alloc_edge::PoisonAssign::alive());
}

// list::merge（自定义比较器）：源首元素小于目标当前元素 → 比较器的真臂。
TEST(SeqStrongGuaranteePaths, ListMergeComparatorTrueArm)
{
  IntList target;
  target.push_back(1);
  target.push_back(3);
  target.push_back(5);
  IntList source;
  source.push_back(2);
  source.push_back(4);
  source.push_back(6);

  target.merge(source, MergeLess());

  ASSERT_EQ(static_cast<std::size_t>(6), target.size());
  EXPECT_TRUE(source.empty());
  const int expected[] = {1, 2, 3, 4, 5, 6};
  std::size_t index = 0;
  for (IntList::const_iterator it = target.begin(); it != target.end(); ++it)
    {
      EXPECT_EQ(expected[index], *it);
      ++index;
    }
  EXPECT_EQ(static_cast<std::size_t>(6), index);
}

// list::splice 区间形式的合法边界：pos == last（self，且 first != last）——
// _M_transfer 的 this != __last 假臂要求是 no-op，元素与大小都不变。
TEST(SeqStrongGuaranteePaths, ListSpliceRangePositionEqualsLastIsNoop)
{
  IntList values;
  values.push_back(1);
  values.push_back(2);
  values.push_back(3);

  IntList::iterator first = values.begin();
  ++first;
  values.splice(values.end(), values, first, values.end());

  ASSERT_EQ(static_cast<std::size_t>(3), values.size());
  IntList::const_iterator it = values.begin();
  EXPECT_EQ(1, *it);
  ++it;
  EXPECT_EQ(2, *it);
  ++it;
  EXPECT_EQ(3, *it);
  ++it;
  EXPECT_TRUE(it == values.end());
}
