// ===========================================================================
// tests/unit/functional/functional_function_objects_test.cpp
//
// 契约簇：<functional> 函数对象（[arithmetic.operations] /
//         [comparisons] / [logical.operations] / [bitwise.operations] /
//         [func.identity] + C++14 透明比较/逻辑 [comparisons] p3）
// 标准依据：C++14 20.9.6~20.9.8；C++14 透明函数对象要求嵌套 is_transparent。
//
// 本模块覆盖 functional/function_objects.hpp 提供的 C++14 透明特化（void 形态）
// 与 cxx14::less/less<void>；其余非透明函数对象由容器支撑头提供（契约联动验证）。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace
{

// 检测嵌套 is_transparent（C++14 透明函数对象契约）
template <typename _Tp>
struct has_is_transparent
{
  template <typename _U>
  static char __test(typename _U::is_transparent *);

  template <typename _U>
  static char (&__test(...))[2];

  enum
  {
    value = sizeof(__test<_Tp>(0)) == 1
  };
};

} // namespace

// ---------------------------------------------------------------------------
// cxx14::less / less<void>（function_objects.hpp 的公开主模板与透明特化）
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionObjects, LessAndTransparentLess)
{
  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_FALSE(cxx14::less<int>()(2, 1));
  EXPECT_FALSE(cxx14::less<int>()(1, 1));

  // 弱结果类型/别名（A 类等价）
  EXPECT_TRUE((cxx14::is_same<cxx14::less<int>::first_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::less<int>::second_argument_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::less<int>::result_type, bool>::value));

  // 透明形态：不同实参类型可比较
  EXPECT_TRUE(cxx14::less<void>()(1, 2.5));
  EXPECT_FALSE(cxx14::less<void>()(2.5, 1));
  EXPECT_TRUE((has_is_transparent<cxx14::less<void> >::value != 0));
  EXPECT_FALSE((has_is_transparent<cxx14::less<int> >::value != 0));
}

// ---------------------------------------------------------------------------
// 比较函数对象透明特化（8 个：greater/equal_to/not_equal_to/less_equal/
// greater_equal + 3 个逻辑（单独测））
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionObjects, TransparentComparisons)
{
  EXPECT_TRUE(cxx14::greater<void>()(2.5, 1));
  EXPECT_FALSE(cxx14::greater<void>()(1, 2.5));
  // 等值边界（D11 存活变异 `>`→`>=` 的抓取点；B-D-06 补测）
  EXPECT_FALSE(cxx14::greater<void>()(2, 2));
  EXPECT_FALSE(cxx14::greater<void>()(2.5, 2.5));
  EXPECT_TRUE((has_is_transparent<cxx14::greater<void> >::value != 0));

  EXPECT_TRUE(cxx14::equal_to<void>()(1, 1.0));
  EXPECT_FALSE(cxx14::equal_to<void>()(1, 2));
  EXPECT_TRUE((has_is_transparent<cxx14::equal_to<void> >::value != 0));

  EXPECT_TRUE(cxx14::not_equal_to<void>()(1, 2));
  EXPECT_FALSE(cxx14::not_equal_to<void>()(1, 1));
  EXPECT_TRUE((has_is_transparent<cxx14::not_equal_to<void> >::value != 0));

  EXPECT_TRUE(cxx14::less_equal<void>()(1, 1.0));
  EXPECT_TRUE(cxx14::less_equal<void>()(1, 2.0));
  EXPECT_FALSE(cxx14::less_equal<void>()(2, 1));
  EXPECT_TRUE((has_is_transparent<cxx14::less_equal<void> >::value != 0));

  EXPECT_TRUE(cxx14::greater_equal<void>()(2.5, 2));
  EXPECT_TRUE(cxx14::greater_equal<void>()(2, 2.0));
  EXPECT_FALSE(cxx14::greater_equal<void>()(1, 2));
  EXPECT_TRUE((has_is_transparent<cxx14::greater_equal<void> >::value != 0));
}

// ---------------------------------------------------------------------------
// 逻辑函数对象透明特化（logical_and/or 二元、logical_not 一元）
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionObjects, TransparentLogical)
{
  EXPECT_TRUE(cxx14::logical_and<void>()(true, 1));
  EXPECT_FALSE(cxx14::logical_and<void>()(true, 0));
  EXPECT_FALSE(cxx14::logical_and<void>()(0, 1)); // 首操作数短路路径
  EXPECT_TRUE((has_is_transparent<cxx14::logical_and<void> >::value != 0));

  EXPECT_TRUE(cxx14::logical_or<void>()(0, true));
  EXPECT_FALSE(cxx14::logical_or<void>()(0, 0));
  EXPECT_TRUE(cxx14::logical_or<void>()(1, 0)); // 首操作数短路路径
  EXPECT_TRUE((has_is_transparent<cxx14::logical_or<void> >::value != 0));

  EXPECT_TRUE(cxx14::logical_not<void>()(false));
  EXPECT_FALSE(cxx14::logical_not<void>()(true));
  EXPECT_TRUE((has_is_transparent<cxx14::logical_not<void> >::value != 0));
}

// ---------------------------------------------------------------------------
// C2（v8.3.1）：透明比较器主模板的 `= void` 默认实参 —— `cxx14::less<>` 等
// 空模板实参形态必须可构造（C++98 合法），且混合类型可比较（透明语义）。
// 契约：docs/test-contract/functional.md #2/#3。
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionObjects, TransparentComparatorsEmptyTemplateArgument)
{
  // 六个比较器均以 `<>` 空实参构造（默认实参 = void → 选择 <void> 特化）。
  cxx14::less<> less_than;
  cxx14::greater<> greater_than;
  cxx14::equal_to<> equal;
  cxx14::not_equal_to<> not_equal;
  cxx14::less_equal<> less_equal;
  cxx14::greater_equal<> greater_equal;

  EXPECT_TRUE(less_than(1, 2.5));
  EXPECT_FALSE(less_than(2.5, 1));
  EXPECT_TRUE(greater_than(2.5, 1));
  EXPECT_FALSE(greater_than(1, 2.5));
  EXPECT_TRUE(equal(1, 1.0));
  EXPECT_FALSE(equal(1, 2));
  EXPECT_TRUE(not_equal(1, 2.0));
  EXPECT_FALSE(not_equal(2, 2.0));
  EXPECT_TRUE(less_equal(1, 1.0));
  EXPECT_FALSE(less_equal(2, 1));
  EXPECT_TRUE(greater_equal(2.0, 2));
  EXPECT_FALSE(greater_equal(1, 2));

  // 空实参选择的类型与显式 <void> 特化同一实体（透明契约）；is_transparent 可用。
  EXPECT_TRUE((cxx14::is_same<cxx14::less<>,
                               cxx14::less<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::greater<>,
                               cxx14::greater<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::equal_to<>,
                               cxx14::equal_to<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::not_equal_to<>,
                               cxx14::not_equal_to<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::less_equal<>,
                               cxx14::less_equal<void> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::greater_equal<>,
                               cxx14::greater_equal<void> >::value));
  EXPECT_TRUE((has_is_transparent<cxx14::less<> >::value != 0));
  EXPECT_TRUE((has_is_transparent<cxx14::greater_equal<> >::value != 0));
}

// ---------------------------------------------------------------------------
// 非透明函数对象（容器支撑头提供，functional 聚合头下可用）：等价性校验
// ---------------------------------------------------------------------------
TEST(FunctionalFunctionObjects, OrdinaryArithmeticAndBitwise)
{
  EXPECT_EQ(5, cxx14::plus<int>()(2, 3));
  EXPECT_EQ(-1, cxx14::minus<int>()(2, 3));
  EXPECT_EQ(6, cxx14::multiplies<int>()(2, 3));
  EXPECT_EQ(3, cxx14::divides<int>()(7, 2));
  EXPECT_EQ(1, cxx14::modulus<int>()(7, 3));
  EXPECT_EQ(-5, cxx14::negate<int>()(5));

  EXPECT_EQ(2u, cxx14::bit_and<unsigned>()(6u, 3u));
  EXPECT_EQ(7u, cxx14::bit_or<unsigned>()(6u, 3u));
  EXPECT_EQ(5u, cxx14::bit_xor<unsigned>()(6u, 3u));

  EXPECT_TRUE(cxx14::equal_to<int>()(3, 3));
  EXPECT_TRUE(cxx14::not_equal_to<int>()(3, 4));
  EXPECT_TRUE(cxx14::greater<int>()(4, 3));
  EXPECT_FALSE(cxx14::greater<int>()(3, 3)); // 等值边界（B-D-06）
  EXPECT_TRUE(cxx14::less<int>()(3, 4));
  EXPECT_TRUE(cxx14::greater_equal<int>()(3, 3));
  EXPECT_TRUE(cxx14::less_equal<int>()(3, 3));
  EXPECT_TRUE(cxx14::logical_and<bool>()(true, true));
  EXPECT_TRUE(cxx14::logical_or<bool>()(false, true));
  EXPECT_TRUE(cxx14::logical_not<bool>()(false));

  // 一元 identity（容器支撑头提供，invoke 族行为）
  EXPECT_EQ(7, cxx14::identity<int>()(7));
}
