// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{

inline int element_ptr_kind(const int*) { return 0; }
inline int element_ptr_kind(int*) { return 1; }
inline int element_ptr_kind(const long*) { return 0; }
inline int element_ptr_kind(const std::string*) { return 0; }
inline int element_ptr_kind(const utility_test::counted_movable*) { return 0; }

}

TEST(UtilityConst, ConstPairObjectApi)
{
  const cxx14::pair<int, std::string> p(7, "seven");
  EXPECT_EQ(7, p.first);
  EXPECT_EQ("seven", p.second);

  const int& first = cxx14::get<0>(p);
  const std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(p)));
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<1>(p)));

  const cxx14::pair<int, std::string> same(7, "seven");
  const cxx14::pair<int, std::string> greater(8, "eight");
  EXPECT_TRUE(p == same);
  EXPECT_FALSE(p != same);
  EXPECT_TRUE(p < greater);
  EXPECT_TRUE(greater > p);
  EXPECT_TRUE(p <= same);
  EXPECT_TRUE(p >= same);

  cxx14::pair<int, std::string> copied(p);
  EXPECT_EQ(7, copied.first);
  EXPECT_EQ("seven", copied.second);

  const cxx14::pair<int, long> zero;
  EXPECT_EQ(0, zero.first);
  EXPECT_EQ(0L, zero.second);

  const int constant_value = 9;
  cxx14::pair<int, int> decayed =
    cxx14::make_pair(constant_value, constant_value);
  EXPECT_EQ(9, decayed.first);
  EXPECT_EQ(9, decayed.second);
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::pair<int, int> >::type,
                              int>::value));
}

TEST(UtilityConst, ConstOverloadSelection)
{
  cxx14::pair<int, int> p(1, 2);
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<0>(p)));
  cxx14::get<0>(p) = 10;
  EXPECT_EQ(10, p.first);
  EXPECT_EQ(&p.first, &cxx14::get<0>(p));

  const cxx14::pair<int, int>& cp = p;
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(cp)));
  EXPECT_EQ(10, cxx14::get<0>(cp));
  EXPECT_EQ(&p.first, &cxx14::get<0>(cp));

  cxx14::pair<int, long> q(3, 4L);
  EXPECT_EQ(3, cxx14::get<int>(q));
  EXPECT_EQ(&q.first, &cxx14::get<int>(q));
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<int>(q)));
  EXPECT_EQ(4L, cxx14::get<long>(q));
  EXPECT_EQ(&q.second, &cxx14::get<long>(q));

  const cxx14::pair<int, long>& cq = q;
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<int>(cq)));
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<long>(cq)));
  EXPECT_EQ(3, cxx14::get<int>(cq));
  EXPECT_EQ(4L, cxx14::get<long>(cq));

  cxx14::pair<long, int> r(5L, 6);
  EXPECT_EQ(6, cxx14::get<int>(r));
  EXPECT_EQ(&r.second, &cxx14::get<int>(r));
}

TEST(UtilityConst, ConstPairReferenceElementWriteThrough)
{
  int x = 1;
  const cxx14::pair<int&, int> reference_pair(x, 2);
  EXPECT_EQ(&x, &cxx14::get<0>(reference_pair));
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<0>(reference_pair)));
  cxx14::get<0>(reference_pair) = 42;
  EXPECT_EQ(42, x);
  EXPECT_EQ(42, reference_pair.first);

  EXPECT_EQ(42, cxx14::get<int&>(reference_pair));
  cxx14::get<int&>(reference_pair) = 43;
  EXPECT_EQ(43, x);

  const cxx14::pair<const int&, int> const_reference_pair(x, 2);
  const int& cref = cxx14::get<0>(const_reference_pair);
  EXPECT_EQ(&x, &cref);
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(const_reference_pair)));
  EXPECT_EQ(&x, &cxx14::get<0>(const_reference_pair));
}

TEST(UtilityConst, CvTupleTraits)
{
  typedef cxx14::pair<int, long> plain_pair;

  EXPECT_EQ(static_cast<cxx14::size_t>(2), cxx14::tuple_size<plain_pair>::value);
  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            cxx14::tuple_size<const plain_pair>::value);
  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            cxx14::tuple_size<volatile plain_pair>::value);
  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            cxx14::tuple_size<const volatile plain_pair>::value);
  EXPECT_TRUE((cxx14::is_base_of<cxx14::integral_constant<cxx14::size_t, 2>,
                                 cxx14::tuple_size<const plain_pair> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const plain_pair>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const plain_pair>::type,
                              const long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, volatile plain_pair>::type,
                              volatile int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, const volatile plain_pair>::type,
                    const volatile int>::value));

  typedef cxx14::pair<int&, int> reference_pair;
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const reference_pair>::type,
                              int&>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, volatile reference_pair>::type,
                    int&>::value));

  typedef cxx14::pair<utility_test::counted_movable, int> class_pair;
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, const class_pair>::type,
                    const utility_test::counted_movable>::value));
}

TEST(UtilityConst, ConstClassElementNoCopy)
{
  utility_test::counted_movable element(5);
  cxx14::tag<utility_test::counted_movable> element_tag(element);
  cxx14::pair<utility_test::counted_movable, int> p(element_tag, 1);
  const cxx14::pair<utility_test::counted_movable, int>& cp = p;

  utility_test::reset_counts();
  const utility_test::counted_movable& by_index = cxx14::get<0>(cp);
  const utility_test::counted_movable& by_type =
    cxx14::get<utility_test::counted_movable>(cp);
  EXPECT_EQ(&p.first, &by_index);
  EXPECT_EQ(&p.first, &by_type);
  EXPECT_EQ(5, by_index.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(cp)));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<
         0, cxx14::pair<utility_test::counted_movable, int> >::type,
     utility_test::counted_movable>::value));
}

TEST(UtilityConst, TagGetConstPropagation)
{
  cxx14::pair<int, int> p(1, 2);
  cxx14::tag<int> first_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, int> >(p));
  EXPECT_EQ(&p.first, &first_tag.get());
  first_tag.get() = 10;
  EXPECT_EQ(10, p.first);

  cxx14::pair<const int, int> const_key_pair(3, 4);
  cxx14::tag<const int> const_key_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<const int, int> >(const_key_pair));
  EXPECT_EQ(&const_key_pair.first, &const_key_tag.get());
  EXPECT_EQ(3, const_key_tag.get());
  EXPECT_EQ(0, element_ptr_kind(&const_key_tag.get()));

  int x = 5;
  cxx14::pair<const int&, int> const_reference_pair(x, 6);
  const int* const_reference_ref = &cxx14::get<0>(
    cxx14::tag<cxx14::pair<const int&, int> >(const_reference_pair));
  EXPECT_EQ(&x, const_reference_ref);
  EXPECT_EQ(5, *const_reference_ref);
  EXPECT_EQ(0, element_ptr_kind(const_reference_ref));

  cxx14::pair<int&, int> reference_pair(x, 7);
  int& reference_ref =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int&, int> >(reference_pair));
  reference_ref = 50;
  EXPECT_EQ(50, x);
}

TEST(UtilityConst, ConstStaticAndConstants)
{
  cxx14::piecewise_construct_t piecewise_defaulted;
  (void)piecewise_defaulted;
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));
  const cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  cxx14::piecewise_construct_t piecewise_value(piecewise_copy);
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_value));

  typedef cxx14::make_index_sequence<4>::__type sequence;
  EXPECT_EQ(static_cast<cxx14::size_t>(4),
            (cxx14::integer_sequence<cxx14::size_t, sequence>::size));
  int constant_bound[cxx14::integer_sequence<cxx14::size_t, sequence>::size];
  EXPECT_EQ(4u, sizeof(constant_bound) / sizeof(constant_bound[0]));

  const cxx14::integer_sequence<cxx14::size_t, sequence> const_sequence =
      cxx14::integer_sequence<cxx14::size_t, sequence>();
  EXPECT_EQ(static_cast<cxx14::size_t>(4), const_sequence.size);

  EXPECT_EQ(static_cast<cxx14::size_t>(0), (cxx14::seq_at<sequence, 0>::value));
  EXPECT_EQ(static_cast<cxx14::size_t>(2), (cxx14::seq_at<sequence, 2>::value));
  EXPECT_EQ(static_cast<cxx14::size_t>(3), (cxx14::seq_at<sequence, 3>::value));
}
