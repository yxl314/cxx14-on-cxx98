// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 回归：HUNT-R1-C8-01 —— pair 的成员/自由 swap 必须按标准调用元素的
// **无限定 swap**（`using std::swap; swap(a,b)`，两阶段查找命中 ADL 定制 swap），
// 而不是限定调用 std::swap 绕过元素命名空间内的定制 swap。
//
// 只用公开聚合头；纯 C++98；无平台/编译器/语言标准分支。
//
// 缺陷形态（修复前）：pair 元素无 tag 移动构造时，元素交换兜底为限定
// `::std::swap`，元素命名空间内的定制 swap 不被调用（值仍正确交换，故为静默
// 语义偏差）；标准 std::pair 同场景调用定制 swap 1 次。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>

namespace hunt_r1_c8_utility
{

// 拷贝构造/赋值可用、无 tag 移动入口的元素：修复前走 std::swap 兜底。
struct adl_value
{
  int value;

  adl_value() : value(0) {}
  explicit adl_value(int v) : value(v) {}
};

int &adl_swap_calls()
{
  static int calls = 0;
  return calls;
}

// 定义在元素类型的命名空间内：元素的无限定 swap 查找必须经 ADL 命中本函数。
void swap(adl_value &lhs, adl_value &rhs)
{
  ++adl_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

} // namespace hunt_r1_c8_utility

// REGRESSION: HUNT-R1-C8-01
TEST(UtilityRegression, HuntR1C801PairMemberSwapCallsAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, int> a(adl_value(1), 10);
  cxx14::pair<adl_value, int> b(adl_value(2), 20);

  adl_swap_calls() = 0;
  a.swap(b);

  // 定制 swap 被调用一次，两个元素都完成交换。
  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(2, a.first.value);
  EXPECT_EQ(1, b.first.value);
  EXPECT_EQ(20, a.second);
  EXPECT_EQ(10, b.second);
}

// REGRESSION: HUNT-R1-C8-01
TEST(UtilityRegression, HuntR1C801PairFreeSwapCallsAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, int> a(adl_value(3), 30);
  cxx14::pair<adl_value, int> b(adl_value(4), 40);

  // 自由 swap(pair&,pair&) 委托成员 swap，同样必须经 ADL 命中元素定制 swap。
  adl_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(4, a.first.value);
  EXPECT_EQ(3, b.first.value);
  EXPECT_EQ(40, a.second);
  EXPECT_EQ(30, b.second);

  // 无限定调用经 ADL 命中 cxx14::swap（pair 在 cxx14 命名空间）。
  adl_swap_calls() = 0;
  swap(a, b);
  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(3, a.first.value);
  EXPECT_EQ(4, b.first.value);
}

// REGRESSION: HUNT-R1-C8-01
TEST(UtilityRegression, HuntR1C801PairBothElementsUseAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, adl_value> a(adl_value(5), adl_value(6));
  cxx14::pair<adl_value, adl_value> b(adl_value(7), adl_value(8));

  adl_swap_calls() = 0;
  a.swap(b);

  // 每个元素各命中一次定制 swap。
  EXPECT_EQ(2, adl_swap_calls());
  EXPECT_EQ(7, a.first.value);
  EXPECT_EQ(5, b.first.value);
  EXPECT_EQ(8, a.second.value);
  EXPECT_EQ(6, b.second.value);
}
