// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>
#include <iterator>

namespace
{
  template <class C>
  void verify_empty_source_back_sequence()
  {
    C target;
    target.push_back(1);
    target.push_back(2);
    target.push_back(3);
    EXPECT_EQ(3u, target.size());

    C source;
    target = cxx14::move(source);

    EXPECT_EQ(0u, target.size());
    EXPECT_TRUE(target.empty());
    EXPECT_TRUE(target.begin() == target.end());
    EXPECT_EQ(0u, source.size());

    target.push_back(7);
    EXPECT_EQ(1u, target.size());
    EXPECT_EQ(7, target.front());
    target.clear();
    EXPECT_TRUE(target.empty());

    C empty_source;
    target = cxx14::move(empty_source);
    EXPECT_TRUE(target.empty());
  }

  template <class C>
  std::size_t fwd_size(const C& c)
  {
    return static_cast<std::size_t>(cxx14::distance(c.begin(), c.end()));
  }

  template <class C>
  void verify_empty_source_forward_list()
  {
    C target;
    target.push_front(1);
    target.push_front(2);
    target.push_front(3);
    EXPECT_EQ(3u, fwd_size(target));

    C source;
    target = cxx14::move(source);

    EXPECT_EQ(0u, fwd_size(target));
    EXPECT_TRUE(target.empty());
    EXPECT_TRUE(target.begin() == target.end());
    EXPECT_EQ(0u, fwd_size(source));

    target.push_front(7);
    EXPECT_EQ(1u, fwd_size(target));
    EXPECT_EQ(7, target.front());
    target.clear();
    EXPECT_TRUE(target.empty());

    C empty_source;
    target = cxx14::move(empty_source);
    EXPECT_TRUE(target.empty());
  }
}

TEST(ContainerMoveAssignEmptySource, VectorEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::vector<int> >();
}

TEST(ContainerMoveAssignEmptySource, DequeEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::deque<int> >();
}

TEST(ContainerMoveAssignEmptySource, ListEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::list<int> >();
}

TEST(ContainerMoveAssignEmptySource, ForwardListEmptySourceBecomesEmpty)
{
  verify_empty_source_forward_list<cxx14::forward_list<int> >();
}

TEST(ContainerMoveAssignEmptySource, ListNonEmptySourceStealsAndStaysUsable)
{
  cxx14::list<int> a;
  a.push_back(1);
  cxx14::list<int> b;
  b.push_back(2);
  b.push_back(3);

  a = cxx14::move(b);
  ASSERT_EQ(2u, a.size());
  EXPECT_EQ(2, a.front());
  EXPECT_EQ(3, a.back());

  a = cxx14::move(a);
  EXPECT_TRUE(a.empty() || a.size() >= 1u);
  a.clear();
  a.push_back(4);
  EXPECT_EQ(1u, a.size());
}
