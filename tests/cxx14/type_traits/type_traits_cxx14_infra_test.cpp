// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式测试 · 基础设施自检。
//
// 本目录（tests/cxx14/）承载只在 C++14 标准模式编译的测试：type_traits 模块的
// 平台层标准版本内建路径在 C++14 标准模式下与 std 精确一致，故需要以
// -std=c++14 编译。
// 本 TU 证明两件事：
//   1. 本 TU 确实以 C++14 标准模式编译（C++14 语言设施在旧标准档下直接编译
//      失败，不存在运行时跳过）；
//   2. 只用公开聚合头 <cxx14/type_traits/type_traits.hpp> 就能使用 type_traits。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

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
