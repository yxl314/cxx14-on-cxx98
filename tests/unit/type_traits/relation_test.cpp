#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsRelation, IsPolymorphic)
{

  EXPECT_FALSE(cxx14::is_polymorphic<int>::value);
}

TEST(TypeTraitsRelation, IsAbstract)
{

  EXPECT_FALSE(cxx14::is_abstract<int>::value);
}

TEST(TypeTraitsRelation, IsConvertible)
{

  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_TRUE((cxx14::is_convertible<long, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, void*>::value));
}

TEST(TypeTraitsRelation, ConvertibleAccessBoundaryNeverHardErrors)
{
  ttfix::static_check<
      cxx14::is_base_of<ttfix::InaccessibleBase,
                        ttfix::InaccessibleDerived>::value>();
  ttfix::static_check<
      cxx14::is_base_of<ttfix::PrivateBase, ttfix::PrivateDerived>::value>();

  (void)cxx14::is_convertible<ttfix::InaccessibleDerived&,
                              ttfix::InaccessibleBase&>::value;
  (void)cxx14::is_convertible<ttfix::InaccessibleDerived*,
                              ttfix::InaccessibleBase*>::value;
  (void)cxx14::is_convertible<ttfix::NoCopy&, ttfix::NoCopy>::value;
  (void)cxx14::is_convertible<ttfix::PrivateDerived&,
                              ttfix::PrivateBase&>::value;

  EXPECT_TRUE((cxx14::is_base_of<ttfix::InaccessibleBase,
                                 ttfix::InaccessibleDerived>::value));
  EXPECT_TRUE((cxx14::is_base_of<ttfix::PrivateBase,
                                 ttfix::PrivateDerived>::value));
}
