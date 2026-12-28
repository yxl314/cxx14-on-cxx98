// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

struct Empty
{
};
struct NonEmpty
{
  int value;
};
struct Polymorphic
{
  virtual ~Polymorphic();
};
struct NonPolymorphic
{
  ~NonPolymorphic();
};
struct Abstract
{
  virtual void function() = 0;
};
struct WithMembers
{
  int member;
  char other;
};
struct VirtDtor
{
  virtual ~VirtDtor();
};
union UnionType
{
  int integer;
  double floating;
};
enum PlainEnum
{
  plain_a = 0
};
enum class ScopedEnum : short
{
  scoped_a = 1
};
enum class UnsignedEnum : unsigned char
{
  unsigned_a = 2
};
struct Base
{
  int base;
};
struct Derived : Base
{
  int derived;
};
struct Derived2 : Derived
{
};
class PrivateBase
{
};
struct DerivedPrivate : private PrivateBase
{
};
struct Ambig1
{
  int a;
};
struct Ambig2
{
  int a;
};
struct DerivedAmbiguous : Ambig1, Ambig2
{
};
struct ClassWithMembers
{
  int function(int);
  int const_function() const;
  static int static_function();
  int data;
};
typedef int (*FunctionPointer)();
typedef int (ClassWithMembers::*MemberFunctionPointer)(int);
typedef int ClassWithMembers::*MemberDataPointer;

typedef void Type0;
typedef const void Type1;
typedef bool Type2;
typedef char Type3;
typedef signed char Type4;
typedef unsigned char Type5;
typedef short Type6;
typedef unsigned short Type7;
typedef int Type8;
typedef unsigned int Type9;
typedef long Type10;
typedef unsigned long Type11;
typedef long long Type12;
typedef unsigned long long Type13;
typedef float Type14;
typedef double Type15;
typedef long double Type16;
typedef wchar_t Type17;
typedef char16_t Type18;
typedef char32_t Type19;
typedef std::nullptr_t Type20;
typedef Empty Type21;
typedef NonEmpty Type22;
typedef Polymorphic Type23;
typedef NonPolymorphic Type24;
typedef Abstract Type25;
typedef UnionType Type26;
typedef PlainEnum Type27;
typedef ScopedEnum Type28;
typedef UnsignedEnum Type29;
typedef int* Type30;
typedef const int* Type31;
typedef int** Type32;
typedef int& Type33;
typedef const int& Type34;
typedef int&& Type35;
typedef const int&& Type36;
typedef int Type37[3];
typedef int Type38[3][4];
typedef int Type39[];
typedef int (*Type40)[3];
typedef int (*Type41)(int);
typedef FunctionPointer Type42;
typedef MemberDataPointer Type43;
typedef MemberFunctionPointer Type44;
typedef int Type45();
typedef int Type46(int);
typedef void (*Type47)();
typedef volatile int Type48;
typedef const int Type49;
typedef int* const Type50;
typedef int* volatile Type51;
typedef void (*Type52)();

#define REVIEW_CHECK_VALUE(trait, ...)                                  \
  static_assert(::cxx14::trait<__VA_ARGS__>::value ==                  \
                    ::std::trait<__VA_ARGS__>::value,                  \
                #trait " 与 std 不一致: " #__VA_ARGS__)

#define REVIEW_CHECK_TYPE(trait, ...)                                   \
  static_assert(::std::is_same<                                        \
                    ::cxx14::trait<__VA_ARGS__>::type,                 \
                    ::std::trait<__VA_ARGS__>::type>::value,           \
                #trait "::type 与 std 不一致: " #__VA_ARGS__)

#define REVIEW_EXPAND_ONE(trait, index)                                 \
  REVIEW_CHECK_VALUE(trait, Type##index);
#define REVIEW_EXPAND_TYPE_ONE(trait, index)                            \
  REVIEW_CHECK_TYPE(trait, Type##index);

#define REVIEW_TRAIT_VALUE_LIST(F)                                      \
  F(is_void) F(is_integral) F(is_floating_point) F(is_array)           \
  F(is_pointer) F(is_lvalue_reference) F(is_rvalue_reference)          \
  F(is_reference) F(is_enum) F(is_union) F(is_class) F(is_function)    \
  F(is_member_pointer) F(is_member_object_pointer)                     \
  F(is_member_function_pointer) F(is_fundamental) F(is_arithmetic)     \
  F(is_scalar) F(is_object) F(is_compound) F(is_const) F(is_volatile)  \
  F(is_empty) F(is_signed) F(is_unsigned) F(has_virtual_destructor)

#define REVIEW_TRAIT_TYPE_LIST(F)                                       \
  F(remove_const) F(remove_volatile) F(remove_cv) F(add_const)         \
  F(add_volatile) F(add_cv) F(remove_reference) F(add_lvalue_reference)\
  F(add_rvalue_reference) F(remove_pointer) F(add_pointer)             \
  F(remove_extent) F(remove_all_extents) F(decay)

#define REVIEW_APPLY_ALL_TYPES(trait, check)                            \
  check(trait, 0) check(trait, 1) check(trait, 2) check(trait, 3)      \
  check(trait, 4) check(trait, 5) check(trait, 6) check(trait, 7)      \
  check(trait, 8) check(trait, 9) check(trait, 10) check(trait, 11)    \
  check(trait, 12) check(trait, 13) check(trait, 14) check(trait, 15)  \
  check(trait, 16) check(trait, 17) check(trait, 18) check(trait, 19)  \
  check(trait, 20) check(trait, 21) check(trait, 22) check(trait, 23)  \
  check(trait, 24) check(trait, 25) check(trait, 26) check(trait, 27)  \
  check(trait, 28) check(trait, 29) check(trait, 30) check(trait, 31)  \
  check(trait, 32) check(trait, 33) check(trait, 34) check(trait, 35)  \
  check(trait, 36) check(trait, 37) check(trait, 38) check(trait, 39)  \
  check(trait, 40) check(trait, 41) check(trait, 42) check(trait, 43)  \
  check(trait, 44) check(trait, 45) check(trait, 46) check(trait, 47)  \
  check(trait, 48) check(trait, 49) check(trait, 50) check(trait, 51)

#define REVIEW_EMIT_VALUE_TRAIT(trait) \
  REVIEW_APPLY_ALL_TYPES(trait, REVIEW_EXPAND_ONE)
#define REVIEW_EMIT_TYPE_TRAIT(trait) \
  REVIEW_APPLY_ALL_TYPES(trait, REVIEW_EXPAND_TYPE_ONE)

REVIEW_TRAIT_VALUE_LIST(REVIEW_EMIT_VALUE_TRAIT)
REVIEW_TRAIT_TYPE_LIST(REVIEW_EMIT_TYPE_TRAIT)

REVIEW_CHECK_VALUE(rank, Type37);
REVIEW_CHECK_VALUE(rank, Type38);
REVIEW_CHECK_VALUE(rank, Type39);
REVIEW_CHECK_VALUE(extent, Type37, 0);
REVIEW_CHECK_VALUE(extent, Type37, 1);
REVIEW_CHECK_VALUE(extent, Type38, 0);
REVIEW_CHECK_VALUE(extent, Type38, 1);
REVIEW_CHECK_VALUE(extent, Type38, 2);
REVIEW_CHECK_VALUE(extent, Type38, 3);
REVIEW_CHECK_VALUE(extent, Type39, 0);
REVIEW_CHECK_VALUE(extent, Type39, 1);

#define REVIEW_CHECK_SIGN(trait, index) \
  REVIEW_CHECK_TYPE(trait, Type##index);
#define REVIEW_APPLY_SIGN_TYPES(trait, check)                           \
  check(trait, 3) check(trait, 4) check(trait, 5) check(trait, 6)      \
  check(trait, 7) check(trait, 8) check(trait, 9) check(trait, 10)     \
  check(trait, 11) check(trait, 12) check(trait, 13)                   \
  check(trait, 27) check(trait, 28) check(trait, 29)
#define REVIEW_EMIT_SIGN_TRAIT(trait) \
  REVIEW_APPLY_SIGN_TYPES(trait, REVIEW_CHECK_SIGN)
REVIEW_EMIT_SIGN_TRAIT(make_signed)
REVIEW_EMIT_SIGN_TRAIT(make_unsigned)

#define REVIEW_CHECK_SIGN_BASELINE(trait, T, Expected)                  \
  static_assert(::cxx14::is_same<::cxx14::trait<T>::type,              \
                                 Expected>::value,                     \
                #trait "<" #T "> 与 GCC 6.4 基线映射不一致");
typedef typename ::std::conditional<
    sizeof(wchar_t) == sizeof(int), int, short>::type WcharSignedBaseline;
typedef typename ::std::conditional<
    sizeof(wchar_t) == sizeof(int), unsigned int,
    unsigned short>::type WcharUnsignedBaseline;
REVIEW_CHECK_SIGN_BASELINE(make_signed, wchar_t, WcharSignedBaseline)
REVIEW_CHECK_SIGN_BASELINE(make_unsigned, wchar_t, WcharUnsignedBaseline)
REVIEW_CHECK_SIGN_BASELINE(make_signed, char16_t, short)
REVIEW_CHECK_SIGN_BASELINE(make_unsigned, char16_t, unsigned short)
REVIEW_CHECK_SIGN_BASELINE(make_signed, char32_t, int)
REVIEW_CHECK_SIGN_BASELINE(make_unsigned, char32_t, unsigned int)

#define REVIEW_CHECK_PAIR(A, B)                                         \
  static_assert(::cxx14::is_same<A, B>::value ==                       \
                    ::std::is_same<A, B>::value,                       \
                "is_same 与 std 不一致");                              \
  static_assert(::cxx14::is_base_of<A, B>::value ==                    \
                    ::std::is_base_of<A, B>::value,                    \
                "is_base_of 与 std 不一致");

REVIEW_CHECK_PAIR(Base, Derived)
REVIEW_CHECK_PAIR(Base, Derived2)
REVIEW_CHECK_PAIR(Derived, Base)
REVIEW_CHECK_PAIR(PrivateBase, DerivedPrivate)
REVIEW_CHECK_PAIR(Ambig1, DerivedAmbiguous)
REVIEW_CHECK_PAIR(Ambig2, DerivedAmbiguous)
REVIEW_CHECK_PAIR(Empty, NonEmpty)
REVIEW_CHECK_PAIR(int, int)
REVIEW_CHECK_PAIR(int, long)
REVIEW_CHECK_PAIR(const int, int)
REVIEW_CHECK_PAIR(int&, int)
REVIEW_CHECK_PAIR(void, void)

#define REVIEW_CHECK_COMMON_TYPE(A, B)                                  \
  REVIEW_CHECK_TYPE(common_type, A, B)

REVIEW_CHECK_COMMON_TYPE(int, long);
REVIEW_CHECK_COMMON_TYPE(int, double);
REVIEW_CHECK_COMMON_TYPE(Empty, Empty);
REVIEW_CHECK_COMMON_TYPE(const int, int);
REVIEW_CHECK_COMMON_TYPE(int&, int);
REVIEW_CHECK_COMMON_TYPE(const int&, int);
REVIEW_CHECK_COMMON_TYPE(int*, const int*);
REVIEW_CHECK_COMMON_TYPE(unsigned int, int);
REVIEW_CHECK_COMMON_TYPE(unsigned short, int);
REVIEW_CHECK_COMMON_TYPE(char, unsigned char);

REVIEW_CHECK_TYPE(conditional, true, int, long);
REVIEW_CHECK_TYPE(conditional, false, int, long);
REVIEW_CHECK_TYPE(enable_if, true, int);
REVIEW_CHECK_TYPE(enable_if, true, Base);

static_assert(cxx14::integral_constant<int, 42>::value ==
                  std::integral_constant<int, 42>::value,
              "integral_constant::value 与 std 不一致");
static_assert(std::is_same<cxx14::integral_constant<int, 42>::value_type,
                           std::integral_constant<int, 42>::value_type>::value,
              "integral_constant::value_type 与 std 不一致");
static_assert(std::is_same<cxx14::true_type, cxx14::integral_constant<bool, true> >::value,
              "true_type 别名不一致");
static_assert(std::is_same<cxx14::false_type,
                           cxx14::integral_constant<bool, false> >::value,
              "false_type 别名不一致");
static_assert(cxx14::true_type::value == std::true_type::value,
              "true_type::value 不一致");
static_assert(cxx14::false_type::value == std::false_type::value,
              "false_type::value 不一致");

static_assert(std::is_lvalue_reference<
                  decltype(cxx14::declval<int>())>::value,
              "declval<int>() 应为左值引用（项目 A52 口径）");
static_assert(std::is_same<
                  typename std::remove_reference<
                      decltype(cxx14::declval<int>())>::type,
                  int>::value,
              "declval<int>() 引用的类型应为 int");

static_assert(std::is_same<
                  cxx14::add_lvalue_reference<int()>::type,
                  int(&)()>::value,
              "add_lvalue_reference<int()> 应为 int(&)()");
static_assert(std::is_same<
                  cxx14::add_lvalue_reference<void>::type, void>::value,
              "add_lvalue_reference<void> 应为 void");

static_assert(std::is_same<cxx14::remove_pointer<int* const>::type,
                           int>::value,
              "remove_pointer<int* const> 应为 int");
static_assert(std::is_same<cxx14::remove_pointer<int* volatile>::type,
                           int>::value,
              "remove_pointer<int* volatile> 应为 int");

}

TEST(TypeTraitsCxx14AReview, CompileTimeMatrixIsWellFormed)
{
  EXPECT_EQ(static_cast<int>(cxx14::integral_constant<int, 3>::value),
            static_cast<int>(std::integral_constant<int, 3>::value));
}
