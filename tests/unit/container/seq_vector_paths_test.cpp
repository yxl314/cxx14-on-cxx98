// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"

namespace
{

class PathThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& copies()
  {
    static int value = 0;
    return value;
  }
  static void reset(int copy_budget)
  {
    alive() = 0;
    copies() = copy_budget;
  }

  explicit PathThrower(int value_ = 0) : value(value_) { ++alive(); }

  PathThrower(const PathThrower& other) : value(other.value)
  {
    if (copies() <= 0)
      throw std::runtime_error("PathThrower: copy budget exhausted");
    --copies();
    ++alive();
  }

  PathThrower& operator=(const PathThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathThrower() { --alive(); }

  int value;
};

class PathCtorThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ctor_budget)
  {
    alive() = 0;
    budget() = ctor_budget;
  }

  explicit PathCtorThrower(int value_ = 0) : value(value_)
  {
    if (budget() <= 0)
      throw std::runtime_error("PathCtorThrower: budget exhausted");
    --budget();
    ++alive();
  }

  PathCtorThrower(const PathCtorThrower& other) : value(other.value) { ++alive(); }

  PathCtorThrower& operator=(const PathCtorThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathCtorThrower() { --alive(); }

  int value;
};

typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<PathThrower> ThrowerVector;
typedef cxx14::vector<bool> BoolVector;

}

TEST(SeqVectorPaths, VectorBoolCheckLenLengthError)
{
  typedef seq_support::TinyAlloc<bool> Alloc;
  typedef cxx14::vector<bool, Alloc> TinyBoolVector;

  TinyBoolVector values;
  const std::size_t limit = values.max_size();
  EXPECT_TRUE(limit > 0);
  values.resize(limit);
  EXPECT_EQ(limit, values.size());
  EXPECT_THROW(values.push_back(true), std::length_error);

  TinyBoolVector short_values;
  short_values.resize(limit - 1);
  short_values.push_back(true);
  EXPECT_EQ(limit, short_values.size());
}

TEST(SeqVectorPaths, ReallocInsertMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(4));
    for (int i = 0; i < 4; ++i)
      values.push_back(PathThrower(i));

    PathThrower probe(99);
    PathThrower::copies() = 1;
    EXPECT_THROW(values.push_back(probe), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(0, values[0].value);
    EXPECT_EQ(3, values[3].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqVectorPaths, FillInsertMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(2));
    values.push_back(PathThrower(1));
    values.push_back(PathThrower(2));

    PathThrower probe(7);
    PathThrower::copies() = 2;
    EXPECT_THROW(values.insert(values.begin() + 1, static_cast<std::size_t>(2), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), values.size());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(2, values[1].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqVectorPaths, EmplaceBackReallocRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector first;
    first.reserve(static_cast<std::size_t>(2));
    first.push_back(PathThrower(1));
    first.push_back(PathThrower(2));
    PathThrower::copies() = 0;
    EXPECT_THROW(first.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), first.size());

    PathThrower::copies() = 1000000;
    ThrowerVector second;
    second.reserve(static_cast<std::size_t>(2));
    second.push_back(PathThrower(1));
    second.push_back(PathThrower(2));
    PathThrower::copies() = 1;
    EXPECT_THROW(second.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), second.size());
    EXPECT_EQ(1, second[0].value);
    EXPECT_EQ(2, second[1].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqVectorPaths, EmplaceBackCtorRollback)
{
  PathCtorThrower::reset(100000);
  {
    cxx14::vector<PathCtorThrower> values;
    values.reserve(static_cast<std::size_t>(2));
    values.push_back(PathCtorThrower(1));
    values.push_back(PathCtorThrower(2));

    PathCtorThrower::budget() = 0;
    EXPECT_THROW(values.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(2), values.size());
    EXPECT_EQ(1, values[0].value);
    EXPECT_EQ(2, values[1].value);
  }
  EXPECT_EQ(0, PathCtorThrower::alive());
}

TEST(SeqVectorPaths, InPlaceInsertPaths)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    values.reserve(static_cast<std::size_t>(8));
    values.push_back(PathThrower(1));
    values.push_back(PathThrower(3));

    ThrowerVector::iterator inserted = values.insert(values.begin() + 1, PathThrower(2));
    EXPECT_EQ(2, inserted->value);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());

    PathThrower probe(7);
    values.insert(values.begin() + 1, static_cast<std::size_t>(2), probe);
    EXPECT_EQ(static_cast<std::size_t>(5), values.size());
    EXPECT_EQ(7, values[1].value);
    values.insert(values.end(), static_cast<std::size_t>(2), probe);
    EXPECT_EQ(static_cast<std::size_t>(7), values.size());
    EXPECT_EQ(7, values[6].value);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqVectorPaths, ReserveMoveRollback)
{
  PathThrower::reset(1000000);
  {
    ThrowerVector values;
    for (int i = 0; i < 3; ++i)
      values.push_back(PathThrower(i));

    PathThrower::copies() = 0;
    EXPECT_THROW(values.reserve(static_cast<std::size_t>(100)), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(0, values[0].value);
    EXPECT_EQ(1, values[1].value);
    EXPECT_EQ(2, values[2].value);
    PathThrower::copies() = 1000000;
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqVectorPaths, ResizeEqualGrowShrink)
{
  IntVector values(static_cast<std::size_t>(2), 1);
  values.resize(values.size(), 9);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values[0]);

  values.resize(static_cast<std::size_t>(5), 7);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_EQ(7, values[4]);

  values.resize(static_cast<std::size_t>(1), 7);
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_EQ(1, values[0]);
}

TEST(SeqVectorPaths, EqualitySizeShortCircuit)
{
  IntVector shorter(2, 5);
  IntVector longer(3, 5);
  EXPECT_FALSE(shorter == longer);
  EXPECT_TRUE(shorter != longer);
  EXPECT_TRUE(shorter == IntVector(2, 5));
}

TEST(SeqVectorPaths, VectorBoolIteratorLessArms)
{
  BoolVector values(static_cast<std::size_t>(300), false);
  BoolVector::iterator first = values.begin();

  EXPECT_TRUE(first < first + 5);
  EXPECT_FALSE(first + 5 < first);
  EXPECT_TRUE(first + 5 < first + 70);
  EXPECT_FALSE(first + 70 < first + 5);
  EXPECT_TRUE(first < values.end());
}

TEST(SeqVectorPaths, VectorBoolFillCrossWordArms)
{
  BoolVector values(static_cast<std::size_t>(300), false);
  values.insert(values.begin() + 5, static_cast<std::size_t>(100), true);
  EXPECT_EQ(static_cast<std::size_t>(400), values.size());
  EXPECT_FALSE(values[4]);
  EXPECT_TRUE(values[5]);
  EXPECT_TRUE(values[104]);
  EXPECT_FALSE(values[105]);

  BoolVector cleared(static_cast<std::size_t>(300), true);
  cleared.insert(cleared.begin() + 5, static_cast<std::size_t>(100), false);
  EXPECT_EQ(static_cast<std::size_t>(400), cleared.size());
  EXPECT_TRUE(cleared[4]);
  EXPECT_FALSE(cleared[5]);
  EXPECT_FALSE(cleared[104]);
  EXPECT_TRUE(cleared[105]);
}

TEST(SeqVectorPaths, VectorBoolResizeAndEraseArms)
{
  BoolVector values(static_cast<std::size_t>(10), true);
  values.resize(static_cast<std::size_t>(3));
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  values.resize(static_cast<std::size_t>(6), false);
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());
  EXPECT_TRUE(values[2]);
  EXPECT_FALSE(values[5]);
  values.resize(values.size());
  EXPECT_EQ(static_cast<std::size_t>(6), values.size());

  values.erase(values.end() - 1);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  values.erase(values.begin() + 1, values.begin() + 1);
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
}

TEST(SeqVectorPaths, VectorBoolInsertArms)
{
  BoolVector values(static_cast<std::size_t>(10), false);
  const std::size_t before = values.size();
  values.insert(values.begin(), values.begin(), values.begin());
  EXPECT_EQ(before, values.size());

  values.insert(values.begin() + 3, true);
  EXPECT_EQ(static_cast<std::size_t>(11), values.size());
  EXPECT_TRUE(values[3]);

  values.insert(values.end(), true);
  EXPECT_EQ(static_cast<std::size_t>(12), values.size());
  EXPECT_TRUE(values[11]);

  BoolVector full(static_cast<std::size_t>(64), false);
  EXPECT_EQ(static_cast<std::size_t>(64), full.capacity());
  full.insert(full.end(), true);
  EXPECT_EQ(static_cast<std::size_t>(65), full.size());
  EXPECT_TRUE(full[64]);
}

TEST(SeqVectorPaths, VectorBoolFillAssignAndCopyAssignArms)
{
  BoolVector values(static_cast<std::size_t>(3), false);
  values.assign(static_cast<std::size_t>(200), true);
  EXPECT_EQ(static_cast<std::size_t>(200), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_TRUE(values[199]);

  values.assign(static_cast<std::size_t>(2), true);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_TRUE(values[1]);

  values.assign(static_cast<std::size_t>(10), false);
  EXPECT_EQ(static_cast<std::size_t>(10), values.size());
  EXPECT_FALSE(values[9]);
  values.assign(static_cast<std::size_t>(2), false);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_FALSE(values[1]);

  BoolVector target(static_cast<std::size_t>(3), false);
  BoolVector source(static_cast<std::size_t>(100), true);
  target = source;
  EXPECT_EQ(static_cast<std::size_t>(100), target.size());
  EXPECT_TRUE(target[99]);

  BoolVector roomy(static_cast<std::size_t>(100), false);
  BoolVector small(static_cast<std::size_t>(5), true);
  roomy = small;
  EXPECT_EQ(static_cast<std::size_t>(5), roomy.size());
  EXPECT_TRUE(roomy[4]);
}

TEST(SeqVectorPaths, VectorBoolTagMoveAssignArms)
{
  BoolVector values(static_cast<std::size_t>(4), true);
  values[1] = false;
  values = cxx14::move(values);
  EXPECT_EQ(static_cast<std::size_t>(4), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);

  BoolVector other(static_cast<std::size_t>(2), false);
  other[0] = true;
  values = cxx14::move(other);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);
  EXPECT_TRUE(other.empty());

  typedef seq_support::IdAlloc<bool> Alloc;
  typedef cxx14::vector<bool, Alloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector source(Alloc(1));
    source.push_back(true);
    source.push_back(false);
    source.push_back(true);

    IdBoolVector target(Alloc(1));
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(3), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);
    EXPECT_TRUE(source.empty());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdBoolVector source(Alloc(1));
    source.push_back(true);
    source.push_back(false);
    IdBoolVector target(Alloc(2));
    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_TRUE(target[0]);
    EXPECT_FALSE(target[1]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(2, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}
