#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <cstddef>
#include <type_traits>

#include "support_strict_checks.hpp"

namespace
{

enum std14_nullptr_enum
{
	std14_nullptr_e0
};

STRICT_VALUE_EQ(is_fundamental, std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, volatile std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_compound, std::nullptr_t);
STRICT_VALUE_EQ(is_compound, const std::nullptr_t);
STRICT_VALUE_EQ(is_object, std::nullptr_t);
STRICT_VALUE_EQ(is_object, const std::nullptr_t);
STRICT_VALUE_EQ(is_arithmetic, std::nullptr_t);
STRICT_VALUE_EQ(is_integral, std::nullptr_t);
STRICT_VALUE_EQ(is_pointer, std::nullptr_t);
STRICT_VALUE_EQ(is_enum, std::nullptr_t);
STRICT_VALUE_EQ(is_void, std::nullptr_t);

STRICT_TYPE_EQ(common_type, std14_nullptr_enum, long);

TEST(TypeTraitsCxx14NullptrComposite, CompositeCategoryPredicatesMatchStd)
{
	EXPECT_TRUE(cxx14::is_fundamental<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_scalar<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_compound<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_object<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_arithmetic<std::nullptr_t>::value);
}

TEST(TypeTraitsCxx14NullptrComposite, CommonTypeEnumArithmeticIsExact)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<std14_nullptr_enum, long>::type,
	                            long>::value));
}

}
