// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/utility/support_utility.hpp"

namespace
{

inline int ref_kind(const int *) { return 0; }
inline int ref_kind(int *) { return 1; }

}

TEST(UtilityRefValue, IndexRvalueGetReferenceElements)
{
  int x = 1;
  cxx14::pair<int &, long> p(x, 2L);
  int &first = cxx14::get<0>(cxx14::move(p));
  EXPECT_EQ(&x, &first);
  EXPECT_EQ(1, ref_kind(&first));
  first = 42;
  EXPECT_EQ(42, x);

  int y = 3;
  cxx14::pair<long, int &> q(4L, y);
  int &second = cxx14::get<1>(cxx14::move(q));
  EXPECT_EQ(&y, &second);
  second = 43;
  EXPECT_EQ(43, y);

  const int z = 5;
  cxx14::pair<const int &, int> r(z, 6);
  const int *const_reference = &cxx14::get<0>(cxx14::move(r));
  EXPECT_EQ(&z, const_reference);
  EXPECT_EQ(5, *const_reference);
  EXPECT_EQ(0, ref_kind(const_reference));
}

TEST(UtilityRefValue, IndexRvalueGetNonReferenceElements)
{
  cxx14::pair<int, double> p(3, 4.0);
  cxx14::tag<int> first = cxx14::get<0>(cxx14::move(p));
  EXPECT_TRUE(utility_test::same_type(first, (cxx14::tag<int> *)0));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 30;
  EXPECT_EQ(30, p.first);

  cxx14::pair<int, double> q(5, 6.0);
  cxx14::tag<double> second = cxx14::get<1>(cxx14::move(q));
  EXPECT_TRUE(utility_test::same_type(second, (cxx14::tag<double> *)0));
  EXPECT_EQ(&q.second, &second.get());

  cxx14::pair<const int, int> key_pair(7, 8);
  cxx14::tag<const int> key = cxx14::get<0>(cxx14::move(key_pair));
  EXPECT_TRUE(utility_test::same_type(key, (cxx14::tag<const int> *)0));
  EXPECT_EQ(&key_pair.first, &key.get());
  EXPECT_EQ(7, key.get());
}

TEST(UtilityRefValue, ByTypeRvalueGetNonReferenceElements)
{
  cxx14::pair<int, double> p(3, 4.0);
  cxx14::tag<int> first = cxx14::get<int>(cxx14::move(p));
  EXPECT_TRUE(utility_test::same_type(first, (cxx14::tag<int> *)0));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 33;
  EXPECT_EQ(33, p.first);

  cxx14::pair<double, int> q(5.0, 6);
  cxx14::tag<int> second = cxx14::get<int>(cxx14::move(q));
  EXPECT_EQ(&q.second, &second.get());

  cxx14::pair<utility_test::counted_movable, int> class_pair;
  cxx14::tag<utility_test::counted_movable> class_element =
    cxx14::get<utility_test::counted_movable>(cxx14::move(class_pair));
  EXPECT_EQ(&class_pair.first, &class_element.get());

  cxx14::pair<const int, int> key_pair(9, 10);
  cxx14::tag<const int> key = cxx14::get<const int>(cxx14::move(key_pair));
  EXPECT_TRUE(utility_test::same_type(key, (cxx14::tag<const int> *)0));
  EXPECT_EQ(&key_pair.first, &key.get());
}

TEST(UtilityRefValue, ByTypeRvalueGetReferenceElements)
{
  int x = 1;
  cxx14::pair<int &, long> p(x, 2L);
  int &first = cxx14::get<int &>(cxx14::move(p));
  EXPECT_EQ(&x, &first);
  EXPECT_EQ(1, ref_kind(&first));
  first = 21;
  EXPECT_EQ(21, x);

  int y = 3;
  cxx14::pair<long, int &> q(4L, y);
  int &second = cxx14::get<int &>(cxx14::move(q));
  EXPECT_EQ(&y, &second);
  second = 22;
  EXPECT_EQ(22, y);

  const int z = 5;
  cxx14::pair<const int &, int> r(z, 6);
  const int *const_reference = &cxx14::get<const int &>(cxx14::move(r));
  EXPECT_EQ(&z, const_reference);
  EXPECT_EQ(5, *const_reference);
  EXPECT_EQ(0, ref_kind(const_reference));
}

TEST(UtilityRefValue, LvalueConstAndConstRvalueGet)
{
  cxx14::pair<int, long> p(1, 2L);
  int &mutable_first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &mutable_first);
  mutable_first = 10;
  EXPECT_EQ(10, p.first);

  const cxx14::pair<int, long> &const_p = p;
  const int &const_first = cxx14::get<0>(const_p);
  EXPECT_EQ(&p.first, &const_first);
  long &mutable_second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &mutable_second);

  EXPECT_EQ(10, cxx14::get<int>(p));
  EXPECT_EQ(2L, cxx14::get<long>(const_p));

  const cxx14::pair<int, long> const_pair(3, 4L);
  const int &const_rvalue_first = cxx14::get<0>(cxx14::move(const_pair));
  EXPECT_EQ(&const_pair.first, &const_rvalue_first);
  const long &const_rvalue_second = cxx14::get<1>(cxx14::move(const_pair));
  EXPECT_EQ(&const_pair.second, &const_rvalue_second);
}

TEST(UtilityRefValue, TagCarrierBoundary)
{
  cxx14::pair<utility_test::counted_movable, int> p;
  p.first.value = 7;
  utility_test::reset_counts();
  cxx14::tag<utility_test::counted_movable> element =
    cxx14::get<0>(cxx14::move(p));
  EXPECT_EQ(&p.first, &element.get());
  EXPECT_EQ(7, element.get().value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());

  int x = 1;
  cxx14::pair<int &, int> r(x, 2);
  int &referent = cxx14::get<0>(cxx14::move(r));
  referent = 11;
  EXPECT_EQ(11, x);
}
