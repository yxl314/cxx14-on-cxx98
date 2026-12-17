// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 其余变换（[meta.trans.other]）
//
// 契约行：A46（decay 族）、A47（conditional 族）、A48（enable_if 族）、
// A49（common_type 2 元）、B35（underlying_type 的 C++98 诚实失败边界）、
// B36（common_type 3~8 元定长形态）。
// 只使用公开聚合头；B35 的「有无 ::type」由契约 §2.4 #4 记录为编译器能力档，
// 本测试不硬编码内建可达性，只断言档位一致性与类模板可实例化。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

// B35 能力探针：underlying_type<T>::type 是否存在（存在 = char，缺失 = char[2]）。
// 不对外部能力宏做 #if 分支：档位差异由契约 §2.4 #4 登记，测试只做档位一致性断言。
template <typename T>
struct has_underlying_type
{
  template <typename U>
  static char test(char (*)[sizeof(typename cxx14::underlying_type<U>::type)]);

  template <typename U>
  static char (&test(...))[2];

  enum { value = sizeof(test<T>(0)) == 1 };
};

// A48：enable_if 参与 SFINAE（失败无 ::type）的真实用法。
template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
enabled_for_integral(T)
{
  return 1;
}

} // namespace

// CONTRACT: type_traits:A46
TEST(TypeTraitsTransformOther, Decay)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<const int&>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<int&>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<volatile const int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<int[3]>::type, int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<int[3][4]>::type, int (*)[4]>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<int ()>::type, int (*)()>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::decay<void ()>::type, void (*)()>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::decay<const int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3][4]>::type,
                              int (*)[4]>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::decay<int ()>::type, int (*)()>::value));
}

// CONTRACT: type_traits:A47
TEST(TypeTraitsTransformOther, Conditional)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<true, int, long>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<false, int, long>::type, long>::value>();
  // 不 decay：引用/const 原样选择。
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<true, int&, long&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<false, int&, long&>::type, long&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<true, const int, int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::conditional<false, int*, long*>::type, long*>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int, long>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int&, long&>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int*, long*>::type,
                              long*>::value));
}

// CONTRACT: type_traits:A48
TEST(TypeTraitsTransformOther, EnableIf)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::enable_if<true>::type, void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::enable_if<true, int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::enable_if<true, const int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::enable_if<true, int&>::type, int&>::value>();

  // 作为函数模板返回类型参与重载/SFINAE：整型实参可调用。
  EXPECT_EQ(1, enabled_for_integral(42));
  EXPECT_EQ(1, enabled_for_integral<long>(0L));
}

// CONTRACT: type_traits:A49
TEST(TypeTraitsTransformOther, CommonTypeTwoArguments)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<int, long>::type, long>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<int, int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<const int&, const long&>::type, long>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<int, const int>::type, int>::value>();
  // 两边 decay 后都是 void：结果为 void（std 语义）。
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<void, void>::type, void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<ttfix::Derived*, ttfix::Base*>::type,
      ttfix::Base*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<int*, const int*>::type, const int*>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<const int&, const long&>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<void, void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<ttfix::Derived*,
                                                ttfix::Base*>::type,
                              ttfix::Base*>::value));
}

// CONTRACT: type_traits:B36
TEST(TypeTraitsTransformOther, CommonTypeThreeToEightArguments)
{
  // 3~8 元定长：左结合（先算前 N-1 元，再与第 N 元取公共类型）。
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int, long>::type, long>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int, long, float>::type, float>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int, long, float, double>::type,
      double>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int, long, float, double,
                        long double>::type,
      long double>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<char, short, int, long, float, double,
                        long double, unsigned int>::type,
      long double>::value>();
  // 指针形态的多参数左结合。
  ttfix::static_check<cxx14::is_same<
      cxx14::common_type<int*, const int*, int*, const int*>::type,
      const int*>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<char, short, int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<char, short, int, long>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<
                   cxx14::common_type<char, short, int, long, float, double,
                                     long double>::type,
                   long double>::value));
  EXPECT_TRUE((cxx14::is_same<
                   cxx14::common_type<char, short, int, long, float, double,
                                     long double, unsigned int>::type,
                   long double>::value));
}

// CONTRACT: type_traits:B35
TEST(TypeTraitsTransformOther, UnderlyingTypeCxx98HonestFailureBoundary)
{
  // 类模板必须可实例化（有内建时 ::type 存在，无内建时诚实缺失，契约 §2.4 #4）。
  ttfix::static_check<(sizeof(cxx14::underlying_type<ttfix::Color>) > 0)>();
  ttfix::static_check<(sizeof(cxx14::underlying_type<ttfix::BigEnum>) > 0)>();
  EXPECT_TRUE(cxx14::is_enum<ttfix::Color>::value);
  EXPECT_TRUE(cxx14::is_enum<ttfix::BigEnum>::value);
  // 档位一致性：两种不同枚举在同一编译器上「同有/同无」::type
  // （不硬编码内建可达性，只断言档位不随枚举种类变化）。
  // 用 EXPECT_TRUE(a == b) 而非 EXPECT_EQ(bool, bool)：gtest 1.8 的 EXPECT_EQ
  // 对首实参做 null 字面量探针，`false`（bool 零值）会被老 GCC 报
  // -Wconversion-null（转指针形参）；显式 bool 比较无此问题且强度不变。
  EXPECT_TRUE(static_cast<bool>(has_underlying_type<ttfix::Color>::value)
              == static_cast<bool>(has_underlying_type<ttfix::BigEnum>::value));
}
