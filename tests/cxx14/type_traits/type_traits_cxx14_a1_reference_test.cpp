// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式（标准版本分支）· A1：右值引用形态与 std 精确对拍。
//
// 契约：`docs/test-contract/type_traits.md` §1 A07/A13/A17/A18/A20（引用类别、
// remove_reference/add_rvalue_reference/decay）与 §7 #2（A1 标准模式差异）。
// 对拍口径：transform 的 `::type` 类型身份、判定类的 `value` 均与 C++14 `std` 一致。
//
// C++98 档边界：C++98 无右值引用（`int&&` 不可拼写、`add_rvalue_reference` 与
// `add_lvalue_reference` 同值、`is_rvalue_reference` 恒 false）。精确路径只在
// C++14 标准模式启用（`CXX14_TT_CXX11 == 1`，见 support 头断言）；C++98 档的
// 近似语义由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 在
// `-std=c++98` 锁定。本文件不写 #if 标准版本分支。
//
// 编译标准：-std=c++14（由 tests/CMakeLists.txt 源文件级 COMPILE_FLAGS 覆盖
// 构建矩阵的全局 -std=c++98；旧编译器不注册本目录，见 tests/cxx14/README.md）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

// ── remove_reference：T&& / const T&& / T& / T ──
CXX14_STD14_TYPE_EQ(remove_reference, int&&);
CXX14_STD14_TYPE_EQ(remove_reference, const int&&);
CXX14_STD14_TYPE_EQ(remove_reference, volatile int&&);
CXX14_STD14_TYPE_EQ(remove_reference, int&);
CXX14_STD14_TYPE_EQ(remove_reference, int);
CXX14_STD14_TYPE_EQ(remove_reference, int*&&);

// ── add_rvalue_reference：T → T&&、引用折叠、void 保持 void ──
CXX14_STD14_TYPE_EQ(add_rvalue_reference, int);
CXX14_STD14_TYPE_EQ(add_rvalue_reference, const int);
CXX14_STD14_TYPE_EQ(add_rvalue_reference, int&);
CXX14_STD14_TYPE_EQ(add_rvalue_reference, int&&);
CXX14_STD14_TYPE_EQ(add_rvalue_reference, void);
CXX14_STD14_TYPE_EQ(add_rvalue_reference, int*);

// ── decay：右值引用/左值引用/数组/函数/const 的退化结果 ──
CXX14_STD14_TYPE_EQ(decay, int&&);
CXX14_STD14_TYPE_EQ(decay, const int&&);
CXX14_STD14_TYPE_EQ(decay, int&);
CXX14_STD14_TYPE_EQ(decay, const int&);
CXX14_STD14_TYPE_EQ(decay, int[3]);
CXX14_STD14_TYPE_EQ(decay, int());
CXX14_STD14_TYPE_EQ(decay, int (*)(int));
CXX14_STD14_TYPE_EQ(decay, int(int));
CXX14_STD14_TYPE_EQ(decay, const int);

// ── 引用类别判定：T&& 形态 ──
CXX14_STD14_VALUE_EQ(is_reference, int&&);
CXX14_STD14_VALUE_EQ(is_reference, const int&&);
CXX14_STD14_VALUE_EQ(is_reference, int&);
CXX14_STD14_VALUE_EQ(is_reference, int);
CXX14_STD14_VALUE_EQ(is_lvalue_reference, int&&);
CXX14_STD14_VALUE_EQ(is_lvalue_reference, int&);
CXX14_STD14_VALUE_EQ(is_lvalue_reference, int);
CXX14_STD14_VALUE_EQ(is_rvalue_reference, int&&);
CXX14_STD14_VALUE_EQ(is_rvalue_reference, const int&&);
CXX14_STD14_VALUE_EQ(is_rvalue_reference, int&);
CXX14_STD14_VALUE_EQ(is_rvalue_reference, int);

// ── 标准模式可拼写的 cv/ref 限定函数类型（abominable function）──
CXX14_STD14_VALUE_EQ(is_function, int() const);
CXX14_STD14_VALUE_EQ(is_function, int() volatile);
CXX14_STD14_VALUE_EQ(is_function, int() &);
CXX14_STD14_VALUE_EQ(is_function, int() &&);

TEST(TypeTraitsCxx14A1, RvalueReferenceCategoryMatchesCxx98Approximation) {
  // C++98 近似下这三条会给出 add_rvalue==add_lvalue、is_rvalue_reference 恒 false；
  // C++14 标准模式的精确路径必须给出 std 的值。
  EXPECT_TRUE((cxx14::is_reference<int&&>::value));
  EXPECT_TRUE((cxx14::is_rvalue_reference<int&&>::value));
  EXPECT_TRUE((cxx14::is_rvalue_reference<const int&&>::value));
  EXPECT_FALSE((cxx14::is_lvalue_reference<int&&>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<int&>::value));
}

TEST(TypeTraitsCxx14A1, TransformTraitsMatchStd) {
  EXPECT_TRUE((std::is_same<cxx14::remove_reference<int&&>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int>::type,
                            int&&>::value));
  EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int&>::type,
                            int&>::value));
  EXPECT_TRUE((std::is_same<cxx14::decay<int&&>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::decay<int[3]>::type, int*>::value));
}

TEST(TypeTraitsCxx14A1, FunctionTypeDecayMatchesStd) {
  typedef int (*function_pointer)(int);
  EXPECT_TRUE((std::is_same<cxx14::decay<int(int)>::type,
                            function_pointer>::value));
  EXPECT_TRUE((cxx14::is_function<int(int)>::value));
  EXPECT_FALSE((cxx14::is_function<function_pointer>::value));
}
