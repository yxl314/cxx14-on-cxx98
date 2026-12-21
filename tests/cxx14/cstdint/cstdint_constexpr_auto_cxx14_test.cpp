// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · C++14 标准模式 constexpr / auto / 返回类型测试（1.1.6 属性审计）。
//
// 1.1.6 主题：constexpr / auto / 返回类型。cstdint 的公开面只有 28 个定宽类型
// 别名与 55 个 limits/常量构造宏（无类/函数/成员/模板/运算符），不存在可标注
// constexpr / 尾置返回 / auto 推导的公开声明；本 TU 在 C++14 标准模式下逐项
// 锁定该公开面在属性族下的可观察行为：
//   * 28 个别名均为字面类型（std::is_literal_type 与 std 对拍），可在常量表达
//     式中构造、比较并作为 constexpr 变量/函数参数/返回类型与模板实参；
//   * 45 个 limits 宏（MIN/MAX/UINT*_MAX/INTPTR_*/PTRDIFF_*/SIZE_MAX）是整数
//     常量表达式：值等于对应 cxx14 别名的 numeric_limits 极限；类型为整型、
//     与对应别名同符号且宽度不超过提升型（C11 7.20.2.1 只规定值与整数常量
//     表达式，未规定类型必须等于提升型；GCC6 取提升型，MSVC 8/16 宏用
//     i8/i16 窄字面量扩展，cxx14 原样转发宿主宏），可用于 static_assert、
//     constexpr 变量/函数体与模板非类型实参；
//   * 10 个 *_C 常量构造宏的类型与值（int_leastN_t/uint_leastN_t、intmax_t/
//     uintmax_t 及其提升型；C11 7.20.4）；
//   * auto / decltype(auto) / 尾置返回 / 自动返回类型推导 / 引用与顶层 const
//     在 28 别名与宏表达式上按 C++14 规则推导；
//   * constexpr 函数（C++14 多语句体、循环、分支）以 cxx14 别名与 limits 宏
//     实现饱和/幂次/位掩码逻辑，可在编译期求值且运行期结果一致。
// 分类行来源：docs/API分析/api-surface/target/cstdint.md（本模块为 N/A 面：
// 28 别名 + 55 宏，无 constexpr/auto/返回类型声明对象）；1.1.5 noexcept 面见
// tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp；C++98 侧由
// tests/unit/cxx14/cstdint_* 锁定。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经
// 公开聚合头；无平台/编译器/标准分支。

#include <cxx14/cstdint.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace
{

// limits 宏展开值必须是整数常量表达式且取标准规定值；其类型由宿主 <stdint.h>
// 决定：GCC6/libstdc++ 取提升型，MSVC 的 8/16 位宏用 i8/i16 窄字面量扩展。
// cxx14 原样转发宿主宏，故跨主机锁“整型 + 宽度不超过提升型”（无符号小整型
// 经提升后类型为有符号 int，故不锁符号）；*_C 宏按 C11 7.20.4 仍锁提升型
// （其类型在 GCC/Clang/MSVC 一致）。
template <typename T>
using promoted_type = decltype(+::std::declval<T>());

template <typename T, typename MacroType>
struct limits_macro_type_ok
{
  static constexpr bool value =
      ::std::is_integral<MacroType>::value
      && sizeof(MacroType) <= sizeof(promoted_type<T>);
};

// 别名在常量表达式中的基本可用性：默认值与 1 可 constexpr 构造并比较。
template <typename T>
constexpr bool alias_constexpr_usable()
{
  constexpr T zero = T();
  constexpr T one = T(1);
  return zero == T(0) && one == T(1);
}

} // namespace

// ---------------------------------------------------------------------------
// 28 个类型别名：字面类型 + constexpr 构造/比较（与 std 同型由 1.1.5 的
// cstdint_cxx14_exception_spec_test.cpp 逐项锁定）
// ---------------------------------------------------------------------------
static_assert(
    ::std::is_literal_type<::cxx14::int8_t>::value
        && ::std::is_literal_type<::std::int8_t>::value,
    "cxx14::int8_t 与 std::int8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int16_t>::value
        && ::std::is_literal_type<::std::int16_t>::value,
    "cxx14::int16_t 与 std::int16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int32_t>::value
        && ::std::is_literal_type<::std::int32_t>::value,
    "cxx14::int32_t 与 std::int32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int64_t>::value
        && ::std::is_literal_type<::std::int64_t>::value,
    "cxx14::int64_t 与 std::int64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint8_t>::value
        && ::std::is_literal_type<::std::uint8_t>::value,
    "cxx14::uint8_t 与 std::uint8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint16_t>::value
        && ::std::is_literal_type<::std::uint16_t>::value,
    "cxx14::uint16_t 与 std::uint16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint32_t>::value
        && ::std::is_literal_type<::std::uint32_t>::value,
    "cxx14::uint32_t 与 std::uint32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint64_t>::value
        && ::std::is_literal_type<::std::uint64_t>::value,
    "cxx14::uint64_t 与 std::uint64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_least8_t>::value
        && ::std::is_literal_type<::std::int_least8_t>::value,
    "cxx14::int_least8_t 与 std::int_least8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_least16_t>::value
        && ::std::is_literal_type<::std::int_least16_t>::value,
    "cxx14::int_least16_t 与 std::int_least16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_least32_t>::value
        && ::std::is_literal_type<::std::int_least32_t>::value,
    "cxx14::int_least32_t 与 std::int_least32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_least64_t>::value
        && ::std::is_literal_type<::std::int_least64_t>::value,
    "cxx14::int_least64_t 与 std::int_least64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_least8_t>::value
        && ::std::is_literal_type<::std::uint_least8_t>::value,
    "cxx14::uint_least8_t 与 std::uint_least8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_least16_t>::value
        && ::std::is_literal_type<::std::uint_least16_t>::value,
    "cxx14::uint_least16_t 与 std::uint_least16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_least32_t>::value
        && ::std::is_literal_type<::std::uint_least32_t>::value,
    "cxx14::uint_least32_t 与 std::uint_least32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_least64_t>::value
        && ::std::is_literal_type<::std::uint_least64_t>::value,
    "cxx14::uint_least64_t 与 std::uint_least64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_fast8_t>::value
        && ::std::is_literal_type<::std::int_fast8_t>::value,
    "cxx14::int_fast8_t 与 std::int_fast8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_fast16_t>::value
        && ::std::is_literal_type<::std::int_fast16_t>::value,
    "cxx14::int_fast16_t 与 std::int_fast16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_fast32_t>::value
        && ::std::is_literal_type<::std::int_fast32_t>::value,
    "cxx14::int_fast32_t 与 std::int_fast32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::int_fast64_t>::value
        && ::std::is_literal_type<::std::int_fast64_t>::value,
    "cxx14::int_fast64_t 与 std::int_fast64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_fast8_t>::value
        && ::std::is_literal_type<::std::uint_fast8_t>::value,
    "cxx14::uint_fast8_t 与 std::uint_fast8_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_fast16_t>::value
        && ::std::is_literal_type<::std::uint_fast16_t>::value,
    "cxx14::uint_fast16_t 与 std::uint_fast16_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_fast32_t>::value
        && ::std::is_literal_type<::std::uint_fast32_t>::value,
    "cxx14::uint_fast32_t 与 std::uint_fast32_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uint_fast64_t>::value
        && ::std::is_literal_type<::std::uint_fast64_t>::value,
    "cxx14::uint_fast64_t 与 std::uint_fast64_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::intptr_t>::value
        && ::std::is_literal_type<::std::intptr_t>::value,
    "cxx14::intptr_t 与 std::intptr_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uintptr_t>::value
        && ::std::is_literal_type<::std::uintptr_t>::value,
    "cxx14::uintptr_t 与 std::uintptr_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::intmax_t>::value
        && ::std::is_literal_type<::std::intmax_t>::value,
    "cxx14::intmax_t 与 std::intmax_t 均应为字面类型");
static_assert(
    ::std::is_literal_type<::cxx14::uintmax_t>::value
        && ::std::is_literal_type<::std::uintmax_t>::value,
    "cxx14::uintmax_t 与 std::uintmax_t 均应为字面类型");

static_assert(alias_constexpr_usable<::cxx14::int8_t>(),
              "cxx14::int8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int16_t>(),
              "cxx14::int16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int32_t>(),
              "cxx14::int32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int64_t>(),
              "cxx14::int64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint8_t>(),
              "cxx14::uint8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint16_t>(),
              "cxx14::uint16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint32_t>(),
              "cxx14::uint32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint64_t>(),
              "cxx14::uint64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_least8_t>(),
              "cxx14::int_least8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_least16_t>(),
              "cxx14::int_least16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_least32_t>(),
              "cxx14::int_least32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_least64_t>(),
              "cxx14::int_least64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_least8_t>(),
              "cxx14::uint_least8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_least16_t>(),
              "cxx14::uint_least16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_least32_t>(),
              "cxx14::uint_least32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_least64_t>(),
              "cxx14::uint_least64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_fast8_t>(),
              "cxx14::int_fast8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_fast16_t>(),
              "cxx14::int_fast16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_fast32_t>(),
              "cxx14::int_fast32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::int_fast64_t>(),
              "cxx14::int_fast64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_fast8_t>(),
              "cxx14::uint_fast8_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_fast16_t>(),
              "cxx14::uint_fast16_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_fast32_t>(),
              "cxx14::uint_fast32_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uint_fast64_t>(),
              "cxx14::uint_fast64_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::intptr_t>(),
              "cxx14::intptr_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uintptr_t>(),
              "cxx14::uintptr_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::intmax_t>(),
              "cxx14::intmax_t 应可用于 C++14 常量表达式");
static_assert(alias_constexpr_usable<::cxx14::uintmax_t>(),
              "cxx14::uintmax_t 应可用于 C++14 常量表达式");


// ---------------------------------------------------------------------------
// 45 个 limits 宏：值与整数常量表达式（C11 7.20.2.1）；类型按宿主实现定义校验
// ---------------------------------------------------------------------------
// ---- 精确宽度有符号类型（intN_t） ----
static_assert(INT8_MIN == ::std::numeric_limits<::cxx14::int8_t>::min(),
              "INT8_MIN 应等于 ::cxx14::int8_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int8_t, decltype(INT8_MIN)>::value,
    "INT8_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT8_MAX == ::std::numeric_limits<::cxx14::int8_t>::max(),
              "INT8_MAX 应等于 ::cxx14::int8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int8_t, decltype(INT8_MAX)>::value,
    "INT8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT16_MIN == ::std::numeric_limits<::cxx14::int16_t>::min(),
              "INT16_MIN 应等于 ::cxx14::int16_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int16_t, decltype(INT16_MIN)>::value,
    "INT16_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT16_MAX == ::std::numeric_limits<::cxx14::int16_t>::max(),
              "INT16_MAX 应等于 ::cxx14::int16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int16_t, decltype(INT16_MAX)>::value,
    "INT16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT32_MIN == ::std::numeric_limits<::cxx14::int32_t>::min(),
              "INT32_MIN 应等于 ::cxx14::int32_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int32_t, decltype(INT32_MIN)>::value,
    "INT32_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT32_MAX == ::std::numeric_limits<::cxx14::int32_t>::max(),
              "INT32_MAX 应等于 ::cxx14::int32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int32_t, decltype(INT32_MAX)>::value,
    "INT32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT64_MIN == ::std::numeric_limits<::cxx14::int64_t>::min(),
              "INT64_MIN 应等于 ::cxx14::int64_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int64_t, decltype(INT64_MIN)>::value,
    "INT64_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT64_MAX == ::std::numeric_limits<::cxx14::int64_t>::max(),
              "INT64_MAX 应等于 ::cxx14::int64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int64_t, decltype(INT64_MAX)>::value,
    "INT64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 精确宽度无符号类型（uintN_t） ----
static_assert(UINT8_MAX == ::std::numeric_limits<::cxx14::uint8_t>::max(),
              "UINT8_MAX 应等于 ::cxx14::uint8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint8_t, decltype(UINT8_MAX)>::value,
    "UINT8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT16_MAX == ::std::numeric_limits<::cxx14::uint16_t>::max(),
              "UINT16_MAX 应等于 ::cxx14::uint16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint16_t, decltype(UINT16_MAX)>::value,
    "UINT16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT32_MAX == ::std::numeric_limits<::cxx14::uint32_t>::max(),
              "UINT32_MAX 应等于 ::cxx14::uint32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint32_t, decltype(UINT32_MAX)>::value,
    "UINT32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT64_MAX == ::std::numeric_limits<::cxx14::uint64_t>::max(),
              "UINT64_MAX 应等于 ::cxx14::uint64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint64_t, decltype(UINT64_MAX)>::value,
    "UINT64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 最小宽度有符号类型（int_leastN_t） ----
static_assert(INT_LEAST8_MIN == ::std::numeric_limits<::cxx14::int_least8_t>::min(),
              "INT_LEAST8_MIN 应等于 ::cxx14::int_least8_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least8_t, decltype(INT_LEAST8_MIN)>::value,
    "INT_LEAST8_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST8_MAX == ::std::numeric_limits<::cxx14::int_least8_t>::max(),
              "INT_LEAST8_MAX 应等于 ::cxx14::int_least8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least8_t, decltype(INT_LEAST8_MAX)>::value,
    "INT_LEAST8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST16_MIN == ::std::numeric_limits<::cxx14::int_least16_t>::min(),
              "INT_LEAST16_MIN 应等于 ::cxx14::int_least16_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least16_t, decltype(INT_LEAST16_MIN)>::value,
    "INT_LEAST16_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST16_MAX == ::std::numeric_limits<::cxx14::int_least16_t>::max(),
              "INT_LEAST16_MAX 应等于 ::cxx14::int_least16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least16_t, decltype(INT_LEAST16_MAX)>::value,
    "INT_LEAST16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST32_MIN == ::std::numeric_limits<::cxx14::int_least32_t>::min(),
              "INT_LEAST32_MIN 应等于 ::cxx14::int_least32_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least32_t, decltype(INT_LEAST32_MIN)>::value,
    "INT_LEAST32_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST32_MAX == ::std::numeric_limits<::cxx14::int_least32_t>::max(),
              "INT_LEAST32_MAX 应等于 ::cxx14::int_least32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least32_t, decltype(INT_LEAST32_MAX)>::value,
    "INT_LEAST32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST64_MIN == ::std::numeric_limits<::cxx14::int_least64_t>::min(),
              "INT_LEAST64_MIN 应等于 ::cxx14::int_least64_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least64_t, decltype(INT_LEAST64_MIN)>::value,
    "INT_LEAST64_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_LEAST64_MAX == ::std::numeric_limits<::cxx14::int_least64_t>::max(),
              "INT_LEAST64_MAX 应等于 ::cxx14::int_least64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_least64_t, decltype(INT_LEAST64_MAX)>::value,
    "INT_LEAST64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 最小宽度无符号类型（uint_leastN_t） ----
static_assert(UINT_LEAST8_MAX == ::std::numeric_limits<::cxx14::uint_least8_t>::max(),
              "UINT_LEAST8_MAX 应等于 ::cxx14::uint_least8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_least8_t, decltype(UINT_LEAST8_MAX)>::value,
    "UINT_LEAST8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_LEAST16_MAX == ::std::numeric_limits<::cxx14::uint_least16_t>::max(),
              "UINT_LEAST16_MAX 应等于 ::cxx14::uint_least16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_least16_t, decltype(UINT_LEAST16_MAX)>::value,
    "UINT_LEAST16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_LEAST32_MAX == ::std::numeric_limits<::cxx14::uint_least32_t>::max(),
              "UINT_LEAST32_MAX 应等于 ::cxx14::uint_least32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_least32_t, decltype(UINT_LEAST32_MAX)>::value,
    "UINT_LEAST32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_LEAST64_MAX == ::std::numeric_limits<::cxx14::uint_least64_t>::max(),
              "UINT_LEAST64_MAX 应等于 ::cxx14::uint_least64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_least64_t, decltype(UINT_LEAST64_MAX)>::value,
    "UINT_LEAST64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 最快宽度有符号类型（int_fastN_t） ----
static_assert(INT_FAST8_MIN == ::std::numeric_limits<::cxx14::int_fast8_t>::min(),
              "INT_FAST8_MIN 应等于 ::cxx14::int_fast8_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast8_t, decltype(INT_FAST8_MIN)>::value,
    "INT_FAST8_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST8_MAX == ::std::numeric_limits<::cxx14::int_fast8_t>::max(),
              "INT_FAST8_MAX 应等于 ::cxx14::int_fast8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast8_t, decltype(INT_FAST8_MAX)>::value,
    "INT_FAST8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST16_MIN == ::std::numeric_limits<::cxx14::int_fast16_t>::min(),
              "INT_FAST16_MIN 应等于 ::cxx14::int_fast16_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast16_t, decltype(INT_FAST16_MIN)>::value,
    "INT_FAST16_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST16_MAX == ::std::numeric_limits<::cxx14::int_fast16_t>::max(),
              "INT_FAST16_MAX 应等于 ::cxx14::int_fast16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast16_t, decltype(INT_FAST16_MAX)>::value,
    "INT_FAST16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST32_MIN == ::std::numeric_limits<::cxx14::int_fast32_t>::min(),
              "INT_FAST32_MIN 应等于 ::cxx14::int_fast32_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast32_t, decltype(INT_FAST32_MIN)>::value,
    "INT_FAST32_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST32_MAX == ::std::numeric_limits<::cxx14::int_fast32_t>::max(),
              "INT_FAST32_MAX 应等于 ::cxx14::int_fast32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast32_t, decltype(INT_FAST32_MAX)>::value,
    "INT_FAST32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST64_MIN == ::std::numeric_limits<::cxx14::int_fast64_t>::min(),
              "INT_FAST64_MIN 应等于 ::cxx14::int_fast64_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast64_t, decltype(INT_FAST64_MIN)>::value,
    "INT_FAST64_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INT_FAST64_MAX == ::std::numeric_limits<::cxx14::int_fast64_t>::max(),
              "INT_FAST64_MAX 应等于 ::cxx14::int_fast64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::int_fast64_t, decltype(INT_FAST64_MAX)>::value,
    "INT_FAST64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 最快宽度无符号类型（uint_fastN_t） ----
static_assert(UINT_FAST8_MAX == ::std::numeric_limits<::cxx14::uint_fast8_t>::max(),
              "UINT_FAST8_MAX 应等于 ::cxx14::uint_fast8_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_fast8_t, decltype(UINT_FAST8_MAX)>::value,
    "UINT_FAST8_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_FAST16_MAX == ::std::numeric_limits<::cxx14::uint_fast16_t>::max(),
              "UINT_FAST16_MAX 应等于 ::cxx14::uint_fast16_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_fast16_t, decltype(UINT_FAST16_MAX)>::value,
    "UINT_FAST16_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_FAST32_MAX == ::std::numeric_limits<::cxx14::uint_fast32_t>::max(),
              "UINT_FAST32_MAX 应等于 ::cxx14::uint_fast32_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_fast32_t, decltype(UINT_FAST32_MAX)>::value,
    "UINT_FAST32_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINT_FAST64_MAX == ::std::numeric_limits<::cxx14::uint_fast64_t>::max(),
              "UINT_FAST64_MAX 应等于 ::cxx14::uint_fast64_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uint_fast64_t, decltype(UINT_FAST64_MAX)>::value,
    "UINT_FAST64_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 指针/尺寸极限（intptr_t/uintptr_t/ptrdiff_t/size_t） ----
static_assert(INTPTR_MIN == ::std::numeric_limits<::cxx14::intptr_t>::min(),
              "INTPTR_MIN 应等于 ::cxx14::intptr_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::intptr_t, decltype(INTPTR_MIN)>::value,
    "INTPTR_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INTPTR_MAX == ::std::numeric_limits<::cxx14::intptr_t>::max(),
              "INTPTR_MAX 应等于 ::cxx14::intptr_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::intptr_t, decltype(INTPTR_MAX)>::value,
    "INTPTR_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINTPTR_MAX == ::std::numeric_limits<::cxx14::uintptr_t>::max(),
              "UINTPTR_MAX 应等于 ::cxx14::uintptr_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uintptr_t, decltype(UINTPTR_MAX)>::value,
    "UINTPTR_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(PTRDIFF_MIN == ::std::numeric_limits<::std::ptrdiff_t>::min(),
              "PTRDIFF_MIN 应等于 ::std::ptrdiff_t 的最小值");
static_assert(
    limits_macro_type_ok<::std::ptrdiff_t, decltype(PTRDIFF_MIN)>::value,
    "PTRDIFF_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(PTRDIFF_MAX == ::std::numeric_limits<::std::ptrdiff_t>::max(),
              "PTRDIFF_MAX 应等于 ::std::ptrdiff_t 的最大值");
static_assert(
    limits_macro_type_ok<::std::ptrdiff_t, decltype(PTRDIFF_MAX)>::value,
    "PTRDIFF_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(SIZE_MAX == ::std::numeric_limits<::std::size_t>::max(),
              "SIZE_MAX 应等于 ::std::size_t 的最大值");
static_assert(
    limits_macro_type_ok<::std::size_t, decltype(SIZE_MAX)>::value,
    "SIZE_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---- 最大宽度类型（intmax_t/uintmax_t） ----
static_assert(INTMAX_MIN == ::std::numeric_limits<::cxx14::intmax_t>::min(),
              "INTMAX_MIN 应等于 ::cxx14::intmax_t 的最小值");
static_assert(
    limits_macro_type_ok<::cxx14::intmax_t, decltype(INTMAX_MIN)>::value,
    "INTMAX_MIN 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(INTMAX_MAX == ::std::numeric_limits<::cxx14::intmax_t>::max(),
              "INTMAX_MAX 应等于 ::cxx14::intmax_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::intmax_t, decltype(INTMAX_MAX)>::value,
    "INTMAX_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");
static_assert(UINTMAX_MAX == ::std::numeric_limits<::cxx14::uintmax_t>::max(),
              "UINTMAX_MAX 应等于 ::cxx14::uintmax_t 的最大值");
static_assert(
    limits_macro_type_ok<::cxx14::uintmax_t, decltype(UINTMAX_MAX)>::value,
    "UINTMAX_MAX 应为整型且宽度不超过提升型（宿主宏类型实现定义）");

// ---------------------------------------------------------------------------
// 10 个 *_C 常量构造宏：值、类型（C11 7.20.4）与边界/负值常量
// ---------------------------------------------------------------------------
static_assert(INT8_C(1) == static_cast<::cxx14::int_least8_t>(1),
              "INT8_C(1) 应等于 ::cxx14::int_least8_t 类型的 1");
static_assert(
    ::std::is_same<decltype(INT8_C(1)), promoted_type<::cxx14::int_least8_t> >::value,
    "INT8_C(1) 的类型应与 ::cxx14::int_least8_t 的提升型一致");
static_assert(INT16_C(1) == static_cast<::cxx14::int_least16_t>(1),
              "INT16_C(1) 应等于 ::cxx14::int_least16_t 类型的 1");
static_assert(
    ::std::is_same<decltype(INT16_C(1)), promoted_type<::cxx14::int_least16_t> >::value,
    "INT16_C(1) 的类型应与 ::cxx14::int_least16_t 的提升型一致");
static_assert(INT32_C(1) == static_cast<::cxx14::int_least32_t>(1),
              "INT32_C(1) 应等于 ::cxx14::int_least32_t 类型的 1");
static_assert(
    ::std::is_same<decltype(INT32_C(1)), promoted_type<::cxx14::int_least32_t> >::value,
    "INT32_C(1) 的类型应与 ::cxx14::int_least32_t 的提升型一致");
static_assert(INT64_C(1) == static_cast<::cxx14::int_least64_t>(1),
              "INT64_C(1) 应等于 ::cxx14::int_least64_t 类型的 1");
static_assert(
    ::std::is_same<decltype(INT64_C(1)), promoted_type<::cxx14::int_least64_t> >::value,
    "INT64_C(1) 的类型应与 ::cxx14::int_least64_t 的提升型一致");
static_assert(UINT8_C(1) == static_cast<::cxx14::uint_least8_t>(1),
              "UINT8_C(1) 应等于 ::cxx14::uint_least8_t 类型的 1");
static_assert(
    ::std::is_same<decltype(UINT8_C(1)), promoted_type<::cxx14::uint_least8_t> >::value,
    "UINT8_C(1) 的类型应与 ::cxx14::uint_least8_t 的提升型一致");
static_assert(UINT16_C(1) == static_cast<::cxx14::uint_least16_t>(1),
              "UINT16_C(1) 应等于 ::cxx14::uint_least16_t 类型的 1");
static_assert(
    ::std::is_same<decltype(UINT16_C(1)), promoted_type<::cxx14::uint_least16_t> >::value,
    "UINT16_C(1) 的类型应与 ::cxx14::uint_least16_t 的提升型一致");
static_assert(UINT32_C(1) == static_cast<::cxx14::uint_least32_t>(1),
              "UINT32_C(1) 应等于 ::cxx14::uint_least32_t 类型的 1");
static_assert(
    ::std::is_same<decltype(UINT32_C(1)), promoted_type<::cxx14::uint_least32_t> >::value,
    "UINT32_C(1) 的类型应与 ::cxx14::uint_least32_t 的提升型一致");
static_assert(UINT64_C(1) == static_cast<::cxx14::uint_least64_t>(1),
              "UINT64_C(1) 应等于 ::cxx14::uint_least64_t 类型的 1");
static_assert(
    ::std::is_same<decltype(UINT64_C(1)), promoted_type<::cxx14::uint_least64_t> >::value,
    "UINT64_C(1) 的类型应与 ::cxx14::uint_least64_t 的提升型一致");
static_assert(INTMAX_C(1) == static_cast<::cxx14::intmax_t>(1),
              "INTMAX_C(1) 应等于 ::cxx14::intmax_t 类型的 1");
static_assert(
    ::std::is_same<decltype(INTMAX_C(1)), promoted_type<::cxx14::intmax_t> >::value,
    "INTMAX_C(1) 的类型应与 ::cxx14::intmax_t 的提升型一致");
static_assert(UINTMAX_C(1) == static_cast<::cxx14::uintmax_t>(1),
              "UINTMAX_C(1) 应等于 ::cxx14::uintmax_t 类型的 1");
static_assert(
    ::std::is_same<decltype(UINTMAX_C(1)), promoted_type<::cxx14::uintmax_t> >::value,
    "UINTMAX_C(1) 的类型应与 ::cxx14::uintmax_t 的提升型一致");

static_assert(INT64_C(9223372036854775807)
                  == ::std::numeric_limits<::cxx14::int_least64_t>::max(),
              "INT64_C(INT64_MAX) 应等于 int_least64_t 最大值");
static_assert(UINT64_C(18446744073709551615)
                  == ::std::numeric_limits<::cxx14::uint_least64_t>::max(),
              "UINT64_C(UINT64_MAX) 应等于 uint_least64_t 最大值");
static_assert(INTMAX_C(9223372036854775807)
                  == ::std::numeric_limits<::cxx14::intmax_t>::max(),
              "INTMAX_C(INTMAX_MAX) 应等于 intmax_t 最大值");
static_assert(UINTMAX_C(18446744073709551615)
                  == ::std::numeric_limits<::cxx14::uintmax_t>::max(),
              "UINTMAX_C(UINTMAX_MAX) 应等于 uintmax_t 最大值");
static_assert(INT64_C(-1) == static_cast<::cxx14::int_least64_t>(-1),
              "INT64_C(-1) 应为 int_least64_t 的 -1");
static_assert(INTMAX_C(-1) == static_cast<::cxx14::intmax_t>(-1),
              "INTMAX_C(-1) 应为 intmax_t 的 -1");

// ---------------------------------------------------------------------------
// 宏常量作为模板非类型实参（C++14 转换常量表达式）
// ---------------------------------------------------------------------------
template <::cxx14::int8_t V>
struct Int8Constant
{
  static constexpr ::cxx14::int8_t value = V;
};

template <::cxx14::uint8_t V>
struct UInt8Constant
{
  static constexpr ::cxx14::uint8_t value = V;
};

template <::cxx14::int32_t V>
struct Int32Constant
{
  static constexpr ::cxx14::int32_t value = V;
};

template <::cxx14::uint32_t V>
struct UInt32Constant
{
  static constexpr ::cxx14::uint32_t value = V;
};

template <::cxx14::int64_t V>
struct Int64Constant
{
  static constexpr ::cxx14::int64_t value = V;
};

template <::cxx14::uint64_t V>
struct UInt64Constant
{
  static constexpr ::cxx14::uint64_t value = V;
};

template <::cxx14::intmax_t V>
struct IntMaxConstant
{
  static constexpr ::cxx14::intmax_t value = V;
};

template <::cxx14::uintmax_t V>
struct UIntMaxConstant
{
  static constexpr ::cxx14::uintmax_t value = V;
};

static_assert(Int8Constant<INT8_MIN>::value == INT8_MIN,
              "INT8_MIN 应可作 int8_t 模板非类型实参");
static_assert(Int8Constant<INT8_MAX>::value == INT8_MAX,
              "INT8_MAX 应可作 int8_t 模板非类型实参");
static_assert(Int8Constant<INT8_C(1)>::value == INT8_C(1),
              "INT8_C(1) 应可作 int8_t 模板非类型实参");
static_assert(UInt8Constant<UINT8_MAX>::value == UINT8_MAX,
              "UINT8_MAX 应可作 uint8_t 模板非类型实参");
static_assert(UInt8Constant<UINT8_C(255)>::value == UINT8_C(255),
              "UINT8_C(255) 应可作 uint8_t 模板非类型实参");
static_assert(Int32Constant<INT32_MIN>::value == INT32_MIN,
              "INT32_MIN 应可作 int32_t 模板非类型实参");
static_assert(Int32Constant<INT32_MAX>::value == INT32_MAX,
              "INT32_MAX 应可作 int32_t 模板非类型实参");
static_assert(Int32Constant<INT32_C(1)>::value == INT32_C(1),
              "INT32_C(1) 应可作 int32_t 模板非类型实参");
static_assert(UInt32Constant<UINT32_MAX>::value == UINT32_MAX,
              "UINT32_MAX 应可作 uint32_t 模板非类型实参");
static_assert(UInt32Constant<UINT32_C(1)>::value == UINT32_C(1),
              "UINT32_C(1) 应可作 uint32_t 模板非类型实参");
static_assert(Int64Constant<INT64_MIN>::value == INT64_MIN,
              "INT64_MIN 应可作 int64_t 模板非类型实参");
static_assert(Int64Constant<INT64_MAX>::value == INT64_MAX,
              "INT64_MAX 应可作 int64_t 模板非类型实参");
static_assert(Int64Constant<INT64_C(1)>::value == INT64_C(1),
              "INT64_C(1) 应可作 int64_t 模板非类型实参");
static_assert(UInt64Constant<UINT64_MAX>::value == UINT64_MAX,
              "UINT64_MAX 应可作 uint64_t 模板非类型实参");
static_assert(UInt64Constant<UINT64_C(1)>::value == UINT64_C(1),
              "UINT64_C(1) 应可作 uint64_t 模板非类型实参");
static_assert(IntMaxConstant<INTMAX_MIN>::value == INTMAX_MIN,
              "INTMAX_MIN 应可作 intmax_t 模板非类型实参");
static_assert(IntMaxConstant<INTMAX_MAX>::value == INTMAX_MAX,
              "INTMAX_MAX 应可作 intmax_t 模板非类型实参");
static_assert(IntMaxConstant<INTMAX_C(1)>::value == INTMAX_C(1),
              "INTMAX_C(1) 应可作 intmax_t 模板非类型实参");
static_assert(UIntMaxConstant<UINTMAX_MAX>::value == UINTMAX_MAX,
              "UINTMAX_MAX 应可作 uintmax_t 模板非类型实参");
static_assert(UIntMaxConstant<UINTMAX_C(1)>::value == UINTMAX_C(1),
              "UINTMAX_C(1) 应可作 uintmax_t 模板非类型实参");

// ---------------------------------------------------------------------------
// constexpr 函数（多语句体 / 分支 / 循环）、auto / decltype(auto) / 尾置返回
// ---------------------------------------------------------------------------
constexpr ::cxx14::int16_t saturate_i16(::cxx14::int32_t value)
{
  return value > INT16_MAX
             ? static_cast<::cxx14::int16_t>(INT16_MAX)
             : (value < INT16_MIN
                    ? static_cast<::cxx14::int16_t>(INT16_MIN)
                    : static_cast<::cxx14::int16_t>(value));
}

constexpr ::cxx14::uint16_t saturate_u16(::cxx14::uint32_t value)
{
  return value > static_cast<::cxx14::uint32_t>(UINT16_MAX)
             ? static_cast<::cxx14::uint16_t>(UINT16_MAX)
             : static_cast<::cxx14::uint16_t>(value);
}

constexpr ::cxx14::int32_t add_i32(::cxx14::int32_t lhs, ::cxx14::int32_t rhs)
{
  return lhs + rhs;
}

// C++14 自动返回类型推导（非尾置返回）。
auto add_i32_auto(::cxx14::int32_t lhs, ::cxx14::int32_t rhs)
{
  return lhs + rhs;
}

// C++14 尾置返回类型 + constexpr 循环体：大于等于 value 的最小 2 的幂。
constexpr auto next_pow2_u16(::cxx14::uint16_t value) -> ::cxx14::uint16_t
{
  ::cxx14::uint32_t result = static_cast<::cxx14::uint32_t>(1);
  while (result < static_cast<::cxx14::uint32_t>(value))
  {
    result <<= 1;
  }
  return static_cast<::cxx14::uint16_t>(result);
}

// 尾置返回类型 + limits 宏掩码：取 uint32_t 的低 8 位。
constexpr auto low_byte_u32(::cxx14::uint32_t value) -> ::cxx14::uint8_t
{
  return static_cast<::cxx14::uint8_t>(
      value & static_cast<::cxx14::uint32_t>(UINT8_MAX));
}

// 尾置返回类型 + 多语句体：无符号绝对差。
constexpr auto difference_u64(::cxx14::uint64_t lhs, ::cxx14::uint64_t rhs)
    -> ::cxx14::uint64_t
{
  return lhs >= rhs ? lhs - rhs : rhs - lhs;
}

// decltype(auto) 返回：参数本身（值返回时推导为 uint8_t）。
constexpr decltype(auto) make_u8(::cxx14::uint8_t value)
{
  return value;
}

constexpr ::cxx14::int32_t kSeedI32 = INT32_C(7);

// decltype(auto) 返回：括号表达式推导为左值引用。
template <typename T>
constexpr decltype(auto) as_lvalue(T &value)
{
  return (value);
}

template <typename T>
constexpr decltype(auto) as_cref(const T &value)
{
  return (value);
}

// decltype(auto) 返回：非括号 id 表达式推导为按值返回类型。
template <typename T>
constexpr decltype(auto) decay_copy(T value)
{
  return value;
}

// 编译期求值（C++14 常量表达式 / 多语句 constexpr 函数）
static_assert(saturate_i16(100000) == INT16_MAX,
              "saturate_i16 编译期应饱和到 INT16_MAX");
static_assert(saturate_i16(-100000) == INT16_MIN,
              "saturate_i16 编译期应饱和到 INT16_MIN");
static_assert(saturate_i16(12345) == 12345,
              "saturate_i16 编译期应保留范围内值");
static_assert(saturate_i16(INT16_MAX) == INT16_MAX,
              "saturate_i16 编译期应保留 INT16_MAX");
static_assert(saturate_i16(INT16_MIN) == INT16_MIN,
              "saturate_i16 编译期应保留 INT16_MIN");
static_assert(saturate_u16(90000u) == UINT16_MAX,
              "saturate_u16 编译期应饱和到 UINT16_MAX");
static_assert(saturate_u16(12345u) == 12345,
              "saturate_u16 编译期应保留范围内值");
static_assert(saturate_u16(0u) == 0,
              "saturate_u16 编译期应保留 0");
static_assert(saturate_u16(static_cast<::cxx14::uint32_t>(UINT16_MAX))
                  == UINT16_MAX,
              "saturate_u16 编译期应保留 UINT16_MAX");
static_assert(add_i32(INT32_C(1), INT32_C(2)) == 3,
              "add_i32 编译期结果应为 3");
static_assert(add_i32(INT32_MIN, INT32_C(0)) == INT32_MIN,
              "add_i32 编译期应保留 INT32_MIN");
static_assert(add_i32(INT32_MAX, INT32_C(0)) == INT32_MAX,
              "add_i32 编译期应保留 INT32_MAX");
static_assert(next_pow2_u16(UINT16_C(1)) == 1,
              "next_pow2_u16(1) 编译期应为 1");
static_assert(next_pow2_u16(UINT16_C(300)) == 512,
              "next_pow2_u16(300) 编译期应为 512");
static_assert(next_pow2_u16(UINT16_C(1000)) == 1024,
              "next_pow2_u16(1000) 编译期应为 1024");
static_assert(next_pow2_u16(UINT16_C(32768)) == 32768,
              "next_pow2_u16(32768) 编译期应为 32768");
static_assert(low_byte_u32(UINT32_C(0x1234)) == UINT8_C(0x34),
              "low_byte_u32 编译期应取低 8 位 0x34");
static_assert(low_byte_u32(UINT32_C(0x1200)) == 0,
              "low_byte_u32 编译期低 8 位应为 0");
static_assert(difference_u64(UINT64_C(10), UINT64_C(3)) == UINT64_C(7),
              "difference_u64 编译期应返回 7");
static_assert(difference_u64(UINT64_C(3), UINT64_C(10)) == UINT64_C(7),
              "difference_u64 编译期应返回无符号差 7");
static_assert(difference_u64(UINT64_MAX, UINT64_C(0)) == UINT64_MAX,
              "difference_u64 编译期应保留 UINT64_MAX");
static_assert(make_u8(UINT8_C(7)) == 7,
              "make_u8 编译期应返回 7");
static_assert(decay_copy(kSeedI32) == kSeedI32,
              "decay_copy 编译期应按值返回 kSeedI32");
static_assert(as_lvalue(kSeedI32) == kSeedI32,
              "as_lvalue 编译期应返回 kSeedI32 的 const 左值引用");
static_assert(as_cref(kSeedI32) == kSeedI32,
              "as_cref 编译期应返回 kSeedI32 的 const 左值引用");

// 返回类型（decltype 对拍）
static_assert(::std::is_same<decltype(saturate_i16(0)),
                             ::cxx14::int16_t>::value,
              "saturate_i16 返回类型应为 int16_t");
static_assert(::std::is_same<decltype(saturate_u16(0u)),
                             ::cxx14::uint16_t>::value,
              "saturate_u16 返回类型应为 uint16_t");
static_assert(::std::is_same<decltype(add_i32(0, 0)),
                             ::cxx14::int32_t>::value,
              "add_i32 返回类型应为 int32_t");
static_assert(::std::is_same<decltype(add_i32_auto(0, 0)),
                             ::cxx14::int32_t>::value,
              "add_i32_auto 推导返回类型应为 int32_t");
static_assert(::std::is_same<decltype(next_pow2_u16(0)),
                             ::cxx14::uint16_t>::value,
              "next_pow2_u16 尾置返回类型应为 uint16_t");
static_assert(::std::is_same<decltype(low_byte_u32(0u)),
                             ::cxx14::uint8_t>::value,
              "low_byte_u32 尾置返回类型应为 uint8_t");
static_assert(::std::is_same<decltype(difference_u64(0, 0)),
                             ::cxx14::uint64_t>::value,
              "difference_u64 尾置返回类型应为 uint64_t");
static_assert(::std::is_same<decltype(make_u8(0)),
                             ::cxx14::uint8_t>::value,
              "make_u8 的 decltype(auto) 返回类型应为 uint8_t");
static_assert(::std::is_same<decltype(as_lvalue(kSeedI32)),
                             const ::cxx14::int32_t &>::value,
              "as_lvalue 对 const 左值应返回 const int32_t&");
static_assert(::std::is_same<decltype(as_cref(kSeedI32)),
                             const ::cxx14::int32_t &>::value,
              "as_cref 对 const 左值应返回 const int32_t&");
static_assert(::std::is_same<decltype(as_cref(INT64_MAX)),
                             const decltype(INT64_MAX) &>::value,
              "as_cref 对 INT64_MAX 右值应返回 const int64_t&");
static_assert(::std::is_same<decltype(decay_copy(kSeedI32)),
                             ::cxx14::int32_t>::value,
              "decay_copy 的 decltype(auto) 返回类型应为 int32_t");

// 命名空间作用域 auto / decltype(auto) 变量与类型推导
constexpr auto kAutoMax64 = INT64_MAX;
static_assert(::std::is_same<decltype(kAutoMax64),
                             const decltype(INT64_MAX)>::value,
              "constexpr auto 从 INT64_MAX 推导的类型应为 const int64_t");
static_assert(kAutoMax64 == INT64_MAX,
              "kAutoMax64 应等于 INT64_MAX");

const auto kAutoFromInt8C = INT8_C(1);
static_assert(::std::is_same<decltype(kAutoFromInt8C),
                             const decltype(INT8_C(1))>::value,
              "const auto 从 INT8_C(1) 推导的类型应为 const int");
static_assert(kAutoFromInt8C == INT8_C(1),
              "kAutoFromInt8C 应等于 INT8_C(1)");

const auto kAutoFromAlias = static_cast<::cxx14::int64_t>(INT64_MAX);
static_assert(::std::is_same<decltype(kAutoFromAlias),
                             const ::cxx14::int64_t>::value,
              "const auto 从 int64_t 表达式推导的类型应为 const int64_t");
static_assert(kAutoFromAlias == INT64_MAX,
              "kAutoFromAlias 应等于 INT64_MAX");

constexpr auto &kAutoRef = kSeedI32;
static_assert(::std::is_same<decltype(kAutoRef),
                             const ::cxx14::int32_t &>::value,
              "constexpr auto& 应推导为 const int32_t&");
static_assert(&kAutoRef == &kSeedI32,
              "kAutoRef 应引用 kSeedI32");

// ---------------------------------------------------------------------------
// TEST：0 个公开声明带 constexpr/auto/返回类型（N/A 面）→ 以别名/宏/调用面锁定
// ---------------------------------------------------------------------------
TEST(CstdintConstexprAuto, AliasesAreLiteralTypesAndConstexprUsable)
{
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_least8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_least16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_least32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_least64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_least8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_least16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_least32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_least64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_fast8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_fast16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_fast32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::int_fast64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_fast8_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_fast16_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_fast32_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uint_fast64_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::intptr_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uintptr_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::intmax_t>::value));
  EXPECT_TRUE((::std::is_literal_type<::cxx14::uintmax_t>::value));

  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::intptr_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uintptr_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::intmax_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uintmax_t>()));
}

TEST(CstdintConstexprAuto, SignedLimitsMacrosAsConstexprVariables)
{
  constexpr ::cxx14::int8_t kInt8Min = static_cast<::cxx14::int8_t>(INT8_MIN);
  constexpr ::cxx14::int8_t kInt8Max = static_cast<::cxx14::int8_t>(INT8_MAX);
  constexpr ::cxx14::int16_t kInt16Min = static_cast<::cxx14::int16_t>(INT16_MIN);
  constexpr ::cxx14::int16_t kInt16Max = static_cast<::cxx14::int16_t>(INT16_MAX);
  constexpr ::cxx14::int32_t kInt32Min = static_cast<::cxx14::int32_t>(INT32_MIN);
  constexpr ::cxx14::int32_t kInt32Max = static_cast<::cxx14::int32_t>(INT32_MAX);
  constexpr ::cxx14::int64_t kInt64Min = static_cast<::cxx14::int64_t>(INT64_MIN);
  constexpr ::cxx14::int64_t kInt64Max = static_cast<::cxx14::int64_t>(INT64_MAX);
  constexpr ::cxx14::int_least8_t kIntLeast8Min = static_cast<::cxx14::int_least8_t>(INT_LEAST8_MIN);
  constexpr ::cxx14::int_least8_t kIntLeast8Max = static_cast<::cxx14::int_least8_t>(INT_LEAST8_MAX);
  constexpr ::cxx14::int_least16_t kIntLeast16Min = static_cast<::cxx14::int_least16_t>(INT_LEAST16_MIN);
  constexpr ::cxx14::int_least16_t kIntLeast16Max = static_cast<::cxx14::int_least16_t>(INT_LEAST16_MAX);
  constexpr ::cxx14::int_least32_t kIntLeast32Min = static_cast<::cxx14::int_least32_t>(INT_LEAST32_MIN);
  constexpr ::cxx14::int_least32_t kIntLeast32Max = static_cast<::cxx14::int_least32_t>(INT_LEAST32_MAX);
  constexpr ::cxx14::int_least64_t kIntLeast64Min = static_cast<::cxx14::int_least64_t>(INT_LEAST64_MIN);
  constexpr ::cxx14::int_least64_t kIntLeast64Max = static_cast<::cxx14::int_least64_t>(INT_LEAST64_MAX);
  constexpr ::cxx14::int_fast8_t kIntFast8Min = static_cast<::cxx14::int_fast8_t>(INT_FAST8_MIN);
  constexpr ::cxx14::int_fast8_t kIntFast8Max = static_cast<::cxx14::int_fast8_t>(INT_FAST8_MAX);
  constexpr ::cxx14::int_fast16_t kIntFast16Min = static_cast<::cxx14::int_fast16_t>(INT_FAST16_MIN);
  constexpr ::cxx14::int_fast16_t kIntFast16Max = static_cast<::cxx14::int_fast16_t>(INT_FAST16_MAX);
  constexpr ::cxx14::int_fast32_t kIntFast32Min = static_cast<::cxx14::int_fast32_t>(INT_FAST32_MIN);
  constexpr ::cxx14::int_fast32_t kIntFast32Max = static_cast<::cxx14::int_fast32_t>(INT_FAST32_MAX);
  constexpr ::cxx14::int_fast64_t kIntFast64Min = static_cast<::cxx14::int_fast64_t>(INT_FAST64_MIN);
  constexpr ::cxx14::int_fast64_t kIntFast64Max = static_cast<::cxx14::int_fast64_t>(INT_FAST64_MAX);
  constexpr ::cxx14::intptr_t kIntPtrMin = static_cast<::cxx14::intptr_t>(INTPTR_MIN);
  constexpr ::cxx14::intptr_t kIntPtrMax = static_cast<::cxx14::intptr_t>(INTPTR_MAX);
  constexpr ::std::ptrdiff_t kPtrdiffMin = static_cast<::std::ptrdiff_t>(PTRDIFF_MIN);
  constexpr ::std::ptrdiff_t kPtrdiffMax = static_cast<::std::ptrdiff_t>(PTRDIFF_MAX);
  constexpr ::cxx14::intmax_t kIntMaxMin = static_cast<::cxx14::intmax_t>(INTMAX_MIN);
  constexpr ::cxx14::intmax_t kIntMaxMax = static_cast<::cxx14::intmax_t>(INTMAX_MAX);

  EXPECT_EQ(static_cast<int>(kInt8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int8_t>::min()));
  EXPECT_EQ(static_cast<int>(kInt8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int8_t>::max()));
  EXPECT_EQ(static_cast<int>(kInt16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int16_t>::min()));
  EXPECT_EQ(static_cast<int>(kInt16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int16_t>::max()));
  EXPECT_EQ(kInt32Min, ::std::numeric_limits<::cxx14::int32_t>::min());
  EXPECT_EQ(kInt32Max, ::std::numeric_limits<::cxx14::int32_t>::max());
  EXPECT_EQ(kInt64Min, ::std::numeric_limits<::cxx14::int64_t>::min());
  EXPECT_EQ(kInt64Max, ::std::numeric_limits<::cxx14::int64_t>::max());
  EXPECT_EQ(static_cast<int>(kIntLeast8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least8_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntLeast8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least8_t>::max()));
  EXPECT_EQ(static_cast<int>(kIntLeast16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least16_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntLeast16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least16_t>::max()));
  EXPECT_EQ(kIntLeast32Min, ::std::numeric_limits<::cxx14::int_least32_t>::min());
  EXPECT_EQ(kIntLeast32Max, ::std::numeric_limits<::cxx14::int_least32_t>::max());
  EXPECT_EQ(kIntLeast64Min, ::std::numeric_limits<::cxx14::int_least64_t>::min());
  EXPECT_EQ(kIntLeast64Max, ::std::numeric_limits<::cxx14::int_least64_t>::max());
  EXPECT_EQ(static_cast<int>(kIntFast8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast8_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntFast8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast8_t>::max()));
  EXPECT_EQ(static_cast<int>(kIntFast16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast16_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntFast16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast16_t>::max()));
  EXPECT_EQ(kIntFast32Min, ::std::numeric_limits<::cxx14::int_fast32_t>::min());
  EXPECT_EQ(kIntFast32Max, ::std::numeric_limits<::cxx14::int_fast32_t>::max());
  EXPECT_EQ(kIntFast64Min, ::std::numeric_limits<::cxx14::int_fast64_t>::min());
  EXPECT_EQ(kIntFast64Max, ::std::numeric_limits<::cxx14::int_fast64_t>::max());
  EXPECT_EQ(kIntPtrMin, ::std::numeric_limits<::cxx14::intptr_t>::min());
  EXPECT_EQ(kIntPtrMax, ::std::numeric_limits<::cxx14::intptr_t>::max());
  EXPECT_EQ(kPtrdiffMin, ::std::numeric_limits<::std::ptrdiff_t>::min());
  EXPECT_EQ(kPtrdiffMax, ::std::numeric_limits<::std::ptrdiff_t>::max());
  EXPECT_EQ(kIntMaxMin, ::std::numeric_limits<::cxx14::intmax_t>::min());
  EXPECT_EQ(kIntMaxMax, ::std::numeric_limits<::cxx14::intmax_t>::max());
}

TEST(CstdintConstexprAuto, UnsignedLimitsMacrosAsConstexprVariables)
{
  constexpr ::cxx14::uint8_t kUint8Max = static_cast<::cxx14::uint8_t>(UINT8_MAX);
  constexpr ::cxx14::uint16_t kUint16Max = static_cast<::cxx14::uint16_t>(UINT16_MAX);
  constexpr ::cxx14::uint32_t kUint32Max = static_cast<::cxx14::uint32_t>(UINT32_MAX);
  constexpr ::cxx14::uint64_t kUint64Max = static_cast<::cxx14::uint64_t>(UINT64_MAX);
  constexpr ::cxx14::uint_least8_t kUintLeast8Max = static_cast<::cxx14::uint_least8_t>(UINT_LEAST8_MAX);
  constexpr ::cxx14::uint_least16_t kUintLeast16Max = static_cast<::cxx14::uint_least16_t>(UINT_LEAST16_MAX);
  constexpr ::cxx14::uint_least32_t kUintLeast32Max = static_cast<::cxx14::uint_least32_t>(UINT_LEAST32_MAX);
  constexpr ::cxx14::uint_least64_t kUintLeast64Max = static_cast<::cxx14::uint_least64_t>(UINT_LEAST64_MAX);
  constexpr ::cxx14::uint_fast8_t kUintFast8Max = static_cast<::cxx14::uint_fast8_t>(UINT_FAST8_MAX);
  constexpr ::cxx14::uint_fast16_t kUintFast16Max = static_cast<::cxx14::uint_fast16_t>(UINT_FAST16_MAX);
  constexpr ::cxx14::uint_fast32_t kUintFast32Max = static_cast<::cxx14::uint_fast32_t>(UINT_FAST32_MAX);
  constexpr ::cxx14::uint_fast64_t kUintFast64Max = static_cast<::cxx14::uint_fast64_t>(UINT_FAST64_MAX);
  constexpr ::cxx14::uintptr_t kUintPtrMax = static_cast<::cxx14::uintptr_t>(UINTPTR_MAX);
  constexpr ::std::size_t kSizeMax = static_cast<::std::size_t>(SIZE_MAX);
  constexpr ::cxx14::uintmax_t kUintMaxMax = static_cast<::cxx14::uintmax_t>(UINTMAX_MAX);

  EXPECT_EQ(static_cast<unsigned>(kUint8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUint16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUint32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint32_t>::max()));
  EXPECT_EQ(kUint64Max, ::std::numeric_limits<::cxx14::uint64_t>::max());
  EXPECT_EQ(static_cast<unsigned>(kUintLeast8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintLeast16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintLeast32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least32_t>::max()));
  EXPECT_EQ(kUintLeast64Max, ::std::numeric_limits<::cxx14::uint_least64_t>::max());
  EXPECT_EQ(static_cast<unsigned>(kUintFast8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintFast16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintFast32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast32_t>::max()));
  EXPECT_EQ(kUintFast64Max, ::std::numeric_limits<::cxx14::uint_fast64_t>::max());
  EXPECT_EQ(kUintPtrMax, ::std::numeric_limits<::cxx14::uintptr_t>::max());
  EXPECT_EQ(kSizeMax, ::std::numeric_limits<::std::size_t>::max());
  EXPECT_EQ(kUintMaxMax, ::std::numeric_limits<::cxx14::uintmax_t>::max());
}

TEST(CstdintConstexprAuto, ConstantsFromCMacrosAndTemplateArguments)
{
  constexpr ::cxx14::int_least8_t kCInt8 =
      static_cast<::cxx14::int_least8_t>(INT8_C(1));
  constexpr ::cxx14::int_least16_t kCInt16 =
      static_cast<::cxx14::int_least16_t>(INT16_C(1));
  constexpr ::cxx14::int_least32_t kCInt32 =
      static_cast<::cxx14::int_least32_t>(INT32_C(1));
  constexpr ::cxx14::int_least64_t kCInt64 =
      static_cast<::cxx14::int_least64_t>(INT64_C(1));
  constexpr ::cxx14::uint_least8_t kCUint8 =
      static_cast<::cxx14::uint_least8_t>(UINT8_C(1));
  constexpr ::cxx14::uint_least16_t kCUint16 =
      static_cast<::cxx14::uint_least16_t>(UINT16_C(1));
  constexpr ::cxx14::uint_least32_t kCUint32 =
      static_cast<::cxx14::uint_least32_t>(UINT32_C(1));
  constexpr ::cxx14::uint_least64_t kCUint64 =
      static_cast<::cxx14::uint_least64_t>(UINT64_C(1));
  constexpr ::cxx14::intmax_t kCIntMax =
      static_cast<::cxx14::intmax_t>(INTMAX_C(1));
  constexpr ::cxx14::uintmax_t kCUintMax =
      static_cast<::cxx14::uintmax_t>(UINTMAX_C(1));

  EXPECT_EQ(static_cast<int>(kCInt8), 1);
  EXPECT_EQ(static_cast<int>(kCInt16), 1);
  EXPECT_EQ(kCInt32, static_cast<::cxx14::int_least32_t>(1));
  EXPECT_EQ(kCInt64, static_cast<::cxx14::int_least64_t>(1));
  EXPECT_EQ(static_cast<unsigned>(kCUint8), 1u);
  EXPECT_EQ(static_cast<unsigned>(kCUint16), 1u);
  EXPECT_EQ(kCUint32, static_cast<::cxx14::uint_least32_t>(1));
  EXPECT_EQ(kCUint64, static_cast<::cxx14::uint_least64_t>(1));
  EXPECT_EQ(kCIntMax, static_cast<::cxx14::intmax_t>(1));
  EXPECT_EQ(kCUintMax, static_cast<::cxx14::uintmax_t>(1));

  constexpr ::cxx14::int_least64_t kCInt64Max =
      static_cast<::cxx14::int_least64_t>(INT64_C(9223372036854775807));
  constexpr ::cxx14::uint_least64_t kCUint64Max =
      static_cast<::cxx14::uint_least64_t>(UINT64_C(18446744073709551615));
  constexpr ::cxx14::intmax_t kCIntMaxMax =
      static_cast<::cxx14::intmax_t>(INTMAX_C(9223372036854775807));
  constexpr ::cxx14::uintmax_t kCUintMaxMax =
      static_cast<::cxx14::uintmax_t>(UINTMAX_C(18446744073709551615));
  constexpr ::cxx14::int_least64_t kCInt64Neg =
      static_cast<::cxx14::int_least64_t>(INT64_C(-1));
  constexpr ::cxx14::intmax_t kCIntMaxNeg =
      static_cast<::cxx14::intmax_t>(INTMAX_C(-1));

  EXPECT_EQ(kCInt64Max,
            ::std::numeric_limits<::cxx14::int_least64_t>::max());
  EXPECT_EQ(kCUint64Max,
            ::std::numeric_limits<::cxx14::uint_least64_t>::max());
  EXPECT_EQ(kCIntMaxMax, ::std::numeric_limits<::cxx14::intmax_t>::max());
  EXPECT_EQ(kCUintMaxMax, ::std::numeric_limits<::cxx14::uintmax_t>::max());
  EXPECT_EQ(kCInt64Neg, static_cast<::cxx14::int_least64_t>(-1));
  EXPECT_EQ(kCIntMaxNeg, static_cast<::cxx14::intmax_t>(-1));

  // 模板静态成员以「值使用」方式比对，避免 C++14 下 ODR-use 需要类外定义。
  EXPECT_TRUE(static_cast<int>(Int8Constant<INT8_MIN>::value) ==
              static_cast<int>(INT8_MIN));
  EXPECT_TRUE(static_cast<int>(Int8Constant<INT8_MAX>::value) ==
              static_cast<int>(INT8_MAX));
  EXPECT_TRUE(static_cast<unsigned>(UInt8Constant<UINT8_MAX>::value) ==
              static_cast<unsigned>(UINT8_MAX));
  EXPECT_TRUE(Int32Constant<INT32_MIN>::value == INT32_MIN);
  EXPECT_TRUE(Int32Constant<INT32_MAX>::value == INT32_MAX);
  EXPECT_TRUE(UInt32Constant<UINT32_MAX>::value == UINT32_MAX);
  EXPECT_TRUE(Int64Constant<INT64_MIN>::value == INT64_MIN);
  EXPECT_TRUE(Int64Constant<INT64_MAX>::value == INT64_MAX);
  EXPECT_TRUE(UInt64Constant<UINT64_MAX>::value == UINT64_MAX);
  EXPECT_TRUE(IntMaxConstant<INTMAX_MIN>::value == INTMAX_MIN);
  EXPECT_TRUE(IntMaxConstant<INTMAX_MAX>::value == INTMAX_MAX);
  EXPECT_TRUE(UIntMaxConstant<UINTMAX_MAX>::value == UINTMAX_MAX);
  EXPECT_TRUE(IntMaxConstant<INTMAX_C(42)>::value ==
              static_cast<::cxx14::intmax_t>(42));
  EXPECT_TRUE(UIntMaxConstant<UINTMAX_C(42)>::value ==
              static_cast<::cxx14::uintmax_t>(42));
}

TEST(CstdintConstexprAuto, ConstexprFunctionsAndAutoReturnDeduction)
{
  EXPECT_EQ(static_cast<int>(saturate_i16(100000)), INT16_MAX);
  EXPECT_EQ(static_cast<int>(saturate_i16(-100000)), INT16_MIN);
  EXPECT_EQ(static_cast<int>(saturate_i16(12345)), 12345);
  EXPECT_EQ(static_cast<int>(saturate_i16(INT16_MAX)), INT16_MAX);
  EXPECT_EQ(static_cast<int>(saturate_i16(INT16_MIN)), INT16_MIN);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(90000u)),
            static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(12345u)), 12345u);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(0u)), 0u);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(
                static_cast<::cxx14::uint32_t>(UINT16_MAX))),
            static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(add_i32(INT32_C(1), INT32_C(2)), 3);
  EXPECT_EQ(add_i32(INT32_MIN, INT32_C(0)), INT32_MIN);
  EXPECT_EQ(add_i32(INT32_MAX, INT32_C(0)), INT32_MAX);
  EXPECT_EQ(add_i32_auto(INT32_C(1), INT32_C(2)), 3);
  EXPECT_EQ(static_cast<unsigned>(low_byte_u32(UINT32_C(0x1234))),
            static_cast<unsigned>(UINT8_C(0x34)));
  EXPECT_EQ(static_cast<unsigned>(low_byte_u32(UINT32_C(0x1200))), 0u);
  EXPECT_EQ(difference_u64(UINT64_C(10), UINT64_C(3)), UINT64_C(7));
  EXPECT_EQ(difference_u64(UINT64_C(3), UINT64_C(10)), UINT64_C(7));
  EXPECT_EQ(difference_u64(UINT64_MAX, UINT64_C(0)), UINT64_MAX);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(1))), 1u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(300))), 512u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(1000))), 1024u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(32768))), 32768u);
  EXPECT_EQ(static_cast<unsigned>(make_u8(UINT8_C(7))), 7u);
  EXPECT_EQ(decay_copy(kSeedI32), kSeedI32);
  EXPECT_EQ(as_lvalue(kSeedI32), kSeedI32);
  EXPECT_EQ(as_cref(kSeedI32), kSeedI32);
  EXPECT_EQ(kAutoMax64, INT64_MAX);
  EXPECT_EQ(kAutoFromInt8C, INT8_C(1));
  EXPECT_EQ(kAutoFromAlias, INT64_MAX);
  EXPECT_EQ(&kAutoRef, &kSeedI32);
}

TEST(CstdintConstexprAuto, AutoAndDecltypeAutoDeduction)
{
  ::cxx14::int32_t runtime = INT32_C(7);

  auto auto_copy = runtime;
  static_assert(::std::is_same<decltype(auto_copy),
                               ::cxx14::int32_t>::value,
                "auto 从 int32_t 左值应推导为 int32_t");
  auto &auto_ref = runtime;
  static_assert(::std::is_same<decltype(auto_ref),
                               ::cxx14::int32_t &>::value,
                "auto& 从 int32_t 左值应推导为 int32_t&");
  const auto &auto_cref = runtime;
  static_assert(::std::is_same<decltype(auto_cref),
                               const ::cxx14::int32_t &>::value,
                "const auto& 应推导为 const int32_t&");

  auto_ref = 9;
  EXPECT_EQ(9, runtime);
  EXPECT_EQ(7, auto_copy);
  EXPECT_EQ(9, auto_cref);

  constexpr ::cxx14::uint16_t kBase =
      static_cast<::cxx14::uint16_t>(UINT16_C(1234));
  auto auto_u16 = kBase;
  static_assert(::std::is_same<decltype(auto_u16),
                               ::cxx14::uint16_t>::value,
                "auto 从 const uint16_t 应丢弃顶层 const");
  EXPECT_EQ(auto_u16, kBase);

  const auto auto_macro = INT8_C(1);
  static_assert(::std::is_same<decltype(auto_macro),
                               const decltype(INT8_C(1))>::value,
                "const auto 从 INT8_C(1) 应推导为 const int");
  EXPECT_EQ(auto_macro, INT8_C(1));

  decltype(auto) decl_lvalue = as_lvalue(runtime);
  static_assert(::std::is_same<decltype(decl_lvalue),
                               ::cxx14::int32_t &>::value,
                "decltype(auto) 从返回引用的调用应推导为 int32_t&");
  decl_lvalue = 11;
  EXPECT_EQ(11, runtime);

  decltype(auto) decl_paren = (runtime);
  static_assert(::std::is_same<decltype(decl_paren),
                               ::cxx14::int32_t &>::value,
                "decltype(auto) 从括号左值表达式应推导为 int32_t&");
  decl_paren = 13;
  EXPECT_EQ(13, runtime);

  decltype(auto) decl_value = runtime;
  static_assert(::std::is_same<decltype(decl_value),
                               ::cxx14::int32_t>::value,
                "decltype(auto) 从非括号 id 表达式应推导为 int32_t");
  decl_value = 15;
  EXPECT_EQ(13, runtime);
  EXPECT_EQ(15, decl_value);

  decltype(auto) decl_cref = as_cref(kSeedI32);
  static_assert(::std::is_same<decltype(decl_cref),
                               const ::cxx14::int32_t &>::value,
                "decltype(auto) 从 as_cref 应推导为 const int32_t&");
  EXPECT_EQ(decl_cref, kSeedI32);

  decltype(auto) decl_copy = decay_copy(kSeedI32);
  static_assert(::std::is_same<decltype(decl_copy),
                               ::cxx14::int32_t>::value,
                "decltype(auto) 从 decay_copy 应推导为 int32_t");
  decl_copy = 21;
  EXPECT_EQ(21, decl_copy);
  EXPECT_EQ(kSeedI32, 7);
}
