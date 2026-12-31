// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include "unit/tuple/support_tuple_types.hpp"

namespace
{

struct copy_counted
{
  int value;
  copy_counted() : value(0) { }
  copy_counted(const copy_counted &other) : value(other.value)
  {
    ++copies();
  }
  copy_counted &operator=(const copy_counted &other)
  {
    value = other.value;
    return *this;
  }
  static int &copies()
  {
    static int count = 0;
    return count;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, long, double> t3;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;

}

TEST(TupleConst, ConstObjectGetByIndex)
{
  t3 value(1, 2L, 3.5);
  const t3 &const_value = value;

  const int *p0 = &cxx14::get<0>(const_value);
  const long *p1 = &cxx14::get<1>(const_value);
  const double *p2 = &cxx14::get<2>(const_value);
  EXPECT_EQ(1, *p0);
  EXPECT_EQ(2L, *p1);
  EXPECT_EQ(3.5, *p2);

  int *mutable_p0 = &cxx14::get<0>(value);
  *mutable_p0 = 11;
  EXPECT_EQ(11, cxx14::get<0>(value));

  const t3 copied = value;
  EXPECT_EQ(11, cxx14::get<0>(copied));

  t8 eight(0, 1, 2, 3, 4, 5, 6, 7);
  const t8 &const_eight = eight;
  const int *p7 = &cxx14::get<7>(const_eight);
  EXPECT_EQ(7, *p7);
}

TEST(TupleConst, ConstObjectGetByType)
{
  const t3 value(5, 6L, 7.5);
  const long &by_long = cxx14::get<long>(value);
  const double &by_double = cxx14::get<double>(value);
  EXPECT_EQ(6L, by_long);
  EXPECT_EQ(7.5, by_double);

  int referent = 1;
  const cxx14::tuple<int &> reference_value(referent);
  int &by_reference = cxx14::get<int &>(reference_value);
  by_reference = 9;
  EXPECT_EQ(9, referent);
}

TEST(TupleConst, ConstElementTypes)
{
  const int const_referent = 7;
  const cxx14::tuple<const int &> const_reference_value(const_referent);
  const int &const_reference = cxx14::get<0>(const_reference_value);
  EXPECT_EQ(7, const_reference);

  const cxx14::tuple<const int> const_element_value(5);
  const int *const_element_pointer = &cxx14::get<0>(const_element_value);
  EXPECT_EQ(5, *const_element_pointer);
  const int copied_out = cxx14::get<0>(const_element_value);
  EXPECT_EQ(5, copied_out);

  const cxx14::tuple<volatile int> volatile_element_value;
  const volatile int *volatile_element_pointer =
      &cxx14::get<0>(volatile_element_value);
  EXPECT_EQ(0, *volatile_element_pointer);

  const cxx14::tuple<const volatile int> cv_element_value;
  const volatile int *cv_element_pointer = &cxx14::get<0>(cv_element_value);
  EXPECT_EQ(0, *cv_element_pointer);
}

TEST(TupleConst, ConstReferenceElementWriteThrough)
{
  int first = 1;
  int second = 2;
  cxx14::tuple<int &, int &> references(first, second);
  const cxx14::tuple<int &, int &> &const_references = references;

  EXPECT_EQ(1, cxx14::get<0>(const_references));
  cxx14::get<0>(const_references) = 11;
  cxx14::get<1>(const_references) = 22;
  EXPECT_EQ(11, first);
  EXPECT_EQ(22, second);

  int &written = cxx14::get<0>(const_references);
  written = 33;
  EXPECT_EQ(33, first);
}

TEST(TupleConst, ConstTupleValueSemantics)
{
  const t3 source(3, 4L, 5.5);

  cxx14::tuple<int, long, double> copied(source);
  EXPECT_EQ(3, cxx14::get<0>(copied));
  EXPECT_EQ(4L, cxx14::get<1>(copied));

  cxx14::tuple<long, long, double> converted(source);
  EXPECT_EQ(3L, cxx14::get<0>(converted));

  cxx14::tuple<int, long, double> assigned(0, 0L, 0.0);
  assigned = source;
  EXPECT_EQ(5.5, cxx14::get<2>(assigned));

  int first = 0;
  long second = 0;
  cxx14::tie(first, second) = cxx14::make_tuple(8, 9L);
  EXPECT_EQ(8, first);
  EXPECT_EQ(9L, second);

  const cxx14::tuple<int, long> const_source(10, 11L);
  cxx14::tie(first, second) = const_source;
  EXPECT_EQ(10, first);
  EXPECT_EQ(11L, second);

  const cxx14::tuple<int, long> lhs(1, 2L);
  const cxx14::tuple<int, long> rhs(1, 3L);
  EXPECT_TRUE(lhs != rhs);
  EXPECT_TRUE(lhs < rhs);
  EXPECT_TRUE(lhs <= rhs);
  EXPECT_TRUE(rhs > lhs);
  EXPECT_TRUE(rhs >= lhs);
  EXPECT_TRUE((lhs == cxx14::tuple<int, long>(1, 2L)));
}

TEST(TupleConst, ConstTupleCat)
{
  const t1 first(1);
  const cxx14::tuple<double, long> second(2.5, 3L);

  cxx14::tuple<int, double, long> combined =
      cxx14::tuple_cat(first, second);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2.5, cxx14::get<1>(combined));
  EXPECT_EQ(3L, cxx14::get<2>(combined));

  int referent = 4;
  const cxx14::tuple<int &> reference_source(referent);
  cxx14::tuple<int &> reference_result = cxx14::tuple_cat(reference_source);
  cxx14::get<0>(reference_result) = 5;
  EXPECT_EQ(5, referent);

  const cxx14::tuple<const int> const_element_source(6);
  cxx14::tuple<const int> const_element_result =
      cxx14::tuple_cat(const_element_source);
  EXPECT_EQ(6, cxx14::get<0>(const_element_result));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<const int> >::type,
                              const int>::value));
}

TEST(TupleConst, ConstPairObject)
{
  const cxx14::pair<int, double> value(1, 2.5);
  EXPECT_EQ(1, value.first);
  EXPECT_EQ(2.5, value.second);

  const int &first = cxx14::get<0>(value);
  const double &second = cxx14::get<1>(value);
  EXPECT_EQ(1, first);
  EXPECT_EQ(2.5, second);

  int x = 1;
  int y = 2;
  const cxx14::pair<int &, int &> references(x, y);
  cxx14::get<0>(references) = 7;
  cxx14::get<1>(references) = 8;
  EXPECT_EQ(7, x);
  EXPECT_EQ(8, y);

  const int referent = 9;
  const cxx14::pair<const int &, int> const_reference_pair(referent, 10);
  const int &const_referent = cxx14::get<0>(const_reference_pair);
  EXPECT_EQ(9, const_referent);

  cxx14::pair<int, double> copied(value);
  EXPECT_EQ(1, copied.first);
  cxx14::pair<long, double> converted(value);
  EXPECT_EQ(1L, converted.first);
}

TEST(TupleConst, CvTupleTraits)
{
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<int> >::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, volatile cxx14::tuple<int> >::type,
      volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const volatile cxx14::tuple<int> >::type,
      const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<int &> >::type, int &>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::tuple<const int &> >::type,
      const int &>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, const cxx14::pair<int, double> >::type,
      const int>::value));
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<1, const cxx14::pair<int &, double> >::type,
      const double>::value));

  EXPECT_EQ(3u, (cxx14::tuple_size<const t3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<volatile t3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<const volatile t3>::value));
  EXPECT_EQ(2u, (cxx14::tuple_size<const cxx14::pair<int, double> >::value));
}

TEST(TupleConst, ConstGetDoesNotCopyClassElement)
{
  copy_counted::copies() = 0;
  cxx14::tuple<copy_counted> value;
  const cxx14::tuple<copy_counted> &const_value = value;

  const copy_counted &element = cxx14::get<0>(const_value);
  EXPECT_EQ(0, copy_counted::copies());
  EXPECT_EQ(&cxx14::get<0>(const_value), &element);

  const copy_counted *element_pointer = &cxx14::get<0>(const_value);
  EXPECT_EQ(element_pointer, &element);
}

TEST(TupleConst, ConstNestedAndEbo)
{
  cxx14::tuple<cxx14::tuple<int>, int> nested(cxx14::tuple<int>(1), 2);
  const cxx14::tuple<cxx14::tuple<int>, int> &const_nested = nested;
  const cxx14::tuple<int> &inner = cxx14::get<0>(const_nested);
  EXPECT_EQ(1, cxx14::get<0>(inner));
  EXPECT_EQ(2, cxx14::get<1>(const_nested));

  cxx14::tuple<tuple_test_support::empty1> empty_value;
  const cxx14::tuple<tuple_test_support::empty1> &const_empty = empty_value;
  const tuple_test_support::empty1 *element_pointer =
      &cxx14::get<0>(const_empty);
  EXPECT_TRUE(element_pointer != 0);

  tuple_test_support::empty1 &mutable_element =
      cxx14::get<0>(empty_value);
  EXPECT_EQ(element_pointer, &mutable_element);
}

TEST(TupleConst, MakeTieForwardAsTupleConst)
{
  const int constant = 5;

  cxx14::tuple<int> made = cxx14::make_tuple(constant);
  EXPECT_EQ(5, cxx14::get<0>(made));

  const int &forwarded = cxx14::get<0>(cxx14::forward_as_tuple(constant));
  EXPECT_EQ(5, forwarded);
  EXPECT_TRUE((cxx14::is_same<
      cxx14::tuple_element<0, cxx14::tuple<const int &> >::type,
      const int &>::value));

  const int tied_value = 6;
  cxx14::tuple<const int &> tied = cxx14::tie(tied_value);
  EXPECT_EQ(6, cxx14::get<0>(tied));

  cxx14::ignore = 42;
}
