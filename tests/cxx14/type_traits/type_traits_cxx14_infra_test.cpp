// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式测试（标准版本分支）· 基础设施自检。
//
// 本目录（tests/cxx14/）承载**只在 C++14 标准模式编译**的测试：type_traits 模块
// 的标准版本分支（platform 层 `#if __cplusplus >= 201103L`，旧 MSVC 配合
// `_MSVC_LANG`）在 C++14 标准模式下与 std 精确一致，故需要以 -std=c++14 编译本库测试。
// 本 TU 证明两件事：
//   1. 本 TU 确实以 C++14 标准模式编译（标准档由 CMake 配置层注入，见
//      tests/cxx14/README.md；不满足时是编译失败，不是运行时跳过）；
//   2. 只用公开聚合头 <cxx14/type_traits/type_traits.hpp> 就能使用 type_traits。
//
// 标准档事实源：CXX14_TEST_STD_LEVEL 由 tests/CMakeLists.txt 按编译器注入为
// 标准版本宏（GCC/Clang：__cplusplus；MSVC：_MSVC_LANG —— 旧 MSVC 的
// __cplusplus 恒为 199711L，标准档必须看 _MSVC_LANG）。测试源码里不直写
// 编译器/标准探测宏，沿用 tests/ 的纯净度纪律（零例外）。
//
// C++14 语言设施（泛型 lambda / 变长模板常量）同时充当兜底：任一旧标准档下
// 本 TU 都直接编译失败。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

static_assert(CXX14_TEST_STD_LEVEL >= 201402L,
              "tests/cxx14/ 的 TU 必须以 C++14 标准模式编译（-std=c++14）");

// 标准版本分支自检：平台层唯一守卫文件 type_traits_language.hpp 归一化的
// CXX14_TT_CXX11 在 C++14 标准模式必须为 1（精确路径启用）；C++98 档为 0
// （近似路径，由 tests/regression/type_traits/hunt_r4_tt_01_test.cpp 锁定）。
static_assert(CXX14_TT_CXX11 == 1,
              "标准版本分支：C++14 标准模式下 CXX14_TT_CXX11 必须为 1");

namespace
{

// C++14 变长模板常量：C++98/11 下无法编译。
template <typename T>
constexpr T std14_probe_value = T(3);

} // namespace

TEST(TypeTraitsCxx14Infra, StandardModeIsCxx14)
{
  // C++14 泛型 lambda + 自动返回类型推导。
  auto identity = [](auto value) { return value; };
  EXPECT_EQ(3, identity(std14_probe_value<int>));
}

TEST(TypeTraitsCxx14Infra, PublicAggregateHeaderIsUsable)
{
  // 只经公开聚合头使用本库：integral_constant 的最小承诺（当前已精确）。
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  EXPECT_TRUE(cxx14::true_type::value);
  EXPECT_FALSE(cxx14::false_type::value);
}
