// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 模块：分配器公开面同型拷贝赋值（1.0.8 B 收口 BUG-108-B-CORE-01 锚点）。
//
// 背景：1.0.7 core A 复审报告 R6 发现 detail/container/allocator.hpp 的
// new_allocator/__allocator_base/allocator 只有用户声明拷贝构造、没有拷贝赋值；
// C++14 消费方严格档（-Wdeprecated-copy + -Werror）编译容器 tag 移动赋值路径时
// 直接失败（1.0.8 已补同型拷贝赋值修复）。C++14 严格档回归由
// docs/API分析/api-surface/b-review/probes/consumer_cxx14_strict.cpp 承担；
// 本 C++98 用例锁定公开面 `cxx14::allocator` 的同型拷贝赋值可用、语义为无状态
// 分配器（赋值后等价、仍可分配/释放），防止修复被回退或引入状态的隐式变化。
//
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

// CONTRACT: container-sequences:23
TEST(ContainerAllocatorCopyAssign, PublicAllocatorSameTypeCopyAssignment)
{
  cxx14::allocator<int> source;
  cxx14::allocator<int> target;
  target = source;
  EXPECT_TRUE(target == source);
  EXPECT_FALSE(target != source);

  // 赋值后仍可正常分配/释放（无状态分配器，行为与赋值前一致）。
  cxx14::allocator<int>::pointer p = target.allocate(4);
  ASSERT_TRUE(p != 0);
  for (int i = 0; i < 4; ++i)
    p[i] = i;
  EXPECT_EQ(3, p[3]);
  target.deallocate(p, 4);

  // 链式/自赋值安全（用别名避免 clang -Wself-assign-overloaded）。
  cxx14::allocator<int>& target_alias = target;
  target = target_alias;
  EXPECT_TRUE(target == source);
}

// CONTRACT: container-sequences:20
TEST(ContainerAllocatorCopyAssign, AllocatorCopyAssignFeedsTagMovePath)
{
  // tag 移动赋值路径内部会做 allocator 相等性分派（相等 → 接管存储）；
  // 这里验证公开 allocator 的拷贝赋值与容器 tag 移动组合可用。
  typedef cxx14::vector<int, cxx14::allocator<int> > IntVector;
  IntVector source;
  source.push_back(1);
  source.push_back(2);

  IntVector target;
  target = cxx14::move(source);
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(2, target[1]);
  EXPECT_TRUE(source.empty());
  EXPECT_TRUE(target.get_allocator() == cxx14::allocator<int>());
}
