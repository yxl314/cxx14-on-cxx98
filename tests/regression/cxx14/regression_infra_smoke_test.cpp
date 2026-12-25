#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

TEST(RegressionInfraSmoke, UmbrellaHeaderIsUsableFromRegressionDir)
{
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  EXPECT_EQ(3, static_cast<int>(sequence.size()));
  EXPECT_EQ(1, sequence.front());
  EXPECT_EQ(3, sequence.back());
}
