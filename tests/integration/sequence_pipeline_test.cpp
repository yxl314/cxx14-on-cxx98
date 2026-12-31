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

struct referent_less
{
  bool operator()(const cxx14::shared_ptr<int> &lhs,
                  const cxx14::shared_ptr<int> &rhs) const
  {
    return *lhs < *rhs;
  }
};

struct referent_is
{
  explicit referent_is(int expected) : expected(expected) { }
  bool operator()(const cxx14::shared_ptr<int> &value) const
  {
    return *value == expected;
  }
  int expected;
};

struct unique_less
{
  bool operator()(const cxx14::unique_ptr<int> &lhs,
                  const cxx14::unique_ptr<int> &rhs) const
  {
    return *lhs < *rhs;
  }
};

struct throwing_less
{
  bool operator()(int lhs, int rhs) const
  {
    (void)lhs;
    (void)rhs;
    throw std::runtime_error("comparator failure");
  }
};

}

TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)
{
  cxx14::vector<cxx14::shared_ptr<int> > values;
  const int unordered[] = { 5, 2, 4, 1, 3 };
  for (std::size_t i = 0; i < sizeof(unordered) / sizeof(unordered[0]); ++i)
    {
      cxx14::shared_ptr<int> element = cxx14::make_shared<int>(unordered[i]);
      EXPECT_EQ(1L, element.use_count());
      values.push_back(element);
      EXPECT_EQ(2L, element.use_count());
    }
  ASSERT_EQ(5u, values.size());

  cxx14::sort(values.begin(), values.end(), referent_less());
  for (std::size_t i = 1; i < values.size(); ++i)
    EXPECT_TRUE(*values[i - 1] < *values[i]);

  cxx14::vector<cxx14::shared_ptr<int> >::iterator found =
    cxx14::find_if(values.begin(), values.end(), referent_is(3));
  ASSERT_TRUE(found != values.end());
  EXPECT_EQ(3, **found);

  cxx14::shared_ptr<int> keep = *found;
  EXPECT_EQ(2L, keep.use_count());
  EXPECT_EQ(5, static_cast<int>(cxx14::distance(values.begin(), values.end())));

  values.clear();
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(1L, keep.use_count());
  EXPECT_EQ(3, *keep);
}

TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)
{
  cxx14::unique_ptr<int> source(new int(9));
  ASSERT_TRUE(source.get() != 0);

  cxx14::unique_ptr<int> recipient(cxx14::move(source));
  EXPECT_TRUE(source.get() == 0);
  ASSERT_TRUE(recipient.get() != 0);
  EXPECT_EQ(9, *recipient);

  cxx14::vector<cxx14::unique_ptr<int> > owners;
  owners.push_back(cxx14::move(recipient));
  EXPECT_TRUE(recipient.get() == 0);
  cxx14::unique_ptr<int> next(new int(2));
  cxx14::unique_ptr<int> last(new int(7));
  owners.push_back(cxx14::move(next));
  owners.push_back(cxx14::move(last));
  ASSERT_EQ(3u, owners.size());

  cxx14::sort(owners.begin(), owners.end(), unique_less());
  EXPECT_EQ(2, *owners[0]);
  EXPECT_EQ(7, *owners[1]);
  EXPECT_EQ(9, *owners[2]);

  cxx14::unique_ptr<int> final_owner(cxx14::move(owners[0]));
  EXPECT_TRUE(owners[0].get() == 0);
  EXPECT_EQ(2, *final_owner);
}

TEST(SequencePipeline, ComparatorExceptionPropagatesAndContainerStaysValid)
{
  cxx14::vector<int> values;
  for (int i = 0; i < 8; ++i)
    values.push_back(8 - i);

  bool thrown = false;
  try
    {
      cxx14::sort(values.begin(), values.end(), throwing_less());
    }
  catch (const std::runtime_error &error)
    {
      thrown = true;
      EXPECT_STREQ("comparator failure", error.what());
    }
  EXPECT_TRUE(thrown);

  ASSERT_EQ(8u, values.size());
  int checksum = 0;
  for (std::size_t i = 0; i < values.size(); ++i)
    checksum += values[i];
  EXPECT_EQ(36, checksum);
}
