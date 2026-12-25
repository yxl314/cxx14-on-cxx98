#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(TypeTraitsNothrowExceptionSpec, DefaultCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<void>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, CopyCtorRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<int[3]>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, CopyAssignRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<const int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_assignable<int&, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int&, void*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_assignable<int, int>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, ConstructibleFromIntRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, double>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int*, int*>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int&, int&>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, DestructibleRespectsThrowSpec)
{
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int*>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[2][3]>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_destructible<int[3]>::value));
  EXPECT_FALSE((cxx14::is_destructible<void>::value));
}

TEST(TypeTraitsNothrowExceptionSpec, NothrowImpliesUsable)
{
  EXPECT_TRUE((!cxx14::is_nothrow_default_constructible<int>::value
               || cxx14::is_default_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_constructible<int>::value
               || cxx14::is_copy_constructible<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_copy_assignable<int>::value
               || cxx14::is_copy_assignable<int>::value));
  EXPECT_TRUE((!cxx14::is_nothrow_destructible<int[2]>::value
               || cxx14::is_destructible<int[2]>::value));
}
