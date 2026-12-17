// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 容器 tag 移动赋值的边界回归：**源为空**时目标必须被正确清空、sentinel 有效、可继续复用。
//
// 发现的真实缺陷（本轮测试重写暴露）：list::operator=(const tag<list>&) 的
// “分配器相等 → O(1) 接管”路径只 _M_clear() 后 _M_steal_nodes()；源为空时
// _M_steal_nodes 是 no-op，而 _M_clear() 不重置 sentinel → sentinel 悬空，
// 随后 size()/析构解引用已释放内存（段错误）。库已修复（补 _M_init()）。
// 本文件同时把 vector/deque/forward_list 的同类空源边界一并锁定。
//
// 只使用公开接口：<cxx14/container/container.hpp>；纯 C++98、gtest；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>

#include <cstddef>
#include <iterator>

namespace
{
  // 支持 push_back()/size() 的序列（vector/deque/list）
  template <class C>
  void verify_empty_source_back_sequence()
  {
    C target;
    target.push_back(1);
    target.push_back(2);
    target.push_back(3);
    EXPECT_EQ(3u, target.size());

    C source;                        // 空源
    target = cxx14::move(source);

    EXPECT_EQ(0u, target.size());    // 目标被清空
    EXPECT_TRUE(target.empty());
    EXPECT_TRUE(target.begin() == target.end());
    EXPECT_EQ(0u, source.size());

    // sentinel 必须有效：继续插入/清空/析构都不能触到已释放内存
    target.push_back(7);
    EXPECT_EQ(1u, target.size());
    EXPECT_EQ(7, target.front());
    target.clear();
    EXPECT_TRUE(target.empty());

    // 空→空 的 tag 赋值同样安全
    C empty_source;
    target = cxx14::move(empty_source);
    EXPECT_TRUE(target.empty());
  }

  // forward_list：无 size()/push_back()，用 push_front + distance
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

    C source;                        // 空源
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

// CONTRACT: container-sequences:23
TEST(ContainerMoveAssignEmptySource, VectorEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::vector<int> >();
}

// CONTRACT: container-sequences:55
TEST(ContainerMoveAssignEmptySource, DequeEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::deque<int> >();
}

// CONTRACT: container-sequences:71
TEST(ContainerMoveAssignEmptySource, ListEmptySourceBecomesEmpty)
{
  verify_empty_source_back_sequence<cxx14::list<int> >();
}

// CONTRACT: container-sequences:94
TEST(ContainerMoveAssignEmptySource, ForwardListEmptySourceBecomesEmpty)
{
  verify_empty_source_forward_list<cxx14::forward_list<int> >();
}

// 非空源：list tag 移动赋值后目标接管内容；对象（含自移动）必须保持可用、可安全析构。
// CONTRACT: container-sequences:71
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

  // 自移动赋值：C++14 语义为“有效但未指定”，这里只要求对象保持有效、可复用、可析构。
  a = cxx14::move(a);
  EXPECT_TRUE(a.empty() || a.size() >= 1u);
  a.clear();
  a.push_back(4);
  EXPECT_EQ(1u, a.size());
}
