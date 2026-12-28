// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

static_assert(std::is_trivially_default_constructible<
		cxx14::piecewise_construct_t>::value,
	      "tuple-first: piecewise_construct_t 默认构造须平凡（1.1.9 F1）");
static_assert(std::is_default_constructible<
		cxx14::piecewise_construct_t>::value,
	      "piecewise_construct_t 默认构造可用");

namespace tuple_odr
{

const ::std::size_t* tuple_size2_address_tu2();
const ::std::size_t* tuple_size0_address_tu2();
const ::std::size_t* tuple_size_const_address_tu2();
const ::std::size_t* tuple_size_volatile_address_tu2();
const ::std::size_t& tuple_size2_ref_tu2();
::std::size_t tuple_size2_value_tu2();

const cxx14::_Swallow_assign* ignore_address_tu2();
const cxx14::piecewise_construct_t* piecewise_address_tu2();

cxx14::tuple<int, char> (*make_tuple_address_tu2())(int, char);
cxx14::tuple<int&, char&> (*tie_address_tu2())(int&, char&);

cxx14::tuple<int, char> make_tuple_tu2(int i, char c);
int get0_tu2(const cxx14::tuple<int, char>& t);
char get1_tu2(const cxx14::tuple<int, char>& t);
void set0_tu2(cxx14::tuple<int, char>& t, int v);
bool eq_tu2(const cxx14::tuple<int, char>& a, const cxx14::tuple<int, char>& b);
bool lt_tu2(const cxx14::tuple<int, char>& a, const cxx14::tuple<int, char>& b);
void swap_tu2(cxx14::tuple<int, char>& a, cxx14::tuple<int, char>& b);
void tie_write_tu2(int& i, char& c, int vi, char vc);
cxx14::tuple<int, char, long> cat_tu2(const cxx14::tuple<int, char>& first,
                                      const cxx14::tuple<long>& rest);

}

namespace
{

typedef cxx14::tuple<int, char> t2;
typedef cxx14::tuple<int, char> (*make_fn_t)(int, char);
typedef cxx14::tuple<int&, char&> (*tie_fn_t)(int&, char&);

}

TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)
{
  const ::std::size_t* size2 = &cxx14::tuple_size<t2>::value;
  const ::std::size_t* size0 = &cxx14::tuple_size<cxx14::tuple<> >::value;
  const ::std::size_t* size_const = &cxx14::tuple_size<const t2>::value;
  const ::std::size_t* size_volatile = &cxx14::tuple_size<volatile t2>::value;
  ASSERT_TRUE(size2 != 0);
  ASSERT_TRUE(size0 != 0);

  EXPECT_EQ(size2, tuple_odr::tuple_size2_address_tu2());
  EXPECT_EQ(size0, tuple_odr::tuple_size0_address_tu2());
  EXPECT_EQ(size_const, tuple_odr::tuple_size_const_address_tu2());
  EXPECT_EQ(size_volatile, tuple_odr::tuple_size_volatile_address_tu2());

  EXPECT_EQ(size2, size_const);
  EXPECT_EQ(size2, size_volatile);
  EXPECT_EQ(static_cast<::std::size_t>(2), *size2);
  EXPECT_EQ(static_cast<::std::size_t>(0), *size0);
  EXPECT_TRUE(size2 != size0);

  make_fn_t make_fn = &cxx14::make_tuple<int, char>;
  tie_fn_t tie_fn = &cxx14::tie<int, char>;
  EXPECT_EQ(make_fn, tuple_odr::make_tuple_address_tu2());
  EXPECT_EQ(tie_fn, tuple_odr::tie_address_tu2());

  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  ASSERT_TRUE(ignore_local != 0);
  ASSERT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr::piecewise_address_tu2());
}

TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)
{
  cxx14::tuple<int, char> t = tuple_odr::make_tuple_tu2(7, 'q');
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ('q', cxx14::get<1>(t));
  EXPECT_EQ(7, tuple_odr::get0_tu2(t));
  EXPECT_EQ('q', tuple_odr::get1_tu2(t));

  std::tuple<int, char> st = std::make_tuple(7, 'q');
  EXPECT_EQ(std::get<0>(st), cxx14::get<0>(t));
  EXPECT_EQ(std::get<1>(st), cxx14::get<1>(t));
  const ::std::size_t std_size =
      static_cast<::std::size_t>(std::tuple_size<std::tuple<int, char> >::value);
  const ::std::size_t cxx_size =
      static_cast<::std::size_t>(cxx14::tuple_size<t2>::value);
  EXPECT_EQ(std_size, cxx_size);
  EXPECT_TRUE((std::is_same<std::tuple_element<0, std::tuple<int, char> >::type,
                            cxx14::tuple_element<0, t2>::type>::value));
  EXPECT_TRUE((std::is_same<std::tuple_element<1, std::tuple<int, char> >::type,
                            cxx14::tuple_element<1, t2>::type>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<1, t2>::type, char>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple<int&, char&>,
                            decltype(cxx14::forward_as_tuple(cxx14::get<0>(t),
                                                             cxx14::get<1>(t)))>::value));

  tuple_odr::set0_tu2(t, 11);
  EXPECT_EQ(11, cxx14::get<0>(t));

  cxx14::tuple<int, char> same = tuple_odr::make_tuple_tu2(11, 'q');
  cxx14::tuple<int, char> less = tuple_odr::make_tuple_tu2(10, 'z');
  EXPECT_TRUE(tuple_odr::eq_tu2(t, same));
  EXPECT_FALSE(tuple_odr::eq_tu2(t, less));
  EXPECT_TRUE(tuple_odr::lt_tu2(less, t));
  EXPECT_FALSE(tuple_odr::lt_tu2(t, less));
  EXPECT_TRUE(t == same);
  EXPECT_TRUE(t != less);
  EXPECT_TRUE(less < t);
  EXPECT_FALSE(t < same);
  EXPECT_TRUE((less < t) ==
              (std::make_tuple(10, 'z') < std::make_tuple(11, 'q')));

  cxx14::tuple<int, char> a = tuple_odr::make_tuple_tu2(1, 'a');
  cxx14::tuple<int, char> b = tuple_odr::make_tuple_tu2(2, 'b');
  std::tuple<int, char> sa = std::make_tuple(1, 'a');
  std::tuple<int, char> sb = std::make_tuple(2, 'b');
  tuple_odr::swap_tu2(a, b);
  std::swap(sa, sb);
  EXPECT_EQ(std::get<0>(sa), cxx14::get<0>(a));
  EXPECT_EQ(std::get<1>(sa), cxx14::get<1>(a));
  EXPECT_EQ(std::get<0>(sb), cxx14::get<0>(b));
  EXPECT_EQ(std::get<1>(sb), cxx14::get<1>(b));

  int tied_i = 0;
  char tied_c = 'x';
  tuple_odr::tie_write_tu2(tied_i, tied_c, 21, 'w');
  std::tuple<int, char> tied_std(0, 'x');
  std::tie(std::get<0>(tied_std), std::get<1>(tied_std)) =
      std::make_tuple(21, 'w');
  EXPECT_EQ(std::get<0>(tied_std), tied_i);
  EXPECT_EQ(std::get<1>(tied_std), tied_c);

  int only_i = 0;
  cxx14::tie(cxx14::ignore, only_i) = cxx14::make_tuple(5, 42);
  int std_i = 0;
  std::tie(std::ignore, std_i) = std::make_tuple(5, 42);
  EXPECT_EQ(std_i, only_i);

  cxx14::tuple<int, char, long> cat =
      tuple_odr::cat_tu2(t, cxx14::make_tuple(9L));
  EXPECT_EQ(11, cxx14::get<0>(cat));
  EXPECT_EQ('q', cxx14::get<1>(cat));
  EXPECT_EQ(9L, cxx14::get<2>(cat));
}

TEST(TupleCxx14OdrLink, ConstReferenceBindingsLinkToSingleDefinition)
{
  const ::std::size_t& size2_ref = cxx14::tuple_size<t2>::value;
  const ::std::size_t& size0_ref = cxx14::tuple_size<cxx14::tuple<> >::value;
  EXPECT_EQ(&size2_ref, &cxx14::tuple_size<t2>::value);
  EXPECT_EQ(&size2_ref, tuple_odr::tuple_size2_address_tu2());
  EXPECT_EQ(&size2_ref, &tuple_odr::tuple_size2_ref_tu2());
  EXPECT_EQ(&size0_ref, tuple_odr::tuple_size0_address_tu2());
  EXPECT_EQ(static_cast<::std::size_t>(2), size2_ref);
  EXPECT_EQ(static_cast<::std::size_t>(0), size0_ref);

  const ::std::size_t& size_const_ref = cxx14::tuple_size<const t2>::value;
  EXPECT_EQ(&size2_ref, &size_const_ref);
  EXPECT_EQ(size2_ref, size_const_ref);

  const ::std::size_t& same_value_ref =
      cxx14::tuple_size<cxx14::tuple<int, char> >::value;
  EXPECT_EQ(&size2_ref, &same_value_ref);

  const ::std::size_t* size3 = &cxx14::tuple_size<cxx14::tuple<int, char, long> >::value;
  ASSERT_TRUE(size3 != 0);
  EXPECT_TRUE(&size2_ref != size3);

  const cxx14::_Swallow_assign& ignore_ref = cxx14::ignore;
  const cxx14::piecewise_construct_t& piecewise_ref = cxx14::piecewise_construct;
  EXPECT_EQ(&ignore_ref, &cxx14::ignore);
  EXPECT_EQ(&piecewise_ref, &cxx14::piecewise_construct);
}

TEST(TupleCxx14OdrLink, DistinctEntitiesAndInternalLinkageObjectsStayDistinct)
{
  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  EXPECT_TRUE(ignore_local != 0);
  EXPECT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr::piecewise_address_tu2());

  const ::std::size_t* size0_local = &cxx14::tuple_size<cxx14::tuple<> >::value;
  const ::std::size_t* size2_local = &cxx14::tuple_size<t2>::value;
  const ::std::size_t* size3_local =
      &cxx14::tuple_size<cxx14::tuple<int, char, long> >::value;
  ASSERT_TRUE(size0_local != 0);
  ASSERT_TRUE(size2_local != 0);
  ASSERT_TRUE(size3_local != 0);
  EXPECT_TRUE(size0_local != size2_local);
  EXPECT_TRUE(size2_local != size3_local);

  cxx14::tuple<int, char> m = tuple_odr::make_tuple_tu2(3, 'm');
  cxx14::tuple<int, char> n = tuple_odr::make_tuple_tu2(4, 'n');
  m.swap(n);
  EXPECT_EQ(4, cxx14::get<0>(m));
  EXPECT_EQ('n', cxx14::get<1>(m));
  EXPECT_EQ(3, cxx14::get<0>(n));
  EXPECT_EQ('m', cxx14::get<1>(n));
  EXPECT_TRUE(tuple_odr::lt_tu2(n, m));
  EXPECT_FALSE(tuple_odr::lt_tu2(m, n));

  EXPECT_TRUE((std::is_same<cxx14::piecewise_construct_t,
                            std::remove_const<decltype(cxx14::piecewise_construct)>::type>::value));
  EXPECT_EQ(static_cast<::std::size_t>(1), sizeof(cxx14::piecewise_construct_t));
  EXPECT_TRUE((std::is_same<std::piecewise_construct_t,
                            std::remove_const<decltype(std::piecewise_construct)>::type>::value));
}
