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
typedef ::std::string host_string;
}

namespace
{

class copy_sealed
{
public:
  copy_sealed() : value(0) {}
  explicit copy_sealed(int value_) : value(value_) {}

  int value;

private:
  copy_sealed(const copy_sealed &);
  copy_sealed &operator=(const copy_sealed &);
};

class derived_pair : public cxx14::pair<int, int>
{
public:
  derived_pair(int first_value, int second_value)
    : cxx14::pair<int, int>(first_value, second_value)
  {
  }

  int sum() const { return this->first + this->second; }
};

}

TEST(UtilitySpecialMembers, PairCopyAndAssignment)
{
  cxx14::pair<int, long> default_pair;
  EXPECT_EQ(0, default_pair.first);
  EXPECT_EQ(0L, default_pair.second);

  cxx14::pair<int, host_string> source(7, "seven");
  cxx14::pair<int, host_string> copied(source);
  EXPECT_EQ(7, copied.first);
  EXPECT_EQ("seven", copied.second);

  cxx14::pair<int, host_string> assigned;
  cxx14::pair<int, host_string> &assign_result = (assigned = copied);
  EXPECT_EQ(&assigned, &assign_result);
  EXPECT_EQ(7, assigned.first);
  EXPECT_EQ("seven", assigned.second);

  cxx14::pair<int, int> a(1, 2), b(3, 4), c(5, 6);
  a = b = c;
  EXPECT_EQ(5, a.first);
  EXPECT_EQ(6, a.second);
  EXPECT_EQ(5, b.first);
  EXPECT_EQ(6, b.second);

  cxx14::pair<int, int>& self_pair = a;
  a = self_pair;
  EXPECT_EQ(5, a.first);
  EXPECT_EQ(6, a.second);

  int x = 10;
  int y = 20;
  cxx14::pair<int &, int> ref_source(x, 2);
  cxx14::pair<int &, int> ref_copy(ref_source);
  EXPECT_EQ(&x, &ref_copy.first);
  ref_copy.second = 22;
  EXPECT_EQ(22, ref_copy.second);

  cxx14::pair<int &, int> ref_target(y, 3);
  ref_target = ref_source;
  EXPECT_EQ(10, x);
  EXPECT_EQ(10, y);
  EXPECT_EQ(10, ref_target.first);
  EXPECT_EQ(2, ref_target.second);

  cxx14::pair<const int, int> const_key_source(31, 32);
  cxx14::pair<const int, int> const_key_copy(const_key_source);
  EXPECT_EQ(31, const_key_copy.first);
  EXPECT_EQ(32, const_key_copy.second);

  cxx14::pair<int, int> left(1, 2), right(3, 4);
  left.swap(right);
  EXPECT_EQ(3, left.first);
  EXPECT_EQ(4, left.second);
  EXPECT_EQ(1, right.first);
  EXPECT_EQ(2, right.second);
  cxx14::swap(left, right);
  EXPECT_EQ(1, left.first);
  EXPECT_EQ(2, left.second);
  EXPECT_EQ(3, right.first);
  EXPECT_EQ(4, right.second);
}

TEST(UtilitySpecialMembers, PairCopyConstraintBoundary)
{
  cxx14::pair<int, int> int_defaulted;
  EXPECT_EQ(0, int_defaulted.first);
  EXPECT_EQ(0, int_defaulted.second);
  cxx14::pair<copy_sealed, int> sealed_defaulted;
  (void)sealed_defaulted;

  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::pair<const int, int> >::value));

  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::pair<int &, int> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::pair<int &, int> >::value));

  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::pair<int, int> >::value));

  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::pair<host_string, int> >::value));
}

TEST(UtilitySpecialMembers, PairTagCarrierMoveSpecialMembers)
{

  utility_test::move_only first_element(71);
  cxx14::tag<utility_test::move_only> first_tag(first_element);
  cxx14::pair<utility_test::move_only, int> source(first_tag, 5);
  EXPECT_EQ(71, source.first.value);

  cxx14::tag<cxx14::pair<utility_test::move_only, int> > moved_tag(source);
  cxx14::pair<utility_test::move_only, int> moved(moved_tag);
  EXPECT_EQ(71, moved.first.value);
  EXPECT_EQ(5, moved.second);
  EXPECT_EQ(-1, source.first.value);

  utility_test::move_only target_element(99);
  cxx14::tag<utility_test::move_only> target_tag(target_element);
  cxx14::pair<utility_test::move_only, int> target(target_tag, 6);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > assign_tag(moved);
  target = assign_tag;
  EXPECT_EQ(71, target.first.value);
  EXPECT_EQ(5, target.second);
}

TEST(UtilitySpecialMembers, PairAccessControl)
{
  cxx14::pair<int, host_string> value(1, "one");
  value.first = 2;
  value.second = "two";
  EXPECT_EQ(2, value.first);
  EXPECT_EQ("two", value.second);
  EXPECT_EQ(&value.first, &value.first);
  EXPECT_EQ(&value.second, &value.second);

  typedef cxx14::pair<int, long>::first_type first_type;
  typedef cxx14::pair<int, long>::second_type second_type;
  EXPECT_TRUE((cxx14::is_same<first_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<second_type, long>::value));

  derived_pair derived(3, 4);
  derived.first = 10;
  derived.second = 20;
  EXPECT_EQ(30, derived.sum());
  EXPECT_EQ(10, (static_cast<cxx14::pair<int, int> &>(derived).first));
}

TEST(UtilitySpecialMembers, TupleInterfaceAndGetPublicAccess)
{
  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            (cxx14::tuple_size<cxx14::pair<int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<0, cxx14::pair<int, long> >::type,
                int>::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<1, cxx14::pair<int, long> >::type,
                long>::value));

  cxx14::pair<int, long> value(5, 6L);
  EXPECT_EQ(5, cxx14::get<0>(value));
  EXPECT_EQ(6L, cxx14::get<1>(value));
  EXPECT_EQ(5, cxx14::get<int>(value));
  EXPECT_EQ(6L, cxx14::get<long>(value));
  const cxx14::pair<int, long> &const_value = value;
  EXPECT_EQ(5, cxx14::get<0>(const_value));
  EXPECT_EQ(6L, cxx14::get<long>(const_value));
}

TEST(UtilitySpecialMembers, PiecewiseAndSequenceSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_empty<cxx14::piecewise_construct_t>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));
  cxx14::piecewise_construct_t piecewise_defaulted;
  (void)piecewise_defaulted;

  const cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_copy));

  typedef cxx14::make_index_sequence<4>::__type sequence;
  typedef cxx14::integer_sequence<cxx14::size_t, sequence> integer_seq;
  EXPECT_TRUE((cxx14::is_empty<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_trivial<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<integer_seq>::value));
  EXPECT_EQ(static_cast<cxx14::size_t>(4), integer_seq::size);

  EXPECT_TRUE((cxx14::is_empty<cxx14::make_index_sequence<4> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::make_index_sequence<4> >::value));

  EXPECT_EQ(static_cast<cxx14::size_t>(4),
            (cxx14::tuple_size<sequence>::value));
  EXPECT_EQ(static_cast<cxx14::size_t>(0), (cxx14::seq_at<sequence, 0>::value));
  EXPECT_EQ(static_cast<cxx14::size_t>(3), (cxx14::seq_at<sequence, 3>::value));
}
