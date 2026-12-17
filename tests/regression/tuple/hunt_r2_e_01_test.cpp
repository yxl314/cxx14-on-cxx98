// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/tuple/hunt_r2_e_01_test.cpp
//
// HUNT-R2-E-01（P2）：tuple(const tag<pair<U1,U2>>&) 对非 const 引用元素硬错误。
//
// 缺陷形态（修复前）：pair 右值（tag 载体）构造 tuple 的实现直接
// `cxx14::move(__pair_in.get().first)`；对非 const 引用元素，平凡入口 ① 把
// `int&` 搬成 int 副本（move.hpp 语义：平凡类型 move 即拷贝），随后
// _Head_base<T&> 无法由 const int& 初始化 -> 硬编译错误。真实的
// `tuple<int&,int&> t(cxx14::move(make_pair(ref(x), ref(y))))` 完全不可用；
// 而 std 逐元素以 get<I>(pair&&) 取回 referent 左值绑定引用元素，写穿原对象。
//
// 修复：与同型/转换 tuple tag ctor 同构，改用 detail::tuple_move_marker
// （引用元素转发 tag<E>、值元素 move_if_noexcept），不再直接 cxx14::move。
//
// 回归判据：pair<引用元素> 的 tag 载体构造必须可编译、绑定同一 referent 并
// 写穿原对象（make_pair(ref,ref) 的族也成立），同时既有值元素 pair 互操作
// 不回退。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_r2_e_01
{

// 同型引用元素：pair<int&,int&> -> tuple<int&,int&>。
// REGRESSION: HUNT-R2-E-01
TEST(TupleRegression, HuntR2E01PairRefElementsBindAndWriteThrough)
{
  int x = 1;
  int y = 2;
  cxx14::pair<int &, int &> p(x, y);
  cxx14::tuple<int &, int &> t(cxx14::move(p));

  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));

  cxx14::get<0>(t) = 42;
  cxx14::get<1>(t) = 43;
  EXPECT_EQ(42, x);
  EXPECT_EQ(43, y);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));
}

// make_pair(ref, ref) -> pair<int&,int&> -> tuple<int&,int&>（真实高频形态）。
// REGRESSION: HUNT-R2-E-01
TEST(TupleRegression, HuntR2E01MakePairRefToTupleRef)
{
  int x = 7;
  int y = 8;
  cxx14::pair<int &, int &> p =
      cxx14::make_pair(cxx14::ref(x), cxx14::ref(y));
  cxx14::tuple<int &, int &> t(cxx14::move(p));

  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));

  cxx14::get<0>(t) = 70;
  cxx14::get<1>(t) = 80;
  EXPECT_EQ(70, x);
  EXPECT_EQ(80, y);
}

// 混合引用/值元素与 const 引用元素：转换面不得硬错，引用元素写穿、值元素搬值。
// REGRESSION: HUNT-R2-E-01
TEST(TupleRegression, HuntR2E01MixedRefAndConstRefElements)
{
  int x = 3;
  int y = 4;

  cxx14::pair<int &, int> p_mixed(x, y);
  cxx14::tuple<int &, int> t_mixed(cxx14::move(p_mixed));
  EXPECT_EQ(&x, &cxx14::get<0>(t_mixed));
  EXPECT_EQ(4, cxx14::get<1>(t_mixed));
  cxx14::get<0>(t_mixed) = 30;
  EXPECT_EQ(30, x);
  EXPECT_EQ(4, y);

  int z = 5;
  cxx14::pair<const int &, int &> p_const(z, x);
  cxx14::tuple<const int &, int &> t_const(cxx14::move(p_const));
  EXPECT_EQ(&z, &cxx14::get<0>(t_const));
  EXPECT_EQ(&x, &cxx14::get<1>(t_const));
  EXPECT_EQ(5, cxx14::get<0>(t_const));
  cxx14::get<1>(t_const) = 31;
  EXPECT_EQ(31, x);
}

// 非 tag 的拷贝转换（pair 左值 -> tuple）对引用元素同样写穿（既有行为不回退）。
// REGRESSION: HUNT-R2-E-01
TEST(TupleRegression, HuntR2E01PairCopyCtorRefElementsStillWork)
{
  int x = 11;
  int y = 12;
  cxx14::pair<int &, int &> p(x, y);
  cxx14::tuple<int &, int &> t(p);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));
  cxx14::get<1>(t) = 120;
  EXPECT_EQ(120, y);
}

// 值元素 pair 的 tag 载体构造仍按值/移动正确搬运（不回退）。
// REGRESSION: HUNT-R2-E-01
TEST(TupleRegression, HuntR2E01ValuePairTagCtorStillWorks)
{
  cxx14::pair<int, int> p(1, 2);
  cxx14::tuple<int, int> t(cxx14::move(p));
  EXPECT_EQ(1, cxx14::get<0>(t));
  EXPECT_EQ(2, cxx14::get<1>(t));
  cxx14::get<0>(t) = 10;
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(10, cxx14::get<0>(t));
}

} // namespace hunt_r2_e_01
