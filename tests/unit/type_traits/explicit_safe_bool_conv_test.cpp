// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 隐式转换 / explicit 边界（[meta.rel] B30）
//
// 铁面测试规范：C++98 表达式 SFINAE 在类类型转换/私有成员访问上的取值属于
// 编译器近似档；safe-bool 惯用法、explicit 构造、拷贝边界与用户定义转换等
// 类类型精确矩阵已迁至
// tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp（C++14 严格
// std 对拍）。本文件只保留 C++98 可由语言规则精确判定的基础类型转换断言。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

// CONTRACT: type_traits:B30
TEST(TypeTraitsExplicitSafeBool, SafeBoolIdiomConversions)
{
  // 基础算术隐式转换。
  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, double>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, bool>::value));
  EXPECT_TRUE((cxx14::is_convertible<bool, int>::value));
  // 指针/整数之间无隐式转换。
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, int*>::value));
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsExplicitSafeBool, ImplicitConversionOperatorsAndChains)
{
  // 指针 cv / void* 转换链。
  EXPECT_TRUE((cxx14::is_convertible<int*, void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int*, const int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int*, int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int*>::value));
  // 不同函数指针类型之间无隐式转换（与 std 一致：false）。
  EXPECT_FALSE((cxx14::is_convertible<int (*)(int), void (*)()>::value));
  // 引用绑定方向。
  EXPECT_TRUE((cxx14::is_convertible<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int&, int&>::value));
  // 数组退化。
  EXPECT_TRUE((cxx14::is_convertible<int[3], int*>::value));
}

// CONTRACT: type_traits:B30
TEST(TypeTraitsExplicitSafeBool, ExplicitCtorAndCopyBoundaries)
{
  // 基础类型的 explicit 语义由标准转换规则决定，跨编译器一致。
  EXPECT_TRUE((cxx14::is_convertible<const char*, void*>::value) == false);
  EXPECT_TRUE((cxx14::is_convertible<char*, const void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, const int>::value));
  // 左值可拷贝初始化目标值（std::is_convertible<int&, int> == true）。
  EXPECT_TRUE((cxx14::is_convertible<int&, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, int&>::value));
}
