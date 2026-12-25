#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

enum hunt_r2_enum_a
{
	hunt_r2_a0,
	hunt_r2_a1
};

enum hunt_r2_enum_b
{
	hunt_r2_b0
};

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithIntegerOperandIsIntegerType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, long>::type with_long;
	typedef cxx14::common_type<hunt_r2_enum_a, unsigned long>::type with_ulong;
	typedef cxx14::common_type<hunt_r2_enum_a, int>::type with_int;
	typedef cxx14::common_type<const hunt_r2_enum_a&, long>::type with_cref;

	EXPECT_TRUE((cxx14::is_same<with_long, long>::value));
	EXPECT_TRUE((cxx14::is_same<with_ulong, unsigned long>::value));
	EXPECT_TRUE((cxx14::is_same<with_int, int>::value));
	EXPECT_TRUE((cxx14::is_same<with_cref, long>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithFloatingOperandIsFloatingType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, double>::type with_double;
	typedef cxx14::common_type<hunt_r2_enum_a, float>::type with_float;

	EXPECT_TRUE((cxx14::is_same<with_double, double>::value));
	EXPECT_TRUE((cxx14::is_same<with_float, float>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithItselfKeepsEnumType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, hunt_r2_enum_a>::type with_self;

	EXPECT_TRUE((cxx14::is_same<with_self, hunt_r2_enum_a>::value));
}

}
