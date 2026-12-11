// type_traits · C++14 标准模式（标准版本分支）· A2：char16_t/char32_t 与 std 对拍。
//
// 契约：`docs/test-contract/type_traits.md` §1 A02（is_integral）与 §7 #15
// （A2/B5 标准模式差异）：`is_integral<char16_t/char32_t>` 在 C++11/14 标准模式
// 为真，`make_signed/make_unsigned` 按宽度映射（char16_t→short/unsigned short、
// char32_t→int/unsigned int）。
//
// C++98 档边界：C++98 类型空间不可拼写 char16_t/char32_t（特化不出现），精确路径
// 只在 C++14 标准模式启用（`CXX14_TT_CXX11 == 1`，见 support 头断言）；C++98 档
// 非回归由 `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 锁定。本文件不写
// #if 标准版本分支。
//
// 编译标准：-std=c++14（见 tests/cxx14/README.md）。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

// ── is_integral：C++11 新的字符整型 ──
CXX14_STD14_VALUE_EQ(is_integral, char16_t);
CXX14_STD14_VALUE_EQ(is_integral, char32_t);
CXX14_STD14_VALUE_EQ(is_integral, const char16_t);
CXX14_STD14_VALUE_EQ(is_integral, volatile char32_t);
CXX14_STD14_VALUE_EQ(is_integral, const volatile char16_t);
CXX14_STD14_VALUE_EQ(is_integral, char16_t*);
CXX14_STD14_VALUE_EQ(is_integral, decltype(u'a'));
CXX14_STD14_VALUE_EQ(is_integral, decltype(U'a'));

// ── 由 is_integral 衍生的类别判定 ──
CXX14_STD14_VALUE_EQ(is_arithmetic, char16_t);
CXX14_STD14_VALUE_EQ(is_arithmetic, char32_t);
CXX14_STD14_VALUE_EQ(is_fundamental, char16_t);
CXX14_STD14_VALUE_EQ(is_fundamental, char32_t);
CXX14_STD14_VALUE_EQ(is_scalar, char16_t);
CXX14_STD14_VALUE_EQ(is_scalar, char32_t);
CXX14_STD14_VALUE_EQ(is_compound, char16_t);
CXX14_STD14_VALUE_EQ(is_compound, char32_t);
CXX14_STD14_VALUE_EQ(is_signed, char16_t);
CXX14_STD14_VALUE_EQ(is_signed, char32_t);
CXX14_STD14_VALUE_EQ(is_unsigned, char16_t);
CXX14_STD14_VALUE_EQ(is_unsigned, char32_t);

// ── make_signed / make_unsigned 的宽度映射 ──
CXX14_STD14_TYPE_EQ(make_signed, char16_t);
CXX14_STD14_TYPE_EQ(make_unsigned, char16_t);
CXX14_STD14_TYPE_EQ(make_signed, char32_t);
CXX14_STD14_TYPE_EQ(make_unsigned, char32_t);
CXX14_STD14_TYPE_EQ(make_signed, const char16_t);
CXX14_STD14_TYPE_EQ(make_unsigned, const char32_t);

TEST(TypeTraitsCxx14A2, UnicodeCharacterTypesAreIntegral) {
  // C++98 档这些类型不可拼写；C++14 标准模式必须与 std 一样判真。
  EXPECT_TRUE((cxx14::is_integral<char16_t>::value));
  EXPECT_TRUE((cxx14::is_integral<char32_t>::value));
  EXPECT_TRUE((cxx14::is_integral<const char16_t>::value));
  EXPECT_FALSE((cxx14::is_integral<char16_t*>::value));
  EXPECT_TRUE((cxx14::is_arithmetic<char16_t>::value));
  EXPECT_TRUE((cxx14::is_scalar<char32_t>::value));
}

TEST(TypeTraitsCxx14A2, MakeSignedUnsignedMapByWidth) {
  EXPECT_TRUE((std::is_same<cxx14::make_signed<char16_t>::type,
                            short>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_unsigned<char16_t>::type,
                            unsigned short>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_signed<char32_t>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_unsigned<char32_t>::type,
                            unsigned int>::value));
}
