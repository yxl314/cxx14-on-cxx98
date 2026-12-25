#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsExplicitSafeBool, SafeBoolIdiomConversions)
{
  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, double>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, bool>::value));
  EXPECT_TRUE((cxx14::is_convertible<bool, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, int*>::value));
}

TEST(TypeTraitsExplicitSafeBool, ImplicitConversionOperatorsAndChains)
{
  EXPECT_TRUE((cxx14::is_convertible<int*, void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int*, const int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int*, int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<void*, int*>::value));
  EXPECT_FALSE((cxx14::is_convertible<int (*)(int), void (*)()>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_convertible<const int&, int&>::value));
  EXPECT_TRUE((cxx14::is_convertible<int[3], int*>::value));
}

TEST(TypeTraitsExplicitSafeBool, ExplicitCtorAndCopyBoundaries)
{
  EXPECT_TRUE((cxx14::is_convertible<const char*, void*>::value) == false);
  EXPECT_TRUE((cxx14::is_convertible<char*, const void*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, const int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int&, int&>::value));
}
