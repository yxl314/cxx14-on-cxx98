// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式测试（标准版本分支）：变换/载体类 trait 与 std 对拍。
//
// 对拍口径：变换类比较 ::type 类型身份（cxx14::<t><Args>::type 与
// std::<t><Args>::type 相同）；载体类比较 value/尺寸/对齐。只覆盖**在 C++14 标准
// 模式下当前已精确**的项；A1（remove_reference<T&&>/add_rvalue_reference/decay 的
// 右值引用形态）、B5（integral_constant constexpr）待标准版本分支合并后补齐，
// 清单见 tests/cxx14/README.md「待补对拍」。
//
// 编译标准：-std=c++14（由 tests/CMakeLists.txt 源文件级 COMPILE_FLAGS 覆盖构建
// 矩阵的全局 -std=c++98）；旧编译器不注册本目录，见 README。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

namespace
{

template <typename A, typename B>
struct std14_same_type : ::std::false_type
{
};

template <typename A>
struct std14_same_type<A, A> : ::std::true_type
{
};

} // namespace

// 变换对拍宏：::type 不一致即编译失败。
#define CXX14_STD14_CHECK_TYPE(TRAIT, ...)                               \
  static_assert(                                                         \
      std14_same_type<::cxx14::TRAIT<__VA_ARGS__>::type,                 \
                      ::std::TRAIT<__VA_ARGS__>::type>::value,           \
      #TRAIT "::type 与 std 在 C++14 标准模式下不一致")

// 载体对拍宏：value 不一致即编译失败（extent/rank 等整型载体）。
#define CXX14_STD14_CHECK_VALUE(TRAIT, ...)                              \
  static_assert(                                                         \
      ::cxx14::TRAIT<__VA_ARGS__>::value                                 \
          == ::std::TRAIT<__VA_ARGS__>::value,                           \
      #TRAIT " 与 std 在 C++14 标准模式下不一致")

namespace
{

// ── remove_* ──
CXX14_STD14_CHECK_TYPE(remove_reference, int&);
CXX14_STD14_CHECK_TYPE(remove_reference, int);
CXX14_STD14_CHECK_TYPE(remove_pointer, int**);
CXX14_STD14_CHECK_TYPE(remove_pointer, int);
CXX14_STD14_CHECK_TYPE(remove_const, const int);
CXX14_STD14_CHECK_TYPE(remove_volatile, volatile int);
CXX14_STD14_CHECK_TYPE(remove_cv, const volatile int);
CXX14_STD14_CHECK_TYPE(remove_extent, int[3][4]);
CXX14_STD14_CHECK_TYPE(remove_all_extents, int[3][4]);

// ── extent / rank（整型载体） ──
CXX14_STD14_CHECK_VALUE(extent, int[3][4], 0);
CXX14_STD14_CHECK_VALUE(extent, int[3][4], 1);
CXX14_STD14_CHECK_VALUE(extent, int, 0);
CXX14_STD14_CHECK_VALUE(rank, int[3][4]);
CXX14_STD14_CHECK_VALUE(rank, int);
CXX14_STD14_CHECK_VALUE(rank, int[]);

// ── add_*（add_rvalue_reference 的 T&& 形态属 A1 待补，不在初始对拍内） ──
CXX14_STD14_CHECK_TYPE(add_pointer, int&);
CXX14_STD14_CHECK_TYPE(add_pointer, void);
CXX14_STD14_CHECK_TYPE(add_lvalue_reference, int);
CXX14_STD14_CHECK_TYPE(add_lvalue_reference, int&);
CXX14_STD14_CHECK_TYPE(add_lvalue_reference, void);
CXX14_STD14_CHECK_TYPE(add_const, int&);
CXX14_STD14_CHECK_TYPE(add_volatile, int&);
CXX14_STD14_CHECK_TYPE(add_cv, int&);

// ── make_signed / make_unsigned ──
CXX14_STD14_CHECK_TYPE(make_signed, unsigned char);
CXX14_STD14_CHECK_TYPE(make_unsigned, signed char);

// ── decay（不含右值引用/函数引用形态：A1 待补） ──
CXX14_STD14_CHECK_TYPE(decay, int);
CXX14_STD14_CHECK_TYPE(decay, int[3]);
CXX14_STD14_CHECK_TYPE(decay, int&);
CXX14_STD14_CHECK_TYPE(decay, const int&);
CXX14_STD14_CHECK_TYPE(decay, int (*)(int));

// ── aligned_storage / aligned_union（尺寸/对齐对拍） ──
static_assert(sizeof(::cxx14::aligned_storage<8, 8>::type)
                  == sizeof(::std::aligned_storage<8, 8>::type),
              "aligned_storage 尺寸与 std 不一致");
static_assert(alignof(::cxx14::aligned_storage<8, 8>::type)
                  == alignof(::std::aligned_storage<8, 8>::type),
              "aligned_storage 对齐与 std 不一致");
static_assert(sizeof(::cxx14::aligned_union<8, int, double>::type)
                  == sizeof(::std::aligned_union<8, int, double>::type),
              "aligned_union 尺寸与 std 不一致");

// ── integral_constant 载体（B5 的 constexpr 语义待补，这里只对拍成员承诺） ──
static_assert(cxx14::integral_constant<int, 3>::value == 3,
              "integral_constant::value 错误");
static_assert(::std::is_same<cxx14::integral_constant<int, 3>::value_type,
                             int>::value,
              "integral_constant::value_type 错误");
static_assert(::std::is_same<cxx14::integral_constant<int, 3>::type,
                             cxx14::integral_constant<int, 3> >::value,
              "integral_constant::type 错误");
static_assert(cxx14::true_type::value && !cxx14::false_type::value,
              "true_type/false_type 错误");

} // namespace

TEST(TypeTraitsCxx14Transform, RemoveTraitsMatchStd)
{
  EXPECT_TRUE(
      (std14_same_type<cxx14::remove_reference<int&>::type, int>::value));
  EXPECT_TRUE((std14_same_type<cxx14::remove_pointer<int*>::type, int>::value));
  EXPECT_TRUE((std14_same_type<cxx14::remove_const<const int>::type,
                               int>::value));
  EXPECT_TRUE((std14_same_type<cxx14::remove_extent<int[3][4]>::type,
                               int[4]>::value));
  EXPECT_TRUE((std14_same_type<cxx14::remove_all_extents<int[3][4]>::type,
                               int>::value));
}

TEST(TypeTraitsCxx14Transform, ArrayCarrierValuesMatchStd)
{
  EXPECT_EQ(3, static_cast<int>((cxx14::extent<int[3][4], 0>::value)));
  EXPECT_EQ(4, static_cast<int>((cxx14::extent<int[3][4], 1>::value)));
  EXPECT_EQ(0, static_cast<int>((cxx14::extent<int, 0>::value)));
  EXPECT_EQ(2, static_cast<int>((cxx14::rank<int[3][4]>::value)));
  EXPECT_EQ(0, static_cast<int>((cxx14::rank<int>::value)));
  EXPECT_EQ(1, static_cast<int>((cxx14::rank<int[]>::value)));
}

TEST(TypeTraitsCxx14Transform, AddAndDecayMatchStd)
{
  EXPECT_TRUE(
      (std14_same_type<cxx14::add_pointer<int&>::type, int*>::value));
  EXPECT_TRUE(
      (std14_same_type<cxx14::add_lvalue_reference<int>::type, int&>::value));
  EXPECT_TRUE((std14_same_type<cxx14::decay<int[3]>::type, int*>::value));
  EXPECT_TRUE((std14_same_type<cxx14::decay<const int&>::type, int>::value));
  EXPECT_TRUE((std14_same_type<cxx14::decay<int (*)(int)>::type,
                               int (*)(int)>::value));
}

TEST(TypeTraitsCxx14Transform, IntegralConstantCarrier)
{
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  EXPECT_TRUE((cxx14::integral_constant<bool, true>::value));
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>()()));
}
