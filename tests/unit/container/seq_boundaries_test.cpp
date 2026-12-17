// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：B 类边界与上限（行 121–125）+ move-only 边界。
//
// 契约来源：docs/test-contract/container-sequences.md §1.6/§1.7（B 类边界行）
// 与 §1.2/§1.3 中 move-only 相关语义（erase/insert 的载体移动）。
// 编译失败面（emplace 第 9 元、move-only 经拷贝入口）由 tests/negative 固化，
// 本 TU 只锁定正向可观察语义。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::vector<seq_support::Multi> MultiVector;
typedef cxx14::deque<seq_support::Multi> MultiDeque;
typedef cxx14::list<seq_support::Multi> MultiList;
typedef cxx14::forward_list<seq_support::Multi> MultiForwardList;

typedef cxx14::vector<seq_support::MoveOnly> MoveOnlyVector;
typedef cxx14::deque<seq_support::MoveOnly> MoveOnlyDeque;
typedef cxx14::list<seq_support::MoveOnly> MoveOnlyList;
typedef cxx14::forward_list<seq_support::MoveOnly> MoveOnlyForwardList;

template <typename List>
std::size_t forward_length(const List& values)
{
  std::size_t length = 0;
  for (typename List::const_iterator it = values.begin(); it != values.end();
       ++it)
    ++length;
  return length;
}
} // namespace

// CONTRACT: container-sequences:121
// B 类边界：emplace 族上限 8 元 —— 8 个实参在全部序列容器上必须可用；
// 第 9 元实参的「不可调用」由负向用例固化（不做运行时测试）。
TEST(SeqBoundaries, EmplaceArityUpperBoundIsEight)
{
  MultiVector vector_values;
  vector_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, vector_values.back().argc);
  EXPECT_EQ(8, vector_values.back().v7);

  MultiDeque deque_values;
  deque_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, deque_values.back().argc);
  deque_values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, deque_values.front().argc);

  MultiList list_values;
  list_values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, list_values.back().argc);
  MultiList::iterator list_at = list_values.emplace(list_values.begin(), 1, 2, 3,
                                                    4, 5, 6, 7, 8);
  EXPECT_EQ(8, list_at->argc);

  MultiForwardList forward_values;
  forward_values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, forward_values.front().argc);
  MultiForwardList::iterator forward_at = forward_values.emplace_after(
      forward_values.before_begin(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, forward_at->argc);
  EXPECT_EQ(8, forward_at->v7);
}

// CONTRACT: container-sequences:122
// B 类边界：C++98 移动必须显式 tag；move-only 元素只能经 tag 入口插入
// （拷贝入口要求 CopyInsertable —— 负向用例固化）。这里锁定 tag 入口可用。
TEST(SeqBoundaries, MoveOnlyElementsUseTagEntry)
{
  MoveOnlyVector vector_values;
  seq_support::MoveOnly vector_first(1);
  vector_values.push_back(cxx14::move(vector_first));
  seq_support::MoveOnly vector_second(2);
  vector_values.push_back(cxx14::move(vector_second));
  EXPECT_EQ(static_cast<std::size_t>(2), vector_values.size());
  EXPECT_EQ(1, vector_values[0].value);
  EXPECT_EQ(2, vector_values[1].value);

  MoveOnlyDeque deque_values;
  seq_support::MoveOnly deque_back(3);
  deque_values.push_back(cxx14::move(deque_back));
  seq_support::MoveOnly deque_front(4);
  deque_values.push_front(cxx14::move(deque_front));
  seq_support::MoveOnly deque_mid(5);
  deque_values.insert(deque_values.begin() + 1, cxx14::move(deque_mid));
  EXPECT_EQ(static_cast<std::size_t>(3), deque_values.size());
  EXPECT_EQ(4, deque_values.front().value);
  EXPECT_EQ(5, deque_values[1].value);

  MoveOnlyList list_values;
  seq_support::MoveOnly list_back(6);
  list_values.push_back(cxx14::move(list_back));
  seq_support::MoveOnly list_front(7);
  list_values.push_front(cxx14::move(list_front));
  seq_support::MoveOnly list_mid(8);
  list_values.insert(++list_values.begin(), cxx14::move(list_mid));
  EXPECT_EQ(static_cast<std::size_t>(3), list_values.size());

  MoveOnlyForwardList forward_values;
  seq_support::MoveOnly forward_front(9);
  forward_values.push_front(cxx14::move(forward_front));
  seq_support::MoveOnly forward_after(10);
  forward_values.insert_after(forward_values.before_begin(),
                              cxx14::move(forward_after));
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(forward_values));
  EXPECT_EQ(10, forward_values.front().value);

  // 扩容路径同样经 tag 入口（move_if_noexcept -> tag）。
  MoveOnlyVector growing;
  for (int i = 0; i < 8; ++i)
    {
      seq_support::MoveOnly value(i);
      growing.push_back(cxx14::move(value));
    }
  EXPECT_EQ(static_cast<std::size_t>(8), growing.size());
  EXPECT_EQ(0, growing[0].value);
  EXPECT_EQ(7, growing[7].value);
}

// CONTRACT: container-sequences:123
// B 类继承边界：forward_list::splice_after 的**合法空区间**形态
// (before_begin(), begin()) 在两侧都必须是 no-op。
// 注：契约 §1.7 #123 记录的最左形态 (before_begin(), before_begin()) 与上游
// libstdc++ 同源、会触发继承泄漏，按契约不写会泄漏的回归用例；此处锁定合法形态。
TEST(SeqBoundaries, ForwardListSpliceAfterLegalEmptyRange)
{
  cxx14::forward_list<int> target;
  target.push_front(2);
  target.push_front(1); // 1 2
  cxx14::forward_list<int> source;
  source.push_front(4);
  source.push_front(3); // 3 4

  // 空区间 (before_begin, begin)：两侧均 no-op。
  target.splice_after(target.before_begin(), source, source.before_begin(),
                      source.begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(source));
  EXPECT_EQ(3, source.front());

  // 同一来源的自空区间 splice 也必须是 no-op。
  target.splice_after(target.before_begin(), target, target.before_begin(),
                      target.begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
  EXPECT_EQ(1, target.front());
}

// CONTRACT: container-sequences:124
// B 类文档化降级：deque::shrink_to_fit() 的元素搬运为拷贝语义；拷贝型元素
// 可用且内容保持（move-only 版本的编译失败为负向/文档化 B 边界）。
TEST(SeqBoundaries, DequeShrinkToFitCopySemantics)
{
  seq_support::Tracked::reset();
  {
    cxx14::deque<seq_support::Tracked> values;
    for (int i = 0; i < 50; ++i)
      values.push_back(seq_support::Tracked(i));
    const std::size_t size_before = values.size();

    values.shrink_to_fit();
    EXPECT_EQ(size_before, values.size());
    EXPECT_EQ(0, values.front().value);
    EXPECT_EQ(49, values.back().value);
    EXPECT_EQ(static_cast<int>(size_before), seq_support::Tracked::alive());

    values.shrink_to_fit(); // 重复调用安全
    EXPECT_EQ(size_before, values.size());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:125
// B 类继承基线：max_size() 采用底层 new_allocator 口径（本库与 GCC 6.4 一致，
// 不按现行 libstdc++ 的 PTRDIFF_MAX 收窄）。测试只锁定契约写明的公式/关系与
// 稳定性，不对其它容器硬编码实现数值。
TEST(SeqBoundaries, MaxSizeInheritedBaseline)
{
  // 契约 §1.7 #125 明确写出：vector<int>::max_size() == size_t(-1)/sizeof(int)。
  cxx14::vector<int> vector_values;
  EXPECT_EQ(static_cast<std::size_t>(-1) / sizeof(int),
            vector_values.max_size());
  EXPECT_EQ(cxx14::container::allocator<int>().max_size(),
            vector_values.max_size());

  // 其余序列容器：正值、上界远大于任何可观察 size、且不随内容变化。
  cxx14::deque<int> deque_values;
  cxx14::list<int> list_values;
  cxx14::forward_list<int> forward_values;
  cxx14::array<int, 3> array_values = {{1, 2, 3}};
  EXPECT_TRUE(deque_values.max_size() > 0);
  EXPECT_TRUE(list_values.max_size() > 0);
  EXPECT_TRUE(forward_values.max_size() > 0);
  EXPECT_EQ(static_cast<std::size_t>(3), array_values.max_size());

  const std::size_t vector_before = vector_values.max_size();
  const std::size_t deque_before = deque_values.max_size();
  const std::size_t list_before = list_values.max_size();
  const std::size_t forward_before = forward_values.max_size();

  for (int i = 0; i < 100; ++i)
    {
      vector_values.push_back(i);
      deque_values.push_back(i);
      list_values.push_back(i);
      forward_values.push_front(i);
    }
  EXPECT_EQ(vector_before, vector_values.max_size());
  EXPECT_EQ(deque_before, deque_values.max_size());
  EXPECT_EQ(list_before, list_values.max_size());
  EXPECT_EQ(forward_before, forward_values.max_size());

  EXPECT_TRUE(vector_values.max_size() >= vector_values.size());
  EXPECT_TRUE(deque_values.max_size() >= deque_values.size());
  EXPECT_TRUE(list_values.max_size() >= list_values.size());
  EXPECT_TRUE(forward_values.max_size() >= 100);
}

// move-only 元素在中间位置的 erase/reallocation：按 tag 移动赋值搬移
// （契约行 41/65 的「move-only 中间位置可用」可观察语义）。
TEST(SeqBoundaries, MoveOnlyEraseAndReallocation)
{
  MoveOnlyVector vector_values;
  for (int i = 0; i < 6; ++i)
    {
      seq_support::MoveOnly value(i + 1);
      vector_values.push_back(cxx14::move(value));
    }
  vector_values.erase(vector_values.begin() + 2); // 删 3
  EXPECT_EQ(static_cast<std::size_t>(5), vector_values.size());
  EXPECT_EQ(1, vector_values[0].value);
  EXPECT_EQ(2, vector_values[1].value);
  EXPECT_EQ(4, vector_values[2].value);
  EXPECT_EQ(6, vector_values[4].value);

  MoveOnlyDeque deque_values;
  for (int i = 0; i < 5; ++i)
    {
      seq_support::MoveOnly value(i + 1);
      deque_values.push_back(cxx14::move(value));
    }
  deque_values.erase(deque_values.begin() + 1); // 删 2
  EXPECT_EQ(static_cast<std::size_t>(4), deque_values.size());
  EXPECT_EQ(1, deque_values.front().value);
  EXPECT_EQ(3, deque_values[1].value);
  EXPECT_EQ(5, deque_values.back().value);
}
