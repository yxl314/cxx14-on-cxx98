// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

struct CvPod
{
  int x;
};

struct CvPoly
{
  virtual ~CvPoly() {}
};

struct MutableBox
{
  mutable int cached;
  int plain;
};

typedef int CvArray3[3];
typedef const int ConstCvArray3[3];
typedef volatile int VolatileCvArray3[3];
typedef const volatile int ConstVolatileCvArray3[3];

typedef void CvFunction();
typedef int ConstIntFunction() const;
typedef int VolatileIntFunction() volatile;

struct CvMemberHolder
{
  int data;
  void method() {}
  int const_method() const { return 0; }
};

typedef int (CvMemberHolder::*MemberDataPtr);
typedef int (CvMemberHolder::* const ConstMemberDataPtr);
typedef int (CvMemberHolder::*MemberFunctionPtr)();
typedef int (CvMemberHolder::* const ConstMemberFunctionPtr)();
typedef int (CvMemberHolder::*ConstQualifiedMemberFunctionPtr)() const;
typedef int (CvMemberHolder::* const ConstQualifiedConstMemberFunctionPtr)() const;

}

TEST(TypeTraitsCv, IsConstAndIsVolatileTopLevel)
{
  ttfix::static_check<cxx14::is_const<const int>::value>();
  ttfix::static_check<!cxx14::is_const<int>::value>();
  ttfix::static_check<!cxx14::is_const<volatile int>::value>();
  ttfix::static_check<cxx14::is_const<const volatile int>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int>::value>();
  ttfix::static_check<!cxx14::is_volatile<int>::value>();
  ttfix::static_check<!cxx14::is_volatile<const int>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile int>::value>();

  ttfix::static_check<cxx14::is_const<const void>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile void>::value>();
  ttfix::static_check<cxx14::is_const<const volatile void>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile void>::value>();

  ttfix::static_check<cxx14::is_const<const CvPod>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile CvPod>::value>();
  ttfix::static_check<cxx14::is_const<const ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_volatile<ttfix::Color>::value>();

  EXPECT_TRUE(cxx14::is_const<const int>::value);
  EXPECT_FALSE(cxx14::is_const<volatile int>::value);
  EXPECT_TRUE(cxx14::is_volatile<const volatile int>::value);
  EXPECT_FALSE(cxx14::is_volatile<const int>::value);
}

TEST(TypeTraitsCv, CvOnPointersDistinguishesPointee)
{
  ttfix::static_check<cxx14::is_const<int* const>::value>();
  ttfix::static_check<!cxx14::is_const<const int*>::value>();
  ttfix::static_check<cxx14::is_const<const int* const>::value>();
  ttfix::static_check<cxx14::is_volatile<int* volatile>::value>();
  ttfix::static_check<!cxx14::is_volatile<volatile int*>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int* volatile>::value>();
  ttfix::static_check<cxx14::is_const<const volatile int* const volatile>::value>();

  ttfix::static_check<cxx14::is_const<ConstMemberDataPtr>::value>();
  ttfix::static_check<!cxx14::is_const<MemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_const<ConstMemberFunctionPtr>::value>();
  ttfix::static_check<cxx14::is_const<ConstQualifiedConstMemberFunctionPtr>::value>();

  EXPECT_TRUE(cxx14::is_const<int* const>::value);
  EXPECT_FALSE(cxx14::is_const<const int*>::value);
  EXPECT_TRUE(cxx14::is_volatile<int* volatile>::value);
  EXPECT_FALSE(cxx14::is_volatile<volatile int*>::value);
}

TEST(TypeTraitsCv, CvOnReferencesIsIgnored)
{
  ttfix::static_check<!cxx14::is_const<const int&>::value>();
  ttfix::static_check<!cxx14::is_const<const int&>::value>();
  ttfix::static_check<!cxx14::is_volatile<volatile int&>::value>();
  ttfix::static_check<!cxx14::is_volatile<const volatile int&>::value>();

  EXPECT_FALSE(cxx14::is_const<const int&>::value);
  EXPECT_FALSE(cxx14::is_volatile<volatile int&>::value);
}

TEST(TypeTraitsCv, CvOnArraysAppliesToElement)
{
  ttfix::static_check<cxx14::is_const<ConstCvArray3>::value>();
  ttfix::static_check<!cxx14::is_const<CvArray3>::value>();
  ttfix::static_check<cxx14::is_volatile<VolatileCvArray3>::value>();
  ttfix::static_check<!cxx14::is_volatile<CvArray3>::value>();
  ttfix::static_check<cxx14::is_const<ConstVolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_volatile<ConstVolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_const<const int[]>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile int[]>::value>();

  EXPECT_TRUE(cxx14::is_const<ConstCvArray3>::value);
  EXPECT_TRUE(cxx14::is_volatile<VolatileCvArray3>::value);
}

TEST(TypeTraitsCv, CvOnFunctionTypesIsNotTopLevelCv)
{
  ttfix::static_check<!cxx14::is_const<CvFunction>::value>();
  ttfix::static_check<!cxx14::is_volatile<CvFunction>::value>();
  ttfix::static_check<!cxx14::is_const<ConstIntFunction>::value>();
  ttfix::static_check<!cxx14::is_volatile<VolatileIntFunction>::value>();

  ttfix::static_check<cxx14::is_member_function_pointer<
      ConstQualifiedMemberFunctionPtr>::value>();
  ttfix::static_check<
      !cxx14::is_member_function_pointer<MemberDataPtr>::value>();

  EXPECT_FALSE(cxx14::is_const<CvFunction>::value);
  EXPECT_FALSE(cxx14::is_volatile<CvFunction>::value);
}

TEST(TypeTraitsCv, RemoveCvTopLevelOnly)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int&>::type, const int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<volatile int&>::type, volatile int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const volatile int&>::type, const volatile int&>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<ConstCvArray3>::type, CvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<VolatileCvArray3>::type, CvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<ConstVolatileCvArray3>::type, CvArray3>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int* const>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int* const>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int*>::type, const int*>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<ConstMemberDataPtr>::type, MemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<ConstQualifiedConstMemberFunctionPtr>::type,
      ConstQualifiedMemberFunctionPtr>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<ConstVolatileCvArray3>::type,
                              CvArray3>::value));
}

TEST(TypeTraitsCv, AddCvOnReferenceFunctionAndArray)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int&>::type, int&>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvFunction>::type, CvFunction>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<CvFunction>::type, CvFunction>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<CvFunction>::type, CvFunction>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvArray3>::type, ConstCvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<CvArray3>::type, VolatileCvArray3>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<CvArray3>::type, ConstVolatileCvArray3>::value>();

  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<void>::type, const void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<CvPod>::type, const CvPod>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<MemberDataPtr>::type, ConstMemberDataPtr>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int>::type, const volatile int>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<const int>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_volatile<volatile int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<CvFunction>::type,
                              CvFunction>::value));
}

TEST(TypeTraitsCv, CvDataMembersAndMutableMember)
{
  ttfix::static_check<!cxx14::is_const<ttfix::ConstMember>::value>();
  ttfix::static_check<cxx14::is_const<const ttfix::ConstMember>::value>();

  ttfix::static_check<!cxx14::is_const<MutableBox>::value>();
  ttfix::static_check<cxx14::is_const<const MutableBox>::value>();
  ttfix::static_check<cxx14::is_volatile<volatile MutableBox>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const MutableBox>::type, MutableBox>::value>();

  EXPECT_TRUE(cxx14::is_const<const MutableBox>::value);
}

TEST(TypeTraitsCv, ConstObjectAndConstReferenceCarrierUsable)
{
  const cxx14::integral_constant<int, 7> constant_value =
      cxx14::integral_constant<int, 7>();
  const cxx14::true_type constant_true = cxx14::true_type();
  const cxx14::false_type constant_false = cxx14::false_type();

  const cxx14::integral_constant<int, 7>& constant_value_ref = constant_value;

  EXPECT_EQ(7, static_cast<int>(constant_value));
  EXPECT_EQ(7, static_cast<int>(constant_value()));
  EXPECT_EQ(7, static_cast<int>(constant_value_ref));
  EXPECT_EQ(7, static_cast<int>(constant_value_ref()));
  EXPECT_TRUE(static_cast<bool>(constant_true));
  EXPECT_TRUE(static_cast<bool>(constant_true()));
  EXPECT_FALSE(static_cast<bool>(constant_false));
  EXPECT_FALSE(static_cast<bool>(constant_false()));

  typedef bool (cxx14::true_type::*CallOperatorPtr)() const;
  typedef bool (cxx14::true_type::*ConversionPtr)() const;

  CallOperatorPtr call_operator = &cxx14::true_type::operator();
  ConversionPtr conversion_operator = &cxx14::true_type::operator bool;

  EXPECT_TRUE((constant_true.*call_operator)());
  EXPECT_TRUE((constant_true.*conversion_operator)());

  const cxx14::is_const<const int> const_trait_object = cxx14::is_const<const int>();
  const cxx14::is_same<int, int> same_trait_object = cxx14::is_same<int, int>();
  EXPECT_TRUE(const_trait_object.value);
  EXPECT_TRUE(same_trait_object.value);

  const cxx14::is_same<int, int>& same_trait_ref = same_trait_object;
  EXPECT_TRUE(same_trait_ref.value);
}

TEST(TypeTraitsCv, CvQualifiedTraitArgumentsInConstContext)
{
  const cxx14::is_const<const volatile int> is_const_object =
      cxx14::is_const<const volatile int>();
  const cxx14::is_volatile<const volatile int> is_volatile_object =
      cxx14::is_volatile<const volatile int>();

  ttfix::static_check<cxx14::is_const<const volatile int>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile int>::value>();
  EXPECT_TRUE(is_const_object.value);
  EXPECT_TRUE(is_volatile_object.value);

  ttfix::static_check<!cxx14::is_const<
      cxx14::remove_cv<const volatile int>::type>::value>();
  ttfix::static_check<!cxx14::is_volatile<
      cxx14::remove_cv<const volatile int>::type>::value>();
  EXPECT_FALSE((cxx14::is_const<
                cxx14::remove_cv<const volatile int>::type>::value));
}
