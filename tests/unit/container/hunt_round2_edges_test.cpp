// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 单元测试：第二轮 Bug 狩猎新增边界（max_size 溢出契约/vector<bool> 代理/
// move-only 序列操作/关联容器异常安全/自赋值与空容器边界）。
//
// 契约来源：docs/test-contract/container-sequences.md、container-associative.md
// （max_size 溢出 → length_error；vector<bool> 代理语义；异常保证；move-only 载体）。
// 只使用模块聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

#include "unit/container/seq_support_types.hpp"

namespace
{

typedef cxx14::vector<seq_support::MoveOnly> MoveOnlyVector;
typedef cxx14::list<seq_support::MoveOnly> MoveOnlyList;

// 阻断 max_size()+1 的常量传播（避免 -Walloc-size-larger-than 对库内分配表达式的
// 静态误报；该路径运行期先抛 length_error，不会真的分配）。
std::size_t next_size(std::size_t value)
{
  volatile std::size_t stored = value;
  return stored + 1;
}

struct move_only_less
{
  bool operator()(const seq_support::MoveOnly& lhs,
                  const seq_support::MoveOnly& rhs) const
  { return lhs.value < rhs.value; }
};

struct copy_failure { };
struct hash_failure { };

struct throwing_key
{
  static int alive;
  static int copies;
  static int throw_after;
  int value;

  throwing_key() : value(0) { ++alive; }
  explicit throwing_key(int value_) : value(value_) { ++alive; }
  throwing_key(const throwing_key& other) : value(other.value)
  {
    if (++copies > throw_after) throw copy_failure();
    ++alive;
  }
  ~throwing_key() { --alive; }
  throwing_key& operator=(const throwing_key& other)
  {
    if (++copies > throw_after) throw copy_failure();
    value = other.value;
    return *this;
  }
  bool operator<(const throwing_key& other) const { return value < other.value; }
};

int throwing_key::alive = 0;
int throwing_key::copies = 0;
int throwing_key::throw_after = 1000000;

struct throwing_hash
{
  static int calls;
  static int throw_after;
  std::size_t operator()(int value) const
  {
    if (++calls > throw_after) throw hash_failure();
    return static_cast<std::size_t>(value);
  }
};

int throwing_hash::calls = 0;
int throwing_hash::throw_after = 1000000;

} // namespace

// CONTRACT: container-sequences:66
TEST(ContainerHuntRound2, VectorMaxSizeOverflowThrowsLengthError)
{
  cxx14::vector<int> values;
  const std::size_t limit = values.max_size();
  EXPECT_THROW(values.reserve(next_size(limit)), std::length_error);
  EXPECT_THROW(values.resize(next_size(limit)), std::length_error);
  EXPECT_THROW(values.insert(values.begin(), next_size(limit), 1),
               std::length_error);
}

// CONTRACT: container-sequences:104
TEST(ContainerHuntRound2, VectorBoolMaxSizeOverflowThrowsLengthError)
{
  cxx14::vector<bool> values;
  const std::size_t limit = values.max_size();
  EXPECT_THROW(values.reserve(next_size(limit)), std::length_error);
  EXPECT_THROW(values.resize(next_size(limit)), std::length_error);
}

// CONTRACT: container-sequences:81
TEST(ContainerHuntRound2, VectorBoolProxyAliasingAndCrossWordEdges)
{
  cxx14::vector<bool> values(8, false);
  cxx14::vector<bool>::reference first = values[3];
  cxx14::vector<bool>::reference second = values[3];
  first = true;
  EXPECT_TRUE(static_cast<bool>(second));
  second = false;
  EXPECT_FALSE(values[3]);

  cxx14::vector<bool> empty;
  empty.flip();
  EXPECT_TRUE(empty.empty());

  cxx14::vector<bool> cross(64, false);
  cross.insert(cross.begin() + 63, true);
  ASSERT_EQ(std::size_t(65), cross.size());
  EXPECT_TRUE(cross[63]);
  EXPECT_FALSE(cross[64]);
  cross.erase(cross.begin() + 63);
  ASSERT_EQ(std::size_t(64), cross.size());
  cxx14::vector<bool> reference_bits(64, false);
  EXPECT_TRUE(cross == reference_bits);
  cross.push_back(true);
  EXPECT_TRUE(cross != reference_bits);
}

// CONTRACT: container-sequences:83
TEST(ContainerHuntRound2, VectorBoolFlipAndLargeBits)
{
  cxx14::vector<bool> values(1000000, false);
  ASSERT_EQ(std::size_t(1000000), values.size());
  for (std::size_t i = 0; i < values.size(); i += 997) values[i] = true;
  values.flip();
  std::size_t ones = 0;
  for (std::size_t i = 0; i < values.size(); ++i)
    if (values[i]) ++ones;
  EXPECT_EQ(std::size_t(1000000) - (1000000 + 996) / 997, ones);
  values.resize(500000);
  EXPECT_EQ(std::size_t(500000), values.size());
}

// CONTRACT: container-sequences:74
TEST(ContainerHuntRound2, MoveOnlySequenceOperations)
{
  MoveOnlyVector values;
  for (int i = 0; i < 6; ++i)
  {
    seq_support::MoveOnly item(i);
    values.push_back(cxx14::move(item));
  }
  ASSERT_EQ(std::size_t(6), values.size());
  {
    seq_support::MoveOnly item(99);
    values.insert(values.begin() + 2, cxx14::move(item));
  }
  ASSERT_EQ(std::size_t(7), values.size());
  EXPECT_EQ(99, values[2].value);
  values.erase(values.begin());
  ASSERT_EQ(std::size_t(6), values.size());
  EXPECT_EQ(1, values[0].value);
  values.resize(9);
  EXPECT_EQ(std::size_t(9), values.size());
  values.resize(3);
  ASSERT_EQ(std::size_t(3), values.size());

  MoveOnlyList first;
  MoveOnlyList second;
  for (int i = 0; i < 4; ++i)
  {
    seq_support::MoveOnly item(3 - i);
    first.push_back(cxx14::move(item));
  }
  for (int i = 0; i < 3; ++i)
  {
    seq_support::MoveOnly item(10 + i);
    second.push_back(cxx14::move(item));
  }
  first.sort(move_only_less());
  second.sort(move_only_less());
  first.merge(second, move_only_less());
  EXPECT_EQ(std::size_t(7), first.size());
  EXPECT_TRUE(second.empty());
  first.splice(first.end(), first); // C++14 口径：整表自 splice no-op
  EXPECT_EQ(std::size_t(7), first.size());
}

TEST(ContainerHuntRound2, MapThrowingKeyInsertKeepsContainerUnchanged)
{
  typedef cxx14::map<throwing_key, int> Map;
  throwing_key::alive = 0;
  throwing_key::throw_after = 1000000;
  {
    Map values;
    for (int i = 0; i < 10; ++i) values[throwing_key(i)] = i;
    ASSERT_EQ(std::size_t(10), values.size());
    const int alive_before = throwing_key::alive;
    throwing_key::copies = 0;
    throwing_key::throw_after = 0;
    EXPECT_THROW(values[throwing_key(99)] = 1, copy_failure);
    throwing_key::throw_after = 1000000;
    EXPECT_EQ(std::size_t(10), values.size());
    EXPECT_EQ(alive_before, throwing_key::alive);
    EXPECT_TRUE(values.find(throwing_key(5)) != values.end());
  }
  EXPECT_EQ(0, throwing_key::alive);
}

TEST(ContainerHuntRound2, SetThrowingKeyInsertKeepsContainerUnchanged)
{
  typedef cxx14::set<throwing_key> Set;
  throwing_key::alive = 0;
  throwing_key::throw_after = 1000000;
  {
    Set values;
    for (int i = 0; i < 8; ++i) values.insert(throwing_key(i));
    ASSERT_EQ(std::size_t(8), values.size());
    const int alive_before = throwing_key::alive;
    throwing_key::copies = 0;
    throwing_key::throw_after = 0;
    EXPECT_THROW(values.insert(throwing_key(88)), copy_failure);
    throwing_key::throw_after = 1000000;
    EXPECT_EQ(std::size_t(8), values.size());
    EXPECT_EQ(alive_before, throwing_key::alive);
  }
  EXPECT_EQ(0, throwing_key::alive);
}

TEST(ContainerHuntRound2, UnorderedMapThrowingHashKeepsBasicGuarantee)
{
  typedef cxx14::unordered_map<int, int, throwing_hash> Map;
  throwing_hash::throw_after = 1000000;
  {
    Map values;
    for (int i = 0; i < 100; ++i) values[i] = i;
    ASSERT_EQ(std::size_t(100), values.size());
    throwing_hash::calls = 0;
    throwing_hash::throw_after = 0;
    EXPECT_THROW(values[1000] = 1, hash_failure);
    throwing_hash::throw_after = 1000000;
    EXPECT_TRUE(values.size() >= std::size_t(100));
    EXPECT_TRUE(values.find(50) != values.end());
  }
}

TEST(ContainerHuntRound2, SelfAssignmentSwapAndEmptyContainerEdges)
{
  cxx14::vector<int> values;
  for (int i = 0; i < 5; ++i) values.push_back(i);
  cxx14::vector<int>& self = values;
  values = self;
  ASSERT_EQ(std::size_t(5), values.size());
  EXPECT_EQ(4, values[4]);
  values.swap(self);
  ASSERT_EQ(std::size_t(5), values.size());
  EXPECT_EQ(4, values[4]);

  cxx14::vector<int> empty;
  empty.swap(empty);
  /* 经别名做自赋值：避免 clang -Wself-assign-overloaded 把字面自赋值
     提升为 -Werror（语义仍是自赋值）。 */
  cxx14::vector<int>& empty_self = empty;
  empty = empty_self;
  empty.erase(empty.begin(), empty.end());
  empty.clear();
  EXPECT_TRUE(empty.empty());
  empty.reserve(0);
  empty.shrink_to_fit();
  EXPECT_EQ(std::size_t(0), empty.capacity());

  cxx14::vector<int> filled;
  for (int i = 0; i < 5; ++i) filled.push_back(i);
  cxx14::vector<int>::iterator middle =
      filled.erase(filled.begin() + 2, filled.begin() + 2);
  EXPECT_EQ(filled.begin() + 2, middle);
  EXPECT_EQ(std::size_t(5), filled.size());
  cxx14::vector<int>::iterator inserted = filled.insert(filled.begin(), 42);
  EXPECT_EQ(filled.begin(), inserted);
  EXPECT_EQ(42, filled[0]);
  EXPECT_EQ(std::size_t(6), filled.size());
}
