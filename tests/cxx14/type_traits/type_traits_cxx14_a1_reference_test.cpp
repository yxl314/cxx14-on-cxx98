#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support_strict_checks.hpp"

STRICT_TYPE_EQ(remove_reference, int&&);
STRICT_TYPE_EQ(remove_reference, const int&&);
STRICT_TYPE_EQ(remove_reference, volatile int&&);
STRICT_TYPE_EQ(remove_reference, int&);
STRICT_TYPE_EQ(remove_reference, int);
STRICT_TYPE_EQ(remove_reference, int*&&);

STRICT_TYPE_EQ(add_rvalue_reference, int);
STRICT_TYPE_EQ(add_rvalue_reference, const int);
STRICT_TYPE_EQ(add_rvalue_reference, int&);
STRICT_TYPE_EQ(add_rvalue_reference, int&&);
STRICT_TYPE_EQ(add_rvalue_reference, void);
STRICT_TYPE_EQ(add_rvalue_reference, int*);

STRICT_TYPE_EQ(decay, int&&);
STRICT_TYPE_EQ(decay, const int&&);
STRICT_TYPE_EQ(decay, int&);
STRICT_TYPE_EQ(decay, const int&);
STRICT_TYPE_EQ(decay, int[3]);
STRICT_TYPE_EQ(decay, int());
STRICT_TYPE_EQ(decay, int (*)(int));
STRICT_TYPE_EQ(decay, int(int));
STRICT_TYPE_EQ(decay, const int);

STRICT_VALUE_EQ(is_reference, int&&);
STRICT_VALUE_EQ(is_reference, const int&&);
STRICT_VALUE_EQ(is_reference, int&);
STRICT_VALUE_EQ(is_reference, int);
STRICT_VALUE_EQ(is_lvalue_reference, int&&);
STRICT_VALUE_EQ(is_lvalue_reference, int&);
STRICT_VALUE_EQ(is_lvalue_reference, int);
STRICT_VALUE_EQ(is_rvalue_reference, int&&);
STRICT_VALUE_EQ(is_rvalue_reference, const int&&);
STRICT_VALUE_EQ(is_rvalue_reference, int&);
STRICT_VALUE_EQ(is_rvalue_reference, int);

STRICT_VALUE_EQ(is_function, int() const);
STRICT_VALUE_EQ(is_function, int() volatile);
STRICT_VALUE_EQ(is_function, int() &);
STRICT_VALUE_EQ(is_function, int() &&);

TEST(TypeTraitsCxx14A1, RvalueReferenceCategoryMatchesCxx98Approximation) {
  EXPECT_TRUE((cxx14::is_reference<int&&>::value));
  EXPECT_TRUE((cxx14::is_rvalue_reference<int&&>::value));
  EXPECT_TRUE((cxx14::is_rvalue_reference<const int&&>::value));
  EXPECT_FALSE((cxx14::is_lvalue_reference<int&&>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<int&>::value));
}

TEST(TypeTraitsCxx14A1, TransformTraitsMatchStd) {
  EXPECT_TRUE((std::is_same<cxx14::remove_reference<int&&>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int>::type,
                            int&&>::value));
  EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int&>::type,
                            int&>::value));
  EXPECT_TRUE((std::is_same<cxx14::decay<int&&>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::decay<int[3]>::type, int*>::value));
}

TEST(TypeTraitsCxx14A1, FunctionTypeDecayMatchesStd) {
  typedef int (*function_pointer)(int);
  EXPECT_TRUE((std::is_same<cxx14::decay<int(int)>::type,
                            function_pointer>::value));
  EXPECT_TRUE((cxx14::is_function<int(int)>::value));
  EXPECT_FALSE((cxx14::is_function<function_pointer>::value));
}
