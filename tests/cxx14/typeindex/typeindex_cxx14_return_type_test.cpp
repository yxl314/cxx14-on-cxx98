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
static_assert(selfcheck(), "必须以 C++14 标准模式编译（decltype(auto) 保留引用类别）");
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

static_assert(::std::is_literal_type<cxx14_ti>::value
                  == ::std::is_literal_type<std_ti>::value,
              "type_index 的字面类型判定必须与 std 一致");
static_assert(!::std::is_literal_type<cxx14_ti>::value,
              "type_index 非字面类型：标准未要求 constexpr，也不应标注 constexpr");
static_assert(::std::is_trivially_copyable<cxx14_ti>::value
                  == ::std::is_trivially_copyable<std_ti>::value,
              "type_index 的平凡可拷贝性必须与 std 一致");
static_assert(::std::is_trivially_destructible<cxx14_ti>::value
                  == ::std::is_trivially_destructible<std_ti>::value,
              "type_index 的平凡可析构性必须与 std 一致");

static_assert(::std::is_convertible<const ::std::type_info &, cxx14_ti>::value
                  == ::std::is_convertible<const ::std::type_info &, std_ti>::value,
              "type_index(const type_info&) 的隐式转换性必须与 std 一致（标准无 explicit）");
static_assert(::std::is_constructible<cxx14_ti, const ::std::type_info &>::value,
              "type_index 必须可由 const type_info& 构造");
static_assert(
    ::std::is_same<decltype(cxx14_ti(::std::declval<const ::std::type_info &>())),
                   cxx14_ti>::value,
    "type_index(const type_info&) 的返回类型必须为 type_index");
static_assert(
    ::std::is_same<decltype(std_ti(::std::declval<const ::std::type_info &>())),
                   std_ti>::value,
    "std::type_index(const type_info&) 的返回类型必须为 std::type_index");

static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            == ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator== 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            == ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            == ::std::declval<const std_ti &>())>::value,
    "operator== 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            != ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator!= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            != ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            != ::std::declval<const std_ti &>())>::value,
    "operator!= 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            < ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator< 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            < ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            < ::std::declval<const std_ti &>())>::value,
    "operator< 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            <= ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator<= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            <= ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            <= ::std::declval<const std_ti &>())>::value,
    "operator<= 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            > ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator> 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            > ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            > ::std::declval<const std_ti &>())>::value,
    "operator> 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            >= ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator>= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            >= ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            >= ::std::declval<const std_ti &>())>::value,
    "operator>= 返回类型必须与 std 一致");

static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().name()),
                   const char *>::value,
    "name() 返回类型必须为 const char*（按值、无顶层 const）");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().name()),
                   decltype(::std::declval<const std_ti &>().name())>::value,
    "name() 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().hash_code()),
                   ::std::size_t>::value,
    "hash_code() 返回类型必须为 std::size_t（按值）");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().hash_code()),
                   decltype(::std::declval<const std_ti &>().hash_code())>::value,
    "hash_code() 返回类型必须与 std 一致");

static_assert(::std::is_same<cxx14_ti_hash::result_type, ::std::size_t>::value,
              "hash<type_index>::result_type 必须为 std::size_t");
static_assert(::std::is_same<cxx14_ti_hash::argument_type, cxx14_ti>::value,
              "hash<type_index>::argument_type 必须为 type_index");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti_hash &>()(
                       ::std::declval<const cxx14_ti &>())),
                   ::std::size_t>::value,
    "hash<type_index>::operator() 返回类型必须为 std::size_t");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti_hash &>()(
                       ::std::declval<const cxx14_ti &>())),
                   decltype(::std::declval<const std_ti_hash &>()(
                       ::std::declval<const std_ti &>()))>::value,
    "hash<type_index>::operator() 返回类型必须与 std 一致");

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
  static_assert(::std::is_same<decltype(eq), bool>::value,
                "operator== 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(ne), bool>::value,
                "operator!= 的 decltype(auto) 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(lt), bool>::value,
                "operator< 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(le), bool>::value,
                "operator<= 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(gt), bool>::value,
                "operator> 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(ge), bool>::value,
                "operator>= 的 auto 推导结果必须为 bool");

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
  const cxx14_ti_hash h;

  decltype(auto) nm = a.name();
  auto hc = a.hash_code();
  static_assert(::std::is_same<decltype(nm), const char *>::value,
                "name() 的 decltype(auto) 推导结果必须为 const char*");
  static_assert(::std::is_same<decltype(hc), ::std::size_t>::value,
                "hash_code() 的 auto 推导结果必须为 std::size_t");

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
  const cxx14_ti_hash h;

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
  static_assert(::std::is_same<decltype(hr), ::std::size_t>::value,
                "hash<type_index>::operator() 的 decltype(auto) 推导结果必须为 std::size_t");
  EXPECT_EQ(r, a.hash_code());
  EXPECT_EQ(hr, a.hash_code());
  EXPECT_EQ(h(c), c.hash_code());
}
