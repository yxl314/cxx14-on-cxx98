#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsConstruct, IsConstructible)
{

  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, double>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

TEST(TypeTraitsConstruct, IsTriviallyConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_constructible<int>::value);
  EXPECT_TRUE(
      (cxx14::is_trivially_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, int, int>::value));
}

TEST(TypeTraitsConstruct, IsNothrowConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

TEST(TypeTraitsConstruct, IsDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
}

TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_copy_constructible<void>::value);
  EXPECT_EQ(cxx14::is_copy_constructible<int>::value,
            (cxx14::is_constructible<int, const int&>::value));
}

TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
}

TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)
{

  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<int>::value);
}

TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)
{

  EXPECT_TRUE(cxx14::is_trivially_move_constructible<int>::value);
}
