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

// C++98 可拼写的拷贝型/非平凡析构型（用于锁定「移动即拷贝」C++98 边界）。
struct Cxx98Copy
{
  Cxx98Copy() {}
  Cxx98Copy(const Cxx98Copy &) {}
  Cxx98Copy &operator=(const Cxx98Copy &) { return *this; }
};

struct Cxx98NontrivialDtor
{
  ~Cxx98NontrivialDtor() {}
  int value;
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
  // A3 表达式探针仅在 GCC 标准模式下启用；全部 C++98 构建档恒 0。
  EXPECT_STREQ("0", CXX14_REGRESSION_TT_STRINGIZE(CXX14_TT_CXX11_EXPR_PROBE));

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
  // A4 C++98 边界：移动族与拷贝族同值（契约 B10/B11/B12/B19/B20/B21 登记的
  // 「移动即拷贝」近似不得在 C++98 档被静默改成 T&& 语义）。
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
  // 析构族：非类目标恒真、void/函数类型恒假、数组按元素递归——两档一致。
  EXPECT_TRUE((cxx14::is_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_destructible<int &>::value));
  EXPECT_FALSE((cxx14::is_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_destructible<int()>::value));
  EXPECT_TRUE((cxx14::is_destructible<int[3]>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<int &>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<void>::value));
  EXPECT_FALSE((cxx14::is_nothrow_destructible<int()>::value));

  // 非平凡析构类：C++98 档保守近似（无 __is_nothrow_destructible 内建的档位
  // 判假）；有该内建的档位（Clang/MSVC，无论 -std 档）按内建精确判真。
  const bool has_nothrow_builtin =
      (0 != std::strcmp("CXX14_TT_NOTHROW_DESTRUCTIBLE",
                        CXX14_REGRESSION_TT_STRINGIZE(
                            CXX14_TT_NOTHROW_DESTRUCTIBLE)));
  EXPECT_EQ(has_nothrow_builtin,
            (bool)(cxx14::is_nothrow_destructible<Cxx98NontrivialDtor>::value));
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
  EXPECT_EQ(42, (cxx14::integral_constant<int, 42>::value));
  EXPECT_EQ(42, ((int)(cxx14::integral_constant<int, 42>())));
  EXPECT_EQ(42, (cxx14::integral_constant<int, 42>()()));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
}
