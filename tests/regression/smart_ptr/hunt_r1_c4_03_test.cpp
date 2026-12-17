// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/smart_ptr/hunt_r1_c4_03_test.cpp
//
// 回归：HUNT-R1-C4-03 —— `shared_ptr<T[]>` / `shared_ptr<T[N]>` 的有序比较
// （4 个双 shared_ptr 重载 + 8 个 nullptr 重载共 12 个）曾以 `_Tp*`（数组
// 类型时是「指向数组的指针」int(*)[]）实例化 `std::less`，与 get() 的
// element_type*（元素指针 int*）不匹配而不可实例化。本用例覆盖标量数组/
// 定长数组/const 元素/异型数组，断言 12 个重载可实例化且与「按元素指针的
// 严格全序」一致。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <functional>

namespace
{

// T[] 形态：4 个双指针 + 8 个 nullptr 重载。
void check_array_shared_ordered()
{
  cxx14::shared_ptr<int[]> first(new int[2]);
  cxx14::shared_ptr<int[]> second(new int[2]);
  cxx14::shared_ptr<int[]> first_copy(first);

  EXPECT_TRUE(first < second || second < first);
  EXPECT_FALSE(first < first_copy);
  EXPECT_FALSE(first > first_copy);
  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_TRUE((first < second) != (second < first));
  EXPECT_TRUE(first < second ? second > first : first > second);

  // 与元素指针的 std::less 一致（标准：按 get() 的严格全序）。
  EXPECT_EQ(std::less<int *>()(first.get(), second.get()), first < second);
  EXPECT_EQ(std::less<int *>()(second.get(), first.get()), second < first);

  // nullptr 形式（两方向 × 4 运算符）。
  cxx14::shared_ptr<int[]> empty;
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
  EXPECT_TRUE((first < 0) != (0 < first));
  EXPECT_EQ(!(0 < first), first <= 0);
  EXPECT_EQ(0 < first, first > 0);
  EXPECT_EQ(!(first < 0), first >= 0);
}

// T[N] 形态。
void check_fixed_array_shared_ordered()
{
  cxx14::shared_ptr<int[3]> first(new int[3]);
  cxx14::shared_ptr<int[3]> second(new int[3]);
  cxx14::shared_ptr<int[3]> first_copy(first);

  EXPECT_FALSE(first < first_copy);
  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_TRUE((first < second) != (second < first));
  EXPECT_EQ(std::less<int *>()(first.get(), second.get()), first < second);

  cxx14::shared_ptr<int[3]> empty;
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
}

// const 元素 + 异型数组（T[] vs T[N]）。
void check_const_and_mixed_array_shared_ordered()
{
  cxx14::shared_ptr<const int[]> const_first(new int[2]);
  cxx14::shared_ptr<const int[]> const_first_copy(const_first);
  EXPECT_FALSE(const_first < const_first_copy);
  EXPECT_TRUE(const_first <= const_first_copy);
  EXPECT_TRUE(const_first >= const_first_copy);
  // 非空值与 0：与「空指针值」比较的三歧性（严格全序 → 恰有一支成立）。
  EXPECT_TRUE((const_first < 0) != (0 < const_first));
  EXPECT_EQ(!(0 < const_first), const_first <= 0);
  EXPECT_EQ(!(const_first < 0), 0 <= const_first);
  EXPECT_EQ(0 < const_first, const_first > 0);
  EXPECT_EQ(!(const_first < 0), const_first >= 0);

  cxx14::shared_ptr<int[]> dynamic_array(new int[2]);
  cxx14::shared_ptr<int[3]> fixed_array(new int[3]);
  // 异型数组：common_type<int*, int*> == int*，三歧性成立。
  EXPECT_TRUE((dynamic_array < fixed_array) != (fixed_array < dynamic_array));
  EXPECT_FALSE(dynamic_array == fixed_array);

  // less<shared_ptr<T[]>> 泛型形态可用（_Sp_less 用 element_type*）。
  EXPECT_FALSE(std::less<cxx14::shared_ptr<int[]> >()(dynamic_array,
                                                      dynamic_array));
  EXPECT_EQ(dynamic_array < fixed_array,
            std::less<int *>()(dynamic_array.get(), fixed_array.get()));
}

} // namespace

// REGRESSION: HUNT-R1-C4-03
TEST(SmartPtrRegression, HuntR1C403ArraySharedOrderedComparison)
{
  check_array_shared_ordered();
  check_fixed_array_shared_ordered();
  check_const_and_mixed_array_shared_ordered();
}
