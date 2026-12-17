// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`vector` 修改器 / emplace / resize / swap / 比较。
//
// 契约来源：docs/test-contract/container-sequences.md §1.2（行 36–47，A/B 类）。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<seq_support::Tracked> TrackedVector;
typedef cxx14::vector<seq_support::Multi> MultiVector;
typedef cxx14::vector<seq_support::Thrower> ThrowerVector;
typedef cxx14::vector<seq_support::DefaultThrower> DefaultThrowerVector;
} // namespace

// CONTRACT: container-sequences:36
// insert(const_iterator pos, const T&)：末尾/中间插入；返回指向新元素的 iterator；
// 单元素插入提供强异常保证。
TEST(SeqVector, InsertSingle)
{
  IntVector values;
  values.push_back(1);
  values.push_back(4);

  IntVector::iterator inserted = values.insert(values.begin() + 1, 3);
  EXPECT_EQ(3, *inserted);
  EXPECT_EQ(1, inserted - values.begin());
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(3, values[1]);
  EXPECT_EQ(4, values[2]);

  inserted = values.insert(values.end(), 5); // 末尾插入
  EXPECT_EQ(5, *inserted);
  EXPECT_EQ(values.end() - 1, inserted);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());

  inserted = values.insert(values.cbegin(), 0); // const_iterator 形态
  EXPECT_EQ(0, *inserted);
  EXPECT_EQ(0, inserted - values.begin());

  // 强异常保证：新元素拷贝构造抛出时，容器内容不变。
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector guarded;
  guarded.reserve(4);
  guarded.push_back(seq_support::Thrower(1));
  guarded.push_back(seq_support::Thrower(2));
  seq_support::Thrower::reset(0, 0); // 任何拷贝都抛
  seq_support::Thrower probe(9);
  EXPECT_THROW(guarded.insert(guarded.begin() + 1, probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(2), guarded.size());
  EXPECT_EQ(1, guarded[0].value);
  EXPECT_EQ(2, guarded[1].value);
  seq_support::Thrower::reset(1000, 1000);
}

// CONTRACT: container-sequences:37
// insert(pos, tag<T>)：C++98 载体移动插入，与 const T& / (n,v) 重载不二义。
TEST(SeqVector, InsertTagCarrier)
{
  seq_support::Tracked::reset();
  TrackedVector values;
  values.push_back(seq_support::Tracked(1));
  values.push_back(seq_support::Tracked(3));

  seq_support::Tracked carrier(2);
  const int moves_before = seq_support::Tracked::moves();
  TrackedVector::iterator inserted =
      values.insert(values.begin() + 1, cxx14::move(carrier));

  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(2, inserted->value);
  EXPECT_EQ(1, values[0].value);
  EXPECT_EQ(2, values[1].value);
  EXPECT_EQ(3, values[2].value);
  EXPECT_TRUE(seq_support::Tracked::moves() - moves_before >= 1); // 走载体入口
  EXPECT_EQ(seq_support::Tracked::moved_from, carrier.value);

  // 末尾 tag 插入同样可用（不二义）。
  seq_support::Tracked tail(4);
  inserted = values.insert(values.cend(), cxx14::move(tail));
  EXPECT_EQ(4, inserted->value);
  EXPECT_EQ(seq_support::Tracked::moved_from, tail.value);

  values.clear();
  EXPECT_EQ(2, seq_support::Tracked::alive()); // carrier/tail 是被移走的源对象
}

// CONTRACT: container-sequences:38
// insert(pos, n, v)：返回首个插入元素；n==0 返回原 pos；扩容路径与两侧分支。
TEST(SeqVector, InsertFillReturnValue)
{
  IntVector values;
  values.push_back(1);
  values.push_back(4);

  IntVector::iterator inserted = values.insert(values.begin() + 1, 2, 9);
  EXPECT_EQ(values.begin() + 1, inserted);
  EXPECT_EQ(9, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(9, values[1]);
  EXPECT_EQ(9, values[2]);
  EXPECT_EQ(4, values[3]);

  // n==0：返回原 pos，容器不变。
  const std::size_t before = values.size();
  inserted = values.insert(values.begin() + 2, 0, 7);
  EXPECT_EQ(values.begin() + 2, inserted);
  EXPECT_EQ(before, values.size());

  // 扩容路径：中间 fill 插入触发重新分配。
  IntVector growing;
  growing.push_back(1);
  inserted = growing.insert(growing.begin() + 1, 10, 5);
  EXPECT_EQ(5, *inserted);
  EXPECT_EQ(1, inserted - growing.begin());
  EXPECT_EQ(static_cast<std::size_t>(11), growing.size());
  EXPECT_EQ(1, growing[0]);
  EXPECT_EQ(5, growing[10]);
}

// CONTRACT: container-sequences:39
// insert(pos, first, last)：返回首个插入元素；空区间返回 pos；区间搬运正确。
TEST(SeqVector, InsertRangeReturnValue)
{
  IntVector values;
  values.push_back(1);
  values.push_back(2);

  const int extra[] = {7, 8};
  IntVector::iterator inserted =
      values.insert(values.begin() + 1, extra, extra + 2);
  EXPECT_EQ(values.begin() + 1, inserted);
  EXPECT_EQ(7, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(7, values[1]);
  EXPECT_EQ(8, values[2]);
  EXPECT_EQ(2, values[3]);

  // 空区间：no-op 且返回 pos。
  inserted = values.insert(values.begin() + 2, extra, extra);
  EXPECT_EQ(values.begin() + 2, inserted);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());

  // 另一容器迭代器区间。
  IntVector other;
  other.push_back(5);
  other.push_back(6);
  inserted = values.insert(values.begin(), other.begin(), other.end());
  EXPECT_EQ(5, *inserted);
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());
  EXPECT_EQ(5, values[0]);
  EXPECT_EQ(2, values[5]);
}

// CONTRACT: container-sequences:40
// emplace(pos, 0~8 元)：原位构造，返回新元素 iterator；末尾/中间两路径。
TEST(SeqVector, EmplaceArityMatrix)
{
  MultiVector values;
  MultiVector::iterator it = values.emplace(values.end());
  EXPECT_EQ(0, it->argc);
  it = values.emplace(values.end(), 1);
  EXPECT_EQ(1, it->argc);
  EXPECT_EQ(1, it->v0);
  it = values.emplace(values.end(), 1, 2);
  EXPECT_EQ(2, it->argc);
  it = values.emplace(values.end(), 1, 2, 3);
  EXPECT_EQ(3, it->argc);
  it = values.emplace(values.end(), 1, 2, 3, 4);
  EXPECT_EQ(4, it->argc);
  it = values.emplace(values.end(), 1, 2, 3, 4, 5);
  EXPECT_EQ(5, it->argc);
  it = values.emplace(values.end(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, it->argc);
  it = values.emplace(values.end(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, it->argc);
  it = values.emplace(values.end(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, it->argc);
  EXPECT_EQ(8, it->v7);
  EXPECT_EQ(static_cast<std::size_t>(9), values.size());

  // 中间位置 emplace：返回指向新元素（数组插入后 10 个元素）。
  it = values.emplace(values.begin() + 1, 41, 42);
  EXPECT_EQ(2, it->argc);
  EXPECT_EQ(41, it->v0);
  EXPECT_EQ(42, it->v1);
  EXPECT_EQ(1, it - values.begin());
  EXPECT_EQ(static_cast<std::size_t>(10), values.size());
}

// CONTRACT: container-sequences:41
// erase(pos) / erase(first, last)：单点/区间删除，返回后继 iterator。
TEST(SeqVector, Erase)
{
  IntVector values;
  for (int i = 1; i <= 5; ++i)
    values.push_back(i);

  IntVector::iterator next = values.erase(values.begin() + 1); // 删 2
  EXPECT_EQ(3, *next);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(3, values[1]);

  next = values.erase(values.end() - 1); // 删尾部，返回 end
  EXPECT_EQ(values.end(), next);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());

  next = values.erase(values.cbegin()); // const_iterator 形态
  EXPECT_EQ(3, *next);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  // 区间删除（中间段）。
  IntVector range;
  for (int i = 1; i <= 6; ++i)
    range.push_back(i);
  next = range.erase(range.begin() + 1, range.begin() + 4); // 删 2,3,4
  EXPECT_EQ(5, *next);
  EXPECT_EQ(static_cast<std::size_t>(3), range.size());
  EXPECT_EQ(1, range[0]);
  EXPECT_EQ(5, range[1]);
  EXPECT_EQ(6, range[2]);

  // 空区间 erase：no-op。
  next = range.erase(range.begin(), range.begin());
  EXPECT_EQ(range.begin(), next);
  EXPECT_EQ(static_cast<std::size_t>(3), range.size());

  // 全区间 erase 清空。
  next = range.erase(range.begin(), range.end());
  EXPECT_EQ(range.end(), next);
  EXPECT_TRUE(range.empty());
}

// CONTRACT: container-sequences:42
// push_back(const T&) / push_back(tag<T>)：追加元素（拷贝 / 载体移动）；强异常保证。
TEST(SeqVector, PushBackCopyAndTag)
{
  seq_support::Tracked::reset();
  TrackedVector values;
  seq_support::Tracked source(7);
  const int copies_before = seq_support::Tracked::copies();

  values.push_back(source);
  EXPECT_EQ(1, seq_support::Tracked::copies() - copies_before);
  EXPECT_EQ(7, values[0].value);

  const int moves_before = seq_support::Tracked::moves();
  values.push_back(cxx14::move(source));
  EXPECT_TRUE(seq_support::Tracked::moves() - moves_before >= 1);
  EXPECT_EQ(7, values[1].value);
  EXPECT_EQ(seq_support::Tracked::moved_from, source.value);

  values.clear();
  EXPECT_EQ(1, seq_support::Tracked::alive()); // source 被移走后仍存活

  // push_back 强异常保证：扩容拷贝抛出时容器不变。
  seq_support::Thrower::reset(1000, 1000);
  ThrowerVector guarded;
  guarded.reserve(1);
  guarded.push_back(seq_support::Thrower(1));
  seq_support::Thrower::reset(0, 0);
  const seq_support::Thrower probe(2);
  EXPECT_THROW(guarded.push_back(probe), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), guarded.size());
  EXPECT_EQ(1, guarded[0].value);
  seq_support::Thrower::reset(1000, 1000);
}

// CONTRACT: container-sequences:43
// emplace_back(0~8 元)：尾部原位构造；0 次元素自身拷贝（含扩容路径）。
TEST(SeqVector, EmplaceBackArityAndZeroCopies)
{
  MultiVector values;
  values.emplace_back();
  values.emplace_back(1);
  values.emplace_back(1, 2);
  values.emplace_back(1, 2, 3);
  values.emplace_back(1, 2, 3, 4);
  values.emplace_back(1, 2, 3, 4, 5);
  values.emplace_back(1, 2, 3, 4, 5, 6);
  values.emplace_back(1, 2, 3, 4, 5, 6, 7);
  values.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(static_cast<std::size_t>(9), values.size());
  for (int argc = 0; argc <= 8; ++argc)
    EXPECT_EQ(argc, values[static_cast<std::size_t>(argc)].argc);
  EXPECT_EQ(8, values[8].v7);

  // 0 次元素自身拷贝：Tracked 只有 tag 入口，扩容走载体转移。
  seq_support::Tracked::reset();
  {
    TrackedVector tracked;
    EXPECT_EQ(static_cast<std::size_t>(0), tracked.capacity());
    for (int i = 0; i < 16; ++i)
      tracked.emplace_back(i);
    EXPECT_EQ(static_cast<std::size_t>(16), tracked.size());
    EXPECT_EQ(0, seq_support::Tracked::copies()); // 扩容不拷贝元素
    EXPECT_TRUE(seq_support::Tracked::moves() > 0); // 扩容确实走载体转移
    EXPECT_EQ(16, seq_support::Tracked::alive());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:44
// pop_back()：删除末尾元素并析构。
TEST(SeqVector, PopBack)
{
  seq_support::Tracked::reset();
  TrackedVector values;
  values.push_back(seq_support::Tracked(1));
  values.push_back(seq_support::Tracked(2));
  EXPECT_EQ(2, seq_support::Tracked::alive());

  values.pop_back();
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(1, seq_support::Tracked::alive());
  EXPECT_EQ(1, values[0].value);

  values.pop_back();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(0, seq_support::Tracked::alive());
}

// CONTRACT: container-sequences:45
// resize(n) / resize(n, v)：增长/缩小/等长；缩小不改容量；失败时强保证。
TEST(SeqVector, Resize)
{
  IntVector values;
  values.push_back(1);
  values.push_back(2);
  const std::size_t capacity = values.capacity();

  values.resize(static_cast<std::size_t>(5)); // 默认填充 0
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(0, values[2]);
  EXPECT_EQ(0, values[4]);
  EXPECT_TRUE(values.capacity() >= values.size());
  EXPECT_TRUE(values.capacity() >= capacity); // 增长不缩小既有容量

  const std::size_t grown_capacity = values.capacity();
  values.resize(static_cast<std::size_t>(2)); // 缩小
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);
  EXPECT_EQ(2, values[1]);
  EXPECT_EQ(grown_capacity, values.capacity()); // 缩小不改容量

  values.resize(static_cast<std::size_t>(2)); // 等长 no-op
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());

  values.resize(static_cast<std::size_t>(4), 7); // 拷贝填充
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_EQ(7, values[2]);
  EXPECT_EQ(7, values[3]);

  // 强异常保证：默认构造抛出时容器不变。
  DefaultThrowerVector fixed;
  fixed.reserve(8);
  seq_support::DefaultThrower::reset(1); // 允许 1 次默认构造
  fixed.push_back(seq_support::DefaultThrower()); // 消耗预算
  seq_support::DefaultThrower::reset(0);          // 后续默认构造全部抛出
  EXPECT_THROW(fixed.resize(static_cast<std::size_t>(4)), std::runtime_error);
  EXPECT_EQ(static_cast<std::size_t>(1), fixed.size());
}

// CONTRACT: container-sequences:46
// swap(vector&) / 自由 swap：交换缓冲（内容互换）。
TEST(SeqVector, Swap)
{
  IntVector lhs;
  lhs.push_back(1);
  lhs.push_back(2);
  IntVector rhs;
  rhs.push_back(3);

  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_EQ(3, lhs[0]);
  EXPECT_EQ(static_cast<std::size_t>(2), rhs.size());
  EXPECT_EQ(1, rhs[0]);
  EXPECT_EQ(2, rhs[1]);

  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(2), lhs.size());
  EXPECT_EQ(1, lhs[0]);
  EXPECT_EQ(static_cast<std::size_t>(1), rhs.size());

  IntVector empty;
  IntVector full;
  full.push_back(9);
  empty.swap(full);
  EXPECT_EQ(1u, empty.size());
  EXPECT_TRUE(full.empty());
}

// CONTRACT: container-sequences:47
// 比较运算：逐元素字典序，六个运算符。
TEST(SeqVector, Comparisons)
{
  IntVector abc;
  abc.push_back(1);
  abc.push_back(2);
  abc.push_back(3);
  IntVector abc_again(abc);
  IntVector abd;
  abd.push_back(1);
  abd.push_back(2);
  abd.push_back(4);
  IntVector prefix;
  prefix.push_back(1);
  prefix.push_back(2);

  EXPECT_TRUE(abc == abc_again);
  EXPECT_FALSE(abc != abc_again);
  EXPECT_FALSE(abc == abd);
  EXPECT_TRUE(abc != abd);

  EXPECT_TRUE(abc < abd);
  EXPECT_TRUE(prefix < abc); // 前缀更短 -> 更小
  EXPECT_TRUE(abc > prefix);
  EXPECT_FALSE(abd < abc);

  EXPECT_TRUE(abc <= abc_again);
  EXPECT_TRUE(prefix <= abc);
  EXPECT_TRUE(abc >= prefix);
  EXPECT_TRUE(abd >= abc);
  EXPECT_FALSE(abc <= prefix);
}
