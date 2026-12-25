#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

TEST(TupleLayout, EmptyTupleSize)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1,
                                     tuple_test_support::empty2>));
}

TEST(TupleLayout, EmptyElementEbo)
{
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, tuple_test_support::empty1>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1,
                                             int,
                                             tuple_test_support::empty2>));
}

TEST(TupleLayout, NestedEmptyTupleEbo)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, cxx14::tuple<> >));
}

TEST(TupleLayout, SameTypeEmptyElementsAreUsable)
{
  typedef cxx14::tuple<tuple_test_support::empty1,
                       tuple_test_support::empty1> empty_pair;
  empty_pair value;
  cxx14::get<0>(value) = tuple_test_support::empty1();
  cxx14::get<1>(value) = tuple_test_support::empty1();

  const void *first = &cxx14::get<0>(value);
  const void *second = &cxx14::get<1>(value);
  EXPECT_TRUE(first != 0);
  EXPECT_TRUE(second != 0);

  cxx14::tuple<empty_pair, empty_pair> nested;
  cxx14::get<0>(nested) = value;
  cxx14::get<1>(nested) = value;
  const void *nested_first = &cxx14::get<0>(cxx14::get<0>(nested));
  EXPECT_TRUE(nested_first != 0);
}

TEST(TupleLayout, NestedTupleComposition)
{
  cxx14::tuple<cxx14::tuple<int, int>, int> value(
    cxx14::make_tuple(1, 2), 3);

  EXPECT_EQ(1, cxx14::get<0>(cxx14::get<0>(value)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::get<0>(value)));
  EXPECT_EQ(3, cxx14::get<1>(value));

  cxx14::get<0>(cxx14::get<0>(value)) = 10;
  EXPECT_EQ(10, cxx14::get<0>(cxx14::get<0>(value)));

  cxx14::tuple<cxx14::tuple<int, int>, int> other(
    cxx14::make_tuple(1, 2), 4);
  EXPECT_TRUE(other < value);
  EXPECT_TRUE(value != other);
}
