// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（二）：17 个模块聚合头的单头自足。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #2 每个 <cxx14/<m>/<m>.hpp> 单独 include（不含伞头/其它模块头）即可使用本模块公开面；
//   #14 模块聚合头不越界聚合其它模块（正向证据：每个聚合头只凭自身即可提供
//       本模块公开面；「不导出其它模块名」的反向由 tests/negative 编译失败用例承担）。
//
// 机制：同目录 17 个 selfsuff_test_<module>.cpp 辅助 TU 各自只 include 一个模块
// 聚合头并定义 probe；本 TU 只 include 伞头 + 共享声明，链接全部辅助 TU 后逐个
// 调用 probe。任一聚合头漏 include 前置模块，对应辅助 TU 直接编译失败。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

// CONTRACT: cxx14:2 —— 17 个模块聚合头单头自足：每个辅助 TU 只含一个聚合头
// CONTRACT: cxx14:14 —— 单头即可提供本模块公开面（不依赖伞头或其它聚合头）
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

// CONTRACT: cxx14:2 —— 单头自足的另一可观察面：辅助 TU 之间互不共享 include 面，
// 因此任一模块聚合头把「本模块所需前置模块」漏在 detail 之外的显式 include 里，
// 只有该辅助 TU 编译失败，伞头 TU 仍绿——定位能力由 17 个独立 TU 保证。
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
