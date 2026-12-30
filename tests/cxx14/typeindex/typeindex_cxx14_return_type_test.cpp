// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>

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
constexpr decltype(auto) selfcheck_ref(int &value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

}

TEST(TypeIndexCxx14ReturnType, ComparisonsDeduceBoolAndMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const ::std::type_info &long_info = typeid(long);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(long_info);
  const cxx14_ti from_typeid(typeid(int));
  const std_ti sa(int_info);
  const std_ti sb(int_info);
  const std_ti sc(long_info);

  auto eq = (a == b);
  decltype(auto) ne = (a != c);
  auto lt = (a < c);
  auto le = (a <= b);
  auto gt = (a > c);
  auto ge = (a >= b);
EXPECT_EQ(eq, (sa == sb));
  EXPECT_EQ(ne, (sa != sc));
  EXPECT_EQ(lt, (sa < sc));
  EXPECT_EQ(le, (sa <= sb));
  EXPECT_EQ(gt, (sa > sc));
  EXPECT_EQ(ge, (sa >= sb));

  EXPECT_TRUE(eq);
  EXPECT_TRUE(ne);
  EXPECT_FALSE(a != b);
  EXPECT_TRUE(a == from_typeid);
  EXPECT_TRUE(from_typeid == a);
  EXPECT_EQ(a == c, sa == sc);
  EXPECT_EQ(a != b, sa != sb);
  EXPECT_EQ(a < c, sa < sc);
  EXPECT_EQ(c < a, sc < sa);
  EXPECT_EQ(a <= c, sa <= sc);
  EXPECT_EQ(a > c, sa > sc);
  EXPECT_EQ(c > a, sc > sa);
  EXPECT_EQ(a >= c, sa >= sc);
  EXPECT_EQ((a < c), !(c < a));
  EXPECT_EQ((a > c), (c < a));
  EXPECT_EQ((a <= b), !(b < a));
  EXPECT_EQ((a >= b), !(a < b));
}

TEST(TypeIndexCxx14ReturnType, NameAndHashCodeDeduceValueTypesAndMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(typeid(double));
  const std_ti sa(int_info);
  const cxx14_ti_hash h = {};  // v22：clang 3.8 系对 C++14 "constexpr 默认构造可默认初始化 const" 规则实现不全，显式 {} 全标准合法

  decltype(auto) nm = a.name();
  auto hc = a.hash_code();
EXPECT_TRUE(nm != 0);
  EXPECT_STREQ(nm, int_info.name());
  EXPECT_STREQ(nm, sa.name());
  EXPECT_STREQ(nm, b.name());
  EXPECT_EQ(nm, a.name());

  EXPECT_EQ(hc, a.hash_code());
  EXPECT_EQ(hc, b.hash_code());
  EXPECT_EQ(hc, h(a));
  EXPECT_EQ(h(a), h(b));
  EXPECT_EQ(c.hash_code(), h(c));
  EXPECT_EQ(a.hash_code() == b.hash_code(), sa == sa);
}

TEST(TypeIndexCxx14ReturnType, ConstMembersAndHashFunctorBindByExactReturnTypes)
{
  bool (cxx14_ti::*eq)(const cxx14_ti &) const = &cxx14_ti::operator==;
  bool (cxx14_ti::*ne)(const cxx14_ti &) const = &cxx14_ti::operator!=;
  bool (cxx14_ti::*lt)(const cxx14_ti &) const = &cxx14_ti::operator<;
  bool (cxx14_ti::*le)(const cxx14_ti &) const = &cxx14_ti::operator<=;
  bool (cxx14_ti::*gt)(const cxx14_ti &) const = &cxx14_ti::operator>;
  bool (cxx14_ti::*ge)(const cxx14_ti &) const = &cxx14_ti::operator>=;
  ::std::size_t (cxx14_ti::*hc)() const = &cxx14_ti::hash_code;
  const char *(cxx14_ti::*nm)() const = &cxx14_ti::name;
  ::std::size_t (cxx14_ti_hash::*fn)(const cxx14_ti &) const =
      &cxx14_ti_hash::operator();

  const cxx14_ti a(typeid(int));
  const cxx14_ti b(typeid(int));
  const cxx14_ti c(typeid(double));
  const cxx14_ti_hash h = {};  // v22：clang 3.8 系对 C++14 "constexpr 默认构造可默认初始化 const" 规则实现不全，显式 {} 全标准合法

  EXPECT_TRUE((a.*eq)(b));
  EXPECT_FALSE((a.*ne)(b));
  EXPECT_TRUE((a.*lt)(c) || (c.*lt)(a));
  EXPECT_EQ((a.*lt)(c), !(c.*lt)(a));
  EXPECT_EQ((a.*gt)(c), (c.*lt)(a));
  EXPECT_EQ((a.*le)(b), !((b.*lt)(a)));
  EXPECT_EQ((a.*ge)(b), !((a.*lt)(b)));
  EXPECT_EQ((a.*hc)(), (b.*hc)());
  EXPECT_EQ((a.*hc)(), (h.*fn)(a));
  EXPECT_STREQ((a.*nm)(), a.name());

  const cxx14_ti_hash::argument_type &arg = a;
  const cxx14_ti_hash::result_type r = h(arg);
  decltype(auto) hr = h(a);
EXPECT_EQ(r, a.hash_code());
  EXPECT_EQ(hr, a.hash_code());
  EXPECT_EQ(h(c), c.hash_code());
}
