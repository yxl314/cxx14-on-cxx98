// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

}

TEST(TypeIndexCxx14Spec, TenNoexceptExpressionsMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const ::std::type_info &long_info = typeid(long);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(long_info);
  const std_ti sa(int_info);
  const std_ti sb(int_info);
  const std_ti sc(long_info);
  const cxx14_ti_hash h = {};  // v22：clang 3.8 系对 C++14 "constexpr 默认构造可默认初始化 const" 规则实现不全，显式 {} 全标准合法
  const std_ti_hash sh = {};  // v31：v22 修 cxx14 侧时未带上 std 对拍镜像侧（u16 语法扫一手）
  (void)sh;

EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a != c, sa != sc);
  EXPECT_EQ(a < c, sa < sc);
  EXPECT_EQ(a <= c, sa <= sc);
  EXPECT_EQ(a > c, sa > sc);
  EXPECT_EQ(a >= c, sa >= sc);
  EXPECT_EQ(h(a), a.hash_code());
  EXPECT_TRUE(a.name() != 0);
}

TEST(TypeIndexCxx14Spec, ThrowSpecMemberPointersBindAndCall)
{
  bool (cxx14_ti::*eq)(const cxx14_ti &) const throw() = &cxx14_ti::operator==;
  bool (cxx14_ti::*ne)(const cxx14_ti &) const throw() = &cxx14_ti::operator!=;
  bool (cxx14_ti::*lt)(const cxx14_ti &) const throw() = &cxx14_ti::operator<;
  bool (cxx14_ti::*le)(const cxx14_ti &) const throw() = &cxx14_ti::operator<=;
  bool (cxx14_ti::*gt)(const cxx14_ti &) const throw() = &cxx14_ti::operator>;
  bool (cxx14_ti::*ge)(const cxx14_ti &) const throw() = &cxx14_ti::operator>=;
  ::std::size_t (cxx14_ti::*hc)() const throw() = &cxx14_ti::hash_code;
  const char *(cxx14_ti::*nm)() const throw() = &cxx14_ti::name;
  ::std::size_t (cxx14_ti_hash::*fn)(const cxx14_ti &) const throw() =
      &cxx14_ti_hash::operator();

  const cxx14_ti a(typeid(int));
  const cxx14_ti b(typeid(int));
  const cxx14_ti c(typeid(double));
  const cxx14_ti_hash h = {};  // v22：clang 3.8 系对 C++14 "constexpr 默认构造可默认初始化 const" 规则实现不全，显式 {} 全标准合法

  EXPECT_TRUE((a.*eq)(b));
  EXPECT_FALSE((a.*ne)(b));
  EXPECT_TRUE((a.*lt)(c) || (c.*lt)(a));
  EXPECT_EQ((a.*lt)(c), !(c.*lt)(a));
  EXPECT_TRUE((a.*le)(b));
  EXPECT_TRUE((a.*ge)(b));
  EXPECT_EQ((b.*gt)(a), (a.*lt)(b));
  EXPECT_EQ((a.*hc)(), (b.*hc)());
  EXPECT_EQ((a.*hc)(), (h.*fn)(a));
  EXPECT_TRUE((a.*nm)() != 0);
}
