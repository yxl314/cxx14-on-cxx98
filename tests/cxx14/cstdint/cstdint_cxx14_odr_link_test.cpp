// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint 模块 · 1.1.9 声明与链接 ODR 回归（C++14 标准模式正向 2-TU 测试）。
//
// 契约行：`docs/test-contract/cxx14.md` §1 #18（`<cxx14/cstdint.hpp>` 定宽整型
// 公开面：28 别名 + 55 个 MIN/MAX/常量构造宏）。
//
// 1.1.9 声明与链接口径（本 TU 锁定）：
//   * cstdint 公开面只有 `using` 转发（28 别名 = 宿主 `<stdint.h>` typedef 的
//     using 声明）与 55 个 `#ifndef` 守卫宏（取值由宿主 `<stdint.h>` 提供）；
//     没有函数/变量/类/模板/静态数据成员/占位符/默认实参/`extern "C"`/
//     `extern template`/`inline` 变量 —— 因此**没有类外定义 / 显式实例化 /
//     占位符链接缺口**；2-TU 链接成功 + 类型同型 + 宏取值/字面量类型跨 TU
//     一致即证明 ODR 与声明一致；
//   * C++14 标准模式可用标准 oracle（`std::is_same`、`std::numeric_limits`、
//     `decltype`）验证 28 别名与宿主 `<cstdint>` 同型、fast/least 族宏与宿主
//     std 类型取值一致（B13-AUDIT-01 回归：fast 16/32 与宿主同型）、`*_C`
//     字面量类型为对应的 least/max 宽度类型（[cstdint.syn]）；
//   * 主 TU 先 `<cxx14/cstdint.hpp>` 后宿主 `<cstdint>`；辅助 TU 先 `<cstdint>`
//     后 `<cxx14/cstdint.hpp>`，两种 include 顺序跨 TU 混链无冲突；
//   * `INT8_C`/`INT16_C` 字面量类型不锁 `int_least8_t`/`int_least16_t`：glibc
//     把二者定义为 `int` 字面量（标准只要求可提升为 int 的至少对应宽度），
//     仅锁其值；B-14 已登记。
//
// 2-TU 约定：本文件（主 TU）+ `cstdint_cxx14_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头与标准头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace cstdint_odr14
{

// 28 别名在辅助 TU 侧逐一与宿主 <cstdint> 同型（编译期 static_assert），
// 返回 true 供主 TU 记录。
bool all_aliases_match_std_tu2();

// 指针身份往返：主 TU 以 std:: 类型取址传入，辅助 TU 以 cxx14:: 类型接收并原样
// 返回；两侧别名同型则编译通过且地址一致，跨 TU 实体一致则链接唯一。
cxx14::int8_t *int8_identity_tu2(cxx14::int8_t *p);
cxx14::uint16_t *uint16_identity_tu2(cxx14::uint16_t *p);
cxx14::int32_t *int32_identity_tu2(cxx14::int32_t *p);
cxx14::uint64_t *uint64_identity_tu2(cxx14::uint64_t *p);
cxx14::int_least8_t *least8_identity_tu2(cxx14::int_least8_t *p);
cxx14::uint_least32_t *uleast32_identity_tu2(cxx14::uint_least32_t *p);
cxx14::int_fast16_t *fast16_identity_tu2(cxx14::int_fast16_t *p);
cxx14::uint_fast64_t *ufast64_identity_tu2(cxx14::uint_fast64_t *p);
cxx14::intptr_t *intptr_identity_tu2(cxx14::intptr_t *p);
cxx14::uintptr_t *uintptr_identity_tu2(cxx14::uintptr_t *p);
cxx14::intmax_t *intmax_identity_tu2(cxx14::intmax_t *p);
cxx14::uintmax_t *uintmax_identity_tu2(cxx14::uintmax_t *p);

// `*_C` 常量构造宏在辅助 TU 侧的字面量类型（decltype）判定。
bool constant_macro_types_match_tu2();

// 常量构造宏取值往返：辅助 TU 侧按同一宏拼出常量并返回给主 TU 对拍。
int int8_c_value_tu2();
int int16_c_value_tu2();
cxx14::int_least32_t int32_c_value_tu2();
cxx14::uint_least32_t uint32_c_value_tu2();
cxx14::int_least64_t int64_c_value_tu2();
cxx14::uint_least64_t uint64_c_value_tu2();
cxx14::intmax_t intmax_c_value_tu2();
cxx14::uintmax_t uintmax_c_value_tu2();

// MIN/MAX 宏跨 TU 一致：辅助 TU 侧按 cxx14:: 定宽类型返回宏值。
cxx14::int8_t int8_min_tu2();
cxx14::int8_t int8_max_tu2();
cxx14::uint8_t uint8_max_tu2();
cxx14::int16_t int16_min_tu2();
cxx14::int16_t int16_max_tu2();
cxx14::uint16_t uint16_max_tu2();
cxx14::int32_t int32_min_tu2();
cxx14::int32_t int32_max_tu2();
cxx14::uint32_t uint32_max_tu2();
cxx14::int64_t int64_min_tu2();
cxx14::int64_t int64_max_tu2();
cxx14::uint64_t uint64_max_tu2();
cxx14::int_least16_t int_least16_max_tu2();
cxx14::uint_least16_t uint_least16_max_tu2();
cxx14::int_least32_t int_least32_max_tu2();
cxx14::uint_least32_t uint_least32_max_tu2();
cxx14::int_fast16_t int_fast16_max_tu2();
cxx14::uint_fast16_t uint_fast16_max_tu2();
cxx14::int_fast32_t int_fast32_max_tu2();
cxx14::uint_fast32_t uint_fast32_max_tu2();
cxx14::int_fast64_t int_fast64_max_tu2();
cxx14::uint_fast64_t uint_fast64_max_tu2();
cxx14::intptr_t intptr_min_tu2();
cxx14::intptr_t intptr_max_tu2();
cxx14::uintptr_t uintptr_max_tu2();
cxx14::intmax_t intmax_min_tu2();
cxx14::intmax_t intmax_max_tu2();
cxx14::uintmax_t uintmax_max_tu2();
std::size_t size_max_tu2();
std::ptrdiff_t ptrdiff_min_tu2();
std::ptrdiff_t ptrdiff_max_tu2();

// 尺寸与对齐读数（宿主头先 include 的 TU 侧）。
std::size_t size_of_int_fast16_tu2();
std::size_t size_of_int_least32_tu2();
std::size_t size_of_int64_tu2();
std::size_t size_of_intptr_tu2();
std::size_t size_of_intmax_tu2();
std::size_t size_of_uintmax_tu2();
std::size_t align_of_int64_tu2();
std::size_t align_of_int_fast16_tu2();

} // namespace cstdint_odr14

// 契约 #18 / 1.1.9：cstdint 公开面只有 using 转发与宏 —— 28 别名与宿主
// <cstdint> 同型（主 TU/辅助 TU 双侧），代表类型指针跨 TU 往返同一地址，证明
// 跨 TU 实体唯一（无平行类型定义 / 无 ODR 冲突）。
// CONTRACT: cxx14:18
TEST(CstdintCxx14OdrLink, AliasFamiliesMatchStdAndRoundTripAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr14::all_aliases_match_std_tu2());

  // 28 别名与宿主 <cstdint> 逐一同一（exact / least / fast / ptr / max）。
  EXPECT_TRUE((std::is_same<cxx14::int8_t, std::int8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int16_t, std::int16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int32_t, std::int32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int64_t, std::int64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint8_t, std::uint8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint16_t, std::uint16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint32_t, std::uint32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint64_t, std::uint64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least8_t, std::int_least8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least16_t, std::int_least16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least32_t, std::int_least32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_least64_t, std::int_least64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least8_t, std::uint_least8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least16_t, std::uint_least16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least32_t, std::uint_least32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_least64_t, std::uint_least64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast8_t, std::int_fast8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast16_t, std::int_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast32_t, std::int_fast32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::int_fast64_t, std::int_fast64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast8_t, std::uint_fast8_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast16_t, std::uint_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast32_t, std::uint_fast32_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uint_fast64_t, std::uint_fast64_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uintptr_t, std::uintptr_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::intmax_t, std::intmax_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::uintmax_t, std::uintmax_t>::value));

  // 指针身份跨 TU 往返：主 TU 以 std:: 取址传入、以 std:: 指针接收；若两侧
  // 别名不同型则编译失败，若跨 TU 实体不唯一则地址不相等。
  std::int8_t v_int8 = -5;
  EXPECT_EQ(&v_int8, cstdint_odr14::int8_identity_tu2(&v_int8));
  std::uint16_t v_uint16 = 7;
  EXPECT_EQ(&v_uint16, cstdint_odr14::uint16_identity_tu2(&v_uint16));
  std::int32_t v_int32 = -9;
  EXPECT_EQ(&v_int32, cstdint_odr14::int32_identity_tu2(&v_int32));
  std::uint64_t v_uint64 = 11;
  EXPECT_EQ(&v_uint64, cstdint_odr14::uint64_identity_tu2(&v_uint64));
  std::int_least8_t v_least8 = -3;
  EXPECT_EQ(&v_least8, cstdint_odr14::least8_identity_tu2(&v_least8));
  std::uint_least32_t v_uleast32 = 13;
  EXPECT_EQ(&v_uleast32, cstdint_odr14::uleast32_identity_tu2(&v_uleast32));
  std::int_fast16_t v_fast16 = -15;
  EXPECT_EQ(&v_fast16, cstdint_odr14::fast16_identity_tu2(&v_fast16));
  std::uint_fast64_t v_ufast64 = 17;
  EXPECT_EQ(&v_ufast64, cstdint_odr14::ufast64_identity_tu2(&v_ufast64));
  std::intptr_t v_intptr = -19;
  EXPECT_EQ(&v_intptr, cstdint_odr14::intptr_identity_tu2(&v_intptr));
  std::uintptr_t v_uintptr = 21;
  EXPECT_EQ(&v_uintptr, cstdint_odr14::uintptr_identity_tu2(&v_uintptr));
  std::intmax_t v_intmax = -23;
  EXPECT_EQ(&v_intmax, cstdint_odr14::intmax_identity_tu2(&v_intmax));
  std::uintmax_t v_uintmax = 25;
  EXPECT_EQ(&v_uintmax, cstdint_odr14::uintmax_identity_tu2(&v_uintmax));

  // 值语义跨 TU 传递（同一实体上的往返读写）。
  std::int32_t roundtrip = 12345;
  std::int32_t *same = cstdint_odr14::int32_identity_tu2(&roundtrip);
  ASSERT_TRUE(same != 0);
  EXPECT_EQ(12345, *same);
}

// 契约 #18 / 1.1.9：`*_C` 常量构造宏跨 TU 同值且字面量类型为对应的 least/max
// 宽度类型（C++14 [cstdint.syn]）。glibc 的 INT8_C/INT16_C 为 int 字面量，
// 仅锁其值不锁类型（B-14）。
// CONTRACT: cxx14:18
TEST(CstdintCxx14OdrLink, ConstantConstructionMacrosAgreeAcrossTUs)
{
  static_assert(std::is_same<decltype(INT32_C(1)), std::int_least32_t>::value,
                "INT32_C literal type must be int_least32_t");
  static_assert(std::is_same<decltype(INT64_C(1)), std::int_least64_t>::value,
                "INT64_C literal type must be int_least64_t");
  static_assert(std::is_same<decltype(INTMAX_C(1)), std::intmax_t>::value,
                "INTMAX_C literal type must be intmax_t");
  static_assert(std::is_same<decltype(UINT32_C(1)), std::uint_least32_t>::value,
                "UINT32_C literal type must be uint_least32_t");
  static_assert(std::is_same<decltype(UINT64_C(1)), std::uint_least64_t>::value,
                "UINT64_C literal type must be uint_least64_t");
  static_assert(std::is_same<decltype(UINTMAX_C(1)), std::uintmax_t>::value,
                "UINTMAX_C literal type must be uintmax_t");

  EXPECT_TRUE(cstdint_odr14::constant_macro_types_match_tu2());

  // 值跨 TU 一致（辅助 TU 用同一宏拼出常量，主 TU 用宏值对拍）。
  EXPECT_EQ(INT8_C(42), cstdint_odr14::int8_c_value_tu2());
  EXPECT_EQ(INT16_C(1234), cstdint_odr14::int16_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least32_t>(INT32_C(123456)),
            cstdint_odr14::int32_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uint_least32_t>(UINT32_C(4000000000)),
            cstdint_odr14::uint32_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least64_t>(INT64_C(1234567890123)),
            cstdint_odr14::int64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uint_least64_t>(UINT64_C(12345678901234)),
            cstdint_odr14::uint64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::intmax_t>(INTMAX_C(1234567890123)),
            cstdint_odr14::intmax_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(12345678901234)),
            cstdint_odr14::uintmax_c_value_tu2());

  // 字面量值本身符合标准常量语义（非仅跨 TU 自洽）。
  EXPECT_EQ(42, static_cast<int>(INT8_C(42)));
  EXPECT_EQ(1234, static_cast<int>(INT16_C(1234)));
  EXPECT_EQ(123456, static_cast<int>(INT32_C(123456)));
  EXPECT_EQ(1234567890123LL, INT64_C(1234567890123));
  EXPECT_EQ(4000000000U, UINT32_C(4000000000));
}

// 契约 #18 / 1.1.9：MIN/MAX 宏跨 TU 一致且与宿主 std 类型极值一致；fast 16/32
// 与宿主 std::int_fast16/32_t 同型（B13-AUDIT-01 回归：fast 族类型/宏不得取
// 编译器内建值而与宿主 C 库分歧），least/ptr/max/size/ptrdiff 族同口径。
// CONTRACT: cxx14:18
TEST(CstdintCxx14OdrLink, LimitMacrosAgreeWithStdLimitsAcrossTUs)
{
  // exact-width：宏值跨 TU 一致 + 与宿主 std 极值一致。
  EXPECT_EQ(INT8_MIN, cstdint_odr14::int8_min_tu2());
  EXPECT_EQ(INT8_MIN, std::numeric_limits<std::int8_t>::min());
  EXPECT_EQ(INT8_MAX, cstdint_odr14::int8_max_tu2());
  EXPECT_EQ(INT8_MAX, std::numeric_limits<std::int8_t>::max());
  EXPECT_EQ(UINT8_MAX, cstdint_odr14::uint8_max_tu2());
  EXPECT_EQ(UINT8_MAX, std::numeric_limits<std::uint8_t>::max());
  EXPECT_EQ(INT16_MIN, cstdint_odr14::int16_min_tu2());
  EXPECT_EQ(INT16_MIN, std::numeric_limits<std::int16_t>::min());
  EXPECT_EQ(INT16_MAX, cstdint_odr14::int16_max_tu2());
  EXPECT_EQ(INT16_MAX, std::numeric_limits<std::int16_t>::max());
  EXPECT_EQ(UINT16_MAX, cstdint_odr14::uint16_max_tu2());
  EXPECT_EQ(UINT16_MAX, std::numeric_limits<std::uint16_t>::max());
  EXPECT_EQ(INT32_MIN, cstdint_odr14::int32_min_tu2());
  EXPECT_EQ(INT32_MIN, std::numeric_limits<std::int32_t>::min());
  EXPECT_EQ(INT32_MAX, cstdint_odr14::int32_max_tu2());
  EXPECT_EQ(INT32_MAX, std::numeric_limits<std::int32_t>::max());
  EXPECT_EQ(UINT32_MAX, cstdint_odr14::uint32_max_tu2());
  EXPECT_EQ(UINT32_MAX, std::numeric_limits<std::uint32_t>::max());
  EXPECT_EQ(INT64_MIN, cstdint_odr14::int64_min_tu2());
  EXPECT_EQ(INT64_MIN, std::numeric_limits<std::int64_t>::min());
  EXPECT_EQ(INT64_MAX, cstdint_odr14::int64_max_tu2());
  EXPECT_EQ(INT64_MAX, std::numeric_limits<std::int64_t>::max());
  EXPECT_EQ(UINT64_MAX, cstdint_odr14::uint64_max_tu2());
  EXPECT_EQ(UINT64_MAX, std::numeric_limits<std::uint64_t>::max());

  // least / fast：宿主 std 类型极值对拍（含 B13-AUDIT-01 回归的 fast 16/32）。
  EXPECT_EQ(INT_LEAST16_MAX, cstdint_odr14::int_least16_max_tu2());
  EXPECT_EQ(INT_LEAST16_MAX, std::numeric_limits<std::int_least16_t>::max());
  EXPECT_EQ(UINT_LEAST16_MAX, cstdint_odr14::uint_least16_max_tu2());
  EXPECT_EQ(UINT_LEAST16_MAX,
            std::numeric_limits<std::uint_least16_t>::max());
  EXPECT_EQ(INT_LEAST32_MAX, cstdint_odr14::int_least32_max_tu2());
  EXPECT_EQ(INT_LEAST32_MAX, std::numeric_limits<std::int_least32_t>::max());
  EXPECT_EQ(UINT_LEAST32_MAX, cstdint_odr14::uint_least32_max_tu2());
  EXPECT_EQ(UINT_LEAST32_MAX,
            std::numeric_limits<std::uint_least32_t>::max());
  EXPECT_EQ(INT_FAST16_MAX, cstdint_odr14::int_fast16_max_tu2());
  EXPECT_EQ(INT_FAST16_MAX, std::numeric_limits<std::int_fast16_t>::max());
  EXPECT_EQ(UINT_FAST16_MAX, cstdint_odr14::uint_fast16_max_tu2());
  EXPECT_EQ(UINT_FAST16_MAX, std::numeric_limits<std::uint_fast16_t>::max());
  EXPECT_EQ(INT_FAST32_MAX, cstdint_odr14::int_fast32_max_tu2());
  EXPECT_EQ(INT_FAST32_MAX, std::numeric_limits<std::int_fast32_t>::max());
  EXPECT_EQ(UINT_FAST32_MAX, cstdint_odr14::uint_fast32_max_tu2());
  EXPECT_EQ(UINT_FAST32_MAX, std::numeric_limits<std::uint_fast32_t>::max());
  EXPECT_EQ(INT_FAST64_MAX, cstdint_odr14::int_fast64_max_tu2());
  EXPECT_EQ(INT_FAST64_MAX, std::numeric_limits<std::int_fast64_t>::max());
  EXPECT_EQ(UINT_FAST64_MAX, cstdint_odr14::uint_fast64_max_tu2());
  EXPECT_EQ(UINT_FAST64_MAX, std::numeric_limits<std::uint_fast64_t>::max());

  // 指针/最大宽度/尺寸族：跨 TU 一致 + 宿主 std 类型极值一致。
  EXPECT_EQ(INTPTR_MIN, cstdint_odr14::intptr_min_tu2());
  EXPECT_EQ(INTPTR_MIN, std::numeric_limits<std::intptr_t>::min());
  EXPECT_EQ(INTPTR_MAX, cstdint_odr14::intptr_max_tu2());
  EXPECT_EQ(INTPTR_MAX, std::numeric_limits<std::intptr_t>::max());
  EXPECT_EQ(UINTPTR_MAX, cstdint_odr14::uintptr_max_tu2());
  EXPECT_EQ(UINTPTR_MAX, std::numeric_limits<std::uintptr_t>::max());
  EXPECT_EQ(INTMAX_MIN, cstdint_odr14::intmax_min_tu2());
  EXPECT_EQ(INTMAX_MIN, std::numeric_limits<std::intmax_t>::min());
  EXPECT_EQ(INTMAX_MAX, cstdint_odr14::intmax_max_tu2());
  EXPECT_EQ(INTMAX_MAX, std::numeric_limits<std::intmax_t>::max());
  EXPECT_EQ(UINTMAX_MAX, cstdint_odr14::uintmax_max_tu2());
  EXPECT_EQ(UINTMAX_MAX, std::numeric_limits<std::uintmax_t>::max());
  EXPECT_EQ(SIZE_MAX, cstdint_odr14::size_max_tu2());
  EXPECT_EQ(SIZE_MAX, std::numeric_limits<std::size_t>::max());
  EXPECT_EQ(PTRDIFF_MIN, cstdint_odr14::ptrdiff_min_tu2());
  EXPECT_EQ(PTRDIFF_MIN, std::numeric_limits<std::ptrdiff_t>::min());
  EXPECT_EQ(PTRDIFF_MAX, cstdint_odr14::ptrdiff_max_tu2());
  EXPECT_EQ(PTRDIFF_MAX, std::numeric_limits<std::ptrdiff_t>::max());
}

// 契约 #18 / 1.1.9：主 TU（库头在前）与辅助 TU（宿主 <cstdint> 在前）两种
// include 顺序跨 TU 混链 —— 类型同型、尺寸/对齐、宏取值与 `*_C` 字面量类型
// 全部一致（无重定义 / 无 ODR 冲突）。
// CONTRACT: cxx14:18
TEST(CstdintCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr14::all_aliases_match_std_tu2());
  EXPECT_TRUE(cstdint_odr14::constant_macro_types_match_tu2());

  EXPECT_EQ(sizeof(cxx14::int_fast16_t),
            cstdint_odr14::size_of_int_fast16_tu2());
  EXPECT_EQ(sizeof(cxx14::int_least32_t),
            cstdint_odr14::size_of_int_least32_tu2());
  EXPECT_EQ(sizeof(cxx14::int64_t), cstdint_odr14::size_of_int64_tu2());
  EXPECT_EQ(sizeof(cxx14::intptr_t), cstdint_odr14::size_of_intptr_tu2());
  EXPECT_EQ(sizeof(cxx14::intmax_t), cstdint_odr14::size_of_intmax_tu2());
  EXPECT_EQ(sizeof(cxx14::uintmax_t), cstdint_odr14::size_of_uintmax_tu2());
  EXPECT_EQ(alignof(cxx14::int64_t),
            cstdint_odr14::align_of_int64_tu2());
  EXPECT_EQ(alignof(cxx14::int_fast16_t),
            cstdint_odr14::align_of_int_fast16_tu2());

  EXPECT_EQ(INT_FAST16_MAX, cstdint_odr14::int_fast16_max_tu2());
  EXPECT_EQ(UINT_FAST32_MAX, cstdint_odr14::uint_fast32_max_tu2());
  EXPECT_EQ(INTPTR_MAX, cstdint_odr14::intptr_max_tu2());
  EXPECT_EQ(SIZE_MAX, cstdint_odr14::size_max_tu2());
  EXPECT_EQ(PTRDIFF_MAX, cstdint_odr14::ptrdiff_max_tu2());
  EXPECT_EQ(static_cast<cxx14::int_least64_t>(INT64_C(1234567890123)),
            cstdint_odr14::int64_c_value_tu2());
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(12345678901234)),
            cstdint_odr14::uintmax_c_value_tu2());

  std::int32_t roundtrip = -77;
  EXPECT_EQ(&roundtrip, cstdint_odr14::int32_identity_tu2(&roundtrip));
  EXPECT_EQ(static_cast<std::int32_t>(-77), roundtrip);
}
