#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

template <typename T>
constexpr T std14_probe_value = T(3);

}

TEST(TypeTraitsCxx14Infra, StandardModeIsCxx14)
{
  auto identity = [](auto value) { return value; };
  EXPECT_EQ(3, identity(std14_probe_value<int>));
}

TEST(TypeTraitsCxx14Infra, PublicAggregateHeaderIsUsable)
{
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  EXPECT_TRUE(cxx14::true_type::value);
  EXPECT_FALSE(cxx14::false_type::value);
}
