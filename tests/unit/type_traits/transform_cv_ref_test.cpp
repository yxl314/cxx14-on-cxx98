#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsTransformCv, RemoveCv)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const volatile int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_volatile<volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<int* const>::type, int*>::value));
}

TEST(TypeTraitsTransformCv, AddCv)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int>::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int&>::type, int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_volatile<int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_cv<int>::type,
                              const volatile int>::value));
}

TEST(TypeTraitsTransformRef, RemoveReference)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<const int&>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int (&)[3]>::type,
                              int[3]>::value));
}

TEST(TypeTraitsTransformRef, AddLvalueReference)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int&>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<const int>::type,
                              const int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<void ()>::type,
                              void (&)()>::value));
}

TEST(TypeTraitsTransformRef, AddRvalueReferenceCrossModeStableBoundary)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                              cxx14::add_lvalue_reference<int &>::type>::value));
  EXPECT_TRUE((cxx14::is_reference<
               cxx14::add_rvalue_reference<int>::type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_reference<
                   cxx14::add_rvalue_reference<int>::type>::type,
               int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_reference<
                   cxx14::add_rvalue_reference<const int>::type>::type,
               const int>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<const void>::type,
                              const void>::value));
}
