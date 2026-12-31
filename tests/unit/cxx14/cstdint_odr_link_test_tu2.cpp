// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#define __STDC_LIMIT_MACROS
#define __STDC_CONSTANT_MACROS

#include <stdint.h>

#include <cxx14/cstdint.hpp>

#include <cstddef>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

struct align_probe_int64
{
  char c;
  cxx14::int64_t v;
};

struct align_probe_int_fast16
{
  char c;
  cxx14::int_fast16_t v;
};

}

namespace cstdint_odr98
{

bool all_aliases_match_host_tu2()
{
  return same_type<cxx14::int8_t, ::int8_t>::value
      + same_type<cxx14::int16_t, ::int16_t>::value
      + same_type<cxx14::int32_t, ::int32_t>::value
      + same_type<cxx14::int64_t, ::int64_t>::value
      + same_type<cxx14::uint8_t, ::uint8_t>::value
      + same_type<cxx14::uint16_t, ::uint16_t>::value
      + same_type<cxx14::uint32_t, ::uint32_t>::value
      + same_type<cxx14::uint64_t, ::uint64_t>::value
      + same_type<cxx14::int_least8_t, ::int_least8_t>::value
      + same_type<cxx14::int_least16_t, ::int_least16_t>::value
      + same_type<cxx14::int_least32_t, ::int_least32_t>::value
      + same_type<cxx14::int_least64_t, ::int_least64_t>::value
      + same_type<cxx14::uint_least8_t, ::uint_least8_t>::value
      + same_type<cxx14::uint_least16_t, ::uint_least16_t>::value
      + same_type<cxx14::uint_least32_t, ::uint_least32_t>::value
      + same_type<cxx14::uint_least64_t, ::uint_least64_t>::value
      + same_type<cxx14::int_fast8_t, ::int_fast8_t>::value
      + same_type<cxx14::int_fast16_t, ::int_fast16_t>::value
      + same_type<cxx14::int_fast32_t, ::int_fast32_t>::value
      + same_type<cxx14::int_fast64_t, ::int_fast64_t>::value
      + same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value
      + same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value
      + same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value
      + same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value
      + same_type<cxx14::intptr_t, ::intptr_t>::value
      + same_type<cxx14::uintptr_t, ::uintptr_t>::value
      + same_type<cxx14::intmax_t, ::intmax_t>::value
      + same_type<cxx14::uintmax_t, ::uintmax_t>::value
      == 28;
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

long int8_min_tu2()
{
  return static_cast<long>(INT8_MIN);
}

long int8_max_tu2()
{
  return static_cast<long>(INT8_MAX);
}

long int16_min_tu2()
{
  return static_cast<long>(INT16_MIN);
}

long int16_max_tu2()
{
  return static_cast<long>(INT16_MAX);
}

long int32_min_tu2()
{
  return static_cast<long>(INT32_MIN);
}

long int32_max_tu2()
{
  return static_cast<long>(INT32_MAX);
}

long int_least16_max_tu2()
{
  return static_cast<long>(INT_LEAST16_MAX);
}

long int_least32_max_tu2()
{
  return static_cast<long>(INT_LEAST32_MAX);
}

long int32_c_value_tu2()
{
  return static_cast<long>(INT32_C(123456));
}

unsigned long uint8_max_tu2()
{
  return static_cast<unsigned long>(UINT8_MAX);
}

unsigned long uint16_max_tu2()
{
  return static_cast<unsigned long>(UINT16_MAX);
}

unsigned long uint32_max_tu2()
{
  return static_cast<unsigned long>(UINT32_MAX);
}

unsigned long uint_least16_max_tu2()
{
  return static_cast<unsigned long>(UINT_LEAST16_MAX);
}

unsigned long uint_least32_max_tu2()
{
  return static_cast<unsigned long>(UINT_LEAST32_MAX);
}

unsigned long uint32_c_value_tu2()
{
  return static_cast<unsigned long>(UINT32_C(4000000000));
}

unsigned long size_of_int_fast16_tu2()
{
  return static_cast<unsigned long>(sizeof(cxx14::int_fast16_t));
}

unsigned long size_of_int_least32_tu2()
{
  return static_cast<unsigned long>(sizeof(cxx14::int_least32_t));
}

unsigned long size_of_int64_tu2()
{
  return static_cast<unsigned long>(sizeof(cxx14::int64_t));
}

unsigned long size_of_intptr_tu2()
{
  return static_cast<unsigned long>(sizeof(cxx14::intptr_t));
}

unsigned long size_of_intmax_tu2()
{
  return static_cast<unsigned long>(sizeof(cxx14::intmax_t));
}

unsigned long align_of_int64_tu2()
{
  return static_cast<unsigned long>(offsetof(align_probe_int64, v));
}

unsigned long align_of_int_fast16_tu2()
{
  return static_cast<unsigned long>(offsetof(align_probe_int_fast16, v));
}

}
