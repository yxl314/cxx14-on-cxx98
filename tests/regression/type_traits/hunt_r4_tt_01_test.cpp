// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归：HUNT-R4-TT —— 类型萃取「标准版本分支」改造后的 **C++98 档零回归**。
//
// 背景：A1/A2/A3/A4/B5（T&& 形态 trait、char16_t/char32_t、noexcept 析构、
// move 族 T&& 语义、integral_constant constexpr）按用户裁决改为「C++11/14
// 标准模式精确 + C++98 档原语义」。语言标准版本分支只允许出现在 type_traits
// 的 platform 层（detail/platform/compiler/type_traits_language.hpp）与本头内
// CXX14_TT_* 平台宏包裹的区域。
//
// 本用例锁定 C++98 档（CMake 以 -std=c++98 编译全部测试）：
//   1) 标准版本分支探测在 C++98 档为 0；constexpr 修饰宏展开为空；
//   2) A1/A4 的 C++98 语言边界（无右值引用 → add_rvalue_reference 与
//      add_lvalue_reference 同值、移动族与拷贝族同值）**不被精确路径改写**；
//   3) A2 的 char16_t/char32_t 特化在 C++98 档不出现（类型空间不可拼写）；
//   4) A3 的 C++98 保守近似与 B5 的 C++98 可调用语义保持。
//
// 标准模式（C++11/14）的精确性由 tests/cxx14/（标准模式测试目录，另一交付）
// 与 platform 层对拍验证承担；本文件只守 C++98 非回归面。

#include <gtest/gtest.h>

#include <cstring>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

#define CXX14_REGRESSION_TT_STRINGIZE_RAW(x) #x
#define CXX14_REGRESSION_TT_STRINGIZE(x) CXX14_REGRESSION_TT_STRINGIZE_RAW(x)

// C++98 可拼写的拷贝型/析构型（用于锁定「移动即拷贝」C++98 边界与析构族
// 分档）。析构异常规格差异（C++98 的 throw() / 无规格）都可用 C++98 语法表达，
// 且不同编译器/标准档的 trait 结果不同，故由能力宏 + 标准模式分支对账。
struct Cxx98Copy
{
  Cxx98Copy() {}
  Cxx98Copy(const Cxx98Copy &) {}
  Cxx98Copy &operator=(const Cxx98Copy &) { return *this; }
};

// 平凡析构（隐式、可平凡复制）：两档都应判可析构且不抛析构。
struct Cxx98Trivial
{
  int value;
};

// 用户提供析构、无异常规格：C++11+ 标准模式隐式 noexcept；C++98 语言语义下
// 是“可能抛出”，故 C++98 档（无论内建/近似）都应判不抛析构为假。
struct Cxx98NontrivialDtor
{
  ~Cxx98NontrivialDtor() {}
  int value;
};

// 用户提供析构 + C++98 显式非抛出规格 `throw()`：C++98 语义即非抛出。
// C++98 档下，有 __is_nothrow_destructible 内建的编译器（clang）能精确判真；
// 无内建经典档（g++4.4/clang3.4 等）只有“仅平凡析构为真”的保守近似（假阴性）。
struct Cxx98ThrowSpecDtor
{
  ~Cxx98ThrowSpecDtor() throw() {}
  int value;
};

// 非平凡析构成员：析构异常规格由成员继承（C++98 语义为非抛出），用于覆盖
// “成员级 noexcept 传播”在两种档位下的差异。
struct Cxx98ThrowSpecMember
{
  Cxx98ThrowSpecDtor member;
};

} // namespace

// REGRESSION: HUNT-R4-TT-01
TEST(TypeTraitsRegression, Cxx98StandardModeBoundaryHasNoRvalueSemantics)
{
  // 标准版本探测宏与 constexpr 修饰宏的一致性：C++98 构建档（含 g++/clang++
  // 的 -std=c++98）为 0/空；MSVC 无 C++98 语言模式（_MSVC_LANG 判定为标准
  // 模式）为 1/constexpr。断言按平台探测值对账，不硬编码平台。
  const bool cxx98_semantics = (CXX14_TT_CXX11 == 0);
  EXPECT_EQ(cxx98_semantics,
            (0 == std::strcmp("",
                              CXX14_REGRESSION_TT_STRINGIZE(
                                  CXX14_TT_CXX11_CONSTEXPR))));
  // A3 表达式探针选择宏已登记（其**取值**是实现选择：GCC 标准模式=1（无析构
  // 内建，走表达式探针），有内建档=0；行为差异由 HUNT-R4-TT-03 按能力宏分档
  // 断言，不在此硬编码具体值）。
  EXPECT_STRNE("CXX14_TT_CXX11_EXPR_PROBE",
               CXX14_REGRESSION_TT_STRINGIZE(CXX14_TT_CXX11_EXPR_PROBE));

  // A1：remove_reference / decay / is_reference 在 C++98 与标准模式同值。
  EXPECT_TRUE(
      (cxx14::is_same<cxx14::remove_reference<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_reference<int &>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int &>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));

  // A1 C++98 边界：无右值引用的档位 add_rvalue_reference 必须与
  // add_lvalue_reference 同值（不得被标准模式的 T&& 路径违背）；标准模式
  // （MSVC）下两者不同（int&& vs int&）。
  EXPECT_EQ(cxx98_semantics,
            (cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
                            int &>::value));
}

// REGRESSION: HUNT-R4-TT-02
TEST(TypeTraitsRegression, Cxx98StandardModeMoveTraitsStayCopyEquivalence)
{
  // A4：对「只有拷贝、没有移动」的 C++98 可拼写类型，两个档位都必须满足
  // “移动语义退化为拷贝”的**跨档不变量**（C++98 档是契约 B10/B11/B12/B19/B20/
  // B21 登记的近似；标准模式是 std 的 T&& 语义恰好回落到拷贝构造/赋值）。
  // 对 trivial 类型，两档还都必须判 move/copy 平凡。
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
  // 判据来源（不写编译器/标准分支宏的 #if）：标准版本由 CXX14_TT_CXX11 给出，
  // 内建能力由平台层 CXX14_TT_* 能力宏给出（未定义时字符串化回拼写）。
  const bool standard_mode = (CXX14_TT_CXX11 != 0);
  const bool has_nothrow_builtin =
      (0 != std::strcmp("CXX14_TT_NOTHROW_DESTRUCTIBLE",
                        CXX14_REGRESSION_TT_STRINGIZE(
                            CXX14_TT_NOTHROW_DESTRUCTIBLE)));
  const bool has_destructible_builtin =
      (0 != std::strcmp("CXX14_TT_DESTRUCTIBLE",
                        CXX14_REGRESSION_TT_STRINGIZE(
                            CXX14_TT_DESTRUCTIBLE)));

  // ── 两档恒真不变量（不依赖编译器/标准档）──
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
  // 平凡析构类：无论内建/近似档都判可析构且不抛析构。
  EXPECT_TRUE((cxx14::is_destructible<Cxx98Trivial>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<Cxx98Trivial>::value));

  // ── 用户提供析构、无异常规格 ──
  // 标准模式（C++11+ 语义）：析构隐式 noexcept → 不抛析构为真。
  // C++98 档：语言上“可能抛出”，内建（clang 的 __is_nothrow_destructible 在
  // C++98 模式对无规格用户析构判假）与保守近似（仅平凡析构为真）都给假。
  EXPECT_EQ(standard_mode,
            (bool)(cxx14::is_nothrow_destructible<Cxx98NontrivialDtor>::value));

  // ── C++98 显式非抛出析构 `throw()` / 成员继承 ──
  // 标准模式 → 真（throw() 即 noexcept(true)）；C++98 档按编译器内建能力分档：
  //   有 __is_nothrow_destructible 内建（clang 的 C++98 档也提供）→ 精确判真；
  //   无内建经典档（g++4.4/clang3.4 等）→ 契约 §7 #5 登记的保守近似（假阴性）。
  EXPECT_EQ(standard_mode || has_nothrow_builtin,
            (bool)(cxx14::is_nothrow_destructible<Cxx98ThrowSpecDtor>::value));
  EXPECT_EQ(standard_mode || has_nothrow_builtin,
            (bool)(cxx14::is_nothrow_destructible<Cxx98ThrowSpecMember>::value));

  // ── 可析构性 ──
  // 标准模式或有 __is_destructible 内建 → 精确判真；
  // 无内建经典档 → 契约 §7 #5 登记的保守近似（非平凡析构类假阴性）。
  EXPECT_EQ(standard_mode || has_destructible_builtin,
            (bool)(cxx14::is_destructible<Cxx98NontrivialDtor>::value));
  EXPECT_EQ(standard_mode || has_destructible_builtin,
            (bool)(cxx14::is_destructible<Cxx98ThrowSpecDtor>::value));
}

// REGRESSION: HUNT-R4-TT-04
TEST(TypeTraitsRegression, Cxx98StandardModeIntegralTableKeepsCxx98TypeSpace)
{
  // A2 C++98 边界：char16_t/char32_t 是 C++11 类型，C++98 档不可拼写（其特化被
  // 平台宏关闭）；既有整型字符表的 C++98 类型空间取值不变。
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
  // B5 C++98 档：constexpr 修饰不出现（宏展开为空），但 integral_constant 的
  // C++98 语义（编译期 value + 运行期可转换/可调用）与改造前一致。
  // 旧编译器兼容（g++ 4.4 C++98 centos6 预验收）：宏实参内的 `T(...)()` 形态
  // 会被解析成“返回函数的类型声明”而报错，故用 typedef + 具名对象表达
  // “临时量转换”与“operator() 调用”，断言强度不变（value/转换/调用三面）。
  typedef cxx14::integral_constant<int, 42> ic42_type;
  ic42_type ic42 = ic42_type();
  EXPECT_EQ(42, (ic42_type::value));
  EXPECT_EQ(42, (static_cast<int>(ic42)));
  EXPECT_EQ(42, (static_cast<int>(ic42())));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
}
