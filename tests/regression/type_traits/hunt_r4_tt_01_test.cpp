// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct Cxx98Copy
{
  Cxx98Copy() {}
  Cxx98Copy(const Cxx98Copy &) {}
  Cxx98Copy &operator=(const Cxx98Copy &) { return *this; }
};

struct Cxx98Trivial
{
  int value;
};

struct Cxx98NontrivialDtor
{
  ~Cxx98NontrivialDtor() {}
  int value;
};

struct Cxx98ThrowSpecDtor
{
  ~Cxx98ThrowSpecDtor() throw() {}
  int value;
};

struct Cxx98ThrowSpecMember
{
  Cxx98ThrowSpecDtor member;
};

}

TEST(TypeTraitsRegression, Cxx98StandardModeBoundaryHasNoRvalueSemantics)
{
  EXPECT_TRUE(
      (cxx14::is_same<cxx14::remove_reference<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_reference<int &>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));

  EXPECT_TRUE((cxx14::is_reference<cxx14::add_rvalue_reference<int>::type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_reference<
                   cxx14::add_rvalue_reference<int>::type>::type,
               int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_reference<
               cxx14::add_rvalue_reference<int[3]>::type>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_reference<
                   cxx14::add_rvalue_reference<int[3]>::type>::type,
               int[3]>::value));
}

TEST(TypeTraitsRegression, Cxx98StandardModeMoveTraitsStayCopyEquivalence)
{
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_trivially_move_constructible<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_trivially_move_assignable<Cxx98Trivial>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_constructible<Cxx98Copy>::value),
            (bool)(cxx14::is_move_constructible<Cxx98Copy>::value));
  EXPECT_EQ((bool)(cxx14::is_nothrow_copy_constructible<Cxx98Copy>::value),
            (bool)(cxx14::is_nothrow_move_constructible<Cxx98Copy>::value));
  EXPECT_EQ((bool)(cxx14::is_copy_assignable<Cxx98Copy>::value),
            (bool)(cxx14::is_move_assignable<Cxx98Copy>::value));
  EXPECT_EQ((bool)(cxx14::is_nothrow_copy_assignable<Cxx98Copy>::value),
            (bool)(cxx14::is_nothrow_move_assignable<Cxx98Copy>::value));
  EXPECT_EQ((bool)(cxx14::is_trivially_copy_constructible<Cxx98Copy>::value),
            (bool)(cxx14::is_trivially_move_constructible<Cxx98Copy>::value));
  EXPECT_EQ((bool)(cxx14::is_trivially_copy_assignable<Cxx98Copy>::value),
            (bool)(cxx14::is_trivially_move_assignable<Cxx98Copy>::value));
}

TEST(TypeTraitsRegression, Cxx98StandardModeDestructibleKeepsConservativeBoundary)
{
  EXPECT_TRUE((cxx14::is_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_destructible<int &>::value));
  EXPECT_FALSE((cxx14::is_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_destructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int &>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int[3]>::value));

  EXPECT_TRUE((cxx14::is_destructible<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<Cxx98Trivial>::value));

  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98NontrivialDtor>::value
              || cxx14::is_destructible<Cxx98NontrivialDtor>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98ThrowSpecDtor>::value
              || cxx14::is_destructible<Cxx98ThrowSpecDtor>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98ThrowSpecMember>::value
              || cxx14::is_destructible<Cxx98ThrowSpecMember>::value);
}

TEST(TypeTraitsRegression, Cxx98StandardModeIntegralTableKeepsCxx98TypeSpace)
{
  EXPECT_TRUE((cxx14::is_integral<bool>::value));
  EXPECT_TRUE((cxx14::is_integral<char>::value));
  EXPECT_TRUE((cxx14::is_integral<wchar_t>::value));
  EXPECT_TRUE((cxx14::is_integral<unsigned int>::value));
  EXPECT_FALSE((cxx14::is_integral<float>::value));
  EXPECT_TRUE((cxx14::is_unsigned<bool>::value));
  EXPECT_TRUE((cxx14::is_arithmetic<int>::value));
}

TEST(TypeTraitsRegression, Cxx98StandardModeIntegralConstantStaysCallable)
{
  typedef cxx14::integral_constant<int, 42> ic42_type;
  ic42_type ic42 = ic42_type();
  EXPECT_EQ(42, (ic42_type::value));
  EXPECT_EQ(42, (static_cast<int>(ic42)));
  EXPECT_EQ(42, (static_cast<int>(ic42())));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
}
