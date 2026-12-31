// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

template <typename H, typename T>
struct hash_is_callable
{
  template <typename U>
  static CXX14_TYPEOF((cxx14::declval<U>()(cxx14::declval<T>()), 0))
  probe(int);
  template <typename U>
  static char probe(...);
  static const bool value = sizeof(probe<H>(0)) == sizeof(int);
};

template <typename H, typename T>
const bool hash_is_callable<H, T>::value;

struct ConvertibleToSizeT
{
  operator cxx14::size_t() const { return 7; }
};

struct PlainClass
{
  int value;
};

enum ScopedLikeEnum
{
  enum_value_a = 0,
  enum_value_b = 3
};

}

TEST(FunctionalHash, PrimaryTemplateUsabilityDomainMatchesStd)
{
  EXPECT_FALSE((hash_is_callable<cxx14::hash<ConvertibleToSizeT>,
                                 ConvertibleToSizeT>::value));
  EXPECT_FALSE((hash_is_callable<cxx14::hash<PlainClass>, PlainClass>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<ScopedLikeEnum>,
                                ScopedLikeEnum>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<int>, int>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<long>, long>::value));
  EXPECT_TRUE((hash_is_callable<cxx14::hash<wchar_t>, wchar_t>::value));

  const cxx14::hash<ScopedLikeEnum> enum_hash = cxx14::hash<ScopedLikeEnum>();
  EXPECT_EQ(static_cast<cxx14::size_t>(enum_value_b),
            enum_hash(enum_value_b));
}

TEST(FunctionalHash, IntegralFloatPointerSpecializations)
{
  const cxx14::hash<int> int_hash = cxx14::hash<int>();
  EXPECT_EQ(static_cast<cxx14::size_t>(42), int_hash(42));
  EXPECT_EQ(static_cast<cxx14::size_t>(0), int_hash(0));

  const cxx14::hash<unsigned long> ulong_hash = cxx14::hash<unsigned long>();
  EXPECT_EQ(static_cast<cxx14::size_t>(123UL), ulong_hash(123UL));

  const cxx14::hash<bool> bool_hash = cxx14::hash<bool>();
  EXPECT_EQ(static_cast<cxx14::size_t>(1), bool_hash(true));
  EXPECT_EQ(static_cast<cxx14::size_t>(0), bool_hash(false));

  const cxx14::hash<char> char_hash = cxx14::hash<char>();
  EXPECT_EQ(static_cast<cxx14::size_t>('a'), char_hash('a'));

  EXPECT_TRUE((functional_test::same_type<cxx14::size_t,
               cxx14::hash<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::hash<int>::argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::size_t,
               cxx14::hash<float>::result_type>::value));

  const cxx14::hash<float> float_hash = cxx14::hash<float>();
  const cxx14::hash<double> double_hash = cxx14::hash<double>();
  const cxx14::hash<long double> long_double_hash = cxx14::hash<long double>();
  EXPECT_EQ(float_hash(0.0f), float_hash(-0.0f));
  EXPECT_EQ(double_hash(0.0), double_hash(-0.0));
  EXPECT_EQ(long_double_hash(0.0L), long_double_hash(-0.0L));

  int target = 0;
  int* pointer = &target;
  int* pointer_alias = pointer;
  const cxx14::hash<int*> pointer_hash = cxx14::hash<int*>();
  EXPECT_EQ(pointer_hash(pointer), pointer_hash(pointer_alias));
  const cxx14::hash<const int*> const_pointer_hash = cxx14::hash<const int*>();
  EXPECT_EQ(const_pointer_hash(pointer), const_pointer_hash(pointer_alias));

  cxx14::hash<int> copy(int_hash);
  cxx14::hash<int> assigned;
  assigned = int_hash;
  EXPECT_EQ(copy(9), int_hash(9));
  EXPECT_EQ(assigned(9), int_hash(9));
}

TEST(FunctionalHash, StringSpecializationReachable)
{
  const cxx14::hash< ::std::string> string_hash = cxx14::hash< ::std::string>();
  const ::std::string a("abc");
  const ::std::string b("abc");
  EXPECT_EQ(string_hash(a), string_hash(b));
}
