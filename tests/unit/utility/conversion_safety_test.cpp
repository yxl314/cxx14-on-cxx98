// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <string>
#include <utility>

#include "unit/utility/support_utility.hpp"

namespace
{

typedef ::std::pair<short, short> host_short_pair;
typedef ::std::pair<int, int> host_int_pair;

class tag_movable
{
public:
  tag_movable() : value(0) {}
  explicit tag_movable(int v) : value(v) {}

  tag_movable(const tag_movable &other) : value(other.value) {}

  tag_movable(const cxx14::tag<tag_movable>& other)
    : value(other.get().value)
  {
    other.get().value = -1;
  }

  tag_movable &operator=(const tag_movable &other)
  {
    value = other.value;
    return *this;
  }

  tag_movable &operator=(const cxx14::tag<tag_movable>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  int value;
};

class explicit_elem
{
public:
  explicit explicit_elem(int v) : value(v) {}
  int value;
};

}

TEST(UtilityConversions, PairConstructorArityGuards)
{
  typedef tag_movable movable_type;
  typedef cxx14::tag<movable_type> movable_tag;
  typedef cxx14::pair<movable_type, movable_type> tagged_pair;

  EXPECT_FALSE((cxx14::is_constructible<
                  tagged_pair, const movable_tag &, const movable_tag &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  tagged_pair, const movable_tag &, const movable_tag &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const cxx14::pair<short, short> &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const cxx14::pair<short, short> &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const host_short_pair &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const host_short_pair &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<int, int>, int, int, int>::value));

  EXPECT_TRUE((cxx14::is_constructible<
                 cxx14::pair<long, long>,
                 const cxx14::pair<short, short> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<
                 cxx14::pair<long, long>,
                 const host_short_pair &>::value));

  movable_type first;
  first.value = 11;
  movable_type second;
  second.value = 12;
  movable_tag tag_first(first);
  movable_tag tag_second(second);
  tagged_pair tagged(tag_first, tag_second);
  EXPECT_EQ(11, tagged.first.value);
  EXPECT_EQ(12, tagged.second.value);
  EXPECT_EQ(-1, first.value);
  EXPECT_EQ(-1, second.value);

  {
    movable_type value_first;
    value_first.value = 21;
    movable_tag tag_value_first(value_first);
    cxx14::pair<movable_type, int> tag_plus_value(tag_value_first, 22);
    EXPECT_EQ(21, tag_plus_value.first.value);
    EXPECT_EQ(22, tag_plus_value.second);
    EXPECT_EQ(-1, value_first.value);

    movable_type value_second;
    value_second.value = 23;
    movable_tag tag_value_second(value_second);
    cxx14::pair<int, movable_type> value_plus_tag(24, tag_value_second);
    EXPECT_EQ(24, value_plus_tag.first);
    EXPECT_EQ(23, value_plus_tag.second.value);
    EXPECT_EQ(-1, value_second.value);
  }

  movable_type third;
  third.value = 13;
  movable_tag tag_third(third);
  cxx14::pair<movable_type, int> tag_value(tag_third, 5);
  EXPECT_EQ(13, tag_value.first.value);
  EXPECT_EQ(5, tag_value.second);
  EXPECT_EQ(-1, third.value);

  movable_type fourth;
  fourth.value = 14;
  movable_tag tag_fourth(fourth);
  cxx14::pair<int, movable_type> value_tag(6, tag_fourth);
  EXPECT_EQ(6, value_tag.first);
  EXPECT_EQ(14, value_tag.second.value);
  EXPECT_EQ(-1, fourth.value);

  cxx14::pair<short, short> small(1, 2);
  cxx14::pair<long, long> widened(small);
  EXPECT_EQ(1L, widened.first);
  EXPECT_EQ(2L, widened.second);
  ::std::pair<short, short> host(3, 4);
  cxx14::pair<long, long> interop(host);
  EXPECT_EQ(3L, interop.first);
  EXPECT_EQ(4L, interop.second);
}

TEST(UtilityConversions, PairImplicitAndExplicitConversions)
{
  typedef cxx14::pair<int, int> int_pair;
  typedef cxx14::pair<explicit_elem, int> explicit_pair;

  EXPECT_TRUE((cxx14::is_convertible<int_pair,
                                     cxx14::pair<long, long> >::value));
  EXPECT_TRUE((cxx14::is_convertible< host_int_pair,
                                     cxx14::pair<long, long> >::value));
  EXPECT_FALSE((cxx14::is_convertible<int_pair, explicit_pair>::value));

  int_pair source(7, 8);
  cxx14::pair<long, long> wide = source;
  EXPECT_EQ(7L, wide.first);
  EXPECT_EQ(8L, wide.second);
  cxx14::pair<long, long> wide_direct(source);
  EXPECT_EQ(7L, wide_direct.first);

  cxx14::pair<const int, int> const_key = source;
  EXPECT_EQ(7, const_key.first);
  EXPECT_EQ(8, const_key.second);

  explicit_pair explicit_built(source);
  EXPECT_EQ(7, explicit_built.first.value);
  EXPECT_EQ(8, explicit_built.second);

  struct implicit_int_from_double
  {
    double value;
    explicit implicit_int_from_double(double v) : value(v) {}
    operator int() const { return static_cast<int>(value); }
  };
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  const implicit_int_from_double one_and_a_half(1.5);
  const implicit_int_from_double two_and_a_half(2.5);
  cxx14::pair<int, int> rounded(one_and_a_half, two_and_a_half);
  EXPECT_EQ(1, rounded.first);
  EXPECT_EQ(2, rounded.second);
  cxx14::pair<long, long> from_two_args(1, 2);
  EXPECT_EQ(1L, from_two_args.first);
  EXPECT_EQ(2L, from_two_args.second);

  ::std::pair<int, ::std::string> host(5, "five");
  cxx14::pair<long, ::std::string> from_host = host;
  EXPECT_EQ(5L, from_host.first);
  EXPECT_EQ("five", from_host.second);
  cxx14::pair<long, ::std::string> from_host_direct(host);
  EXPECT_EQ(5L, from_host_direct.first);

  cxx14::pair<int, double> made = cxx14::make_pair(1, 2.5);
  EXPECT_EQ(1, made.first);
  EXPECT_EQ(2.5, made.second);
  const int constant = 9;
  cxx14::pair<int, int> decayed = cxx14::make_pair(constant, 1);
  EXPECT_EQ(9, decayed.first);

  tag_movable element;
  element.value = 21;
  cxx14::tag<tag_movable> tag_element(element);
  cxx14::pair<tag_movable, int> tagged(tag_element, 3);
  EXPECT_EQ(21, tagged.first.value);
  EXPECT_EQ(3, tagged.second);
  EXPECT_EQ(-1, element.value);
}

TEST(UtilityConversions, PiecewiseAndTupleAccessConversions)
{
  EXPECT_TRUE((cxx14::is_empty<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_constructible<cxx14::piecewise_construct_t, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::piecewise_construct_t, bool>::value));
  cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_copy));
  cxx14::piecewise_construct_t piecewise_direct;
  (void)piecewise_direct;

  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            (cxx14::tuple_size<cxx14::pair<int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<0, cxx14::pair<int, long> >::type,
                int>::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<1, cxx14::pair<int, long> >::type,
                long>::value));

  cxx14::pair<int, long> value(1, 2L);
  int &first_reference = cxx14::get<0>(value);
  first_reference = 10;
  EXPECT_EQ(10, value.first);
  long &second_reference = cxx14::get<long>(value);
  second_reference = 20L;
  EXPECT_EQ(20L, value.second);

  const cxx14::pair<int, long> &const_value = value;
  const int &const_first = cxx14::get<0>(const_value);
  EXPECT_EQ(10, const_first);
  const long &const_second = cxx14::get<long>(const_value);
  EXPECT_EQ(20L, const_second);

  cxx14::tag<int> first_rvalue = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(10, first_rvalue.get());
  cxx14::tag<long> second_rvalue = cxx14::get<long>(cxx14::move(value));
  EXPECT_EQ(20L, second_rvalue.get());

  cxx14::pair<short, int> narrowed(3, 4);
  int promoted = cxx14::get<0>(narrowed);
  EXPECT_EQ(3, promoted);
}

TEST(UtilityConversions, NoImplicitBoolOrValueConversions)
{
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, const int &>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, int *>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, void *>::value));
  EXPECT_TRUE(
    (cxx14::is_convertible<cxx14::pair<int, int>,
                           cxx14::pair<int, int> >::value));

  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<tag_movable>, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tag<int>, bool>::value));

  cxx14::pair<int, int> left(1, 2);
  cxx14::pair<int, int> right(1, 3);
  bool less = left < right;
  EXPECT_TRUE(less);
  EXPECT_TRUE(left != right);
  EXPECT_FALSE(left == right);
  EXPECT_TRUE(right > left);
}

TEST(UtilityConversions, PairTagMoveAndMoveOnlyElements)
{
  typedef utility_test::move_only move_only_type;
  typedef cxx14::pair<move_only_type, int> move_pair;

  move_only_type first(11);
  cxx14::tag<move_only_type> tag_first(first);
  move_pair source(tag_first, 5);
  EXPECT_EQ(11, source.first.value);
  EXPECT_EQ(5, source.second);
  EXPECT_EQ(-1, first.value);

  cxx14::tag<move_pair> source_tag(source);
  move_pair moved(source_tag);
  EXPECT_EQ(11, moved.first.value);
  EXPECT_EQ(5, moved.second);
  EXPECT_EQ(-1, source.first.value);

  move_only_type second(22);
  cxx14::tag<move_only_type> tag_second(second);
  move_pair target(tag_second, 6);
  cxx14::tag<move_pair> moved_tag(moved);
  target = moved_tag;
  EXPECT_EQ(11, target.first.value);
  EXPECT_EQ(5, target.second);
  EXPECT_EQ(-1, moved.first.value);

  move_only_type third(33);
  cxx14::tag<move_only_type> tag_third(third);
  move_pair indexed(tag_third, 7);
  move_only_type consumed_indexed(cxx14::get<0>(cxx14::move(indexed)));
  EXPECT_EQ(33, consumed_indexed.value);
  EXPECT_EQ(-1, indexed.first.value);

  move_only_type fourth(44);
  cxx14::tag<move_only_type> tag_fourth(fourth);
  move_pair by_type(tag_fourth, 8);
  move_only_type consumed_by_type(
    cxx14::get<move_only_type>(cxx14::move(by_type)));
  EXPECT_EQ(44, consumed_by_type.value);
  EXPECT_EQ(-1, by_type.first.value);

  move_only_type key(55);
  cxx14::tag<move_only_type> tag_key(key);
  cxx14::pair<const move_only_type, int> const_pair(tag_key, 9);
  EXPECT_EQ(55, const_pair.first.value);
  EXPECT_EQ(9, const_pair.second);
  EXPECT_EQ(-1, key.value);

  move_only_type s1(1);
  move_only_type s2(2);
  cxx14::tag<move_only_type> tag_s1(s1);
  cxx14::tag<move_only_type> tag_s2(s2);
  move_pair left(tag_s1, 10);
  move_pair right(tag_s2, 20);
  left.swap(right);
  EXPECT_EQ(2, left.first.value);
  EXPECT_EQ(1, right.first.value);
  EXPECT_EQ(20, left.second);
  EXPECT_EQ(10, right.second);
  cxx14::swap(left, right);
  EXPECT_EQ(1, left.first.value);
  EXPECT_EQ(2, right.first.value);

  move_only_type e1(3);
  move_only_type e2(4);
  cxx14::tag<move_only_type> tag_e1(e1);
  cxx14::tag<move_only_type> tag_e2(e2);
  move_pair exchange_target(tag_e1, 30);
  move_pair exchange_new(tag_e2, 40);
  cxx14::rvalue<move_pair> old_value =
    cxx14::exchange(exchange_target, cxx14::move(exchange_new));
  EXPECT_EQ(3, old_value.get().first.value);
  EXPECT_EQ(30, old_value.get().second);
  EXPECT_EQ(4, exchange_target.first.value);
  EXPECT_EQ(40, exchange_target.second);
  EXPECT_EQ(-1, exchange_new.first.value);
}

TEST(UtilityConversions, PairMoveOnlyCarrierBoundaries)
{
  typedef utility_test::move_only move_only_type;

  move_only_type first(5);
  cxx14::tag<move_only_type> tag_first(first);
  cxx14::pair<move_only_type, int> from_make_pair(
    cxx14::make_pair(cxx14::move(first), 7));
  EXPECT_EQ(5, from_make_pair.first.value);
  EXPECT_EQ(7, from_make_pair.second);
  EXPECT_EQ(-1, first.value);

  move_only_type second(6);
  cxx14::tag<move_only_type> tag_second(second);
  EXPECT_TRUE(utility_test::same_type(
    cxx14::make_pair(cxx14::move(second), 8),
    static_cast<cxx14::pair<cxx14::tag<move_only_type>, int> *>(0)));

  tag_movable copyable;
  copyable.value = 9;
  cxx14::tag<tag_movable> tag_copyable(copyable);
  cxx14::pair<tag_movable, int> copy_initialized =
    cxx14::make_pair(cxx14::move(copyable), 10);
  EXPECT_EQ(9, copy_initialized.first.value);
  EXPECT_EQ(10, copy_initialized.second);
  EXPECT_EQ(-1, copyable.value);

  move_only_type key(11);
  cxx14::tag<move_only_type> tag_key(key);
  const ::std::pair<cxx14::tag<move_only_type>, int> carrier(tag_key, 12);
  cxx14::pair<move_only_type, int> from_host(carrier);
  EXPECT_EQ(11, from_host.first.value);
  EXPECT_EQ(12, from_host.second);
  EXPECT_EQ(-1, key.value);

  typedef cxx14::pair<tag_movable, int> plain_pair;
  EXPECT_FALSE((cxx14::is_convertible<
                  cxx14::tag<plain_pair>, plain_pair>::value));

  tag_movable element;
  element.value = 13;
  cxx14::tag<tag_movable> tag_element(element);
  plain_pair original(tag_element, 14);
  cxx14::tag<plain_pair> original_tag(original);
  plain_pair moved(original_tag);
  EXPECT_EQ(13, moved.first.value);
  EXPECT_EQ(14, moved.second);
  EXPECT_EQ(-1, original.first.value);
}
