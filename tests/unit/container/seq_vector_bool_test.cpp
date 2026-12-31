// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/seq_support_alloc.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{
typedef cxx14::vector<bool> BoolVector;
}

TEST(SeqVectorBool, ProxyReferenceSemantics)
{
  BoolVector values(static_cast<std::size_t>(4), false);
  EXPECT_FALSE(values[0]);

  BoolVector::reference zero = values[0];
  zero = true;
  EXPECT_TRUE(values[0]);
  EXPECT_TRUE(static_cast<bool>(zero));

  values[1] = true;
  EXPECT_TRUE(values[1]);
  values[1] = false;
  EXPECT_FALSE(values[1]);

  zero.flip();
  EXPECT_FALSE(values[0]);

  values[2] = true;
  values[3] = values[2];
  EXPECT_TRUE(values[3]);

  const BoolVector& const_values = values;
  BoolVector::const_reference const_bit = const_values[2];
  EXPECT_TRUE(const_bit);

  values[0] = true;
  values[1] = false;
  BoolVector::swap(values[0], values[1]);
  EXPECT_FALSE(values[0]);
  EXPECT_TRUE(values[1]);
}

TEST(SeqVectorBool, BitIteratorsRandomAccessAcrossWords)
{
  const std::size_t count = 70;
  BoolVector values(count, false);
  for (std::size_t i = 0; i < count; ++i)
    values[i] = (i % 7 == 0);

  BoolVector::iterator it = values.begin();
  EXPECT_TRUE(*it);
  *it = false;
  values[0] = true;

  EXPECT_EQ(static_cast<BoolVector::difference_type>(70),
            values.end() - values.begin());
  EXPECT_EQ(static_cast<BoolVector::difference_type>(70),
            values.cend() - values.cbegin());
  it = values.begin() + 14;
  EXPECT_TRUE(*it);
  it += 7;
  EXPECT_TRUE(*it);
  it -= 7;
  EXPECT_TRUE(*it);
  EXPECT_TRUE(it[0]);
  EXPECT_FALSE(it[1]);

  BoolVector::iterator first = values.begin();
  BoolVector::iterator second = values.begin() + 1;
  EXPECT_TRUE(first < second);
  EXPECT_TRUE(first <= second);
  EXPECT_TRUE(second > first);
  EXPECT_TRUE(second >= first);
  EXPECT_TRUE(first != second);
  EXPECT_FALSE(first == second);
  EXPECT_EQ(second, first + 1);
  --second;
  EXPECT_EQ(first, second);
  ++second;
  EXPECT_EQ(first + 1, second);

  *first = false;
  EXPECT_FALSE(values[0]);
  (*first).flip();
  EXPECT_TRUE(values[0]);

  BoolVector::const_iterator cit = values.cbegin();
  EXPECT_TRUE(*cit);
  EXPECT_TRUE(*(cit + 7));
  EXPECT_FALSE(*(cit + 1));
  BoolVector::const_iterator converted = values.begin();
  EXPECT_EQ(cit, converted);
  EXPECT_EQ(static_cast<BoolVector::difference_type>(70),
            values.cend() - values.cbegin());

  EXPECT_EQ(values.size() - 1, static_cast<std::size_t>(values.rend() -
                                                       values.rbegin() - 1));
  BoolVector::reverse_iterator rit = values.rbegin();
  EXPECT_EQ(static_cast<bool>(values[count - 1]), static_cast<bool>(*rit));
}

TEST(SeqVectorBool, Flip)
{
  BoolVector values;
  values.push_back(true);
  values.push_back(false);
  values.push_back(true);
  values.push_back(false);

  values.flip();
  EXPECT_FALSE(values[0]);
  EXPECT_TRUE(values[1]);
  EXPECT_FALSE(values[2]);
  EXPECT_TRUE(values[3]);

  values.flip();
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);
  EXPECT_TRUE(values[2]);
  EXPECT_FALSE(values[3]);

  BoolVector empty;
  empty.flip();
  EXPECT_TRUE(empty.empty());

  BoolVector large(static_cast<std::size_t>(100), false);
  large.flip();
  for (std::size_t i = 0; i < large.size(); ++i)
    EXPECT_TRUE(large[i]);
}

TEST(SeqVectorBool, DataReturnsVoid)
{
  typedef void (BoolVector::*DataMember)();
  DataMember data_fn = &BoolVector::data;
  EXPECT_TRUE(data_fn != 0);

  BoolVector values;
  values.push_back(true);
  (values.*data_fn)();
  EXPECT_EQ(static_cast<std::size_t>(1), values.size());
  EXPECT_TRUE(values[0]);
}

TEST(SeqVectorBool, ContainerInterface)
{
  BoolVector empty;
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(static_cast<std::size_t>(0), empty.size());
  EXPECT_EQ(static_cast<std::size_t>(0), empty.capacity());

  BoolVector from_count(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), from_count.size());
  for (std::size_t i = 0; i < from_count.size(); ++i)
    EXPECT_FALSE(from_count[i]);

  BoolVector filled(static_cast<std::size_t>(3), true);
  EXPECT_EQ(static_cast<std::size_t>(3), filled.size());
  EXPECT_TRUE(filled[0]);
  EXPECT_TRUE(filled[2]);

  const bool raw[] = {true, false, true};
  BoolVector from_range(raw, raw + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), from_range.size());
  EXPECT_TRUE(from_range[0]);
  EXPECT_FALSE(from_range[1]);

  BoolVector copied(filled);
  EXPECT_EQ(filled.size(), copied.size());
  EXPECT_TRUE(copied[1]);

  empty = filled;
  EXPECT_EQ(static_cast<std::size_t>(3), empty.size());
  EXPECT_TRUE(empty[1]);

  BoolVector moved_source(static_cast<std::size_t>(2), true);
  BoolVector moved(cxx14::move(moved_source));
  EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
  EXPECT_TRUE(moved[0]);
  EXPECT_TRUE(moved_source.empty());

  BoolVector assign_target;
  assign_target = cxx14::move(moved);
  EXPECT_EQ(static_cast<std::size_t>(2), assign_target.size());
  EXPECT_TRUE(assign_target[1]);

  BoolVector capacity_values;
  capacity_values.push_back(true);
  EXPECT_TRUE(capacity_values.capacity() >= capacity_values.size());
  EXPECT_TRUE(capacity_values.max_size() > 0);
  capacity_values.reserve(static_cast<std::size_t>(64));
  EXPECT_TRUE(capacity_values.capacity() >= 64);
  EXPECT_EQ(static_cast<std::size_t>(1), capacity_values.size());
  capacity_values.shrink_to_fit();
  EXPECT_TRUE(capacity_values.capacity() >= capacity_values.size());

  capacity_values.push_back(false);
  EXPECT_EQ(static_cast<std::size_t>(2), capacity_values.size());
  EXPECT_FALSE(capacity_values[1]);
  capacity_values.pop_back();
  EXPECT_EQ(static_cast<std::size_t>(1), capacity_values.size());

  BoolVector assigned;
  assigned.assign(static_cast<std::size_t>(5), true);
  EXPECT_EQ(static_cast<std::size_t>(5), assigned.size());
  EXPECT_TRUE(assigned[4]);
  assigned.assign(raw, raw + 3);
  EXPECT_EQ(static_cast<std::size_t>(3), assigned.size());
  EXPECT_FALSE(assigned[1]);

  BoolVector inserted;
  inserted.push_back(true);
  inserted.push_back(false);
  BoolVector::iterator at = inserted.insert(inserted.begin() + 1, true);
  EXPECT_TRUE(*at);
  EXPECT_EQ(static_cast<std::size_t>(3), inserted.size());
  EXPECT_TRUE(inserted[1]);
  at = inserted.insert(inserted.begin(), 2, false);
  EXPECT_FALSE(*at);
  EXPECT_EQ(static_cast<std::size_t>(5), inserted.size());
  EXPECT_FALSE(inserted[0]);
  EXPECT_FALSE(inserted[1]);
  at = inserted.insert(inserted.end(), raw, raw + 2);
  EXPECT_TRUE(*at);
  EXPECT_EQ(static_cast<std::size_t>(7), inserted.size());
  EXPECT_TRUE(inserted[5]);
  EXPECT_FALSE(inserted[6]);

  BoolVector erased(static_cast<std::size_t>(5), true);
  BoolVector::iterator next = erased.erase(erased.begin() + 1);
  EXPECT_EQ(static_cast<std::size_t>(4), erased.size());
  EXPECT_TRUE(*next);
  next = erased.erase(erased.begin(), erased.begin() + 2);
  EXPECT_EQ(static_cast<std::size_t>(2), erased.size());
  EXPECT_EQ(erased.begin(), next);

  BoolVector resized;
  resized.resize(static_cast<std::size_t>(4));
  EXPECT_EQ(static_cast<std::size_t>(4), resized.size());
  EXPECT_FALSE(resized[3]);
  resized.resize(static_cast<std::size_t>(6), true);
  EXPECT_TRUE(resized[5]);
  resized.resize(static_cast<std::size_t>(2));
  EXPECT_EQ(static_cast<std::size_t>(2), resized.size());

  resized.clear();
  EXPECT_TRUE(resized.empty());

  BoolVector lhs(static_cast<std::size_t>(2), true);
  BoolVector rhs(static_cast<std::size_t>(1), false);
  lhs.swap(rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), lhs.size());
  EXPECT_FALSE(lhs[0]);
  EXPECT_EQ(static_cast<std::size_t>(2), rhs.size());
  EXPECT_TRUE(rhs[1]);
  cxx14::swap(lhs, rhs);
  EXPECT_EQ(static_cast<std::size_t>(1), rhs.size());

  BoolVector cmp_a(static_cast<std::size_t>(2), true);
  BoolVector cmp_b(static_cast<std::size_t>(2), true);
  BoolVector cmp_c(static_cast<std::size_t>(2), false);
  EXPECT_TRUE(cmp_a == cmp_b);
  EXPECT_TRUE(cmp_a != cmp_c);
  EXPECT_TRUE(cmp_c < cmp_a);
  EXPECT_TRUE(cmp_a > cmp_c);
  EXPECT_TRUE(cmp_a <= cmp_b);
  EXPECT_TRUE(cmp_a >= cmp_b);

  EXPECT_TRUE(cmp_a.get_allocator() == BoolVector::allocator_type());
}

TEST(SeqVectorBoolCoverage, ReserveReallocatesBitmap)
{
  BoolVector values;
  values.push_back(true);
  values.push_back(false);
  values.reserve(static_cast<std::size_t>(200));
  EXPECT_TRUE(values.capacity() >= 200);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[1]);

  values.reserve(static_cast<std::size_t>(10));
  EXPECT_TRUE(values.capacity() >= 200);
}

TEST(SeqVectorBoolCoverage, SelfCopyAssignment)
{
  BoolVector values(static_cast<std::size_t>(5), true);
  values[2] = false;
  BoolVector& self = values;
  values = self;
  EXPECT_EQ(static_cast<std::size_t>(5), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_FALSE(values[2]);
}

TEST(SeqVectorBoolCoverage, CrossWordFillConstructor)
{
  BoolVector values(static_cast<std::size_t>(200), true);
  EXPECT_EQ(static_cast<std::size_t>(200), values.size());
  for (std::size_t i = 0; i < values.size(); ++i)
    EXPECT_TRUE(values[i]);

  BoolVector zeroes(static_cast<std::size_t>(130), false);
  for (std::size_t i = 0; i < zeroes.size(); ++i)
    EXPECT_FALSE(zeroes[i]);
}

TEST(SeqVectorBoolCoverage, TagMoveAssignUnequalAllocator)
{
  typedef seq_support::IdAlloc<bool> BoolAlloc;
  typedef cxx14::vector<bool, BoolAlloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector target(BoolAlloc(3));
    target.push_back(true);
    IdBoolVector source(BoolAlloc(4));
    source.push_back(false);
    source.push_back(true);

    target = cxx14::move(source);
    EXPECT_EQ(static_cast<std::size_t>(2), target.size());
    EXPECT_FALSE(target[0]);
    EXPECT_TRUE(target[1]);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(3, target.get_allocator().id());
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

TEST(SeqVectorBoolCoverage, InsertRangeReallocation)
{
  bool raw[100];
  for (int i = 0; i < 100; ++i)
    raw[i] = (i % 2 == 0);

  BoolVector values;
  values.push_back(true);
  BoolVector::iterator inserted = values.insert(values.begin(), raw, raw + 100);
  EXPECT_TRUE(*inserted);
  EXPECT_EQ(static_cast<std::size_t>(101), values.size());
  EXPECT_FALSE(values[1]);
  EXPECT_TRUE(values[100]);

  bool tail[3];
  tail[0] = false;
  tail[1] = false;
  tail[2] = false;
  values.insert(values.end(), tail, tail + 3);
  EXPECT_EQ(static_cast<std::size_t>(104), values.size());
  EXPECT_FALSE(values[103]);
}

TEST(SeqVectorBoolCoverage, ResizeShrinkWithValue)
{
  BoolVector values(static_cast<std::size_t>(10), true);
  values.resize(static_cast<std::size_t>(3), false);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_TRUE(values[0]);
  for (std::size_t i = 0; i < values.size(); ++i)
    EXPECT_TRUE(values[i]);
}

TEST(SeqVectorBoolCoverage, BitIteratorWordBoundaryOps)
{
  BoolVector values(static_cast<std::size_t>(160), false);

  BoolVector::iterator it = values.begin() + 63;
  ++it;
  EXPECT_EQ(64, it - values.begin());
  --it;
  EXPECT_EQ(63, it - values.begin());

  it += 65;
  EXPECT_EQ(128, it - values.begin());
  it -= 3;
  EXPECT_EQ(125, it - values.begin());
  it += -2;
  EXPECT_EQ(123, it - values.begin());

  BoolVector::iterator copy = it;
  ++copy;
  EXPECT_EQ(it + 1, copy);
  EXPECT_TRUE(it < copy);
  EXPECT_TRUE(it != copy);
  EXPECT_TRUE(it <= copy);
  EXPECT_TRUE(copy >= it);

  *it = true;
  EXPECT_TRUE(values[123]);
  --it;
  EXPECT_EQ(122, it - values.begin());
  it++;
  EXPECT_EQ(123, it - values.begin());
  it--;
  EXPECT_EQ(122, it - values.begin());
}

TEST(SeqVectorBoolCoverage2, InsertSingleAtEndFastPath)
{
  BoolVector values;
  values.reserve(static_cast<std::size_t>(64));
  values.push_back(true);
  BoolVector::iterator inserted = values.insert(values.end(), false);
  EXPECT_FALSE(*inserted);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_FALSE(values[1]);
}

TEST(SeqVectorBoolCoverage2, FillAssignShrinkAndGrow)
{
  BoolVector values(static_cast<std::size_t>(10), true);
  values.assign(static_cast<std::size_t>(3), false);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_FALSE(values[0]);
  values.assign(static_cast<std::size_t>(20), true);
  EXPECT_EQ(static_cast<std::size_t>(20), values.size());
  EXPECT_TRUE(values[19]);
}

TEST(SeqVectorBoolCoverage2, FillInsertReallocationAndZero)
{
  BoolVector values;
  values.push_back(true);
  values.push_back(false);
  values.insert(values.begin(), static_cast<std::size_t>(100), true);
  EXPECT_EQ(static_cast<std::size_t>(102), values.size());
  EXPECT_TRUE(values[0]);
  EXPECT_TRUE(values[100]);
  EXPECT_FALSE(values[101]);

  const std::size_t before = values.size();
  values.insert(values.begin(), static_cast<std::size_t>(0), false);
  EXPECT_EQ(before, values.size());
}

TEST(SeqVectorBoolCoverage2, ReserveBeyondMaxSizeThrowsLengthError)
{
  cxx14::vector<bool, seq_support::TinyAlloc<bool> > values;
  const std::size_t limit = values.max_size();
  EXPECT_THROW(values.reserve(limit + 1), std::length_error);
  EXPECT_TRUE(values.empty());
}

TEST(SeqVectorBoolCoverage2, ShrinkToFitReallocAndAllocationFailure)
{
  BoolVector values;
  values.reserve(static_cast<std::size_t>(1000));
  values.push_back(true);
  const std::size_t capacity_before = values.capacity();
  values.shrink_to_fit();
  EXPECT_TRUE(values.capacity() <= capacity_before);
  EXPECT_TRUE(values.capacity() >= values.size());
  EXPECT_TRUE(values[0]);

  typedef seq_support::IdAlloc<bool> BoolAlloc;
  typedef cxx14::vector<bool, BoolAlloc> IdBoolVector;
  seq_support::AllocStats::reset();
  {
    IdBoolVector failure(BoolAlloc(2));
    failure.reserve(static_cast<std::size_t>(1000));
    failure.push_back(true);
    seq_support::AllocStats::fail_after() = 0;
    failure.shrink_to_fit();
    seq_support::AllocStats::fail_after() = -1;
    EXPECT_EQ(static_cast<std::size_t>(1), failure.size());
    EXPECT_TRUE(failure[0]);
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}
