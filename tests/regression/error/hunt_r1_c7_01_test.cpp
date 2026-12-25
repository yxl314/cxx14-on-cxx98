#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstddef>

TEST(ErrorRegression, HuntR1C701ExceptionPtrNullComparison)
{
  cxx14::exception_ptr empty;
  cxx14::exception_ptr nonnull = cxx14::make_exception_ptr(7);

  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);

  EXPECT_FALSE(nonnull == 0);
  EXPECT_FALSE(0 == nonnull);
  EXPECT_TRUE(nonnull != 0);
  EXPECT_TRUE(0 != nonnull);

  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(empty != NULL);
  EXPECT_FALSE(NULL != empty);
  EXPECT_FALSE(nonnull == NULL);
  EXPECT_FALSE(NULL == nonnull);
  EXPECT_TRUE(nonnull != NULL);
  EXPECT_TRUE(NULL != nonnull);

  EXPECT_EQ(!empty, empty == 0);
  EXPECT_EQ(!nonnull, nonnull == 0);
  EXPECT_EQ(static_cast<bool>(empty), empty != 0);
  EXPECT_EQ(static_cast<bool>(nonnull), nonnull != 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(nonnull == cxx14::exception_ptr());
  EXPECT_TRUE(nonnull != cxx14::exception_ptr());
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!nonnull);

  cxx14::exception_ptr nonnull_copy(nonnull);
  EXPECT_TRUE(nonnull == nonnull_copy);
  EXPECT_FALSE(nonnull_copy == 0);
  EXPECT_TRUE(nonnull_copy != 0);
}
