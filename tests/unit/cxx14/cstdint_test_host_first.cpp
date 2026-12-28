// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#define __STDC_LIMIT_MACROS
#define __STDC_CONSTANT_MACROS

#include <stdint.h>

#include <cxx14/cstdint.hpp>

#include <cstring>

#include "unit/cxx14/support_cstdint.hpp"

namespace
{

#define CSTDINT_TEST_STRINGIZE_RAW(x) #x
#define CSTDINT_TEST_STRINGIZE(x) CSTDINT_TEST_STRINGIZE_RAW(x)
#define CSTDINT_TEST_MACRO_DEFINED(expr) \
  (std::strcmp(#expr, CSTDINT_TEST_STRINGIZE(expr)) != 0)

}

namespace cxx14_test_cstdint
{

int host_header_first_probe()
{
  ::int64_t host64 = 0;
  cxx14::int64_t lib64 = host64;
  host64 = lib64;

  if (INT8_MAX != 127)
    return 0;
  if (UINT32_MAX != 4294967295U)
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INT64_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INT64_MIN)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((UINT64_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INTMAX_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((UINTMAX_MAX)))
    return 0;
  return 1;
}

}
