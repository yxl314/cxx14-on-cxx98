// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

TEST(SelfSuff, EachAggregateHeaderStandaloneProvidesItsOwnPublicFace)
{
  EXPECT_EQ(1, cxx14_test_selfsuff::algorithm_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::atomic_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::bitset_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::chrono_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::concurrency_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::container_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::error_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::functional_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::iterator_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::memory_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::move_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::smart_ptr_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::tuple_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::typeindex_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::type_traits_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::utility_probe());
  EXPECT_EQ(1, cxx14_test_selfsuff::variadic_probe());
}

TEST(SelfSuff, ProbesComeFromDisjointSingleHeaderTranslationUnits)
{
  int total = cxx14_test_selfsuff::algorithm_probe()
              + cxx14_test_selfsuff::atomic_probe()
              + cxx14_test_selfsuff::bitset_probe()
              + cxx14_test_selfsuff::chrono_probe()
              + cxx14_test_selfsuff::concurrency_probe()
              + cxx14_test_selfsuff::container_probe()
              + cxx14_test_selfsuff::error_probe()
              + cxx14_test_selfsuff::functional_probe()
              + cxx14_test_selfsuff::iterator_probe()
              + cxx14_test_selfsuff::memory_probe()
              + cxx14_test_selfsuff::move_probe()
              + cxx14_test_selfsuff::smart_ptr_probe()
              + cxx14_test_selfsuff::tuple_probe()
              + cxx14_test_selfsuff::typeindex_probe()
              + cxx14_test_selfsuff::type_traits_probe()
              + cxx14_test_selfsuff::utility_probe()
              + cxx14_test_selfsuff::variadic_probe();
  EXPECT_EQ(17, total);
}
