// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 模块 bughunt round2 探针 1：typelist 查询/变换/深表/cv
#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>
#include <cstddef>

template <typename A, typename B> struct Same
{
  static const bool value = cxx14::is_same<A, B>::value;
};
template <typename A, typename B> const bool Same<A, B>::value;

typedef cxx14::null_type nil;
typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<double, nil> > > TL3;
typedef cxx14::typelist<int, nil> TL1;

// 深表构造：64/96/128 元
template <int N>
struct deep_builder {
  typedef cxx14::typelist<int, typename deep_builder<N - 1>::type> type;
};
template <>
struct deep_builder<0> { typedef nil type; };
typedef deep_builder<64>::type Deep64;
typedef deep_builder<96>::type Deep96;
typedef deep_builder<128>::type Deep128;

template <typename TL>
struct is_deep_table_ok {
  static const bool value = (cxx14::tuple_size<TL>::value > 0);
};

TEST(HuntR2VariadicTypelist, BasicQueries) {
  EXPECT_TRUE((cxx14::tuple_size<nil>::value == 0));
  EXPECT_TRUE((cxx14::tuple_size<TL1>::value == 1));
  EXPECT_TRUE((cxx14::tuple_size<TL3>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<const TL3>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<volatile TL3>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<const volatile TL3>::value == 3));
  EXPECT_TRUE((cxx14::tuple_size<const nil>::value == 0));
  EXPECT_TRUE((Same<cxx14::typelist<int, nil>::head, int>::value));
  EXPECT_TRUE((Same<cxx14::typelist<int, nil>::tail, nil>::value));

  EXPECT_TRUE((Same<cxx14::tuple_element<0, TL3>::type, int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, TL3>::type, char>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<2, TL3>::type, double>::value));
  // cv 表元素加顶层 cv
  EXPECT_TRUE((Same<cxx14::tuple_element<0, const TL3>::type, const int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, const TL3>::type, const char>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<0, volatile TL3>::type, volatile int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<0, const volatile TL3>::type, const volatile int>::value));
  // 元素已带 cv 时幂等
  typedef cxx14::typelist<const int, cxx14::typelist<volatile char, nil> > CVTL;
  EXPECT_TRUE((Same<cxx14::tuple_element<0, CVTL>::type, const int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<0, const CVTL>::type, const int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, CVTL>::type, volatile char>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<1, const CVTL>::type, const volatile char>::value));
}

TEST(HuntR2VariadicTypelist, ContainsIndex) {
  EXPECT_TRUE((!cxx14::contains<nil, int>::value));
  EXPECT_TRUE((cxx14::contains<TL3, int>::value));
  EXPECT_TRUE((cxx14::contains<TL3, char>::value));
  EXPECT_TRUE((cxx14::contains<TL3, double>::value));
  EXPECT_TRUE((!cxx14::contains<TL3, float>::value));
  EXPECT_TRUE((!cxx14::contains<TL3, const int>::value));   // 不忽略 cv
  EXPECT_TRUE((cxx14::contains<const TL3, int>::value));
  EXPECT_TRUE((cxx14::contains<volatile TL3, double>::value));
  // 重复类型
  typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<int, nil> > > DUP;
  EXPECT_TRUE((cxx14::contains<DUP, int>::value));
  EXPECT_TRUE((cxx14::index_of<DUP, int>::value == 0));     // 首次出现
  EXPECT_TRUE((cxx14::index_of<DUP, char>::value == 1));
  EXPECT_TRUE((cxx14::index_of<DUP, double>::value == 3));  // 未命中 = 表长
  EXPECT_TRUE((cxx14::index_of<DUP, double>::value == cxx14::tuple_size<DUP>::value));
  EXPECT_TRUE((cxx14::index_of<DUP, double>::npos == 3));
  EXPECT_TRUE((cxx14::index_of<DUP, int>::npos == 3));
  EXPECT_TRUE((cxx14::index_of<nil, int>::value == 0));
  EXPECT_TRUE((cxx14::index_of<nil, int>::npos == 0));
  EXPECT_TRUE((cxx14::index_of<TL3, int>::value == 0));
  EXPECT_TRUE((cxx14::index_of<TL3, char>::value == 1));
  EXPECT_TRUE((cxx14::index_of<TL3, double>::value == 2));
  EXPECT_TRUE((cxx14::index_of<TL3, float>::value == 3));
  EXPECT_TRUE((cxx14::index_of<const TL3, char>::value == 1));
  EXPECT_TRUE((cxx14::index_of<volatile TL3, double>::value == 2));
  // 首元命中深表（延迟 npos 定义，不应触发 tuple_size 全展开）
  EXPECT_TRUE((cxx14::index_of<Deep96, int>::value == 0));
  EXPECT_TRUE((cxx14::index_of<Deep128, int>::value == 0));
  // 深表未命中（表长）
  EXPECT_TRUE((cxx14::index_of<Deep64, double>::value == 64));
  EXPECT_TRUE((cxx14::index_of<Deep96, double>::value == 96));
}

TEST(HuntR2VariadicTypelist, Transforms) {
  EXPECT_TRUE((Same<cxx14::push_front<nil, int>::type, cxx14::typelist<int, nil> >::value));
  EXPECT_TRUE((Same<cxx14::push_front<TL3, float>::type,
              cxx14::typelist<float, TL3> >::value));
  EXPECT_TRUE((Same<cxx14::push_back<nil, int>::type, cxx14::typelist<int, nil> >::value));
  EXPECT_TRUE((Same<cxx14::push_back<TL3, float>::type,
              cxx14::typelist<int, cxx14::typelist<char,
                cxx14::typelist<double, cxx14::typelist<float, nil> > > > >::value));
  EXPECT_TRUE((Same<cxx14::concat<nil, nil>::type, nil>::value));
  EXPECT_TRUE((Same<cxx14::concat<nil, TL1>::type, TL1>::value));
  EXPECT_TRUE((Same<cxx14::concat<TL1, nil>::type, TL1>::value));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::concat<TL3, TL3>::type>::value == 6));
  // 8+8
  typedef CXX14_TYPELIST_8(int, char, short, long, float, double, unsigned, signed char) T8;
  EXPECT_TRUE((cxx14::tuple_size<T8>::value == 8));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::concat<T8, T8>::type>::value == 16));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::push_back<Deep64, char>::type>::value == 65));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::push_front<Deep64, char>::type>::value == 65));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::concat<Deep64, Deep64>::type>::value == 128));
  // 深表 tuple_element
  EXPECT_TRUE((Same<cxx14::tuple_element<63, Deep64>::type, int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<95, Deep96>::type, int>::value));
  EXPECT_TRUE((Same<cxx14::tuple_element<127, Deep128>::type, int>::value));
  // 深表 contains/index_of
  EXPECT_TRUE((cxx14::contains<Deep96, int>::value));
  EXPECT_TRUE((!cxx14::contains<Deep96, double>::value));
  EXPECT_TRUE((cxx14::index_of<Deep64, int>::value == 0));
}

// odr-use：value 有类外定义（模板偏特化），多 TU 安全；npos 也应有定义
static const std::size_t* take_addr_size(const std::size_t& v) { return &v; }
static const bool* take_addr_bool(const bool& v) { return &v; }

TEST(HuntR2VariadicTypelist, OdrUse) {
  const std::size_t& s1 = cxx14::tuple_size<TL3>::value;
  EXPECT_TRUE(s1 == 3);
  const std::size_t* p1 = take_addr_size(cxx14::tuple_size<TL3>::value);
  EXPECT_TRUE(*p1 == 3);
  const bool& b1 = cxx14::contains<TL3, int>::value;
  EXPECT_TRUE(b1);
  const bool* pb = take_addr_bool(cxx14::contains<TL3, int>::value);
  EXPECT_TRUE(*pb);
  const std::size_t& i1 = cxx14::index_of<TL3, char>::value;
  EXPECT_TRUE(i1 == 1);
  const std::size_t& n1 = cxx14::index_of<TL3, float>::npos;
  EXPECT_TRUE(n1 == 3);
}

