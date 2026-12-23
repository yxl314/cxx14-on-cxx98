// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 声明与链接 ODR 跨 TU 辅助 TU：链接进
// tests/cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp 目标，不单独注册 CTest。
//
// C++14 标准模式公开面：只经 `<cxx14/cstdint.hpp>`、宿主 `<cstdint>` 与标准头
// 使用 28 个定宽整型别名与 55 个 MIN/MAX/常量构造宏（契约 #18）；不引用任何
// 实现细节名（铁面测试规范 R14），不做条件编译分支。
//
// include 顺序与主 TU 相反：本 TU 先宿主 `<cstdint>` 后 `<cxx14/cstdint.hpp>`，
// 与主 TU（库头在前）混链，验证跨 TU 不同 include 顺序的一致性：类型同型
// （本 TU 侧 static_assert）、宏取值与字面量类型一致（跨 TU 对拍）。

#include <cstdint>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <type_traits>

namespace cstdint_odr14
{

// ── 28 别名与宿主 <cstdint> 逐一同一（本 TU 侧编译期证据）──
static_assert(std::is_same<cxx14::int8_t, std::int8_t>::value,
              "cxx14::int8_t must be std::int8_t");
static_assert(std::is_same<cxx14::int16_t, std::int16_t>::value,
              "cxx14::int16_t must be std::int16_t");
static_assert(std::is_same<cxx14::int32_t, std::int32_t>::value,
              "cxx14::int32_t must be std::int32_t");
static_assert(std::is_same<cxx14::int64_t, std::int64_t>::value,
              "cxx14::int64_t must be std::int64_t");
static_assert(std::is_same<cxx14::uint8_t, std::uint8_t>::value,
              "cxx14::uint8_t must be std::uint8_t");
static_assert(std::is_same<cxx14::uint16_t, std::uint16_t>::value,
              "cxx14::uint16_t must be std::uint16_t");
static_assert(std::is_same<cxx14::uint32_t, std::uint32_t>::value,
              "cxx14::uint32_t must be std::uint32_t");
static_assert(std::is_same<cxx14::uint64_t, std::uint64_t>::value,
              "cxx14::uint64_t must be std::uint64_t");
static_assert(std::is_same<cxx14::int_least8_t, std::int_least8_t>::value,
              "cxx14::int_least8_t must be std::int_least8_t");
static_assert(std::is_same<cxx14::int_least16_t, std::int_least16_t>::value,
              "cxx14::int_least16_t must be std::int_least16_t");
static_assert(std::is_same<cxx14::int_least32_t, std::int_least32_t>::value,
              "cxx14::int_least32_t must be std::int_least32_t");
static_assert(std::is_same<cxx14::int_least64_t, std::int_least64_t>::value,
              "cxx14::int_least64_t must be std::int_least64_t");
static_assert(std::is_same<cxx14::uint_least8_t, std::uint_least8_t>::value,
              "cxx14::uint_least8_t must be std::uint_least8_t");
static_assert(std::is_same<cxx14::uint_least16_t, std::uint_least16_t>::value,
              "cxx14::uint_least16_t must be std::uint_least16_t");
static_assert(std::is_same<cxx14::uint_least32_t, std::uint_least32_t>::value,
              "cxx14::uint_least32_t must be std::uint_least32_t");
static_assert(std::is_same<cxx14::uint_least64_t, std::uint_least64_t>::value,
              "cxx14::uint_least64_t must be std::uint_least64_t");
static_assert(std::is_same<cxx14::int_fast8_t, std::int_fast8_t>::value,
              "cxx14::int_fast8_t must be std::int_fast8_t");
static_assert(std::is_same<cxx14::int_fast16_t, std::int_fast16_t>::value,
              "cxx14::int_fast16_t must be std::int_fast16_t");
static_assert(std::is_same<cxx14::int_fast32_t, std::int_fast32_t>::value,
              "cxx14::int_fast32_t must be std::int_fast32_t");
static_assert(std::is_same<cxx14::int_fast64_t, std::int_fast64_t>::value,
              "cxx14::int_fast64_t must be std::int_fast64_t");
static_assert(std::is_same<cxx14::uint_fast8_t, std::uint_fast8_t>::value,
              "cxx14::uint_fast8_t must be std::uint_fast8_t");
static_assert(std::is_same<cxx14::uint_fast16_t, std::uint_fast16_t>::value,
              "cxx14::uint_fast16_t must be std::uint_fast16_t");
static_assert(std::is_same<cxx14::uint_fast32_t, std::uint_fast32_t>::value,
              "cxx14::uint_fast32_t must be std::uint_fast32_t");
static_assert(std::is_same<cxx14::uint_fast64_t, std::uint_fast64_t>::value,
              "cxx14::uint_fast64_t must be std::uint_fast64_t");
static_assert(std::is_same<cxx14::intptr_t, std::intptr_t>::value,
              "cxx14::intptr_t must be std::intptr_t");
static_assert(std::is_same<cxx14::uintptr_t, std::uintptr_t>::value,
              "cxx14::uintptr_t must be std::uintptr_t");
static_assert(std::is_same<cxx14::intmax_t, std::intmax_t>::value,
              "cxx14::intmax_t must be std::intmax_t");
static_assert(std::is_same<cxx14::uintmax_t, std::uintmax_t>::value,
              "cxx14::uintmax_t must be std::uintmax_t");

// ── `*_C` 常量构造宏字面量类型（C++14 [cstdint.syn]；本 TU 侧编译期证据）──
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

bool all_aliases_match_std_tu2()
{
  return true;
}

bool constant_macro_types_match_tu2()
{
  return true;
}

// ── 指针身份往返（cxx14:: 类型参数，主 TU 以 std:: 类型取址传入）──
cxx14::int8_t *int8_identity_tu2(cxx14::int8_t *p)
{
  return p;
}

cxx14::uint16_t *uint16_identity_tu2(cxx14::uint16_t *p)
{
  return p;
}

cxx14::int32_t *int32_identity_tu2(cxx14::int32_t *p)
{
  return p;
}

cxx14::uint64_t *uint64_identity_tu2(cxx14::uint64_t *p)
{
  return p;
}

cxx14::int_least8_t *least8_identity_tu2(cxx14::int_least8_t *p)
{
  return p;
}

cxx14::uint_least32_t *uleast32_identity_tu2(cxx14::uint_least32_t *p)
{
  return p;
}

cxx14::int_fast16_t *fast16_identity_tu2(cxx14::int_fast16_t *p)
{
  return p;
}

cxx14::uint_fast64_t *ufast64_identity_tu2(cxx14::uint_fast64_t *p)
{
  return p;
}

cxx14::intptr_t *intptr_identity_tu2(cxx14::intptr_t *p)
{
  return p;
}

cxx14::uintptr_t *uintptr_identity_tu2(cxx14::uintptr_t *p)
{
  return p;
}

cxx14::intmax_t *intmax_identity_tu2(cxx14::intmax_t *p)
{
  return p;
}

cxx14::uintmax_t *uintmax_identity_tu2(cxx14::uintmax_t *p)
{
  return p;
}

// ── `*_C` 常量构造宏取值（本 TU 侧宏展开）──
int int8_c_value_tu2()
{
  return INT8_C(42);
}

int int16_c_value_tu2()
{
  return INT16_C(1234);
}

cxx14::int_least32_t int32_c_value_tu2()
{
  return INT32_C(123456);
}

cxx14::uint_least32_t uint32_c_value_tu2()
{
  return UINT32_C(4000000000);
}

cxx14::int_least64_t int64_c_value_tu2()
{
  return INT64_C(1234567890123);
}

cxx14::uint_least64_t uint64_c_value_tu2()
{
  return UINT64_C(12345678901234);
}

cxx14::intmax_t intmax_c_value_tu2()
{
  return INTMAX_C(1234567890123);
}

cxx14::uintmax_t uintmax_c_value_tu2()
{
  return UINTMAX_C(12345678901234);
}

// ── MIN/MAX 宏取值（本 TU 侧宏展开，返回 cxx14:: 定宽类型）──
cxx14::int8_t int8_min_tu2()
{
  return INT8_MIN;
}

cxx14::int8_t int8_max_tu2()
{
  return INT8_MAX;
}

cxx14::uint8_t uint8_max_tu2()
{
  return UINT8_MAX;
}

cxx14::int16_t int16_min_tu2()
{
  return INT16_MIN;
}

cxx14::int16_t int16_max_tu2()
{
  return INT16_MAX;
}

cxx14::uint16_t uint16_max_tu2()
{
  return UINT16_MAX;
}

cxx14::int32_t int32_min_tu2()
{
  return INT32_MIN;
}

cxx14::int32_t int32_max_tu2()
{
  return INT32_MAX;
}

cxx14::uint32_t uint32_max_tu2()
{
  return UINT32_MAX;
}

cxx14::int64_t int64_min_tu2()
{
  return INT64_MIN;
}

cxx14::int64_t int64_max_tu2()
{
  return INT64_MAX;
}

cxx14::uint64_t uint64_max_tu2()
{
  return UINT64_MAX;
}

cxx14::int_least16_t int_least16_max_tu2()
{
  return INT_LEAST16_MAX;
}

cxx14::uint_least16_t uint_least16_max_tu2()
{
  return UINT_LEAST16_MAX;
}

cxx14::int_least32_t int_least32_max_tu2()
{
  return INT_LEAST32_MAX;
}

cxx14::uint_least32_t uint_least32_max_tu2()
{
  return UINT_LEAST32_MAX;
}

cxx14::int_fast16_t int_fast16_max_tu2()
{
  return INT_FAST16_MAX;
}

cxx14::uint_fast16_t uint_fast16_max_tu2()
{
  return UINT_FAST16_MAX;
}

cxx14::int_fast32_t int_fast32_max_tu2()
{
  return INT_FAST32_MAX;
}

cxx14::uint_fast32_t uint_fast32_max_tu2()
{
  return UINT_FAST32_MAX;
}

cxx14::int_fast64_t int_fast64_max_tu2()
{
  return INT_FAST64_MAX;
}

cxx14::uint_fast64_t uint_fast64_max_tu2()
{
  return UINT_FAST64_MAX;
}

cxx14::intptr_t intptr_min_tu2()
{
  return INTPTR_MIN;
}

cxx14::intptr_t intptr_max_tu2()
{
  return INTPTR_MAX;
}

cxx14::uintptr_t uintptr_max_tu2()
{
  return UINTPTR_MAX;
}

cxx14::intmax_t intmax_min_tu2()
{
  return INTMAX_MIN;
}

cxx14::intmax_t intmax_max_tu2()
{
  return INTMAX_MAX;
}

cxx14::uintmax_t uintmax_max_tu2()
{
  return UINTMAX_MAX;
}

std::size_t size_max_tu2()
{
  return SIZE_MAX;
}

std::ptrdiff_t ptrdiff_min_tu2()
{
  return PTRDIFF_MIN;
}

std::ptrdiff_t ptrdiff_max_tu2()
{
  return PTRDIFF_MAX;
}

// ── 尺寸与对齐读数（宿主头先 include 的 TU 侧）──
std::size_t size_of_int_fast16_tu2()
{
  return sizeof(cxx14::int_fast16_t);
}

std::size_t size_of_int_least32_tu2()
{
  return sizeof(cxx14::int_least32_t);
}

std::size_t size_of_int64_tu2()
{
  return sizeof(cxx14::int64_t);
}

std::size_t size_of_intptr_tu2()
{
  return sizeof(cxx14::intptr_t);
}

std::size_t size_of_intmax_tu2()
{
  return sizeof(cxx14::intmax_t);
}

std::size_t size_of_uintmax_tu2()
{
  return sizeof(cxx14::uintmax_t);
}

std::size_t align_of_int64_tu2()
{
  return alignof(cxx14::int64_t);
}

std::size_t align_of_int_fast16_tu2()
{
  return alignof(cxx14::int_fast16_t);
}

} // namespace cstdint_odr14
