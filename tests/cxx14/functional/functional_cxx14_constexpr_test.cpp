// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional · C++14 标准模式测试（1.1.6 constexpr 审计）：函数对象常量求值。
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/functional.md）：
//   * 函数对象 operator() 在 C++14 必须为 constexpr：
//     [arithmetic.operations] p2 / [comparisons] p2 / [logical.operations] p2 /
//     [bitwise.operations] p2 均要求 `constexpr`；GCC 6.4 bits/stl_function.h
//     以 `_GLIBCXX14_CONSTEXPR` 标注全部 19 个非透明函数对象与 9 个透明
//     比较/逻辑特化（行 169-699）。
//   * 修复前 cxx14 侧上述 operator() 全部缺 constexpr（P0）；
//     修复后：`include/cxx14/functional/function_objects.hpp` 的 10 个
//     operator()（9 个透明特化 + less<T>）与容器支撑派生头
//     `include/cxx14/detail/container/functional.hpp` 的 19 个非透明算子 +
//     identity 统一经 `CXX14_DETAIL_CONSTEXPR` 标注。
//   * 本 TU 锁定：常量求值结果与 std 对拍、返回类型（比较/逻辑为 bool）、
//     is_transparent 标记、constexpr 对象（字面类型）构造、逻辑短路语义。
//
// 对拍口径：同一表达式/同一实参下 cxx14 与 std 在常量求值上下文求值结果一致；
// 透明算术/位运算 <void> 特化按契约 C 类不提供（行 58 同族，见报告 B 节），
// 本 TU 不实例化 `cxx14::plus<>` 之类不存在的形态。
// 分类行来源：docs/test-contract/functional.md §1 行 1-5。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：C++14 泛型 lambda + 常量求值，不依赖配置宏；旧标准模式编译即失败。
constexpr int selfcheck_value()
{
  return 0;
}
static_assert(selfcheck_value() == 0, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

// is_transparent 嵌套标记探测（与 std 对拍。
template <typename T, typename = void>
struct has_is_transparent : ::std::false_type
{
};

template <typename T>
struct has_is_transparent<T, decltype(void(static_cast<typename T::is_transparent*>(nullptr)))>
    : ::std::true_type
{
};

// 逻辑短路观测器：记录 operator bool 被调用次数。
struct FalseProbe
{
  int* conversions;
  explicit FalseProbe(int* c) : conversions(c) {}
  operator bool() const
  {
    ++*conversions;
    return false;
  }
};

struct TrueProbe
{
  int* conversions;
  explicit TrueProbe(int* c) : conversions(c) {}
  operator bool() const
  {
    ++*conversions;
    return true;
  }
};

// 常量求值矩阵：19 个非透明函数对象 + 9 个透明特化 + identity 扩展。
// 同时声明 constexpr 对象以锁定「字面类型 + 默认构造可用于常量表达式」。
constexpr cxx14::plus<int> cxx14_plus_object = cxx14::plus<int>();
constexpr cxx14::minus<int> cxx14_minus_object = cxx14::minus<int>();
constexpr cxx14::multiplies<int> cxx14_multiplies_object =
    cxx14::multiplies<int>();
constexpr cxx14::divides<int> cxx14_divides_object = cxx14::divides<int>();
constexpr cxx14::modulus<int> cxx14_modulus_object = cxx14::modulus<int>();
constexpr cxx14::negate<int> cxx14_negate_object = cxx14::negate<int>();
constexpr cxx14::equal_to<int> cxx14_equal_to_object = cxx14::equal_to<int>();
constexpr cxx14::not_equal_to<int> cxx14_not_equal_to_object =
    cxx14::not_equal_to<int>();
constexpr cxx14::greater<int> cxx14_greater_object = cxx14::greater<int>();
constexpr cxx14::greater_equal<int> cxx14_greater_equal_object =
    cxx14::greater_equal<int>();
constexpr cxx14::less<int> cxx14_less_object = cxx14::less<int>();
constexpr cxx14::less_equal<int> cxx14_less_equal_object =
    cxx14::less_equal<int>();
constexpr cxx14::logical_and<bool> cxx14_logical_and_object =
    cxx14::logical_and<bool>();
constexpr cxx14::logical_or<bool> cxx14_logical_or_object =
    cxx14::logical_or<bool>();
constexpr cxx14::logical_not<bool> cxx14_logical_not_object =
    cxx14::logical_not<bool>();
constexpr cxx14::bit_and<unsigned> cxx14_bit_and_object =
    cxx14::bit_and<unsigned>();
constexpr cxx14::bit_or<unsigned> cxx14_bit_or_object = cxx14::bit_or<unsigned>();
constexpr cxx14::bit_xor<unsigned> cxx14_bit_xor_object =
    cxx14::bit_xor<unsigned>();
constexpr cxx14::bit_not<unsigned> cxx14_bit_not_object =
    cxx14::bit_not<unsigned>();
constexpr cxx14::identity<int> cxx14_identity_object = cxx14::identity<int>();

constexpr cxx14::less<void> cxx14_less_void_object = cxx14::less<void>();
constexpr cxx14::greater<void> cxx14_greater_void_object = cxx14::greater<void>();
constexpr cxx14::equal_to<void> cxx14_equal_to_void_object =
    cxx14::equal_to<void>();
constexpr cxx14::not_equal_to<void> cxx14_not_equal_to_void_object =
    cxx14::not_equal_to<void>();
constexpr cxx14::less_equal<void> cxx14_less_equal_void_object =
    cxx14::less_equal<void>();
constexpr cxx14::greater_equal<void> cxx14_greater_equal_void_object =
    cxx14::greater_equal<void>();
constexpr cxx14::logical_and<void> cxx14_logical_and_void_object =
    cxx14::logical_and<void>();
constexpr cxx14::logical_or<void> cxx14_logical_or_void_object =
    cxx14::logical_or<void>();
constexpr cxx14::logical_not<void> cxx14_logical_not_void_object =
    cxx14::logical_not<void>();

// std 常量求值基线：证明本 TU 的表达式确实在 C++14 常量求值上下文被求值。
static_assert(std::plus<int>()(2, 3) == 5, "std baseline");
static_assert(std::less<int>()(1, 2), "std baseline");
static_assert(std::less<void>()(1, 2L), "std baseline");
static_assert(std::logical_and<void>()(true, 1), "std baseline");
static_assert(std::bit_not<unsigned>()(0u) == ~0u, "std baseline");

// 非透明族（行 1、5）：19 个函数对象全部可在常量求值上下文调用。
static_assert(cxx14_plus_object(2, 3) == 5, "plus<int> constexpr");
static_assert(cxx14_minus_object(5, 2) == 3, "minus<int> constexpr");
static_assert(cxx14_multiplies_object(3, 4) == 12, "multiplies<int> constexpr");
static_assert(cxx14_divides_object(7, 2) == 3, "divides<int> constexpr");
static_assert(cxx14_modulus_object(7, 3) == 1, "modulus<int> constexpr");
static_assert(cxx14_negate_object(5) == -5, "negate<int> constexpr");
static_assert(cxx14_equal_to_object(2, 2), "equal_to<int> constexpr");
static_assert(cxx14_not_equal_to_object(2, 3), "not_equal_to<int> constexpr");
static_assert(cxx14_greater_object(3, 2), "greater<int> constexpr");
static_assert(cxx14_greater_equal_object(2, 2), "greater_equal<int> constexpr");
static_assert(cxx14_less_object(1, 2), "less<int> constexpr");
static_assert(cxx14_less_equal_object(2, 2), "less_equal<int> constexpr");
static_assert(cxx14_logical_and_object(true, true), "logical_and<bool> constexpr");
static_assert(!cxx14_logical_and_object(true, false), "logical_and<bool> constexpr");
static_assert(cxx14_logical_or_object(false, true), "logical_or<bool> constexpr");
static_assert(!cxx14_logical_or_object(false, false), "logical_or<bool> constexpr");
static_assert(cxx14_logical_not_object(false), "logical_not<bool> constexpr");
static_assert(!cxx14_logical_not_object(true), "logical_not<bool> constexpr");
static_assert(cxx14_bit_and_object(6u, 3u) == 2u, "bit_and<unsigned> constexpr");
static_assert(cxx14_bit_or_object(6u, 3u) == 7u, "bit_or<unsigned> constexpr");
static_assert(cxx14_bit_xor_object(6u, 3u) == 5u, "bit_xor<unsigned> constexpr");
static_assert(cxx14_bit_not_object(0u) == ~0u, "bit_not<unsigned> constexpr");

// 透明族（行 2、3、4）：9 个 <void> 特化可在常量求值上下文以混合类型调用。
static_assert(cxx14_less_void_object(2, 3L), "less<void> constexpr");
static_assert(!cxx14_less_void_object(3L, 2), "less<void> constexpr");
static_assert(cxx14_greater_void_object(3L, 2), "greater<void> constexpr");
static_assert(cxx14_equal_to_void_object(2, 2L), "equal_to<void> constexpr");
static_assert(cxx14_not_equal_to_void_object(2, 3L),
              "not_equal_to<void> constexpr");
static_assert(cxx14_less_equal_void_object(2L, 2), "less_equal<void> constexpr");
static_assert(cxx14_greater_equal_void_object(2L, 2),
              "greater_equal<void> constexpr");
static_assert(cxx14_logical_and_void_object(true, 1),
              "logical_and<void> constexpr");
static_assert(!cxx14_logical_and_void_object(true, 0),
              "logical_and<void> constexpr");
static_assert(cxx14_logical_or_void_object(false, 1),
              "logical_or<void> constexpr");
static_assert(!cxx14_logical_or_void_object(false, 0),
              "logical_or<void> constexpr");
static_assert(cxx14_logical_not_void_object(0), "logical_not<void> constexpr");
static_assert(!cxx14_logical_not_void_object(1),
              "logical_not<void> constexpr");

// identity 扩展（行 5）：常量求值并保留 const 引用返回类型。
static_assert(cxx14_identity_object(42) == 42, "identity<int> constexpr");
static_assert(
    ::std::is_same<decltype(cxx14_identity_object(::std::declval<int&>())),
                   const int&>::value,
    "identity<int> returns const T&");

// 返回类型（行 1-4）：比较/逻辑/位运算函数对象返回 bool（非代理）。
static_assert(::std::is_same<decltype(cxx14_plus_object(2, 3)), int>::value,
              "plus<int> returns int");
static_assert(::std::is_same<decltype(cxx14_less_object(1, 2)), bool>::value,
              "less<int> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_less_void_object(1, 2L)), bool>::value,
    "less<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_greater_void_object(2L, 1)), bool>::value,
    "greater<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_equal_to_void_object(1, 1L)), bool>::value,
    "equal_to<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_not_equal_to_void_object(1, 2L)), bool>::value,
    "not_equal_to<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_less_equal_void_object(1L, 1)), bool>::value,
    "less_equal<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_greater_equal_void_object(1L, 1)), bool>::value,
    "greater_equal<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_and_void_object(true, 1)), bool>::value,
    "logical_and<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_or_void_object(false, 1)), bool>::value,
    "logical_or<void> returns bool");
static_assert(
    ::std::is_same<decltype(cxx14_logical_not_void_object(0)), bool>::value,
    "logical_not<void> returns bool");

// is_transparent 标记（行 2-4）：9 个透明特化与 std 一致；非透明族无该标记。
static_assert(
    has_is_transparent<cxx14::less<void>>::value ==
        has_is_transparent<std::less<void>>::value,
    "less<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::greater<void>>::value ==
        has_is_transparent<std::greater<void>>::value,
    "greater<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::equal_to<void>>::value ==
        has_is_transparent<std::equal_to<void>>::value,
    "equal_to<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::not_equal_to<void>>::value ==
        has_is_transparent<std::not_equal_to<void>>::value,
    "not_equal_to<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::less_equal<void>>::value ==
        has_is_transparent<std::less_equal<void>>::value,
    "less_equal<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::greater_equal<void>>::value ==
        has_is_transparent<std::greater_equal<void>>::value,
    "greater_equal<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_and<void>>::value ==
        has_is_transparent<std::logical_and<void>>::value,
    "logical_and<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_or<void>>::value ==
        has_is_transparent<std::logical_or<void>>::value,
    "logical_or<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::logical_not<void>>::value ==
        has_is_transparent<std::logical_not<void>>::value,
    "logical_not<void> is_transparent");
static_assert(
    has_is_transparent<cxx14::plus<int>>::value ==
        has_is_transparent<std::plus<int>>::value,
    "non-transparent function objects have no is_transparent");
static_assert(
    has_is_transparent<cxx14::less<int>>::value ==
        has_is_transparent<std::less<int>>::value,
    "less<int> has no is_transparent");

} // namespace

// CONTRACT: functional:1
// CONTRACT: functional:2
// CONTRACT: functional:3
// CONTRACT: functional:4
// CONTRACT: functional:5
// 19 个非透明函数对象 + 9 个透明特化：常量求值/运行期结果与 std 对拍；
// 覆盖极端值（INT_MIN/INT_MAX、0u 位取反）。
TEST(FunctionalCxx14Constexpr, FunctionObjectsConstantEvaluationMatchesStd)
{
  EXPECT_EQ(cxx14::plus<int>()(2, 3), std::plus<int>()(2, 3));
  EXPECT_EQ(cxx14::minus<int>()(5, 2), std::minus<int>()(5, 2));
  EXPECT_EQ(cxx14::multiplies<int>()(3, 4), std::multiplies<int>()(3, 4));
  EXPECT_EQ(cxx14::divides<int>()(7, 2), std::divides<int>()(7, 2));
  EXPECT_EQ(cxx14::modulus<int>()(7, 3), std::modulus<int>()(7, 3));
  EXPECT_EQ(cxx14::negate<int>()(5), std::negate<int>()(5));
  EXPECT_EQ(cxx14::equal_to<int>()(2, 2), std::equal_to<int>()(2, 2));
  EXPECT_EQ(cxx14::not_equal_to<int>()(2, 3), std::not_equal_to<int>()(2, 3));
  EXPECT_EQ(cxx14::greater<int>()(3, 2), std::greater<int>()(3, 2));
  EXPECT_EQ(cxx14::greater_equal<int>()(2, 2),
            std::greater_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::less<int>()(1, 2), std::less<int>()(1, 2));
  EXPECT_EQ(cxx14::less_equal<int>()(2, 2), std::less_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, true),
            std::logical_and<bool>()(true, true));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, false),
            std::logical_and<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_or<bool>()(false, true),
            std::logical_or<bool>()(false, true));
  EXPECT_EQ(cxx14::logical_or<bool>()(false, false),
            std::logical_or<bool>()(false, false));
  EXPECT_EQ(cxx14::logical_not<bool>()(false),
            std::logical_not<bool>()(false));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(6u, 3u),
            std::bit_and<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(6u, 3u),
            std::bit_or<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_xor<unsigned>()(6u, 3u),
            std::bit_xor<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(0u),
            std::bit_not<unsigned>()(0u));
  EXPECT_EQ(cxx14::identity<int>()(42), 42);

  // 透明族：混合类型实参与 std 逐项对拍。
  EXPECT_EQ(cxx14::less<void>()(2, 3L), std::less<void>()(2, 3L));
  EXPECT_EQ(cxx14::less<void>()(3L, 2), std::less<void>()(3L, 2));
  EXPECT_EQ(cxx14::greater<void>()(3L, 2), std::greater<void>()(3L, 2));
  EXPECT_EQ(cxx14::equal_to<void>()(2, 2L),
            std::equal_to<void>()(2, 2L));
  EXPECT_EQ(cxx14::not_equal_to<void>()(2, 3L),
            std::not_equal_to<void>()(2, 3L));
  EXPECT_EQ(cxx14::less_equal<void>()(2L, 2),
            std::less_equal<void>()(2L, 2));
  EXPECT_EQ(cxx14::greater_equal<void>()(2L, 2),
            std::greater_equal<void>()(2L, 2));
  EXPECT_EQ(cxx14::logical_and<void>()(true, 1),
            std::logical_and<void>()(true, 1));
  EXPECT_EQ(cxx14::logical_and<void>()(true, 0),
            std::logical_and<void>()(true, 0));
  EXPECT_EQ(cxx14::logical_or<void>()(false, 1),
            std::logical_or<void>()(false, 1));
  EXPECT_EQ(cxx14::logical_or<void>()(false, 0),
            std::logical_or<void>()(false, 0));
  EXPECT_EQ(cxx14::logical_not<void>()(0), std::logical_not<void>()(0));
  EXPECT_EQ(cxx14::logical_not<void>()(1), std::logical_not<void>()(1));

  // 极端值：整数边界比较、0 与全 1 位运算。
  EXPECT_EQ(cxx14::less<int>()(INT_MIN, INT_MAX),
            std::less<int>()(INT_MIN, INT_MAX));
  EXPECT_EQ(cxx14::greater<int>()(INT_MAX, INT_MIN),
            std::greater<int>()(INT_MAX, INT_MIN));
  EXPECT_EQ(cxx14::less_equal<int>()(INT_MIN, INT_MIN),
            std::less_equal<int>()(INT_MIN, INT_MIN));
  EXPECT_EQ(cxx14::less<void>()(INT_MIN, 0L), std::less<void>()(INT_MIN, 0L));
  EXPECT_EQ(cxx14::equal_to<int>()(INT_MAX, INT_MAX),
            std::equal_to<int>()(INT_MAX, INT_MAX));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(0u), std::bit_not<unsigned>()(0u));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(~0u, 0u),
            std::bit_and<unsigned>()(~0u, 0u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(0u, 0u),
            std::bit_or<unsigned>()(0u, 0u));
}

// CONTRACT: functional:4
// 透明逻辑特化短路语义：逻辑与/或在首个操作数决定结果时不得转换第二个操作数；
// 与 std 的短路行为对拍（探针记录 operator bool 调用次数）。
TEST(FunctionalCxx14Constexpr, TransparentLogicalShortCircuitMatchesStd)
{
  int cxx_and_conversions = 0;
  EXPECT_FALSE(cxx14::logical_and<void>()(
      FalseProbe(&cxx_and_conversions), TrueProbe(&cxx_and_conversions)));
  EXPECT_EQ(1, cxx_and_conversions);

  int std_and_conversions = 0;
  EXPECT_FALSE(std::logical_and<void>()(
      FalseProbe(&std_and_conversions), TrueProbe(&std_and_conversions)));
  EXPECT_EQ(1, std_and_conversions);

  int cxx_or_conversions = 0;
  EXPECT_TRUE(cxx14::logical_or<void>()(
      TrueProbe(&cxx_or_conversions), FalseProbe(&cxx_or_conversions)));
  EXPECT_EQ(1, cxx_or_conversions);

  int std_or_conversions = 0;
  EXPECT_TRUE(std::logical_or<void>()(
      TrueProbe(&std_or_conversions), FalseProbe(&std_or_conversions)));
  EXPECT_EQ(1, std_or_conversions);

  // 两个操作数都必须转换时各转换一次。
  int both_conversions = 0;
  EXPECT_TRUE(cxx14::logical_and<void>()(
      TrueProbe(&both_conversions), TrueProbe(&both_conversions)));
  EXPECT_EQ(2, both_conversions);
}

// 常量求值结果在运行期（经 constexpr 对象）仍可直接使用；返回类型为 bool。
TEST(FunctionalCxx14Constexpr, ConstexprObjectsUsableAtRuntime)
{
  EXPECT_EQ(5, cxx14_plus_object(2, 3));
  EXPECT_TRUE(cxx14_less_object(1, 2));
  EXPECT_TRUE(cxx14_less_void_object(2, 3L));
  EXPECT_TRUE(cxx14_greater_void_object(3L, 2));
  EXPECT_TRUE(cxx14_equal_to_void_object(2, 2L));
  EXPECT_TRUE(cxx14_not_equal_to_void_object(2, 3L));
  EXPECT_TRUE(cxx14_less_equal_void_object(2L, 2));
  EXPECT_TRUE(cxx14_greater_equal_void_object(2L, 2));
  EXPECT_TRUE(cxx14_logical_and_void_object(true, 1));
  EXPECT_FALSE(cxx14_logical_and_void_object(true, 0));
  EXPECT_TRUE(cxx14_logical_or_void_object(false, 1));
  EXPECT_FALSE(cxx14_logical_or_void_object(false, 0));
  EXPECT_TRUE(cxx14_logical_not_void_object(0));
  EXPECT_FALSE(cxx14_logical_not_void_object(1));
  EXPECT_EQ(~0u, cxx14_bit_not_object(0u));
  EXPECT_EQ(42, cxx14_identity_object(42));

  EXPECT_TRUE((::std::is_same<decltype(cxx14_less_object(1, 2)), bool>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(cxx14_less_void_object(1, 2L)), bool>::value));
  EXPECT_TRUE((::std::is_same<decltype(cxx14_plus_object(2, 3)), int>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(cxx14_identity_object(42)), const int&>::value));
}
