// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

#include "support_strict_checks.hpp"

namespace
{

struct std14_base
{
};

struct std14_derived : std14_base
{
};

struct std14_empty
{
};

struct std14_poly
{
  virtual ~std14_poly() {}
};

class std14_abstract
{
public:
  virtual void run() = 0;

protected:
  ~std14_abstract() {}
};

enum std14_color
{
  std14_red
};

union std14_union
{
  int i;
  float f;
};

struct std14_convertible_to_int
{
  std14_convertible_to_int(int) {}
};

struct std14_no_copy
{
  std14_no_copy() {}

private:
  std14_no_copy(const std14_no_copy&);
};

STRICT_VALUE_EQ(is_same, int, int);
STRICT_VALUE_EQ(is_same, int, long);
STRICT_VALUE_EQ(is_same, std14_base, std14_derived);
STRICT_VALUE_EQ(is_void, void);
STRICT_VALUE_EQ(is_void, int);
STRICT_VALUE_EQ(is_void, void*);
STRICT_VALUE_EQ(is_pointer, int*);
STRICT_VALUE_EQ(is_pointer, int);
STRICT_VALUE_EQ(is_pointer, const int* const);
STRICT_VALUE_EQ(is_array, int[3]);
STRICT_VALUE_EQ(is_array, int[]);
STRICT_VALUE_EQ(is_array, int*);

STRICT_VALUE_EQ(is_arithmetic, int);
STRICT_VALUE_EQ(is_arithmetic, double);
STRICT_VALUE_EQ(is_arithmetic, void*);
STRICT_VALUE_EQ(is_integral, int);
STRICT_VALUE_EQ(is_integral, unsigned long);
STRICT_VALUE_EQ(is_integral, float);
STRICT_VALUE_EQ(is_floating_point, float);
STRICT_VALUE_EQ(is_floating_point, int);
STRICT_VALUE_EQ(is_fundamental, int);
STRICT_VALUE_EQ(is_fundamental, void);
STRICT_VALUE_EQ(is_fundamental, std14_base);
STRICT_VALUE_EQ(is_scalar, int);
STRICT_VALUE_EQ(is_scalar, int*);
STRICT_VALUE_EQ(is_scalar, std14_base);
STRICT_VALUE_EQ(is_object, int);
STRICT_VALUE_EQ(is_object, void);
STRICT_VALUE_EQ(is_object, int());
STRICT_VALUE_EQ(is_compound, int);
STRICT_VALUE_EQ(is_compound, std14_base);

STRICT_VALUE_EQ(is_const, const int);
STRICT_VALUE_EQ(is_const, int);
STRICT_VALUE_EQ(is_volatile, volatile int);
STRICT_VALUE_EQ(is_reference, int&);
STRICT_VALUE_EQ(is_reference, int);
STRICT_VALUE_EQ(is_lvalue_reference, int&);
STRICT_VALUE_EQ(is_lvalue_reference, int);
STRICT_VALUE_EQ(is_rvalue_reference, int);
STRICT_VALUE_EQ(is_rvalue_reference, int&);

STRICT_VALUE_EQ(is_function, int());
STRICT_VALUE_EQ(is_function, int);
STRICT_VALUE_EQ(is_member_pointer, int std14_base::*);
STRICT_VALUE_EQ(is_member_pointer, int (std14_base::*)());
STRICT_VALUE_EQ(is_member_pointer, int*);
STRICT_VALUE_EQ(is_member_object_pointer, int std14_base::*);
STRICT_VALUE_EQ(is_member_object_pointer, int (std14_base::*)());
STRICT_VALUE_EQ(is_member_function_pointer, int (std14_base::*)());
STRICT_VALUE_EQ(is_member_function_pointer, int std14_base::*);

STRICT_VALUE_EQ(is_class, std14_base);
STRICT_VALUE_EQ(is_class, int);
STRICT_VALUE_EQ(is_union, std14_union);
STRICT_VALUE_EQ(is_union, std14_base);
STRICT_VALUE_EQ(is_enum, std14_color);
STRICT_VALUE_EQ(is_enum, int);
STRICT_VALUE_EQ(is_abstract, std14_abstract);
STRICT_VALUE_EQ(is_abstract, std14_base);
STRICT_VALUE_EQ(is_polymorphic, std14_poly);
STRICT_VALUE_EQ(is_polymorphic, std14_base);
STRICT_VALUE_EQ(is_empty, std14_empty);
STRICT_VALUE_EQ(is_empty, std14_base);

STRICT_VALUE_EQ(is_base_of, std14_base, std14_derived);
STRICT_VALUE_EQ(is_base_of, std14_derived, std14_base);
STRICT_VALUE_EQ(is_base_of, std14_base, std14_base);
STRICT_VALUE_EQ(is_convertible, std14_derived*, std14_base*);
STRICT_VALUE_EQ(is_convertible, std14_base*, std14_derived*);
STRICT_VALUE_EQ(is_convertible, int, double);
STRICT_VALUE_EQ(is_default_constructible, std14_empty);
STRICT_VALUE_EQ(is_copy_constructible, std14_empty);
STRICT_VALUE_EQ(is_copy_constructible,
                           std14_no_copy);
STRICT_VALUE_EQ(is_destructible, std14_empty);
STRICT_VALUE_EQ(is_destructible, int);
STRICT_VALUE_EQ(is_constructible, std14_convertible_to_int, int);

}

TEST(TypeTraitsCxx14Property, SameVoidPointerArrayMatchStd)
{
  EXPECT_TRUE((cxx14::is_same<int, int>::value));
  EXPECT_FALSE((cxx14::is_same<int, long>::value));
  EXPECT_TRUE(cxx14::is_void<void>::value);
  EXPECT_FALSE(cxx14::is_void<void*>::value);
  EXPECT_TRUE(cxx14::is_pointer<int*>::value);
  EXPECT_FALSE(cxx14::is_pointer<int>::value);
  EXPECT_TRUE(cxx14::is_array<int[3]>::value);
  EXPECT_FALSE(cxx14::is_array<int*>::value);
}

TEST(TypeTraitsCxx14Property, CategoryTraitsMatchStd)
{
  EXPECT_TRUE(cxx14::is_arithmetic<int>::value);
  EXPECT_FALSE(cxx14::is_arithmetic<void*>::value);
  EXPECT_TRUE(cxx14::is_integral<unsigned long>::value);
  EXPECT_FALSE(cxx14::is_integral<float>::value);
  EXPECT_TRUE(cxx14::is_floating_point<double>::value);
  EXPECT_TRUE(cxx14::is_fundamental<void>::value);
  EXPECT_TRUE(cxx14::is_scalar<int*>::value);
  EXPECT_FALSE(cxx14::is_scalar<std14_base>::value);
  EXPECT_FALSE(cxx14::is_object<void>::value);
  EXPECT_TRUE(cxx14::is_compound<std14_base>::value);
}

TEST(TypeTraitsCxx14Property, ClassRelationTraitsMatchStd)
{
  EXPECT_TRUE((cxx14::is_base_of<std14_base, std14_derived>::value));
  EXPECT_FALSE((cxx14::is_base_of<std14_derived, std14_base>::value));
  EXPECT_TRUE((cxx14::is_convertible<std14_derived*, std14_base*>::value));
  EXPECT_FALSE((cxx14::is_convertible<std14_base*, std14_derived*>::value));
  EXPECT_TRUE((cxx14::is_class<std14_base>::value));
  EXPECT_TRUE((cxx14::is_union<std14_union>::value));
  EXPECT_TRUE((cxx14::is_enum<std14_color>::value));
  EXPECT_TRUE((cxx14::is_abstract<std14_abstract>::value));
  EXPECT_TRUE((cxx14::is_polymorphic<std14_poly>::value));
  EXPECT_TRUE((cxx14::is_empty<std14_empty>::value));
}
