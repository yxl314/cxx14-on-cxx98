#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace tt110_unit
{

struct UserAssignOnly
{
  UserAssignOnly& operator=(const UserAssignOnly&) { return *this; }
};

struct UserCopyCtorOnly
{
  UserCopyCtorOnly(const UserCopyCtorOnly&) {}
};

struct UserDtorOnly
{
  ~UserDtorOnly() {}
};

struct UserAssignAndDtor
{
  ~UserAssignAndDtor() {}
  UserAssignAndDtor& operator=(const UserAssignAndDtor&) { return *this; }
};

struct EmptyClass
{
};

struct Aggregate2
{
  int a;
  double b;
};

}

TEST(TypeTraitsTriviallyDefaultUnit, PlainFixturesAreTrivial)
{
  ttfix::static_check<cxx14::is_trivial<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_copy_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivial<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivial<int>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<int>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<int>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<int*>::value>();

  EXPECT_TRUE(cxx14::is_trivial<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivial<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_copyable<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_trivially_default_constructible<void>::value);
  EXPECT_FALSE(cxx14::is_trivial<void>::value);
}

TEST(TypeTraitsTriviallyDefaultUnit, ImplicitTrivialDefaultWithUserAssign)
{
  ttfix::static_check<cxx14::is_default_constructible<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
      tt110_unit::UserAssignOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value>();

  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserAssignOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserAssignOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserAssignOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserAssignOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copy_assignable<tt110_unit::UserAssignOnly>::value);
}

TEST(TypeTraitsTriviallyDefaultUnit, UserCopyCtorSuppressesImplicitDefault)
{
  ttfix::static_check<!cxx14::is_default_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_default_constructible<
      tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserCopyCtorOnly>::value>();

  EXPECT_FALSE(cxx14::is_default_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_default_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserCopyCtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserCopyCtorOnly>::value);
}

TEST(TypeTraitsTriviallyDefaultUnit, UserDtorMakesCopyableNonTrivial)
{
  ttfix::static_check<cxx14::is_default_constructible<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_destructible<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivially_copyable<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<!cxx14::is_trivial<tt110_unit::UserDtorOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value>();

  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_destructible<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserDtorOnly>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserDtorOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value);

  EXPECT_TRUE(cxx14::is_default_constructible<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivially_copyable<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivially_destructible<tt110_unit::UserAssignAndDtor>::value);
  EXPECT_FALSE(cxx14::is_trivial<tt110_unit::UserAssignAndDtor>::value);
}

TEST(TypeTraitsTriviallyDefaultUnit, ZeroArgFormsAgreeAndTypeMembers)
{
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::EmptyClass>::value
                      == cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::Aggregate2>::value
                      == cxx14::is_trivially_constructible<tt110_unit::Aggregate2>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserAssignOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserCopyCtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserCopyCtorOnly>::value>();
  ttfix::static_check<cxx14::is_trivially_default_constructible<
                          tt110_unit::UserDtorOnly>::value
                      == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value>();

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value
              == cxx14::is_trivially_constructible<tt110_unit::EmptyClass>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::Aggregate2>::value
              == cxx14::is_trivially_constructible<tt110_unit::Aggregate2>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserAssignOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserAssignOnly>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::UserDtorOnly>::value
              == cxx14::is_trivially_constructible<tt110_unit::UserDtorOnly>::value);

  ttfix::static_check<cxx14::is_same<
      cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::type,
      cxx14::integral_constant<
          bool, cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value>
      >::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value_type,
      bool>::value>();
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<tt110_unit::EmptyClass>::value);
}
