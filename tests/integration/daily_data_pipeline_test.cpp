// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

struct double_value
{
  int operator()(int value) const { return value * 2; }
};

struct is_even
{
  bool operator()(int value) const { return value % 2 == 0; }
};

struct greater_than_nine
{
  bool operator()(int value) const { return value > 9; }
};

struct counting_deleter
{
  static int deleted;

  void operator()(int *pointer) const
  {
    ++deleted;
    delete pointer;
  }
};

int counting_deleter::deleted = 0;

struct unique_less
{
  bool operator()(const cxx14::unique_ptr<int, counting_deleter> &lhs,
                  const cxx14::unique_ptr<int, counting_deleter> &rhs) const
  {
    return *lhs < *rhs;
  }
};

struct unique_is_even
{
  bool operator()(const cxx14::unique_ptr<int, counting_deleter> &owner) const
  {
    return *owner % 2 == 0;
  }
};

struct throwing_value
{
  static int live;

  explicit throwing_value(int value) : value(value) { ++live; }

  throwing_value(const throwing_value &other) : value(other.value)
  {
    if (copies_before_throw == 0)
      throw std::runtime_error("copy failure");
    --copies_before_throw;
    ++live;
  }

  ~throwing_value() { --live; }

  throwing_value &operator=(const throwing_value &other)
  {
    value = other.value;
    return *this;
  }

  static int copies_before_throw;

  int value;
};

int throwing_value::live = 0;
int throwing_value::copies_before_throw = -1;

}

TEST(DailyDataPipeline, SequenceTransformSortFilterAndNumeric)
{
  cxx14::deque<int> raw;
  const int raw_values[] = { 5, 3, 8, 1, 4, 2 };
  for (std::size_t i = 0; i < sizeof(raw_values) / sizeof(raw_values[0]); ++i)
    raw.push_back(raw_values[i]);

  cxx14::vector<int> doubled(raw.size());
  cxx14::transform(raw.begin(), raw.end(), doubled.begin(), double_value());
  cxx14::sort(doubled.begin(), doubled.end());
  ASSERT_EQ(6u, doubled.size());
  const int sorted_doubled[] = { 2, 4, 6, 8, 10, 16 };
  for (std::size_t i = 0; i < doubled.size(); ++i)
    EXPECT_EQ(sorted_doubled[i], doubled[i]);

  cxx14::vector<int>::iterator new_end =
    cxx14::remove_if(doubled.begin(), doubled.end(), greater_than_nine());
  doubled.erase(new_end, doubled.end());
  ASSERT_EQ(4u, doubled.size());
  EXPECT_EQ(2, doubled[0]);
  EXPECT_EQ(8, doubled[3]);

  const std::size_t even_count = static_cast<std::size_t>(
    cxx14::count_if(doubled.begin(), doubled.end(), is_even()));
  EXPECT_EQ(4u, even_count);
  cxx14::deque<int> evens(even_count);
  cxx14::copy_if(doubled.begin(), doubled.end(), evens.begin(), is_even());
  ASSERT_EQ(4u, evens.size());
  EXPECT_EQ(6, evens[2]);

  int shuffled[] = { 9, 2, 7, 1, 8, 3 };
  cxx14::partial_sort(shuffled, shuffled + 3, shuffled + 6);
  EXPECT_EQ(1, shuffled[0]);
  EXPECT_EQ(2, shuffled[1]);
  EXPECT_EQ(3, shuffled[2]);
  for (int i = 3; i < 6; ++i)
    EXPECT_GE(shuffled[i], 3);

  int unordered[] = { 9, 2, 7, 1, 8, 3 };
  cxx14::nth_element(unordered, unordered + 2, unordered + 6);
  EXPECT_EQ(3, unordered[2]);
  for (int i = 0; i < 2; ++i)
    EXPECT_LE(unordered[i], unordered[2]);
  for (int i = 3; i < 6; ++i)
    EXPECT_GE(unordered[i], unordered[2]);

  EXPECT_EQ(20, cxx14::accumulate(doubled.begin(), doubled.end(), 0));
  EXPECT_EQ(120, cxx14::inner_product(doubled.begin(), doubled.end(),
                                      doubled.begin(), 0));
  EXPECT_EQ(6, cxx14::accumulate(shuffled, shuffled + 3, 0));
}

TEST(DailyDataPipeline, MoveOnlyOwnershipPipelineBalancesDeletions)
{
  counting_deleter::deleted = 0;
  int created = 0;

  {
    cxx14::unique_ptr<int, counting_deleter> released(new int(3),
                                                      counting_deleter());
    int *raw = released.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_TRUE(released.get() == 0);
    EXPECT_EQ(0, counting_deleter::deleted);
    delete raw;
  }

  {
    cxx14::vector<cxx14::unique_ptr<int, counting_deleter> > owners;
    const int values[] = { 8, 1, 5, 3, 2 };
    for (std::size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
      {
        cxx14::unique_ptr<int, counting_deleter> owner(
          new int(values[i]), counting_deleter());
        ++created;
        EXPECT_TRUE(owner.get() != 0);
        owners.push_back(cxx14::move(owner));
        EXPECT_TRUE(owner.get() == 0);
      }
    ASSERT_EQ(static_cast<std::size_t>(created), owners.size());

    cxx14::sort(owners.begin(), owners.end(), unique_less());
    EXPECT_EQ(1, *owners[0]);
    EXPECT_EQ(2, *owners[1]);
    EXPECT_EQ(8, *owners[4]);

    EXPECT_EQ(2, static_cast<int>(
                   cxx14::count_if(owners.begin(), owners.end(),
                                   unique_is_even())));

    cxx14::partial_sort(owners.begin(), owners.begin() + 3, owners.end(),
                        unique_less());
    EXPECT_EQ(1, *owners[0]);
    EXPECT_EQ(2, *owners[1]);
    EXPECT_EQ(3, *owners[2]);

    cxx14::list<cxx14::unique_ptr<int, counting_deleter> > moved;
    for (std::size_t i = 0; i < owners.size(); ++i)
      {
        moved.push_back(cxx14::move(owners[i]));
        EXPECT_TRUE(owners[i].get() == 0);
      }
    EXPECT_EQ(5u, moved.size());
    EXPECT_EQ(0, counting_deleter::deleted);

    cxx14::list<cxx14::unique_ptr<int, counting_deleter> >::iterator it =
      moved.begin();
    EXPECT_EQ(1, **it);
    ++it;
    EXPECT_EQ(2, **it);

    moved.clear();
    EXPECT_EQ(created, counting_deleter::deleted);
  }
  EXPECT_EQ(created, counting_deleter::deleted);
}

TEST(DailyDataPipeline, ThrowingElementCopyRollsBackContainerGrowth)
{
  throwing_value::live = 0;
  throwing_value::copies_before_throw = -1;

  cxx14::vector<throwing_value> values;
  values.reserve(4);
  EXPECT_EQ(0u, values.size());
  EXPECT_GE(values.capacity(), 4u);

  for (int i = 1; i <= 4; ++i)
    values.push_back(throwing_value(i));
  ASSERT_EQ(4u, values.size());
  EXPECT_EQ(4, throwing_value::live);

  throwing_value::copies_before_throw = 1;
  bool thrown = false;
  try
    {
      values.push_back(throwing_value(5));
    }
  catch (const std::runtime_error &error)
    {
      thrown = true;
      EXPECT_STREQ("copy failure", error.what());
    }
  EXPECT_TRUE(thrown);
  throwing_value::copies_before_throw = -1;

  ASSERT_EQ(4u, values.size());
  for (int i = 0; i < 4; ++i)
    EXPECT_EQ(i + 1, values[static_cast<std::size_t>(i)].value);
  EXPECT_EQ(4, throwing_value::live);

  values.push_back(throwing_value(5));
  EXPECT_EQ(5u, values.size());
  EXPECT_EQ(5, throwing_value::live);

  values.clear();
  EXPECT_EQ(0, throwing_value::live);
}
