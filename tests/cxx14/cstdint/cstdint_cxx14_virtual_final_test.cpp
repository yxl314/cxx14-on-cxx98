// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · C++14 标准模式测试（1.1.7 virtual/override/final 审计：无多态类证据）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/cstdint.md）：
//   * cstdint 公开面 = 28 个定宽整型别名 + 55 个 limits/常量宏（由宿主
//     <stdint.h> 同源提供；`include/cxx14/cstdint.hpp` 100 行、`stdint.hpp` 98 行、
//     `stdint_limits.hpp` 439 行，三头共 637 行），全部是标量整型 typedef 与
//     宏展开，**没有类/函数/成员/构造函数/析构函数/虚函数/虚析构/基类**；
//   * 三头中 virtual/override/final/class/struct/union/enum/template/operator/
//     explicit/private/protected/noexcept/throw 关键字出现 0 次，T0 的
//     override/final 适配宏与 `__is_final` 入口 0 引用 → 无 override/final 站点、
//     无内部 final 候选、无 `-Wsuggest-override` 告警；
//   * 因此不存在「标准要求 final/override 而实现未标」的 P0，也不存在可被派生
//     的公开类；`is_final<T>` 对标量别名按标准恒为 false（C 类：不提供公开
//     `is_final` 契约见 docs/test-contract/cxx14.md #21，属 type_traits 域）；
//   * 负向证据：`dynamic_cast` 的源类型必须为多态类型；从标量别名指针做
//     `dynamic_cast<void*>` 必须编译失败 → 见
//     `tests/negative/cstdint/neg_cstdint_int32_t_not_polymorphic.cpp`
//     （`NEG-STD: c++14`）。
//
// 对拍口径（保持 1.1.6 B4 类型映射结论）：
//   * 编译期：28 个别名逐项与宿主 `std::` 同型（B13-AUDIT-01 的 1:1 替换承诺），
//     且 is_integral/is_scalar/literal/trivial/noexcept 与「非类、非多态、非虚析构、
//     非抽象、非 final」逐项锁定；`is_final<别名>` 按标准为 false；
//   * 宏：只锁标准规定的数值/整数常量表达式/与 `numeric_limits` 的值相等；
//     不锁 limits 宏的宿主类型身份（B4：MSVC 窄字面量 vs GCC 提升型），
//     不写实现定义差异断言；
//   * 运行期：代表性别名宽度、指针宽度往返、标量特殊成员与异常规范；
//   * 不写 `#if` 分支，不引用内部名；只 include 公开头 + 标准头 + gtest。

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

// 单个定宽整型别名的「无多态/无类/无虚成员」审计模板。
// 模板体中的 static_assert 在每次实例化时求值（见下方 28 个完整性实例化）。
template <typename T>
struct alias_audit
{
  static_assert(std::is_integral<T>::value, "定宽整型别名须为整型");
  static_assert(std::is_arithmetic<T>::value, "定宽整型别名须为算术类型");
  static_assert(std::is_scalar<T>::value, "定宽整型别名须为标量类型");
  static_assert(std::is_literal_type<T>::value, "定宽整型别名须为字面类型");
  static_assert(std::is_trivially_copyable<T>::value,
                "定宽整型别名须为 trivially copyable");
  static_assert(std::is_trivially_default_constructible<T>::value,
                "定宽整型别名须可平凡默认构造");
  static_assert(std::is_trivially_copy_constructible<T>::value,
                "定宽整型别名须可平凡拷贝构造");
  static_assert(std::is_trivially_copy_assignable<T>::value,
                "定宽整型别名须可平凡拷贝赋值");
  static_assert(std::is_trivially_move_constructible<T>::value,
                "定宽整型别名须可平凡移动构造");
  static_assert(std::is_trivially_move_assignable<T>::value,
                "定宽整型别名须可平凡移动赋值");
  static_assert(std::is_trivially_destructible<T>::value,
                "定宽整型别名须可平凡析构");
  static_assert(std::is_nothrow_default_constructible<T>::value,
                "标量默认构造不得抛出");
  static_assert(std::is_nothrow_copy_constructible<T>::value,
                "标量拷贝构造不得抛出");
  static_assert(std::is_nothrow_move_constructible<T>::value,
                "标量移动构造不得抛出");
  static_assert(std::is_nothrow_copy_assignable<T>::value,
                "标量拷贝赋值不得抛出");
  static_assert(std::is_nothrow_move_assignable<T>::value,
                "标量移动赋值不得抛出");
  static_assert(std::is_nothrow_destructible<T>::value,
                "标量析构不得抛出");
  static_assert(noexcept(T()), "标量值初始化不得抛出");
  static_assert(noexcept(T(static_cast<T>(0))), "标量拷贝初始化不得抛出");
  static_assert(noexcept(static_cast<T>(0) + T()), "标量算术表达式不得抛出");
  // 非类 / 非多态 / 非虚析构 / 非抽象 / 非 final：无 virtual/override/final 面。
  static_assert(!std::is_class<T>::value, "定宽整型别名不得是类类型");
  static_assert(!std::is_union<T>::value, "定宽整型别名不得是联合类型");
  static_assert(!std::is_enum<T>::value, "定宽整型别名不得是枚举类型");
  static_assert(!std::is_polymorphic<T>::value, "定宽整型别名不得为多态类型");
  static_assert(!std::is_abstract<T>::value, "定宽整型别名不得为抽象类型");
  static_assert(!std::has_virtual_destructor<T>::value,
                "定宽整型别名不得有虚析构");
  static_assert(!std::is_final<T>::value, "标量别名不得为 class final");
  static_assert(!std::is_function<T>::value, "定宽整型别名不得是函数类型");
  static_assert(!std::is_reference<T>::value, "定宽整型别名不得是引用类型");
  static_assert(!std::is_pointer<T>::value, "定宽整型别名不得是指针类型");
  static_assert(std::numeric_limits<T>::is_specialized,
                "定宽整型别名须有 numeric_limits 特化");
  static_assert(std::numeric_limits<T>::is_integer,
                "定宽整型别名须为整数数值类型");
};

// 与宿主 std:: 同型 + 符号性/宽度对拍（别名是宿主 typedef 的 1:1 转发）。
template <typename Cx, typename Std>
struct alias_parity : alias_audit<Cx>
{
  static_assert(std::is_same<Cx, Std>::value,
                "cxx14 别名须与宿主 std:: 同型");
  static_assert(std::is_signed<Cx>::value == std::is_signed<Std>::value,
                "有符号性须与宿主 std:: 对拍一致");
  static_assert(std::is_unsigned<Cx>::value == std::is_unsigned<Std>::value,
                "无符号性须与宿主 std:: 对拍一致");
  static_assert(sizeof(Cx) == sizeof(Std), "宽度须与宿主 std:: 对拍一致");
  static_assert(std::is_polymorphic<Cx>::value ==
                    std::is_polymorphic<Std>::value,
                "多态性与宿主 std:: 对拍一致");
  static_assert(std::has_virtual_destructor<Cx>::value ==
                    std::has_virtual_destructor<Std>::value,
                "虚析构与宿主 std:: 对拍一致");
  static_assert(std::is_abstract<Cx>::value == std::is_abstract<Std>::value,
                "抽象性与宿主 std:: 对拍一致");
  static_assert(std::is_final<Cx>::value == std::is_final<Std>::value,
                "final 属性与宿主 std:: 对拍一致");
};

// 28 个别名的完整性实例化 + 公开面契约锚点（1.1.7 审计：无多态类证据）。
// CONTRACT: cxx14:18 —— <cxx14/cstdint.hpp> 定宽整型公开面（28 别名 + 55 宏）
static_assert(sizeof(alias_parity<cx::int8_t, std::int8_t>) > 0, "int8_t 审计");
static_assert(sizeof(alias_parity<cx::int16_t, std::int16_t>) > 0,
              "int16_t 审计");
static_assert(sizeof(alias_parity<cx::int32_t, std::int32_t>) > 0,
              "int32_t 审计");
static_assert(sizeof(alias_parity<cx::int64_t, std::int64_t>) > 0,
              "int64_t 审计");
static_assert(sizeof(alias_parity<cx::uint8_t, std::uint8_t>) > 0,
              "uint8_t 审计");
static_assert(sizeof(alias_parity<cx::uint16_t, std::uint16_t>) > 0,
              "uint16_t 审计");
static_assert(sizeof(alias_parity<cx::uint32_t, std::uint32_t>) > 0,
              "uint32_t 审计");
static_assert(sizeof(alias_parity<cx::uint64_t, std::uint64_t>) > 0,
              "uint64_t 审计");
static_assert(sizeof(alias_parity<cx::int_least8_t, std::int_least8_t>) > 0,
              "int_least8_t 审计");
static_assert(sizeof(alias_parity<cx::int_least16_t, std::int_least16_t>) > 0,
              "int_least16_t 审计");
static_assert(sizeof(alias_parity<cx::int_least32_t, std::int_least32_t>) > 0,
              "int_least32_t 审计");
static_assert(sizeof(alias_parity<cx::int_least64_t, std::int_least64_t>) > 0,
              "int_least64_t 审计");
static_assert(sizeof(alias_parity<cx::uint_least8_t, std::uint_least8_t>) > 0,
              "uint_least8_t 审计");
static_assert(sizeof(alias_parity<cx::uint_least16_t, std::uint_least16_t>) > 0,
              "uint_least16_t 审计");
static_assert(sizeof(alias_parity<cx::uint_least32_t, std::uint_least32_t>) > 0,
              "uint_least32_t 审计");
static_assert(sizeof(alias_parity<cx::uint_least64_t, std::uint_least64_t>) > 0,
              "uint_least64_t 审计");
static_assert(sizeof(alias_parity<cx::int_fast8_t, std::int_fast8_t>) > 0,
              "int_fast8_t 审计");
static_assert(sizeof(alias_parity<cx::int_fast16_t, std::int_fast16_t>) > 0,
              "int_fast16_t 审计");
static_assert(sizeof(alias_parity<cx::int_fast32_t, std::int_fast32_t>) > 0,
              "int_fast32_t 审计");
static_assert(sizeof(alias_parity<cx::int_fast64_t, std::int_fast64_t>) > 0,
              "int_fast64_t 审计");
static_assert(sizeof(alias_parity<cx::uint_fast8_t, std::uint_fast8_t>) > 0,
              "uint_fast8_t 审计");
static_assert(sizeof(alias_parity<cx::uint_fast16_t, std::uint_fast16_t>) > 0,
              "uint_fast16_t 审计");
static_assert(sizeof(alias_parity<cx::uint_fast32_t, std::uint_fast32_t>) > 0,
              "uint_fast32_t 审计");
static_assert(sizeof(alias_parity<cx::uint_fast64_t, std::uint_fast64_t>) > 0,
              "uint_fast64_t 审计");
static_assert(sizeof(alias_parity<cx::intptr_t, std::intptr_t>) > 0,
              "intptr_t 审计");
static_assert(sizeof(alias_parity<cx::uintptr_t, std::uintptr_t>) > 0,
              "uintptr_t 审计");
static_assert(sizeof(alias_parity<cx::intmax_t, std::intmax_t>) > 0,
              "intmax_t 审计");
static_assert(sizeof(alias_parity<cx::uintmax_t, std::uintmax_t>) > 0,
              "uintmax_t 审计");

// 标准规定 is_final 对非类类型为 false；标量别名不可能是 final 类。
static_assert(!std::is_final<cx::int8_t>::value, "int8_t 非 final");
static_assert(!std::is_final<cx::int16_t>::value, "int16_t 非 final");
static_assert(!std::is_final<cx::int32_t>::value, "int32_t 非 final");
static_assert(!std::is_final<cx::int64_t>::value, "int64_t 非 final");
static_assert(!std::is_final<cx::uint8_t>::value, "uint8_t 非 final");
static_assert(!std::is_final<cx::uint16_t>::value, "uint16_t 非 final");
static_assert(!std::is_final<cx::uint32_t>::value, "uint32_t 非 final");
static_assert(!std::is_final<cx::uint64_t>::value, "uint64_t 非 final");
static_assert(!std::is_final<cx::intptr_t>::value, "intptr_t 非 final");
static_assert(!std::is_final<cx::uintptr_t>::value, "uintptr_t 非 final");
static_assert(!std::is_final<cx::intmax_t>::value, "intmax_t 非 final");
static_assert(!std::is_final<cx::uintmax_t>::value, "uintmax_t 非 final");

// limits 宏：只锁值/整数常量表达式（B4：不锁宿主宏类型身份）。
static_assert(INT8_MIN == std::numeric_limits<cx::int8_t>::min(),
              "INT8_MIN 值对拍");
static_assert(INT8_MAX == std::numeric_limits<cx::int8_t>::max(),
              "INT8_MAX 值对拍");
static_assert(INT16_MIN == std::numeric_limits<cx::int16_t>::min(),
              "INT16_MIN 值对拍");
static_assert(INT16_MAX == std::numeric_limits<cx::int16_t>::max(),
              "INT16_MAX 值对拍");
static_assert(INT32_MIN == std::numeric_limits<cx::int32_t>::min(),
              "INT32_MIN 值对拍");
static_assert(INT32_MAX == std::numeric_limits<cx::int32_t>::max(),
              "INT32_MAX 值对拍");
static_assert(INT64_MIN == std::numeric_limits<cx::int64_t>::min(),
              "INT64_MIN 值对拍");
static_assert(INT64_MAX == std::numeric_limits<cx::int64_t>::max(),
              "INT64_MAX 值对拍");
static_assert(UINT8_MAX == std::numeric_limits<cx::uint8_t>::max(),
              "UINT8_MAX 值对拍");
static_assert(UINT16_MAX == std::numeric_limits<cx::uint16_t>::max(),
              "UINT16_MAX 值对拍");
static_assert(UINT32_MAX == std::numeric_limits<cx::uint32_t>::max(),
              "UINT32_MAX 值对拍");
static_assert(UINT64_MAX == std::numeric_limits<cx::uint64_t>::max(),
              "UINT64_MAX 值对拍");
static_assert(INT_LEAST8_MIN == std::numeric_limits<cx::int_least8_t>::min(),
              "INT_LEAST8_MIN 值对拍");
static_assert(INT_LEAST16_MAX == std::numeric_limits<cx::int_least16_t>::max(),
              "INT_LEAST16_MAX 值对拍");
static_assert(UINT_LEAST32_MAX ==
                  std::numeric_limits<cx::uint_least32_t>::max(),
              "UINT_LEAST32_MAX 值对拍");
static_assert(INT_FAST8_MIN == std::numeric_limits<cx::int_fast8_t>::min(),
              "INT_FAST8_MIN 值对拍");
static_assert(INT_FAST32_MAX == std::numeric_limits<cx::int_fast32_t>::max(),
              "INT_FAST32_MAX 值对拍");
static_assert(UINT_FAST16_MAX ==
                  std::numeric_limits<cx::uint_fast16_t>::max(),
              "UINT_FAST16_MAX 值对拍");
static_assert(UINT_FAST64_MAX ==
                  std::numeric_limits<cx::uint_fast64_t>::max(),
              "UINT_FAST64_MAX 值对拍");
static_assert(INTPTR_MIN == std::numeric_limits<cx::intptr_t>::min(),
              "INTPTR_MIN 值对拍");
static_assert(INTPTR_MAX == std::numeric_limits<cx::intptr_t>::max(),
              "INTPTR_MAX 值对拍");
static_assert(UINTPTR_MAX == std::numeric_limits<cx::uintptr_t>::max(),
              "UINTPTR_MAX 值对拍");
static_assert(INTMAX_MIN == std::numeric_limits<cx::intmax_t>::min(),
              "INTMAX_MIN 值对拍");
static_assert(INTMAX_MAX == std::numeric_limits<cx::intmax_t>::max(),
              "INTMAX_MAX 值对拍");
static_assert(UINTMAX_MAX == std::numeric_limits<cx::uintmax_t>::max(),
              "UINTMAX_MAX 值对拍");
static_assert(PTRDIFF_MIN == std::numeric_limits<std::ptrdiff_t>::min(),
              "PTRDIFF_MIN 值对拍");
static_assert(PTRDIFF_MAX == std::numeric_limits<std::ptrdiff_t>::max(),
              "PTRDIFF_MAX 值对拍");
static_assert(SIZE_MAX == std::numeric_limits<std::size_t>::max(),
              "SIZE_MAX 值对拍");

// 常量构造宏：整数常量表达式/值对拍（不锁宿主宏类型身份，保持 B4 口径）。
constexpr cx::int32_t k_int32_from_c = INT32_C(42);
constexpr cx::uint64_t k_uint64_from_c = UINT64_C(42);
constexpr cx::intmax_t k_intmax_from_c = INTMAX_C(7);
constexpr cx::uintmax_t k_uintmax_from_c = UINTMAX_C(7);
static_assert(k_int32_from_c == 42, "INT32_C 常量表达式");
static_assert(k_uint64_from_c == 42, "UINT64_C 常量表达式");
static_assert(k_intmax_from_c == 7, "INTMAX_C 常量表达式");
static_assert(k_uintmax_from_c == 7, "UINTMAX_C 常量表达式");
static_assert(INT8_C(1) == 1, "INT8_C 常量表达式");
static_assert(INT16_C(2) == 2, "INT16_C 常量表达式");
static_assert(INT64_C(9) == 9, "INT64_C 常量表达式");
static_assert(UINT8_C(1) == 1, "UINT8_C 常量表达式");
static_assert(UINT16_C(2) == 2, "UINT16_C 常量表达式");
static_assert(UINT32_C(5) == 5, "UINT32_C 常量表达式");
static_assert(UINT64_C(9) == 9, "UINT64_C 常量表达式");

TEST(CstdintCxx14VirtualFinal, ExactAndLeastAliasesAreNonPolymorphicScalars)
{
  // 编译期已在 alias_parity 实例化中逐项锁定；运行期复核代表性宽度/值域/属性。
  EXPECT_EQ(1u, sizeof(cx::int8_t));
  EXPECT_EQ(1u, sizeof(cx::uint8_t));
  EXPECT_EQ(2u, sizeof(cx::int16_t));
  EXPECT_EQ(2u, sizeof(cx::uint16_t));
  EXPECT_EQ(4u, sizeof(cx::int32_t));
  EXPECT_EQ(4u, sizeof(cx::uint32_t));
  EXPECT_EQ(8u, sizeof(cx::int64_t));
  EXPECT_EQ(8u, sizeof(cx::uint64_t));

  EXPECT_GE(sizeof(cx::int_least8_t), sizeof(cx::int8_t));
  EXPECT_GE(sizeof(cx::int_least16_t), sizeof(cx::int16_t));
  EXPECT_GE(sizeof(cx::int_least32_t), sizeof(cx::int32_t));
  EXPECT_GE(sizeof(cx::int_least64_t), sizeof(cx::int64_t));
  EXPECT_GE(sizeof(cx::uint_least8_t), sizeof(cx::uint8_t));
  EXPECT_GE(sizeof(cx::uint_least16_t), sizeof(cx::uint16_t));
  EXPECT_GE(sizeof(cx::uint_least32_t), sizeof(cx::uint32_t));
  EXPECT_GE(sizeof(cx::uint_least64_t), sizeof(cx::uint64_t));

  EXPECT_TRUE((std::is_same<cx::int32_t, std::int32_t>::value));
  EXPECT_TRUE((std::is_same<cx::uint64_t, std::uint64_t>::value));
  EXPECT_FALSE(std::is_class<cx::int32_t>::value);
  EXPECT_FALSE(std::is_polymorphic<cx::int32_t>::value);
  EXPECT_FALSE(std::is_abstract<cx::int32_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::int32_t>::value);
  EXPECT_FALSE(std::is_final<cx::int32_t>::value);
  EXPECT_TRUE(std::is_integral<cx::int32_t>::value);
  EXPECT_TRUE(std::is_signed<cx::int32_t>::value);
  EXPECT_TRUE(std::is_unsigned<cx::uint64_t>::value);

  cx::int32_t signed_min = INT32_MIN;
  cx::int32_t signed_max = INT32_MAX;
  cx::uint32_t unsigned_max = UINT32_MAX;
  EXPECT_LT(signed_min, 0);
  EXPECT_GT(signed_max, 0);
  EXPECT_EQ(std::numeric_limits<cx::int32_t>::max(), signed_max);
  EXPECT_EQ(std::numeric_limits<cx::uint32_t>::max(), unsigned_max);
  EXPECT_EQ(static_cast<cx::uint64_t>(signed_max),
            static_cast<cx::uint64_t>(2147483647));
}

TEST(CstdintCxx14VirtualFinal, FastPointerAndMaxAliasesAreNonPolymorphicScalars)
{
  EXPECT_EQ(sizeof(cx::intptr_t), sizeof(void *));
  EXPECT_EQ(sizeof(cx::uintptr_t), sizeof(void *));
  EXPECT_GE(sizeof(cx::intmax_t), sizeof(cx::int64_t));
  EXPECT_GE(sizeof(cx::uintmax_t), sizeof(cx::uint64_t));
  EXPECT_GE(sizeof(cx::int_fast8_t), sizeof(cx::int8_t));
  EXPECT_GE(sizeof(cx::int_fast16_t), sizeof(cx::int16_t));
  EXPECT_GE(sizeof(cx::int_fast32_t), sizeof(cx::int32_t));
  EXPECT_GE(sizeof(cx::int_fast64_t), sizeof(cx::int64_t));
  EXPECT_GE(sizeof(cx::uint_fast8_t), sizeof(cx::uint8_t));
  EXPECT_GE(sizeof(cx::uint_fast16_t), sizeof(cx::uint16_t));
  EXPECT_GE(sizeof(cx::uint_fast32_t), sizeof(cx::uint32_t));
  EXPECT_GE(sizeof(cx::uint_fast64_t), sizeof(cx::uint64_t));

  EXPECT_TRUE((std::is_same<cx::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cx::uintptr_t, std::uintptr_t>::value));
  EXPECT_TRUE((std::is_same<cx::intmax_t, std::intmax_t>::value));
  EXPECT_TRUE((std::is_same<cx::uintmax_t, std::uintmax_t>::value));
  EXPECT_TRUE((std::is_same<cx::int_fast16_t, std::int_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cx::uint_fast32_t, std::uint_fast32_t>::value));
  EXPECT_FALSE(std::is_class<cx::intptr_t>::value);
  EXPECT_FALSE(std::is_polymorphic<cx::intptr_t>::value);
  EXPECT_FALSE(std::is_abstract<cx::intptr_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::intptr_t>::value);
  EXPECT_FALSE(std::is_final<cx::intptr_t>::value);
  EXPECT_FALSE(std::is_class<cx::intmax_t>::value);
  EXPECT_FALSE(std::is_polymorphic<cx::intmax_t>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::intmax_t>::value);
  EXPECT_FALSE(std::is_final<cx::intmax_t>::value);

  // 指针宽度别名往返：值语义可用，无用户声明的成员/虚函数面。
  cx::intptr_t raw = static_cast<cx::intptr_t>(0x1234);
  cx::uintptr_t uraw = static_cast<cx::uintptr_t>(raw);
  EXPECT_EQ(static_cast<cx::intptr_t>(0x1234), static_cast<cx::intptr_t>(uraw));
  EXPECT_EQ(static_cast<cx::uintptr_t>(raw), uraw);
  EXPECT_EQ(std::numeric_limits<cx::intptr_t>::max(), INTPTR_MAX);
  EXPECT_EQ(std::numeric_limits<cx::uintptr_t>::max(), UINTPTR_MAX);
  EXPECT_EQ(std::numeric_limits<cx::intmax_t>::max(), INTMAX_MAX);
  EXPECT_EQ(std::numeric_limits<cx::uintmax_t>::max(), UINTMAX_MAX);
}

TEST(CstdintCxx14VirtualFinal, AliasSpecialMembersAreTrivialNoexceptScalars)
{
  // 三头无 noexcept/throw 声明；标量特殊成员为平凡且不抛出（编译期已逐项锁定）。
  EXPECT_TRUE(noexcept(cx::int8_t()));
  EXPECT_TRUE(noexcept(cx::int16_t()));
  EXPECT_TRUE(noexcept(cx::int32_t()));
  EXPECT_TRUE(noexcept(cx::int64_t()));
  EXPECT_TRUE(noexcept(cx::uint8_t()));
  EXPECT_TRUE(noexcept(cx::uint16_t()));
  EXPECT_TRUE(noexcept(cx::uint32_t()));
  EXPECT_TRUE(noexcept(cx::uint64_t()));
  EXPECT_TRUE(noexcept(cx::intptr_t()));
  EXPECT_TRUE(noexcept(cx::uintptr_t()));
  EXPECT_TRUE(noexcept(cx::intmax_t()));
  EXPECT_TRUE(noexcept(cx::uintmax_t()));
  EXPECT_TRUE(noexcept(cx::int_fast32_t()));
  EXPECT_TRUE(noexcept(cx::uint_fast64_t()));

  EXPECT_TRUE(std::is_trivially_copyable<cx::int32_t>::value);
  EXPECT_TRUE(std::is_trivially_default_constructible<cx::int32_t>::value);
  EXPECT_TRUE(std::is_trivially_destructible<cx::int32_t>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cx::uint64_t>::value);
  EXPECT_TRUE(std::is_trivially_default_constructible<cx::uint64_t>::value);
  EXPECT_TRUE(std::is_trivially_destructible<cx::uint64_t>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cx::int_fast16_t>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cx::uintmax_t>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<cx::intptr_t>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<cx::intptr_t>::value);

  // 值语义：拷贝/移动/赋值全部等价（B2：标量移动即拷贝）。
  cx::uint32_t a = 7u;
  cx::uint32_t b = a;
  cx::uint32_t c = static_cast<cx::uint32_t>(0);
  c = a;
  EXPECT_EQ(a, b);
  EXPECT_EQ(a, c);
  EXPECT_EQ(7u, a);
}

TEST(CstdintCxx14VirtualFinal, LimitsAndConstantMacrosStayConstexprWithoutClassSurface)
{
  // limits 宏与 *_C 宏均为整数常量表达式；其值/表达式不携带任何类/多态语义。
  constexpr cx::int8_t lo8 = INT8_MIN;
  constexpr cx::int8_t hi8 = INT8_MAX;
  constexpr cx::uint16_t hi16 = UINT16_MAX;
  constexpr cx::uint32_t umax32 = UINT32_MAX;
  constexpr cx::uint64_t umax64 = UINT64_MAX;
  constexpr cx::int32_t k42 = INT32_C(42);
  constexpr cx::uint64_t ku42 = UINT64_C(42);
  constexpr cx::intmax_t km7 = INTMAX_C(7);
  constexpr cx::uintmax_t kum7 = UINTMAX_C(7);
  constexpr cx::int32_t least16_min = INT_LEAST16_MIN;
  constexpr cx::uint_fast32_t fast32_max = UINT_FAST32_MAX;
  constexpr cx::intptr_t ptr_min = INTPTR_MIN;
  constexpr std::size_t size_max = SIZE_MAX;
  constexpr std::ptrdiff_t diff_min = PTRDIFF_MIN;

  EXPECT_EQ(-128, static_cast<int>(lo8));
  EXPECT_EQ(127, static_cast<int>(hi8));
  EXPECT_EQ(65535u, static_cast<unsigned>(hi16));
  EXPECT_EQ(static_cast<cx::uint32_t>(4294967295u), umax32);
  EXPECT_EQ(static_cast<cx::uint64_t>(18446744073709551615ull), umax64);
  EXPECT_EQ(42, k42);
  EXPECT_EQ(static_cast<cx::uint64_t>(42), ku42);
  EXPECT_EQ(7, static_cast<int>(km7));
  EXPECT_EQ(static_cast<cx::uintmax_t>(7), kum7);
  EXPECT_EQ(static_cast<int>(std::numeric_limits<cx::int_least16_t>::min()),
            static_cast<int>(least16_min));
  EXPECT_EQ(std::numeric_limits<cx::uint_fast32_t>::max(), fast32_max);
  EXPECT_EQ(std::numeric_limits<cx::intptr_t>::min(), ptr_min);
  EXPECT_EQ(std::numeric_limits<std::size_t>::max(), size_max);
  EXPECT_EQ(std::numeric_limits<std::ptrdiff_t>::min(), diff_min);

  // 宏表达式为纯值（无类/无多态）：is_class 为 false，is_final 为 false。
  EXPECT_FALSE(std::is_class<decltype(INT32_C(42))>::value);
  EXPECT_FALSE(std::is_polymorphic<decltype(INT32_C(42))>::value);
  EXPECT_FALSE(std::is_final<decltype(INT32_C(42))>::value);
  EXPECT_FALSE(std::is_class<decltype(SIZE_MAX)>::value);
  EXPECT_FALSE(std::is_polymorphic<decltype(SIZE_MAX)>::value);
  EXPECT_FALSE(std::is_final<decltype(SIZE_MAX)>::value);
  EXPECT_FALSE(std::is_class<decltype(INTPTR_MIN)>::value);
  EXPECT_FALSE(std::is_polymorphic<decltype(INTPTR_MIN)>::value);
  EXPECT_FALSE(std::is_final<decltype(INTPTR_MIN)>::value);
}

} // namespace
