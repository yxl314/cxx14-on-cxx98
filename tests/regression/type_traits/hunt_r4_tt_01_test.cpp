// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：HUNT-R4-TT —— 类型萃取 A1/A2/A3/A4/B5 改造后的 C++98 档非回归。
//
// 铁面测试规范：本文件以 C++98 标准编译（-std=c++98），只做该档位下可由
// 标准语言规则与 C++98 契约（平台近似档）直接判定的断言；不引用任何能力/
// 平台内部宏，不用 std 作 oracle，不写标准版本分支。
//   * A1：C++98 无右值引用 → add_rvalue_reference 在 C++98 档回落到左值引用；
//     C++14 标准模式返回 T&&（MSVC 无 C++98 模式，整树以 C++14 模式编译），
//     共享回归只锁两档都成立的引用类别/remove_reference 边界；
//   * A4：C++98 档移动族与拷贝族同值（近似档语义由契约 B10/B11/B12/B19-B21 登记）；
//   * A3：析构族在 C++98 档保留保守边界（只在恒真不变量/平凡类型上断言）；
//   * A2/B5：C++98 类型空间与 integral_constant 可调用语义不变。
// 标准模式（C++14）的精确类类型矩阵见
// tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp。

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

} // namespace

// REGRESSION: HUNT-R4-TT-01
TEST(TypeTraitsRegression, Cxx98StandardModeBoundaryHasNoRvalueSemantics)
{
  // A1：引用变换在 C++98 类型空间。
  EXPECT_TRUE(
      (cxx14::is_same<cxx14::remove_reference<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_reference<int &>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));

  // A1 跨档稳定边界：无论回落到左值引用还是精确 T&&，结果都是引用，且
  // remove_reference 回到原类型；精确 T&& 形态见 tests/cxx14/type_traits/。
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

// REGRESSION: HUNT-R4-TT-02
TEST(TypeTraitsRegression, Cxx98StandardModeMoveTraitsStayCopyEquivalence)
{
  // A4：C++98 档「移动语义退化为拷贝」的档内等价。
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

// REGRESSION: HUNT-R4-TT-03
TEST(TypeTraitsRegression, Cxx98StandardModeDestructibleKeepsConservativeBoundary)
{
  // 两档恒真不变量（不依赖编译器内建能力）：
  // 标量/引用恒可析构且不抛；void/函数类型恒不可析构；已知界数组按元素递归。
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

  // 平凡析构类：C++98 档无论内建/保守近似都判可析构且不抛析构。
  EXPECT_TRUE((cxx14::is_destructible<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<Cxx98Trivial>::value));

  // 非平凡/用户析构类：C++98 档为保守近似（旧编译器可判假），只锁
  // 「不抛析构 ⇒ 可析构」与「声明可析构时不被判成不抛」的档内一致性。
  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98NontrivialDtor>::value
              || cxx14::is_destructible<Cxx98NontrivialDtor>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98ThrowSpecDtor>::value
              || cxx14::is_destructible<Cxx98ThrowSpecDtor>::value);
  EXPECT_TRUE(!cxx14::is_nothrow_destructible<Cxx98ThrowSpecMember>::value
              || cxx14::is_destructible<Cxx98ThrowSpecMember>::value);
}

// REGRESSION: HUNT-R4-TT-04
TEST(TypeTraitsRegression, Cxx98StandardModeIntegralTableKeepsCxx98TypeSpace)
{
  // A2 C++98 边界：char16_t/char32_t 是 C++11 类型，C++98 档不可拼写；
  // 既有整型字符表的 C++98 类型空间取值不变。
  EXPECT_TRUE((cxx14::is_integral<bool>::value));
  EXPECT_TRUE((cxx14::is_integral<char>::value));
  EXPECT_TRUE((cxx14::is_integral<wchar_t>::value));
  EXPECT_TRUE((cxx14::is_integral<unsigned int>::value));
  EXPECT_FALSE((cxx14::is_integral<float>::value));
  EXPECT_TRUE((cxx14::is_unsigned<bool>::value));
  EXPECT_TRUE((cxx14::is_arithmetic<int>::value));
}

// REGRESSION: HUNT-R4-TT-05
TEST(TypeTraitsRegression, Cxx98StandardModeIntegralConstantStaysCallable)
{
  // B5 C++98 档：integral_constant 编译期 value + 运行期可转换/可调用不变。
  typedef cxx14::integral_constant<int, 42> ic42_type;
  ic42_type ic42 = ic42_type();
  EXPECT_EQ(42, (ic42_type::value));
  EXPECT_EQ(42, (static_cast<int>(ic42)));
  EXPECT_EQ(42, (static_cast<int>(ic42())));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
}
