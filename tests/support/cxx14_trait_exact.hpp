// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/support/cxx14_trait_exact.hpp
// 单元测试的「类类型 trait 精确性」断言宏（旧编译器近似档的唯一测试侧口径）。
//
// 背景：C++98 档在缺少 __is_constructible/__is_assignable 等内建、且访问控制
// 违规不走 SFINAE 的旧编译器（GCC 4.4–4.9、Clang 3.x）上，类类型的构造/赋值/
// 默认构造/布局等 trait 只能走近似路径（契约 B 类边界，见
// docs/test-contract/type_traits.md §7 与 tests/README.md「类类型 trait 能力
// 探针与旧编译器精确性边界」）。
//
// CXX14_TEST_TT_TRAIT_EXACT（0/1）由 tests/CMakeLists.txt configure 期 include
// 公开 type_traits 聚合头真编译探测后注入；本头不写平台/编译器/版本分支：
//   * 1：现代精确档。CXX14_EXPECT_TRAIT_TRUE/FALSE 与普通 EXPECT_TRUE/FALSE
//        完全等价（逐值精确断言，失败时仍报测试源行号）。
//   * 0：旧编译器近似档。对应断言跳过（不硬编码近似值、不把已登记的 B 类边界
//        判成缺陷）；旧编译器上的行为由 tests/regression/ 的 C++98 回归用例锁定。
#ifndef CXX14_TESTS_SUPPORT_TRAIT_EXACT_HPP
#define CXX14_TESTS_SUPPORT_TRAIT_EXACT_HPP 1

#ifndef CXX14_TEST_TT_TRAIT_EXACT
#error "CXX14_TEST_TT_TRAIT_EXACT 必须由 tests/CMakeLists.txt 注入"
#endif

#if CXX14_TEST_TT_TRAIT_EXACT
#define CXX14_TT_EXACT_OR(expr) (expr)
#else
#define CXX14_TT_EXACT_OR(expr) (true)
#endif

#define CXX14_EXPECT_TRAIT_TRUE(expr) \
  do { \
    if (CXX14_TEST_TT_TRAIT_EXACT) { \
      EXPECT_TRUE(expr); \
    } \
  } while (0)

#define CXX14_EXPECT_TRAIT_FALSE(expr) \
  do { \
    if (CXX14_TEST_TT_TRAIT_EXACT) { \
      EXPECT_FALSE(expr); \
    } \
  } while (0)

#endif
