// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{

union number
{
  int integer;
};

template <typename T>
T reference_exchange(T& object, const T& new_value)
{
  T old(object);
  object = new_value;
  return old;
}

}

TEST(UtilityExchange, ValueSemantics)
{
  int value = 3;
  const int old_value = cxx14::exchange(value, 7);
  EXPECT_EQ(3, old_value);
  EXPECT_EQ(7, value);

  std::string text("old");
  const std::string old_text = cxx14::exchange(text, std::string("new"));
  EXPECT_EQ("old", old_text);
  EXPECT_EQ("new", text);

  bool flag = false;
  const bool old_flag = cxx14::exchange(flag, true);
  EXPECT_FALSE(old_flag);
  EXPECT_TRUE(flag);

  int self = 5;
  const int self_old = cxx14::exchange(self, self);
  EXPECT_EQ(5, self_old);
  EXPECT_EQ(5, self);

  utility_test::counted_value object(9);
  utility_test::reset_counts();
  const utility_test::counted_value copied_old =
    cxx14::exchange(object, object);
  EXPECT_EQ(9, copied_old.value);
  EXPECT_EQ(9, object.value);
  EXPECT_EQ(0, utility_test::copy_assign_count());
}

TEST(UtilityExchange, OracleMatchesStd)
{
  const int starts[3] = { 0, -5, 42 };
  const int fresh[4] = { 1, 7, 0, -9 };

  for (int i = 0; i < 3; ++i)
    {
      for (int j = 0; j < 4; ++j)
        {
          int actual = starts[i];
          int expected = starts[i];
          const int actual_old = cxx14::exchange(actual, fresh[j]);
          const int expected_old = reference_exchange(expected, fresh[j]);
          EXPECT_EQ(expected_old, actual_old);
          EXPECT_EQ(expected, actual);
        }
    }

  const std::string start_texts[2] = { "", "abc" };
  const std::string fresh_texts[2] = { "xyz", "q" };
  for (int i = 0; i < 2; ++i)
    {
      for (int j = 0; j < 2; ++j)
        {
          std::string actual = start_texts[i];
          std::string expected = start_texts[i];
          const std::string actual_old = cxx14::exchange(actual, fresh_texts[j]);
          const std::string expected_old =
            reference_exchange(expected, fresh_texts[j]);
          EXPECT_EQ(expected_old, actual_old);
          EXPECT_EQ(expected, actual);
        }
    }
}

TEST(UtilityExchange, TagCarrierMoveOnly)
{
  utility_test::move_only first(1);
  utility_test::move_only second(2);
  cxx14::tag<utility_test::move_only> second_tag(second);
  cxx14::rvalue<utility_test::move_only> old =
    cxx14::exchange(first, second_tag);
  EXPECT_EQ(1, old.get().value);
  EXPECT_EQ(2, first.value);
  EXPECT_EQ(-1, second.value);

  utility_test::move_only self(3);
  cxx14::tag<utility_test::move_only> self_tag(self);
  cxx14::rvalue<utility_test::move_only> self_old =
    cxx14::exchange(self, self_tag);
  EXPECT_EQ(3, self_old.get().value);
  EXPECT_EQ(-1, self.value);

  utility_test::counted_movable a(4);
  utility_test::counted_movable b(5);
  cxx14::tag<utility_test::counted_movable> b_tag(b);
  utility_test::reset_counts();
  cxx14::rvalue<utility_test::counted_movable> a_old =
    cxx14::exchange(a, b_tag);
  EXPECT_EQ(4, a_old.get().value);
  EXPECT_EQ(5, a.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
}

TEST(UtilityExchange, PairTagCarrier)
{
  utility_test::move_only key(1);
  cxx14::tag<utility_test::move_only> key_tag(key);
  cxx14::pair<utility_test::move_only, int> source(key_tag, 10);

  utility_test::move_only next_key(2);
  cxx14::tag<utility_test::move_only> next_key_tag(next_key);
  cxx14::pair<utility_test::move_only, int> replacement(next_key_tag, 20);

  cxx14::tag<cxx14::pair<utility_test::move_only, int> > replacement_tag(
    replacement);
  cxx14::rvalue<cxx14::pair<utility_test::move_only, int> > old =
    cxx14::exchange(source, replacement_tag);
  EXPECT_EQ(1, old.get().first.value);
  EXPECT_EQ(10, old.get().second);
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, replacement.first.value);

  utility_test::tag_ctor_copy_assign first(3);
  cxx14::tag<utility_test::tag_ctor_copy_assign> first_tag(first);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> lhs(first_tag, 30);

  utility_test::tag_ctor_copy_assign second(4);
  cxx14::tag<utility_test::tag_ctor_copy_assign> second_tag(second);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> rhs(second_tag, 40);

  cxx14::tag<cxx14::pair<utility_test::tag_ctor_copy_assign, int> > rhs_tag(rhs);
  cxx14::rvalue<cxx14::pair<utility_test::tag_ctor_copy_assign, int> > lhs_old =
    cxx14::exchange(lhs, rhs_tag);
  EXPECT_EQ(3, lhs_old.get().first.value);
  EXPECT_EQ(30, lhs_old.get().second);
  EXPECT_EQ(4, lhs.first.value);
  EXPECT_EQ(40, lhs.second);
  EXPECT_EQ(4, rhs.first.value);
  EXPECT_EQ(40, rhs.second);

  utility_test::move_only solo_key(5);
  cxx14::tag<utility_test::move_only> solo_tag(solo_key);
  cxx14::pair<utility_test::move_only, int> solo(solo_tag, 50);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > solo_pair_tag(solo);
  cxx14::rvalue<cxx14::pair<utility_test::move_only, int> > solo_old =
    cxx14::exchange(solo, solo_pair_tag);
  EXPECT_EQ(5, solo_old.get().first.value);
  EXPECT_EQ(50, solo_old.get().second);
  EXPECT_EQ(-1, solo.first.value);
}

TEST(UtilityExchange, ReachabilityAndForms)
{
  int trivial = 5;
  const int trivial_copy = cxx14::move(trivial);
  EXPECT_EQ(5, trivial_copy);
  EXPECT_EQ(5, trivial);

  utility_test::move_only resource(1);
  cxx14::tag<utility_test::move_only> marker = cxx14::move(resource);
  EXPECT_EQ(&resource, &marker.get());
  EXPECT_EQ(1, resource.value);
  utility_test::move_only consumed(marker);
  EXPECT_EQ(1, consumed.value);
  EXPECT_EQ(-1, resource.value);

  cxx14::tag<utility_test::move_only> again = cxx14::move(marker);
  EXPECT_EQ(&resource, &again.get());
  utility_test::move_only carrier_source(2);
  cxx14::tag<utility_test::move_only> carrier_marker(carrier_source);
  cxx14::rvalue<utility_test::move_only> carrier(carrier_marker);
  cxx14::tag<utility_test::move_only> from_carrier = cxx14::move(carrier);
  EXPECT_EQ(&carrier.get(), &from_carrier.get());

  const int const_value = 6;
  const int& const_ref = cxx14::move(const_value);
  EXPECT_EQ(&const_value, &const_ref);

  int array_value[3] = { 1, 2, 3 };
  int (&array_ref)[3] = cxx14::move(array_value);
  EXPECT_EQ(&array_value[0], &array_ref[0]);
  EXPECT_EQ(3, array_ref[2]);

  int (&function_ref)(int) = cxx14::move(utility_test::free_function);
  EXPECT_EQ(&utility_test::free_function, &function_ref);
  EXPECT_EQ(8, function_ref(7));

  volatile int volatile_value = 8;
  volatile int& volatile_ref = cxx14::move(volatile_value);
  EXPECT_TRUE(&volatile_value == &volatile_ref);

  int copied = 9;
  const int& copied_ref = cxx14::move_if_noexcept(copied);
  EXPECT_EQ(&copied, &copied_ref);

  utility_test::copy_only copyable(10);
  const utility_test::copy_only& copyable_ref =
    cxx14::move_if_noexcept(copyable);
  EXPECT_EQ(&copyable, &copyable_ref);

  utility_test::move_only movable(11);
  cxx14::tag<utility_test::move_only> movable_marker =
    cxx14::move_if_noexcept(movable);
  EXPECT_EQ(&movable, &movable_marker.get());
  utility_test::move_only movable_consumed(movable_marker);
  EXPECT_EQ(11, movable_consumed.value);
  EXPECT_EQ(-1, movable.value);

  utility_test::throwing_move throwing(12);
  const utility_test::throwing_move& throwing_ref =
    cxx14::move_if_noexcept(throwing);
  EXPECT_EQ(&throwing, &throwing_ref);

  utility_test::move_only forwarded_resource(13);
  cxx14::tag<utility_test::move_only> forwarded_tag =
    cxx14::forward(cxx14::move(forwarded_resource));
  EXPECT_EQ(&forwarded_resource, &forwarded_tag.get());

  cxx14::tag<utility_test::move_only> forwarded_again =
    cxx14::forward(forwarded_tag);
  EXPECT_EQ(&forwarded_resource, &forwarded_again.get());
  EXPECT_EQ(13, forwarded_resource.value);

  cxx14::tag<utility_test::move_only> forward_source(forwarded_resource);
  cxx14::rvalue<utility_test::move_only> forward_carrier(forward_source);
  cxx14::tag<utility_test::move_only> from_forward =
    cxx14::forward(forward_carrier);
  EXPECT_EQ(&forward_carrier.get(), &from_forward.get());

  const int plain = 14;
  const int& plain_forwarded = cxx14::forward(plain);
  EXPECT_EQ(&plain, &plain_forwarded);

  cxx14::tag<utility_test::move_only> explicit_tag =
    cxx14::forward<utility_test::move_only>(forwarded_tag);
  EXPECT_EQ(&forwarded_resource, &explicit_tag.get());

  cxx14::tag<utility_test::move_only> forward_source2(forwarded_resource);
  cxx14::rvalue<utility_test::move_only> forward_carrier2(forward_source2);
  cxx14::tag<utility_test::move_only> explicit_from_carrier =
    cxx14::forward<utility_test::move_only>(forward_carrier2);
  EXPECT_EQ(&forward_carrier2.get(), &explicit_from_carrier.get());
}

TEST(UtilityExchange, ReferenceCollapsing)
{
  EXPECT_EQ(sizeof(char),
            sizeof(utility_test::probe_int_lref(cxx14::declval<int>())));
  EXPECT_EQ(sizeof(long),
            sizeof(utility_test::probe_int_lref(
                     cxx14::declval<const int&>())));

  EXPECT_EQ(sizeof(char),
            sizeof(utility_test::probe_int_lref(cxx14::declval<int&>())));

  typedef ::std::string host_string;
  EXPECT_EQ(sizeof(host_string),
            sizeof(cxx14::declval<host_string>()));

  EXPECT_EQ(sizeof(int), sizeof((cxx14::declval<void>(), 0)));
  EXPECT_EQ(sizeof(int), sizeof((cxx14::declval<const void>(), 0)));
}

TEST(UtilityExchange, Reachability)
{
  utility_test::counted_movable a(1);
  utility_test::counted_movable b(2);
  utility_test::reset_counts();
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.value);
  EXPECT_EQ(1, b.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());

  utility_test::copy_only c(3);
  utility_test::copy_only d(4);
  utility_test::reset_counts();
  cxx14::swap(c, d);
  EXPECT_EQ(4, c.value);
  EXPECT_EQ(3, d.value);
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_ctor_count() +
              utility_test::copy_assign_count() > 0);

  utility_test::counted_movable self(5);
  utility_test::reset_counts();
  cxx14::swap(self, self);
  EXPECT_EQ(5, self.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());

  number first;
  first.integer = 6;
  number second;
  second.integer = 7;
  cxx14::swap(first, second);
  EXPECT_EQ(7, first.integer);
  EXPECT_EQ(6, second.integer);

  int left[3] = { 1, 2, 3 };
  int right[3] = { 4, 5, 6 };
  cxx14::swap(left, right);
  EXPECT_EQ(4, left[0]);
  EXPECT_EQ(5, left[1]);
  EXPECT_EQ(6, left[2]);
  EXPECT_EQ(1, right[0]);
  EXPECT_EQ(2, right[1]);
  EXPECT_EQ(3, right[2]);

  utility_test::counted_movable left_classes[2] = {
    utility_test::counted_movable(1),
    utility_test::counted_movable(2)
  };
  utility_test::counted_movable right_classes[2] = {
    utility_test::counted_movable(3),
    utility_test::counted_movable(4)
  };
  utility_test::reset_counts();
  cxx14::swap(left_classes, right_classes);
  EXPECT_EQ(3, left_classes[0].value);
  EXPECT_EQ(4, left_classes[1].value);
  EXPECT_EQ(1, right_classes[0].value);
  EXPECT_EQ(2, right_classes[1].value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());

  int matrix_a[2][2] = { { 1, 2 }, { 3, 4 } };
  int matrix_b[2][2] = { { 5, 6 }, { 7, 8 } };
  cxx14::swap(matrix_a, matrix_b);
  EXPECT_EQ(5, matrix_a[0][0]);
  EXPECT_EQ(8, matrix_a[1][1]);
  EXPECT_EQ(1, matrix_b[0][0]);
  EXPECT_EQ(4, matrix_b[1][1]);

  std::string text_left[2];
  text_left[0] = "a";
  text_left[1] = "b";
  std::string text_right[2];
  text_right[0] = "c";
  text_right[1] = "d";
  cxx14::swap(text_left, text_right);
  EXPECT_EQ("c", text_left[0]);
  EXPECT_EQ("d", text_left[1]);
  EXPECT_EQ("a", text_right[0]);
  EXPECT_EQ("b", text_right[1]);
}
