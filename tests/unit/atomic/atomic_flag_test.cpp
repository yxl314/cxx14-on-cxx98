// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 单元测试：atomic_flag 与其自由函数。
//
// 契约来源：docs/test-contract/atomic.md §1 的 A/B 行。本文件覆盖
//   A16 atomic_flag 默认构造 / test_and_set（返回旧值并置位）/ clear；
//   A17 自由函数 atomic_flag_test_and_set/atomic_flag_clear；
//   B2 默认构造即 clear（文档化差异：C++14 依赖 ATOMIC_FLAG_INIT）。
// 只包含公开聚合头 <cxx14/atomic/atomic.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

// CONTRACT: atomic:A16
// CONTRACT: atomic:B2 —— 默认构造的 flag 处于 clear 状态；test_and_set 返回旧值
// 并把 flag 置位；clear 后回到 clear；重复 test_and_set 幂等。
TEST(AtomicFlag, DefaultConstructedFlagIsClearAndStateMachine)
{
  cxx14::atomic_flag flag;
  EXPECT_FALSE(flag.test_and_set()); // 旧值 false，随后置位
  EXPECT_TRUE(flag.test_and_set());  // 已置位：旧值 true，状态不变
  EXPECT_TRUE(flag.test_and_set());  // 幂等
  flag.clear();
  EXPECT_FALSE(flag.test_and_set()); // 清除后旧值 false
  flag.clear();
  flag.clear();                      // 重复 clear 幂等
  EXPECT_FALSE(flag.test_and_set());
}

// CONTRACT: atomic:A16 —— 多个 flag 实例互不影响。
TEST(AtomicFlag, IndependentInstances)
{
  cxx14::atomic_flag first;
  cxx14::atomic_flag second;

  EXPECT_FALSE(first.test_and_set());
  EXPECT_FALSE(second.test_and_set());

  EXPECT_TRUE(first.test_and_set());
  EXPECT_TRUE(second.test_and_set());

  first.clear();
  EXPECT_FALSE(first.test_and_set());
  EXPECT_TRUE(second.test_and_set()); // second 不受 first 影响
  second.clear();
  EXPECT_FALSE(second.test_and_set());
}

// CONTRACT: atomic:A17 —— 自由函数转调成员，语义相同。
TEST(AtomicFlag, FreeFunctions)
{
  cxx14::atomic_flag flag;
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&flag));
  EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&flag));
  cxx14::atomic_flag_clear(&flag);
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&flag));
  cxx14::atomic_flag_clear(&flag);
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&flag));
}

// CONTRACT: atomic:A16 —— flag 作为单线程互斥协议：临界区内可见「已置位」，
// 退出后重新可获取。
TEST(AtomicFlag, MutexProtocolSingleThread)
{
  cxx14::atomic_flag flag;
  int counter = 0;

  EXPECT_FALSE(flag.test_and_set());
  ++counter;
  EXPECT_TRUE(flag.test_and_set()); // 重入被拒绝
  EXPECT_EQ(1, counter);
  flag.clear();

  EXPECT_FALSE(flag.test_and_set());
  counter += 10;
  flag.clear();
  EXPECT_EQ(11, counter);
}
