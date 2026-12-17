// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`deque` 单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.3（行 53–68，A/B 类）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::deque<int> IntDeque;
typedef cxx14::deque<seq_support::Tracked> TrackedDeque;
typedef cxx14::deque<seq_support::Multi> MultiDeque;
} // namespace

// CONTRACT: container-sequences:53
// 类型别名（随机访问迭代器 / 引用 / 分配器）。
TEST(SeqDeque, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<IntDeque::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntDeque::reference, int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntDeque::const_reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<IntDeque::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntDeque::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntDeque::allocator_type,
                              cxx14::container::allocator<int> >::value));

  IntDeque values;
  values.push_back(1);
  values.push_back(2);
  IntDeque::iterator it = values.begin();
  IntDeque::const_iterator cit = it;
  EXPECT_EQ(1, *cit);
  EXPECT_EQ(2, static_cast<int>(values.end() - values.begin()));
}

// CONTRACT: container-sequences:54
// 构造族：默认/alloc/n/(n,v)/区间/拷贝/拷贝+alloc/tag 移动 + alloc 变体。
TEST(SeqDeque, Construction)
{
  IntDeque empty;
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), empty.size());

  IntDeque allocated((IntDeque::allocator_type()));
  EXPECT_TRUE(allocated.empty());

  IntDeque counted(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), counted.size());
  for (std::size_t i = 0; i < counted.size(); ++i)
    EXPECT_EQ(0, counted[i]);

  IntDeque filled(static_cast<std::size_t>(3), 7);
  EXPECT_EQ(static_cast<std::size_t>(3), filled.size());
  EXPECT_EQ(7, filled[0]);
  EXPECT_EQ(7, filled[2]);

  IntDeque filled_alloc(static_cast<std::size_t>(2), 8,
                        IntDeque::allocator_type());
  EXPECT_EQ(8, filled_alloc[1]);

  const int source[] = {1, 2, 3};
  IntDeque from_range(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  EXPECT_EQ(3, from_range[2]);

  IntDeque from_range_alloc(source, source + 2, IntDeque::allocator_type());
  EXPECT_EQ(static_cast<std::size_t>(2), from_range_alloc.size());

  IntDeque copied(filled);
  EXPECT_EQ(filled.size(), copied.size());
  copied[0] = 70;
  EXPECT_EQ(7, filled[0]);

  IntDeque copied_alloc(filled, IntDeque::allocator_type());
  EXPECT_EQ(7, copied_alloc[0]);

  IntDeque move_source(static_cast<std::size_t>(2), 5);
  IntDeque moved(cxx14::move(move_source));
  EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
  EXPECT_EQ(5, moved[0]);
  EXPECT_TRUE(move_source.empty());
}

// CONTRACT: container-sequences:55
// operator=(const deque&) / operator=(tag)：自赋值/自移动守卫；tag 接管后源为空。
TEST(SeqDeque, Assignment)
{
  IntDeque target;
  IntDeque source(static_cast<std::size_t>(3), 4);
  target = source;
  EXPECT_EQ(source.size(), target.size());
  EXPECT_EQ(4, target[2]);

  IntDeque& self = target;
  target = self;
  EXPECT_EQ(static_cast<std::size_t>(3), target.size());

  IntDeque moved_source(static_cast<std::size_t>(2), 6);
  target = cxx14::move(moved_source);
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(6, target[1]);
  EXPECT_TRUE(moved_source.empty());

  target = cxx14::move(target); // 自 tag 赋值安全
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(6, target[0]);
}

// CONTRACT: container-sequences:56
// assign(n, v) / assign(first, last)：替换内容（整数/区间分派）。
TEST(SeqDeque, Assign)
{
  IntDeque values;
  values.push_back(1);

  values.assign(static_cast<std::size_t>(5), 2);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(2, values[0]);
  EXPECT_EQ(2, values[4]);

  const int source[] = {3, 4, 5};
  values.assign(source, source + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(3, values[0]);
  EXPECT_EQ(5, values[2]);

  values.assign(source, source); // 空区间
  EXPECT_TRUE(values.empty());

  values.assign(source, source + 2);
  IntDeque other(values);
  values.assign(other.begin(), other.end());
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(4, values[1]);
}

// CONTRACT: container-sequences:57
// at / operator[] / front / back（const 两套）；at 越界抛 out_of_range。
TEST(SeqDeque, ElementAccess)
{
  IntDeque values;
  values.push_back(10);
  values.push_back(20);
  values.push_back(30);

  EXPECT_EQ(10, values.at(0));
  EXPECT_EQ(30, values.at(2));
  values.at(1) = 21;
  EXPECT_EQ(21, values[1]);

  values[0] = 11;
  EXPECT_EQ(11, values[0]);
  EXPECT_EQ(11, values.front());
  EXPECT_EQ(30, values.back());

  const IntDeque& const_values = values;
  EXPECT_EQ(11, const_values.at(0));
  EXPECT_EQ(11, const_values[0]);
  EXPECT_EQ(11, const_values.front());
  EXPECT_EQ(30, const_values.back());

  EXPECT_THROW(values.at(3), std::out_of_range);
  EXPECT_THROW(const_values.at(3), std::out_of_range);
}

// CONTRACT: container-sequences:58
// 8 个迭代器入口；随机访问算术（跨块）；两端插入不使中间迭代器失效的可观察语义。
TEST(SeqDeque, Iterators)
{
  IntDeque values;
  for (int i = 1; i <= 4; ++i)
    values.push_back(i);

  EXPECT_EQ(1, *values.begin());
  EXPECT_EQ(4, *(values.end() - 1));
  EXPECT_EQ(4, static_cast<int>(values.end() - values.begin()));
  EXPECT_EQ(3, *(values.begin() + 2));
  EXPECT_TRUE(values.begin() == values.cbegin());
  EXPECT_TRUE(values.end() == values.cend());
  EXPECT_EQ(4, *values.rbegin());
  EXPECT_EQ(1, *(values.rend() - 1));
  EXPECT_TRUE(values.rbegin() == values.crbegin());
  EXPECT_TRUE(values.rend() == values.crend());
  EXPECT_EQ(4, static_cast<int>(values.rend() - values.rbegin()));

  const IntDeque& const_values = values;
  EXPECT_EQ(1, *const_values.begin());
  EXPECT_EQ(4, *const_values.rbegin());
  EXPECT_EQ(4, static_cast<int>(const_values.cend() - const_values.cbegin()));

  // 跨块算术：构造超过一个节点的元素数（节点容量按 sizeof(T) 计算）。
  IntDeque large;
  const std::size_t count = 1000;
  for (std::size_t i = 0; i < count; ++i)
    large.push_back(static_cast<int>(i));
  EXPECT_EQ(static_cast<std::ptrdiff_t>(count), large.end() - large.begin());
  EXPECT_EQ(0, large[0]);
  EXPECT_EQ(999, large[count - 1]);
  EXPECT_EQ(500, *(large.begin() + 500));
  EXPECT_EQ(499, *(large.end() - 501));

  int sum = 0;
  for (IntDeque::const_iterator it = large.cbegin(); it != large.cend(); ++it)
    sum += (*it) % 2;
  EXPECT_EQ(500, sum);
}

// CONTRACT: container-sequences:59
// size/max_size/empty（deque 无 capacity/reserve/data —— 由负向用例证明不提供）。
TEST(SeqDeque, CapacityQueries)
{
  IntDeque values;
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  EXPECT_TRUE(values.max_size() > 0);

  values.push_back(1);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_TRUE(values.max_size() >= values.size());

  values.push_front(0);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(0, values.front());
  EXPECT_EQ(1, values.back());
}

// CONTRACT: container-sequences:60
// shrink_to_fit()：非绑定请求；内容保持（元素搬运为拷贝语义）、空容器安全。
TEST(SeqDeque, ShrinkToFit)
{
  IntDeque values;
  for (int i = 0; i < 100; ++i)
    values.push_back(i);

  values.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(99, values[99]);

  IntDeque empty;
  empty.shrink_to_fit();
  EXPECT_TRUE(empty.empty());

  IntDeque small(static_cast<std::size_t>(2), 3);
  small.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(2), small.size());
  EXPECT_EQ(3, small[1]);
}

// CONTRACT: container-sequences:61
// push_back / push_front（拷贝 + tag 载体）：两端追加、分块边界快/慢路径。
TEST(SeqDeque, PushBackAndFront)
{
  IntDeque values;
  values.push_back(1);
  values.push_front(0);
  values.push_back(2);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(1, values[1]);
  EXPECT_EQ(2, values[2]);

  // 跨节点边界：两端各压入超过一个节点的元素。
  const std::size_t count = 600;
  for (std::size_t i = 0; i < count; ++i)
    {
      values.push_back(static_cast<int>(1000 + i));
      values.push_front(static_cast<int>(i));
    }
  EXPECT_EQ(static_cast<std::size_t>(3 + 2 * count), values.size());
  EXPECT_EQ(static_cast<int>(count - 1), values.front());
  EXPECT_EQ(static_cast<int>(1000 + count - 1), values.back());

  // tag 载体：Tracked 走移动入口（含节点边界慢路径）。
  seq_support::Tracked::reset();
  {
    TrackedDeque tracked;
    for (int i = 0; i < 200; ++i)
      {
        seq_support::Tracked back(i);
        tracked.push_back(cxx14::move(back));
        EXPECT_EQ(seq_support::Tracked::moved_from, back.value);

        seq_support::Tracked front(-i);
        tracked.push_front(cxx14::move(front));
        EXPECT_EQ(seq_support::Tracked::moved_from, front.value);
      }
    EXPECT_EQ(static_cast<std::size_t>(400), tracked.size());
    EXPECT_EQ(-199, tracked.front().value);
    EXPECT_EQ(199, tracked.back().value);
    EXPECT_TRUE(seq_support::Tracked::moves() >= 400);
    EXPECT_EQ(400, seq_support::Tracked::alive());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:62
// pop_back / pop_front：两端删除并析构元素。
TEST(SeqDeque, PopBackAndFront)
{
  seq_support::Tracked::reset();
  TrackedDeque values;
  values.push_back(seq_support::Tracked(1));
  values.push_back(seq_support::Tracked(2));
  values.push_back(seq_support::Tracked(3));
  EXPECT_EQ(3, seq_support::Tracked::alive());

  values.pop_back();
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(2, seq_support::Tracked::alive());
  EXPECT_EQ(2, values.back().value);

  values.pop_front();
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(1, seq_support::Tracked::alive());
  EXPECT_EQ(2, values.front().value);

  values.pop_back();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:63
// emplace_back/emplace_front/emplace(pos) 0~8 元：原位构造（pos 版返回 iterator）。
TEST(SeqDeque, EmplaceArityMatrix)
{
  MultiDeque values;
  values.emplace_back();
  values.emplace_front();
  values.emplace_back(1);
  values.emplace_front(1, 2);
  values.emplace_back(1, 2, 3);
  values.emplace_front(1, 2, 3, 4);
  values.emplace_back(1, 2, 3, 4, 5);
  values.emplace_front(1, 2, 3, 4, 5, 6);
  values.emplace_back(1, 2, 3, 4, 5, 6, 7);
  values.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(10), values.size());
  EXPECT_EQ(8, values.front().argc);
  EXPECT_EQ(7, values.back().argc);
  EXPECT_EQ(8, values.front().v7);

  MultiDeque::iterator inserted = values.emplace(values.begin() + 1, 41, 42);
  EXPECT_EQ(2, inserted->argc);
  EXPECT_EQ(41, inserted->v0);
  EXPECT_EQ(42, inserted->v1);
  EXPECT_EQ(static_cast<std::size_t>(11), values.size());
  EXPECT_EQ(1, inserted - values.begin());

  inserted = values.emplace(values.end()); // 末尾 pos 版
  EXPECT_EQ(0, inserted->argc);
  inserted = values.emplace(values.begin()); // 首端 pos 版
  EXPECT_EQ(0, inserted->argc);
}

// CONTRACT: container-sequences:64
// insert(pos, v) / insert(pos, n, v) / insert(pos, first, last) / insert(pos, tag)：
// 首/中/尾插入，返回指向首个插入元素的 iterator；tag 载体走移动入口。
TEST(SeqDeque, InsertVariants)
{
  IntDeque values;
  values.push_back(1);
  values.push_back(2);

  IntDeque::iterator inserted = values.insert(values.begin() + 1, 9);
  EXPECT_EQ(9, *inserted);
  EXPECT_EQ(1, inserted - values.begin());
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());

  inserted = values.insert(values.begin(), 0); // 首端
  EXPECT_EQ(0, *inserted);
  inserted = values.insert(values.end(), 8); // 尾端
  EXPECT_EQ(8, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(0, values.front());
  EXPECT_EQ(8, values.back());

  inserted = values.insert(values.begin() + 2, 2, 7); // 填充
  EXPECT_EQ(7, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(7), values.size());

  const int extra[] = {51, 52};
  inserted = values.insert(values.begin() + 1, extra, extra + 2); // 区间
  EXPECT_EQ(51, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(9), values.size());
  EXPECT_EQ(51, values[1]);
  EXPECT_EQ(52, values[2]);

  inserted = values.insert(values.begin(), extra, extra); // 空区间 no-op
  EXPECT_TRUE(values.begin() == inserted);
  EXPECT_EQ(static_cast<std::size_t>(9), values.size());

  // tag 载体插入：Tracked 走移动入口（源被搬空）。
  seq_support::Tracked::reset();
  {
    TrackedDeque tracked;
    tracked.push_back(seq_support::Tracked(1));
    tracked.push_back(seq_support::Tracked(3));
    seq_support::Tracked carrier(2);
    const int moves_before = seq_support::Tracked::moves();
    TrackedDeque::iterator at =
        tracked.insert(tracked.begin() + 1, cxx14::move(carrier));
    EXPECT_EQ(2, at->value);
    EXPECT_TRUE(seq_support::Tracked::moves() > moves_before);
    EXPECT_EQ(seq_support::Tracked::moved_from, carrier.value);
    EXPECT_EQ(static_cast<std::size_t>(3), tracked.size());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive()); // 含被移走的 carrier，全部析构
  seq_support::Tracked::reset();
}

// CONTRACT: container-sequences:65
// erase(pos) / erase(first, last)：单点/区间删除，返回后继 iterator。
TEST(SeqDeque, Erase)
{
  IntDeque values;
  for (int i = 1; i <= 6; ++i)
    values.push_back(i);

  IntDeque::iterator next = values.erase(values.begin() + 1); // 删 2
  EXPECT_EQ(3, *next);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());

  next = values.erase(values.end() - 1); // 删尾部
  EXPECT_TRUE(values.end() == next);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());

  next = values.erase(values.begin(), values.begin() + 2); // 删 1,3
  EXPECT_EQ(4, *next);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(4, values[0]);
  EXPECT_EQ(5, values[1]);

  next = values.erase(values.begin(), values.begin()); // 空区间
  EXPECT_TRUE(values.begin() == next);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  next = values.erase(values.begin(), values.end()); // 全清
  EXPECT_TRUE(values.end() == next);
  EXPECT_TRUE(values.empty());
}

// CONTRACT: container-sequences:66
// resize(n) / resize(n, v)：增删到 n（默认/拷贝填充）。
TEST(SeqDeque, Resize)
{
  IntDeque values;
  values.push_back(1);
  values.push_back(2);

  values.resize(static_cast<std::size_t>(5));
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(0, values[2]);
  EXPECT_EQ(0, values[4]);

  values.resize(static_cast<std::size_t>(2));
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);

  values.resize(static_cast<std::size_t>(2)); // 等长
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  values.resize(static_cast<std::size_t>(4), 7);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(7, values[2]);
  EXPECT_EQ(7, values[3]);

  seq_support::Tracked::reset();
  {
    TrackedDeque tracked;
    tracked.resize(static_cast<std::size_t>(3));
    EXPECT_EQ(3, seq_support::Tracked::alive());
    tracked.resize(static_cast<std::size_t>(1));
    EXPECT_EQ(1, seq_support::Tracked::alive());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:67
// clear() / swap(deque&) / 自由 swap。
TEST(SeqDeque, ClearAndSwap)
{
  IntDeque values;
  values.push_back(1);
  values.push_back(2);
  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), values.size());
  values.clear(); // 空容器再 clear

  IntDeque lhs;
  lhs.push_back(1);
  IntDeque rhs;
  rhs.push_back(2);
  rhs.push_back(3);

  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(2), lhs.size());
  EXPECT_EQ(2, lhs[0]);
  EXPECT_EQ(static_cast<std::size_t>(1), rhs.size());
  EXPECT_EQ(1, rhs[0]);

  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(2, rhs[0]);

  IntDeque empty;
  empty.swap(lhs);
  EXPECT_TRUE(lhs.empty());
  EXPECT_EQ(static_cast<std::size_t>(1), empty.size());
}

// CONTRACT: container-sequences:68
// 比较运算：逐元素字典序，六个运算符。
TEST(SeqDeque, Comparisons)
{
  IntDeque abc;
  abc.push_back(1);
  abc.push_back(2);
  abc.push_back(3);
  IntDeque abc_again(abc);
  IntDeque abd(abc);
  abd[2] = 4;
  IntDeque prefix;
  prefix.push_back(1);
  prefix.push_back(2);

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_TRUE(prefix < abc);
  EXPECT_TRUE(abc > prefix);
  EXPECT_FALSE(abd < abc);

  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(prefix <= abc);
  EXPECT_TRUE(abc >= prefix);
  EXPECT_TRUE(abd >= abc);
  EXPECT_FALSE(abc <= prefix);
}

// ===========================================================================
// 覆盖率补充：节点边界 emplace 元数矩阵 / 迭代器全运算 / 分配失败回滚 /
// insert/erase 边界决策点。
// ===========================================================================

TEST(SeqDequeCoverage, EmplaceArityBoundaryBackPaths)
{
  MultiDeque d0;
  for (int i = 0; i < 20; ++i)
    d0.emplace_back();
  EXPECT_EQ(static_cast<std::size_t>(20), d0.size());

  MultiDeque d1;
  for (int i = 0; i < 20; ++i)
    d1.emplace_back(1);
  EXPECT_EQ(1, d1.back().argc);

  MultiDeque d2;
  for (int i = 0; i < 20; ++i)
    d2.emplace_back(1, 2);
  EXPECT_EQ(2, d2.back().argc);

  MultiDeque d3;
  for (int i = 0; i < 20; ++i)
    d3.emplace_back(1, 2, 3);
  EXPECT_EQ(3, d3.back().argc);

  MultiDeque d4;
  for (int i = 0; i < 20; ++i)
    d4.emplace_back(1, 2, 3, 4);
  EXPECT_EQ(4, d4.back().argc);

  MultiDeque d5;
  for (int i = 0; i < 20; ++i)
    d5.emplace_back(1, 2, 3, 4, 5);
  EXPECT_EQ(5, d5.back().argc);

  MultiDeque d6;
  for (int i = 0; i < 20; ++i)
    d6.emplace_back(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, d6.back().argc);

  MultiDeque d7;
  for (int i = 0; i < 20; ++i)
    d7.emplace_back(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, d7.back().argc);

  MultiDeque d8;
  for (int i = 0; i < 20; ++i)
    d8.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, d8.back().argc);
}

TEST(SeqDequeCoverage, EmplaceArityBoundaryFrontPaths)
{
  MultiDeque d0;
  for (int i = 0; i < 20; ++i)
    d0.emplace_front();
  EXPECT_EQ(0, d0.front().argc);

  MultiDeque d1;
  for (int i = 0; i < 20; ++i)
    d1.emplace_front(1);
  EXPECT_EQ(1, d1.front().argc);

  MultiDeque d2;
  for (int i = 0; i < 20; ++i)
    d2.emplace_front(1, 2);
  EXPECT_EQ(2, d2.front().argc);

  MultiDeque d3;
  for (int i = 0; i < 20; ++i)
    d3.emplace_front(1, 2, 3);
  EXPECT_EQ(3, d3.front().argc);

  MultiDeque d4;
  for (int i = 0; i < 20; ++i)
    d4.emplace_front(1, 2, 3, 4);
  EXPECT_EQ(4, d4.front().argc);

  MultiDeque d5;
  for (int i = 0; i < 20; ++i)
    d5.emplace_front(1, 2, 3, 4, 5);
  EXPECT_EQ(5, d5.front().argc);

  MultiDeque d6;
  for (int i = 0; i < 20; ++i)
    d6.emplace_front(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, d6.front().argc);

  MultiDeque d7;
  for (int i = 0; i < 20; ++i)
    d7.emplace_front(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, d7.front().argc);

  MultiDeque d8;
  for (int i = 0; i < 20; ++i)
    d8.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, d8.front().argc);
}

TEST(SeqDequeCoverage, EmplacePositionBoundaryPaths)
{
  MultiDeque values;
  for (int i = 0; i < 20; ++i)
    values.emplace_back(i);

  // pos == begin / end / middle，0~8 元各路径。
  values.emplace(values.begin());
  values.emplace(values.begin(), 1);
  values.emplace(values.begin(), 1, 2);
  values.emplace(values.begin(), 1, 2, 3);
  values.emplace(values.begin(), 1, 2, 3, 4);
  values.emplace(values.begin(), 1, 2, 3, 4, 5);
  values.emplace(values.begin(), 1, 2, 3, 4, 5, 6);
  values.emplace(values.begin(), 1, 2, 3, 4, 5, 6, 7);
  values.emplace(values.begin(), 1, 2, 3, 4, 5, 6, 7, 8);

  values.emplace(values.end());
  values.emplace(values.end(), 1, 2);
  values.emplace(values.end(), 1, 2, 3, 4, 5);

  MultiDeque::iterator middle = values.begin() + 10;
  MultiDeque::iterator inserted = values.emplace(middle, 1, 2, 3);
  EXPECT_EQ(3, inserted->argc);
  EXPECT_TRUE(values.size() >= 20);
}

TEST(SeqDequeCoverage, PopAtNodeBoundaries)
{
  IntDeque values;
  for (int i = 0; i < 300; ++i)
    values.push_back(i);
  EXPECT_EQ(static_cast<std::size_t>(300), values.size());
  for (int i = 299; i >= 0; --i)
    {
      EXPECT_EQ(i, values.back());
      values.pop_back();
    }
  EXPECT_TRUE(values.empty());

  for (int i = 0; i < 300; ++i)
    values.push_front(i);
  EXPECT_EQ(static_cast<std::size_t>(300), values.size());
  for (int i = 299; i >= 0; --i)
    {
      EXPECT_EQ(i, values.front());
      values.pop_front();
    }
  EXPECT_TRUE(values.empty());
}

TEST(SeqDequeCoverage, IteratorArithmeticAllOperations)
{
  IntDeque values;
  for (int i = 0; i < 200; ++i)
    values.push_back(i);

  IntDeque::iterator it = values.begin();
  EXPECT_EQ(0, *it);
  EXPECT_EQ(150, *(it + 150));
  EXPECT_EQ(3, it[3]);

  IntDeque::iterator advanced = it;
  advanced += 100;
  EXPECT_EQ(100, *advanced);
  EXPECT_EQ(100, advanced - it);
  EXPECT_EQ(-100, it - advanced);
  advanced -= 30;
  EXPECT_EQ(70, *advanced);
  EXPECT_TRUE(it < advanced);
  EXPECT_TRUE(it <= advanced);
  EXPECT_TRUE(advanced > it);
  EXPECT_TRUE(advanced >= it);
  EXPECT_TRUE(it != advanced);
  EXPECT_FALSE(it == advanced);

  IntDeque::iterator copy = advanced;
  ++copy;
  EXPECT_EQ(71, *copy);
  copy++;
  EXPECT_EQ(72, *copy);
  --copy;
  EXPECT_EQ(71, *copy);
  copy--;
  EXPECT_EQ(70, *copy);

  // const_iterator 转换与跨节点算术。
  IntDeque::const_iterator cit = values.begin() + 10;
  EXPECT_EQ(10, *cit);
  cit += 189;
  EXPECT_EQ(199, *cit);
  EXPECT_EQ(199, *(values.cend() - 1));
  EXPECT_EQ(200, values.cend() - values.cbegin());

  // 默认构造迭代器与相等性。
  IntDeque::iterator default_a;
  IntDeque::iterator default_b;
  EXPECT_TRUE(default_a == default_b);
}

TEST(SeqDequeCoverage, BaseAllocationFailures)
{
  typedef seq_support::IdAlloc<int> Alloc;
  typedef cxx14::deque<int, Alloc> IdDeque;
  seq_support::AllocStats::reset();

  // map 分配失败：_M_initialize_map 的第一段回滚。
  seq_support::AllocStats::fail_after() = 0;
  EXPECT_THROW(IdDeque map_failure(static_cast<std::size_t>(10)),
               std::bad_alloc);
  seq_support::AllocStats::fail_after() = -1;

  // 节点分配失败：map 已分配，节点分配中途抛出。
  seq_support::AllocStats::fail_after() = 1;
  EXPECT_THROW(IdDeque node_failure(static_cast<std::size_t>(80)),
               std::bad_alloc);
  seq_support::AllocStats::fail_after() = -1;

  seq_support::AllocStats::reset();
  {
    IdDeque healthy(static_cast<std::size_t>(8));
    EXPECT_EQ(static_cast<std::size_t>(8), healthy.size());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqDequeCoverage, TagMoveConstructorAllocatorRollback)
{
  typedef seq_support::IdAlloc<seq_support::Thrower> Alloc;
  typedef cxx14::deque<seq_support::Thrower, Alloc> ThrowerDeque;
  seq_support::AllocStats::reset();
  {
    seq_support::Thrower::reset(1000, 1000);
    ThrowerDeque source(Alloc(1));
    source.push_back(seq_support::Thrower(1));
    source.push_back(seq_support::Thrower(2));
    seq_support::Thrower::reset(0, 0);
    EXPECT_THROW(ThrowerDeque moved(cxx14::move(source), Alloc(2)),
                 std::runtime_error);
  }
  seq_support::Thrower::reset(1000, 1000);
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqDequeCoverage, ResizeWithValueShrink)
{
  IntDeque values;
  for (int i = 1; i <= 20; ++i)
    values.push_back(i);

  values.resize(static_cast<std::size_t>(3), 99);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(1, values.front());
  EXPECT_EQ(3, values.back());
}

TEST(SeqDequeCoverage, AssignRangesAndIntegers)
{
  IntDeque values;
  values.push_back(9);

  const int source[] = {1, 2, 3, 4, 5};
  values.assign(source, source + 5); // 区间增长
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  values.assign(source, source + 2); // 区间收缩
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  values.assign(source + 2, source + 2); // 空区间
  EXPECT_TRUE(values.empty());

  values.assign(static_cast<std::size_t>(30), 7); // 填充增长
  EXPECT_EQ(static_cast<std::size_t>(30), values.size());
  values.assign(static_cast<std::size_t>(2), 8); // 填充收缩
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  IntDeque other(values);
  values.assign(other.begin(), other.end());
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

TEST(SeqDequeCoverage, InsertAtBoundariesAndReallocation)
{
  IntDeque values;
  for (int i = 0; i < 100; ++i)
    values.push_back(i);

  values.insert(values.begin(), -1); // 首端
  EXPECT_EQ(-1, values.front());
  values.insert(values.end(), 100); // 尾端
  EXPECT_EQ(100, values.back());
  values.insert(values.begin() + 50, 5000); // 中间

  values.insert(values.begin(), static_cast<std::size_t>(3), -2); // fill 首端
  values.insert(values.end(), static_cast<std::size_t>(3), 101); // fill 尾端
  values.insert(values.begin() + 10, static_cast<std::size_t>(3), 777); // fill 中间

  const int extra[] = {41, 42, 43};
  values.insert(values.begin(), extra, extra + 3); // range 首端
  values.insert(values.end(), extra, extra + 2); // range 尾端
  values.insert(values.begin() + 20, extra, extra + 3); // range 中间
  values.insert(values.begin(), extra, extra); // 空区间

  seq_support::Tracked::reset();
  {
    cxx14::deque<seq_support::Tracked> tracked;
    tracked.push_back(seq_support::Tracked(1));
    tracked.push_back(seq_support::Tracked(3));
    seq_support::Tracked carrier(2);
    tracked.insert(tracked.begin(), cxx14::move(carrier));
    EXPECT_EQ(2, tracked.front().value);
    seq_support::Tracked tail(4);
    tracked.insert(tracked.end(), cxx14::move(tail));
    EXPECT_EQ(4, tracked.back().value);
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

TEST(SeqDequeCoverage, EraseAtBoundaries)
{
  IntDeque values;
  for (int i = 0; i < 100; ++i)
    values.push_back(i);

  values.erase(values.begin()); // 首端
  EXPECT_EQ(1, values.front());
  values.erase(values.end() - 1); // 尾端
  EXPECT_EQ(98, values.back());
  values.erase(values.begin() + 40); // 中间
  EXPECT_EQ(static_cast<std::size_t>(97), values.size());

  values.erase(values.begin(), values.begin() + 10); // 区间首端
  EXPECT_EQ(11, values.front());
  values.erase(values.end() - 5, values.end()); // 区间尾端
  EXPECT_EQ(static_cast<std::size_t>(82), values.size());

  const std::size_t before = values.size();
  values.erase(values.begin() + 5, values.begin() + 5); // 空区间
  EXPECT_EQ(before, values.size());
  values.erase(values.begin(), values.end()); // 全清
  EXPECT_TRUE(values.empty());
}

TEST(SeqDequeCoverage, ShrinkToFitVariants)
{
  IntDeque values;
  for (int i = 0; i < 500; ++i)
    values.push_back(i);
  values.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(500), values.size());
  EXPECT_EQ(0, values.front());
  EXPECT_EQ(499, values.back());

  IntDeque empty;
  empty.shrink_to_fit();
  EXPECT_TRUE(empty.empty());

  IntDeque single(static_cast<std::size_t>(1), 5);
  single.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(1), single.size());
  EXPECT_EQ(5, single.front());
}

// 覆盖率补充（第二轮）：middle 位置 emplace 0~8 元（_M_insert_aux_value 路径）。
TEST(SeqDequeCoverage2, EmplaceMiddleAllArities)
{
  MultiDeque values;
  for (int i = 0; i < 10; ++i)
    values.emplace_back(i);

  MultiDeque::iterator middle = values.begin() + 4;
  MultiDeque::iterator inserted = values.emplace(middle); // 0 元
  EXPECT_EQ(0, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1); // 1 元
  EXPECT_EQ(1, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2);
  EXPECT_EQ(2, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3);
  EXPECT_EQ(3, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3, 4);
  EXPECT_EQ(4, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3, 4, 5);
  EXPECT_EQ(5, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, inserted->argc);
  inserted = values.emplace(values.begin() + 2, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, inserted->argc);
  EXPECT_TRUE(values.size() >= 19);
}

// ---------------------------------------------------------------------------
// emplace(pos, ...) 在 end() 处的 1/3/4/6/7/8 元重载（此前只覆盖 begin 侧）。
// ---------------------------------------------------------------------------
TEST(SeqDequeCoverage3, EmplaceAtEndAllArities)
{
  MultiDeque values;
  for (int i = 0; i < 10; ++i)
    values.push_back(seq_support::Multi());

  MultiDeque::iterator inserted = values.emplace(values.end(), 1);
  EXPECT_EQ(1, inserted->argc);
  EXPECT_TRUE(inserted == values.end() - 1);

  inserted = values.emplace(values.end(), 1, 2, 3);
  EXPECT_EQ(3, inserted->argc);
  inserted = values.emplace(values.end(), 1, 2, 3, 4);
  EXPECT_EQ(4, inserted->argc);
  inserted = values.emplace(values.end(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, inserted->argc);
  inserted = values.emplace(values.end(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, inserted->argc);
  inserted = values.emplace(values.end(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, inserted->argc);
  EXPECT_EQ(static_cast<std::size_t>(16), values.size());
}
