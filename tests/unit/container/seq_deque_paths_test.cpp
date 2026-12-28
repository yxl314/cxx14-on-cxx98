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
#include "unit/container/seq_support_types.hpp"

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

class PathDefaultThrower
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
  static void reset(int default_budget)
  {
    alive() = 0;
    budget() = default_budget;
  }

  PathDefaultThrower()
  {
    if (budget() <= 0)
      throw std::runtime_error("PathDefaultThrower: budget exhausted");
    --budget();
    ++alive();
  }

  PathDefaultThrower(const PathDefaultThrower&) { ++alive(); }

  PathDefaultThrower& operator=(const PathDefaultThrower&) { return *this; }

  ~PathDefaultThrower() { --alive(); }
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

  PathCtorThrower(const PathCtorThrower& other) : value(other.value)
  {
    ++alive();
  }

  PathCtorThrower& operator=(const PathCtorThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathCtorThrower() { --alive(); }

  int value;
};

struct DequeBig
{
  DequeBig() { data[0] = 0; }
  char data[600];
};

template <typename T>
class CapAlloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef CapAlloc<U> other;
  };

  CapAlloc() { }
  template <typename U>
  CapAlloc(const CapAlloc<U>&)
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    if (n > max_size())
      throw std::bad_alloc();
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type) { ::operator delete(static_cast<void*>(p)); }

  size_type max_size() const { return 20; }

  void construct(pointer p, const T& value) { new (static_cast<void*>(p)) T(value); }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
inline bool operator==(const CapAlloc<T>&, const CapAlloc<U>&)
{
  return true;
}

template <typename T, typename U>
inline bool operator!=(const CapAlloc<T>&, const CapAlloc<U>&)
{
  return false;
}

struct CapElement
{
  CapElement() : payload(0) { }
  explicit CapElement(int value_) : payload(value_) { }
  int payload;
  char pad[56];
};

typedef cxx14::deque<int> IntDeque;
typedef cxx14::deque<seq_support::Multi> MultiDeque;
typedef cxx14::deque<seq_support::Tracked> TrackedDeque;
typedef cxx14::deque<PathThrower> ThrowerDeque;
typedef cxx14::deque<PathDefaultThrower> DefaultThrowerDeque;
typedef cxx14::deque<PathCtorThrower> CtorThrowerDeque;
typedef cxx14::deque<int, seq_support::IdAlloc<int> > IdIntDeque;
typedef cxx14::deque<CapElement, CapAlloc<CapElement> > CapDeque;

}

TEST(SeqDequePaths, MultiNodeInitializationAndFillAssign)
{
  IntDeque defaulted(300);
  EXPECT_EQ(static_cast<std::size_t>(300), defaulted.size());
  EXPECT_EQ(0, defaulted[0]);
  EXPECT_EQ(0, defaulted[299]);

  IntDeque filled(300, 7);
  EXPECT_EQ(static_cast<std::size_t>(300), filled.size());
  EXPECT_EQ(7, filled[299]);

  int raw[300];
  for (int i = 0; i < 300; ++i)
    raw[i] = i;
  IntDeque ranged(raw, raw + 300);
  EXPECT_EQ(static_cast<std::size_t>(300), ranged.size());
  EXPECT_EQ(0, ranged.front());
  EXPECT_EQ(299, ranged.back());

  IntDeque assigned(static_cast<std::size_t>(300), 1);
  assigned.assign(static_cast<std::size_t>(600), 9);
  EXPECT_EQ(static_cast<std::size_t>(600), assigned.size());
  EXPECT_EQ(9, assigned[0]);
  EXPECT_EQ(9, assigned[599]);

  assigned.assign(static_cast<std::size_t>(5), 3);
  EXPECT_EQ(static_cast<std::size_t>(5), assigned.size());
  EXPECT_EQ(3, assigned[4]);
}

TEST(SeqDequePaths, ResizeCopyAssignCompareEraseBranches)
{
  IntDeque values(10, 42);
  values.resize(static_cast<std::size_t>(3), 99);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(42, values[0]);
  values.resize(static_cast<std::size_t>(3), 99);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  values.resize(static_cast<std::size_t>(0), 99);
  EXPECT_TRUE(values.empty());

  IntDeque target(300, 1);
  IntDeque source(100, 5);
  target = source;
  EXPECT_EQ(static_cast<std::size_t>(100), target.size());
  EXPECT_EQ(5, target[99]);

  IntDeque shorter(2, 1);
  IntDeque longer(3, 1);
  EXPECT_FALSE(shorter == longer);
  EXPECT_TRUE(shorter != longer);
  EXPECT_TRUE(shorter == IntDeque(2, 1));

  IntDeque tail;
  for (int i = 0; i < 100; ++i)
    tail.push_back(i);
  tail.erase(tail.begin() + 60);
  EXPECT_EQ(static_cast<std::size_t>(99), tail.size());
  EXPECT_EQ(61, tail[60]);

  IntDeque front_range;
  for (int i = 0; i < 100; ++i)
    front_range.push_back(i);
  front_range.erase(front_range.begin() + 3, front_range.begin() + 8);
  EXPECT_EQ(static_cast<std::size_t>(95), front_range.size());
  EXPECT_EQ(8, front_range[3]);

  IntDeque back_range;
  for (int i = 0; i < 100; ++i)
    back_range.push_back(i);
  back_range.erase(back_range.begin() + 90, back_range.begin() + 95);
  EXPECT_EQ(static_cast<std::size_t>(95), back_range.size());
  EXPECT_EQ(95, back_range[90]);
}

TEST(SeqDequePaths, ShrinkToFitCopyAndSwap)
{
  IntDeque values;
  for (int i = 0; i < 200; ++i)
    values.push_back(i);
  for (int i = 0; i < 100; ++i)
    values.pop_front();
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  values.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  EXPECT_EQ(100, values.front());
  EXPECT_EQ(199, values.back());

  IntDeque ragged;
  for (int i = 1; i <= 124; ++i)
    ragged.push_front(i);
  for (int i = 125; i <= 244; ++i)
    ragged.push_back(i);
  const std::size_t before = ragged.size();
  ragged.shrink_to_fit();
  EXPECT_EQ(before, ragged.size());
  EXPECT_EQ(244, ragged.back());
}

TEST(SeqDequePaths, IteratorLessBothArms)
{
  IntDeque values;
  for (int i = 0; i < 300; ++i)
    values.push_back(i);

  IntDeque::iterator first = values.begin();
  EXPECT_TRUE(first < first + 5);
  EXPECT_FALSE(first + 5 < first);
  EXPECT_TRUE(first < first + 200);
  EXPECT_FALSE(first + 200 < first + 5);
  EXPECT_TRUE(values.begin() + 200 < values.end() - 1);
}

TEST(SeqDequePaths, OversizedElementsSingleSlotNodes)
{
  cxx14::deque<DequeBig> values;
  DequeBig item;
  item.data[0] = 1;
  values.push_back(item);
  values.push_back(item);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values.front().data[0]);
  values.push_back(item);
  values.pop_front();
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

TEST(SeqDequePaths, FillInsertAtEndsRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());

    PathThrower probe(7);
    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
    EXPECT_EQ(0, values.front().value);

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.end(), static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
    EXPECT_EQ(0, values[127].value);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, RangeInsertAtEndsRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    PathThrower extra[5];
    for (int i = 0; i < 5; ++i)
      extra[i].value = i + 1;

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.begin(), extra, extra + 5),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.end(), extra, extra + 5),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, FillInsertMiddleMoveRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    PathThrower probe(7);

    PathThrower::copies() = 1;
    EXPECT_THROW(values.insert(values.begin() + 10, static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, MoveFillAndFillMovePaths)
{
  PathThrower::reset(1000000);
  {
    PathThrower probe(7);

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 2, static_cast<std::size_t>(10), probe);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(7, inserted->value);
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 3;
      EXPECT_THROW(values.insert(values.begin() + 2, static_cast<std::size_t>(10),
                                 probe),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 122, static_cast<std::size_t>(10), probe);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(7, inserted->value);
      EXPECT_EQ(0, values[132].value);
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 5;
      EXPECT_THROW(values.insert(values.begin() + 122, static_cast<std::size_t>(10),
                                 probe),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, MoveCopyAndCopyMovePaths)
{
  PathThrower::reset(1000000);
  {
    PathThrower extra[10];
    for (int i = 0; i < 10; ++i)
      extra[i].value = i + 1;

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 2, extra, extra + 10);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(1, inserted->value);
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 2;
      EXPECT_THROW(values.insert(values.begin() + 2, extra, extra + 10),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 122, extra, extra + 10);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(1, inserted->value);
      EXPECT_EQ(7, values[128].value);
    }

    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 4;
      EXPECT_THROW(values.insert(values.begin() + 122, extra, extra + 10),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, NodeBoundaryPushRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque back_values(static_cast<std::size_t>(127));
    PathThrower probe(9);
    PathThrower::copies() = 0;
    EXPECT_THROW(back_values.push_back(probe), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(127), back_values.size());
    EXPECT_EQ(0, back_values.back().value);

    ThrowerDeque front_values;
    PathThrower::copies() = 0;
    EXPECT_THROW(front_values.push_front(probe), std::runtime_error);
    EXPECT_TRUE(front_values.empty());
  }
  EXPECT_EQ(0, PathThrower::alive());

  PathCtorThrower::reset(100000);
  {
    CtorThrowerDeque back_values(static_cast<std::size_t>(127));
    PathCtorThrower::budget() = 0;
    EXPECT_THROW(back_values.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(127), back_values.size());

    CtorThrowerDeque front_values;
    PathCtorThrower::budget() = 0;
    EXPECT_THROW(front_values.emplace_front(5), std::runtime_error);
    EXPECT_TRUE(front_values.empty());
  }
  EXPECT_EQ(0, PathCtorThrower::alive());
}

TEST(SeqDequePaths, DefaultAndFillInitializeRollback)
{
  PathDefaultThrower::reset(1000);
  {
    DefaultThrowerDeque healthy(static_cast<std::size_t>(300));
    EXPECT_EQ(static_cast<std::size_t>(300), healthy.size());
  }
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathDefaultThrower::reset(100);
  EXPECT_THROW(DefaultThrowerDeque broken(static_cast<std::size_t>(300)),
               std::runtime_error);
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathDefaultThrower::reset(1000000);
  {
    DefaultThrowerDeque values(static_cast<std::size_t>(10));
    PathDefaultThrower::budget() = 0;
    EXPECT_THROW(values.resize(static_cast<std::size_t>(300)), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(10), values.size());
  }
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathThrower::reset(1000000);
  {
    ThrowerDeque healthy(static_cast<std::size_t>(300), PathThrower(1));
    EXPECT_EQ(static_cast<std::size_t>(300), healthy.size());
  }
  EXPECT_EQ(0, PathThrower::alive());

  PathThrower::reset(100);
  EXPECT_THROW(ThrowerDeque broken(static_cast<std::size_t>(300), PathThrower(1)),
               std::runtime_error);
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, RangeInitializeRollback)
{
  PathThrower::reset(1000000);
  {
    PathThrower source[300];
    for (int i = 0; i < 300; ++i)
      source[i].value = i;

    PathThrower::copies() = 100;
    EXPECT_THROW(ThrowerDeque broken(source, source + 300), std::runtime_error);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

TEST(SeqDequePaths, NewElementsAllocationRollback)
{
  IntDeque grown;
  grown.insert(grown.end(), static_cast<std::size_t>(300), 7);
  EXPECT_EQ(static_cast<std::size_t>(300), grown.size());
  EXPECT_EQ(7, grown.back());

  IntDeque front_grown;
  front_grown.insert(front_grown.begin(), static_cast<std::size_t>(300), 8);
  EXPECT_EQ(static_cast<std::size_t>(300), front_grown.size());
  EXPECT_EQ(8, front_grown.front());

  seq_support::AllocStats::reset();
  {
    IdIntDeque values;
    seq_support::AllocStats::fail_after() = 1;
    EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(300), 1),
                 std::bad_alloc);
    EXPECT_TRUE(values.empty());
    seq_support::AllocStats::fail_after() = -1;
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdIntDeque values;
    for (int i = 0; i < 10; ++i)
      values.push_back(i);
    seq_support::AllocStats::fail_after() = 1;
    EXPECT_THROW(values.insert(values.end(), static_cast<std::size_t>(300), 1),
                 std::bad_alloc);
    EXPECT_EQ(static_cast<std::size_t>(10), values.size());
    seq_support::AllocStats::fail_after() = -1;
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqDequePaths, NewElementsLengthError)
{
  CapDeque front_values(static_cast<std::size_t>(15));
  EXPECT_EQ(static_cast<std::size_t>(15), front_values.size());
  EXPECT_THROW(front_values.insert(front_values.begin(), static_cast<std::size_t>(6),
                                   CapElement(1)),
               std::length_error);
  EXPECT_EQ(static_cast<std::size_t>(15), front_values.size());

  CapDeque back_values(static_cast<std::size_t>(15));
  EXPECT_THROW(back_values.insert(back_values.end(), static_cast<std::size_t>(6),
                                  CapElement(1)),
               std::length_error);
  EXPECT_EQ(static_cast<std::size_t>(15), back_values.size());
}

TEST(SeqDequePaths, CopyAssignmentThreeLengths)
{
  IntDeque base;
  for (int i = 0; i < 300; ++i)
    base.push_back(i);

  IntDeque equal_target;
  for (int i = 0; i < 300; ++i)
    equal_target.push_front(-i);
  equal_target = base;
  EXPECT_EQ(static_cast<std::size_t>(300), equal_target.size());
  EXPECT_EQ(0, equal_target.front());
  EXPECT_EQ(299, equal_target.back());

  IntDeque small_target(2, -1);
  small_target = base;
  EXPECT_EQ(static_cast<std::size_t>(300), small_target.size());
  EXPECT_EQ(299, small_target.back());

  IntDeque large_target(500, -1);
  large_target = base;
  EXPECT_EQ(static_cast<std::size_t>(300), large_target.size());
  EXPECT_EQ(150, large_target[150]);
}

TEST(SeqDequePaths, TagMoveConstructorEqualAllocator)
{
  typedef seq_support::IdAlloc<seq_support::Tracked> Alloc;
  typedef cxx14::deque<seq_support::Tracked, Alloc> TrackedDeque2;
  seq_support::AllocStats::reset();
  seq_support::Tracked::reset();
  {
    TrackedDeque2 source(Alloc(1));
    source.push_back(seq_support::Tracked(1));
    source.push_back(seq_support::Tracked(2));
    TrackedDeque2 moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
    EXPECT_EQ(1, moved.front().value);
    EXPECT_EQ(2, moved.back().value);
    EXPECT_TRUE(source.empty());
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqDequePaths, RangeInsertBackSideAndCopyBackwardBoundaries)
{
  int raw[128];
  for (int i = 0; i < 128; ++i)
    raw[i] = 1000 + i;

  IntDeque values;
  for (int i = 0; i < 384; ++i)
    values.push_back(i);
  values.insert(values.begin() + 250, raw, raw + 128);
  EXPECT_EQ(static_cast<std::size_t>(512), values.size());
  EXPECT_EQ(249, values[249]);
  EXPECT_EQ(1000, values[250]);
  EXPECT_EQ(1127, values[377]);
  EXPECT_EQ(250, values[378]);
  EXPECT_EQ(383, values[511]);

  IntDeque other;
  for (int i = 0; i < 400; ++i)
    other.push_back(i);
  other.insert(other.begin() + 300, raw, raw + 20);
  EXPECT_EQ(static_cast<std::size_t>(420), other.size());
  EXPECT_EQ(1000, other[300]);
  EXPECT_EQ(299, other[299]);
  EXPECT_EQ(300, other[320]);

  IntDeque front_values;
  for (int i = 0; i < 384; ++i)
    front_values.push_back(i);
  front_values.insert(front_values.begin() + 150, raw, raw + 100);
  EXPECT_EQ(static_cast<std::size_t>(484), front_values.size());
  EXPECT_EQ(149, front_values[149]);
  EXPECT_EQ(1000, front_values[150]);
  front_values.insert(front_values.begin() + 2, raw, raw + 100);
  EXPECT_EQ(static_cast<std::size_t>(584), front_values.size());
  EXPECT_EQ(1000, front_values[2]);
}
