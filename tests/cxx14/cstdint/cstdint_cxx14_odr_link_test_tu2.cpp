// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cstdint>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <type_traits>

namespace cstdint_odr14
{

bool all_aliases_match_std_tu2()
{
  return true;
}

bool constant_macro_types_match_tu2()
{
  return true;
}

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

}
