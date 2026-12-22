// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：函数对象（契约驱动，从 docs/test-contract/functional.md
// 的 A/B 契约行出发）。
//
// 契约行：#1（less<T>）、#2（less<void> 透明）、#3（其余透明比较）、
//          #4（透明逻辑 + 短路）、#5（普通算术/位运算/比较/identity）。
// 只使用公开接口：<cxx14/functional/functional.hpp> 与
// <cxx14/container/container.hpp>（契约 #5 明示普通函数对象经聚合头可用）。
// 不依赖实现差异：透明与同质语义、短路可观察量全部为值断言。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/container/container.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

// CONTRACT: functional:1
TEST(FunctionalFunctionObjects, OrderedLess)
{
  cxx14::less<int> less;
  EXPECT_TRUE(less(1, 2));
  EXPECT_FALSE(less(2, 1));
  EXPECT_FALSE(less(3, 3));

  // C++14 公开面：result_type / first_argument_type / second_argument_type。
  EXPECT_TRUE((functional_test::same_type<bool,
               cxx14::less<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::less<int>::first_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::less<int>::second_argument_type>::value));

  // 字符串同质比较（非算术类型也走主模板）。
  cxx14::less<std::string> string_less;
  const std::string a("a");
  const std::string b("b");
  EXPECT_TRUE(string_less(a, b));
  EXPECT_FALSE(string_less(b, a));
}

// CONTRACT: functional:2
TEST(FunctionalFunctionObjects, TransparentLess)
{
  // 主模板的 `= void` 默认实参：C++98 下 `cxx14::less<>` 合法且选择透明特化。
  cxx14::less<> less;
  EXPECT_TRUE(less(1, 2.5));             // 混合类型可比较
  EXPECT_FALSE(less(2.5, 1));
  const std::string a("a");
  EXPECT_TRUE(less(a, "b"));   // const char* 与 string 混合
  EXPECT_FALSE(less(3, 3));

  // is_transparent 嵌套标记存在（空实参选择透明特化，非主模板）。
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::less<> >::value));
  EXPECT_FALSE((functional_test::has_is_transparent<cxx14::less<int> >::value));
}

// CONTRACT: functional:3
TEST(FunctionalFunctionObjects, TransparentComparisons)
{
  EXPECT_TRUE(cxx14::greater<>()(2.5, 1));
  EXPECT_FALSE(cxx14::greater<>()(1, 2.5));
  EXPECT_TRUE(cxx14::equal_to<>()(1, 1.0));
  EXPECT_FALSE(cxx14::equal_to<>()(1, 2.0));
  EXPECT_TRUE(cxx14::not_equal_to<>()(1, 2.0));
  EXPECT_FALSE(cxx14::not_equal_to<>()(1, 1.0));
  EXPECT_TRUE(cxx14::less_equal<>()(1, 2.0));
  EXPECT_FALSE(cxx14::less_equal<>()(2.0, 1));
  EXPECT_TRUE(cxx14::greater_equal<>()(2.0, 1));
  EXPECT_FALSE(cxx14::greater_equal<>()(1, 2.0));

  // 每个透明比较都有 is_transparent 标记。
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::greater<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::equal_to<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::not_equal_to<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::less_equal<> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::greater_equal<> >::value));
}

// CONTRACT: functional:4
TEST(FunctionalFunctionObjects, TransparentLogicalAndShortCircuit)
{
  EXPECT_TRUE(cxx14::logical_and<void>()(1, 2));
  EXPECT_FALSE(cxx14::logical_and<void>()(1, 0));
  EXPECT_FALSE(cxx14::logical_and<void>()(0, 1));
  EXPECT_TRUE(cxx14::logical_or<void>()(0, 2));
  EXPECT_FALSE(cxx14::logical_or<void>()(0, 0));
  EXPECT_TRUE(cxx14::logical_not<void>()(0));
  EXPECT_FALSE(cxx14::logical_not<void>()(5));

  // 短路语义：&& 在首操作数为假时不得求值第二操作数。
  int calls = 0;
  const functional_test::BoolProbe false_probe(&calls, false);
  const functional_test::BoolProbe true_probe(&calls, true);
  EXPECT_FALSE(cxx14::logical_and<void>()(false_probe, true_probe));
  EXPECT_EQ(1, calls);

  // || 在首操作数为真时不得求值第二操作数。
  calls = 0;
  EXPECT_TRUE(cxx14::logical_or<void>()(true_probe, false_probe));
  EXPECT_EQ(1, calls);

  // 非短路路径：两操作数各求值一次。
  calls = 0;
  EXPECT_TRUE(cxx14::logical_and<void>()(true_probe, true_probe));
  EXPECT_EQ(2, calls);

  // 1.0.7 A 复审修正：主模板带 `= void` 默认实参后，C++14 std 合法的空实参拼写
  // `cxx14::logical_and<>`（= logical_and<void>）在 C++98 档同样可用；此前只有
  // 显式 `<void>` 拼写可用，与 C++14 公开面不一致。
  EXPECT_TRUE(cxx14::logical_and<>()(1, 2));
  EXPECT_FALSE(cxx14::logical_and<>()(1, 0));
  EXPECT_TRUE(cxx14::logical_or<>()(0, 2));
  EXPECT_FALSE(cxx14::logical_or<>()(0, 0));
  EXPECT_TRUE(cxx14::logical_not<>()(0));
  EXPECT_FALSE(cxx14::logical_not<>()(5));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_and<>,
               cxx14::logical_and<void> >::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_or<>,
               cxx14::logical_or<void> >::value));
  EXPECT_TRUE((functional_test::same_type<cxx14::logical_not<>,
               cxx14::logical_not<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_and<> >::value));

  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_and<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<cxx14::logical_or<void> >::value));
  EXPECT_TRUE((functional_test::has_is_transparent<
               cxx14::logical_not<void> >::value));
}

// CONTRACT: functional:5
TEST(FunctionalFunctionObjects, OrdinaryArithmeticAndBitwise)
{
  // 算术运算：值语义与嵌套 typedef。
  EXPECT_EQ(7, cxx14::plus<int>()(3, 4));
  EXPECT_EQ(-1, cxx14::minus<int>()(3, 4));
  EXPECT_EQ(12, cxx14::multiplies<int>()(3, 4));
  EXPECT_EQ(2, cxx14::divides<int>()(9, 4));
  EXPECT_EQ(1, cxx14::modulus<int>()(9, 4));
  EXPECT_EQ(5, cxx14::negate<int>()(-5));

  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::first_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::plus<int>::second_argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::negate<int>::argument_type>::value));

  // 位运算。
  EXPECT_EQ(4, cxx14::bit_and<int>()(6, 12));
  EXPECT_EQ(14, cxx14::bit_or<int>()(6, 12));
  EXPECT_EQ(10, cxx14::bit_xor<int>()(6, 12));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_and<int>::result_type>::value));

  // 非同质相等的同质形态（主模板非 void 实例）。
  EXPECT_TRUE(cxx14::equal_to<int>()(4, 4));
  EXPECT_FALSE(cxx14::equal_to<int>()(4, 5));
  EXPECT_TRUE(cxx14::greater<int>()(5, 4));
  EXPECT_TRUE(cxx14::less_equal<int>()(4, 4));
  EXPECT_TRUE(cxx14::greater_equal<int>()(4, 4));
  EXPECT_TRUE(cxx14::not_equal_to<int>()(4, 5));
  EXPECT_TRUE((functional_test::same_type<bool,
               cxx14::equal_to<int>::result_type>::value));

  // identity：返回实参本身的 const 引用。
  // 说明：用具名函数对象调用，避免 高版本实现 的 -Wdangling-reference 对
  // 「在临时函数对象上取返回引用」的误报（identity 返回的是实参引用，
  // 不指向临时对象；断言 &identity_result == &number 保证语义不变）。
  int number = 42;
  cxx14::identity<int> identity_functor;
  const int& identity_result = identity_functor(number);
  EXPECT_EQ(42, identity_result);
  EXPECT_TRUE(&identity_result == &number);
}

// CONTRACT: functional:58
// C++14 [bitwise.operations] p4 的非透明一元 bit_not：~x 语义 + C++14 公开
// 别名 argument_type/result_type；透明特化 bit_not<void> 属 C 类不提供
// （负向用例 neg_functional_bit_not_transparent_absent.cpp 固化）。
TEST(FunctionalFunctionObjects, NonTransparentBitNot)
{
  // ~x 值语义（有符号/无符号按 operator~ 的整型提升）。
  EXPECT_EQ(~0, cxx14::bit_not<int>()(0));
  EXPECT_EQ(~6, cxx14::bit_not<int>()(6));
  EXPECT_EQ(~static_cast<unsigned long>(0UL),
            cxx14::bit_not<unsigned long>()(0UL));
  EXPECT_EQ(static_cast<unsigned char>(~0x0F),
            cxx14::bit_not<unsigned char>()(0x0F));

  // 具名函数对象可 const 调用（与主模板一致的 const operator()）。
  const cxx14::bit_not<int> bit_not_functor = cxx14::bit_not<int>();
  EXPECT_EQ(~42, bit_not_functor(42));

  // C++14 公开面：一元函数对象别名 argument_type / result_type（C++14 参考实现 经
  // unary_function<_Tp, _Tp> 基类提供；本库按 C++14 直接给别名，不引入
  // C++17 已移除的 unary_function）。
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_not<int>::argument_type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::bit_not<int>::result_type>::value));

  // 非透明：没有 is_transparent 标记（透明特化是 C 类不提供）。
  EXPECT_FALSE((functional_test::has_is_transparent<
                cxx14::bit_not<int> >::value));
}
