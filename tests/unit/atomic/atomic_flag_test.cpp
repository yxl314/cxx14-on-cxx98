// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

TEST(AtomicFlag, DefaultConstructedFlagIsClearAndStateMachine)
{
  cxx14::atomic_flag flag;
  EXPECT_FALSE(flag.test_and_set());
  EXPECT_TRUE(flag.test_and_set());
  EXPECT_TRUE(flag.test_and_set());
  flag.clear();
  EXPECT_FALSE(flag.test_and_set());
  flag.clear();
  flag.clear();
  EXPECT_FALSE(flag.test_and_set());
}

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
  EXPECT_TRUE(second.test_and_set());
  second.clear();
  EXPECT_FALSE(second.test_and_set());
}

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

TEST(AtomicFlag, MutexProtocolSingleThread)
{
  cxx14::atomic_flag flag;
  int counter = 0;

  EXPECT_FALSE(flag.test_and_set());
  ++counter;
  EXPECT_TRUE(flag.test_and_set());
  EXPECT_EQ(1, counter);
  flag.clear();

  EXPECT_FALSE(flag.test_and_set());
  counter += 10;
  flag.clear();
  EXPECT_EQ(11, counter);
}
