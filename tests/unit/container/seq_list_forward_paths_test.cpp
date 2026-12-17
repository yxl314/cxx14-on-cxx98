// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`list` / `forward_list` 覆盖率缺口（决策点短臂）单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.4/§1.5（A/B 类）的
// tag 移动、splice/merge/sort 边界与比较语义；只经公开聚合头，纯 C++98 + gtest。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"

namespace
{

typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;

struct Descending
{
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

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

// ---------------------------------------------------------------------------
// list tag 移动构造/赋值：空源 → _M_steal_nodes 的「源为空」防御臂（no-op）。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ListTagMoveFromEmpty)
{
  IntList empty;
  IntList moved(cxx14::move(empty));
  EXPECT_TRUE(moved.empty());
  EXPECT_TRUE(empty.empty());

  // 非空源的 tag 移动（对照：节点被整体窃取，源变空）。
  IntList source;
  source.push_back(7);
  source.push_back(8);
  IntList stolen(cxx14::move(source));
  EXPECT_EQ(static_cast<std::size_t>(2), stolen.size());
  EXPECT_EQ(7, stolen.front());
  EXPECT_TRUE(source.empty());
}

// ---------------------------------------------------------------------------
// list::splice(position, x, first, last)：空区间（no-op）与同表区间 splice 的两个
// 决策臂（__first != __last、this != &x）。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ListSpliceRangeArms)
{
  IntList values;
  for (int i = 0; i < 5; ++i)
    values.push_back(i);

  IntList source;
  source.push_back(9);
  source.push_back(8);

  IntList::iterator position = values.begin();
  ++position;
  IntList::const_iterator same = source.begin();
  values.splice(position, source, same, same); // 空区间：no-op
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(static_cast<std::size_t>(2), source.size());

  // 同表区间 splice（this == &x 臂）：把首元素搬到尾部。
  IntList::const_iterator first = values.begin();
  IntList::const_iterator last = first;
  ++last;
  values.splice(values.end(), values, first, last);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(0, values.back());

  // 跨表区间 splice（this != &x 臂）。
  IntList::const_iterator source_first = source.begin();
  IntList::const_iterator source_last = source.end();
  values.splice(values.begin(), source, source_first, source_last);
  EXPECT_EQ(static_cast<std::size_t>(7), values.size());
  EXPECT_TRUE(source.empty());
}

// ---------------------------------------------------------------------------
// list 相等比较的 while/return 全部短路臂：等长相等 / x 先耗尽 / y 先耗尽 /
// 元素不等提前退出。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ListEqualityArms)
{
  IntList one;
  one.push_back(1);
  IntList one_two;
  one_two.push_back(1);
  one_two.push_back(2);
  IntList one_three;
  one_three.push_back(1);
  one_three.push_back(3);

  EXPECT_TRUE(one == IntList(one));
  EXPECT_FALSE(one == one_two);   // x 先耗尽 -> return 的第二操作数不求值
  EXPECT_FALSE(one_two == one);   // y 先耗尽
  EXPECT_FALSE(one_two == one_three); // 元素不等提前退出
}

// ---------------------------------------------------------------------------
// list::swap 的「this 空 / 对方非空」臂（_List_node_base::swap 的 else-if 分支）。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ListSwapEmptyArms)
{
  IntList empty;
  IntList nonempty;
  nonempty.push_back(1);
  nonempty.push_back(2);

  empty.swap(nonempty);
  EXPECT_EQ(static_cast<std::size_t>(2), empty.size());
  EXPECT_TRUE(nonempty.empty());
  EXPECT_EQ(1, empty.front());

  IntList empty_a;
  IntList empty_b;
  empty_a.swap(empty_b); // 双方空：无操作
  EXPECT_TRUE(empty_a.empty());
  EXPECT_TRUE(empty_b.empty());

  IntList one;
  one.push_back(3);
  IntList two;
  two.push_back(4);
  one.swap(two); // 双方非空
  EXPECT_EQ(3, two.front());
  EXPECT_EQ(4, one.front());
}

// ---------------------------------------------------------------------------
// forward_list tag 移动赋值：分配器相等（O(1) 窃取节点）分支与空源。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ForwardListTagMoveAssignEqualAllocator)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::forward_list<int, Alloc> IdForwardList;
  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    source.push_front(1);
    source.push_front(2);
    IdForwardList target(Alloc(1));
    target.push_front(9);

    target = cxx14::move(source); // 分配器相等：clear + 窃取节点
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
    EXPECT_EQ(2, target.front());
    EXPECT_TRUE(source.empty());

    IdForwardList empty_source(Alloc(1));
    target = cxx14::move(empty_source);
    EXPECT_TRUE(target.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  // 分配器不等：目标按自身 allocator 逐元素搬入；源保持有效（元素被移出但节点
  // 不释放，与 std 的可观察语义一致）。
  seq_support::AllocStats::reset();
  {
    IdForwardList source(Alloc(1));
    source.push_front(1);
    source.push_front(2);
    IdForwardList target(Alloc(2));
    target.push_front(9);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target));
    EXPECT_EQ(2, target.front());
    EXPECT_EQ(2, target.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), forward_length(source));
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// ---------------------------------------------------------------------------
// forward_list::assign(n, val) 收缩臂（先改写 n 个，再 erase_after 掉多余尾段）。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ForwardListAssignShrink)
{
  IntForwardList values;
  for (int i = 5; i >= 1; --i)
    values.push_front(i); // 1..5
  EXPECT_EQ(static_cast<std::size_t>(5), forward_length(values));

  values.assign(static_cast<std::size_t>(2), 9);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(9, values.front());

  // 等长：while 覆盖完 n 个元素后 __curr 恰好到 end（erase 分支不进入）。
  values.assign(static_cast<std::size_t>(2), 7);
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
  EXPECT_EQ(7, values.front());

  // 增长臂（对照）。
  values.assign(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), forward_length(values));
  EXPECT_EQ(7, values.front());
}

// ---------------------------------------------------------------------------
// forward_list::splice_after 的单元素形态：i 为末元素（++i == end）的 no-op
// 防御臂与 pos == j 的 no-op 守卫臂。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ForwardListSpliceAfterGuards)
{
  IntForwardList values;
  values.push_front(3);
  values.push_front(2);
  values.push_front(1);

  // i 指向末元素：++i == end -> 无可搬移元素，no-op。
  IntForwardList::iterator last = values.begin();
  ++last;
  ++last;
  values.splice_after(values.before_begin(), values, last);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  // pos == j：位置恰为待搬移元素自身 -> no-op。
  IntForwardList::iterator first = values.begin();
  IntForwardList::iterator second = first;
  ++second;
  values.splice_after(second, values, first);
  EXPECT_EQ(static_cast<std::size_t>(3), forward_length(values));

  // 正常单元素搬移（对照：i 后继元素被搬到目标位置之后）。
  IntForwardList target;
  target.push_front(9);
  values.splice_after(target.before_begin(), values, values.before_begin());
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(target)); // 9 + 搬来的 1
  EXPECT_EQ(1, target.front());
  EXPECT_EQ(9, *(++target.begin()));
  EXPECT_EQ(static_cast<std::size_t>(2), forward_length(values));
}

// ---------------------------------------------------------------------------
// forward_list 相等比较的 while/return 全部短路臂。
// ---------------------------------------------------------------------------
TEST(SeqListForwardPaths, ForwardListEqualityArms)
{
  IntForwardList empty;
  IntForwardList one;
  one.push_front(1);
  IntForwardList one_two;
  one_two.push_front(2);
  one_two.push_front(1);
  IntForwardList one_three;
  one_three.push_front(3);
  one_three.push_front(1);
  IntForwardList two_one;
  two_one.push_front(1);
  two_one.push_front(2);

  EXPECT_TRUE(empty == IntForwardList(empty));
  EXPECT_TRUE(one == IntForwardList(one));
  EXPECT_FALSE(one == one_two);   // y 先耗尽
  EXPECT_FALSE(one_two == one);   // x 先耗尽
  EXPECT_FALSE(one_two == one_three); // 元素不等提前退出
  EXPECT_FALSE(one_two == two_one);   // 首元素不等
}
