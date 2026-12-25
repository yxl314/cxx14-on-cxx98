#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsSpecialMember, SpecialMemberInvariantsAcrossFixtures)
{
  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_copy_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
  EXPECT_FALSE(cxx14::is_copy_assignable<const int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

TEST(TypeTraitsSpecialMember, ConstructibleInvariantsAcrossFixtures)
{
  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
  EXPECT_TRUE((cxx14::is_constructible<int&, int&>::value));
}

TEST(TypeTraitsSpecialMember, AssignableInvariantsAcrossFixtures)
{
  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_assignable<int&, void*>::value));
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
}

TEST(TypeTraitsSpecialMember, BoundedArrayTrivialDestructibleRecurses)
{
  EXPECT_TRUE(cxx14::is_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_destructible<int[2][3]>::value);
  EXPECT_TRUE((cxx14::is_destructible<int[2][3]>::value));
  EXPECT_TRUE(cxx14::is_trivially_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<int*>::value);
}
