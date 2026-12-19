// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 定宽整型公开面：本库头在前（<cxx14/cstdint.hpp> → <stdint.h>）。
//
// 只 include 本库公开头与宿主 C99 定宽类型头；定义 support_cstdint.hpp 的 probe。
// 本 TU 的编译成功即证明反向包含顺序不冲突（宿主系统头的重定义诊断被抑制，
// 且本库宏值与宿主一致）。
//
// 严格档口径同 cstdint_test_host_first.cpp（64 位字面量展开的 -Wlong-long 与
// 宿主 <stdint.h> 同源；本 TU 保持 0 告警）。

#include <cxx14/cstdint.hpp>

#include <stdint.h>

#include <cstring>

#include "unit/cxx14/support_cstdint.hpp"

namespace
{

// 宏是否已定义：未定义时字符串化回拼写本身。
#define CSTDINT_TEST_STRINGIZE_RAW(x) #x
#define CSTDINT_TEST_STRINGIZE(x) CSTDINT_TEST_STRINGIZE_RAW(x)
#define CSTDINT_TEST_MACRO_DEFINED(expr) \
  (std::strcmp(#expr, CSTDINT_TEST_STRINGIZE(expr)) != 0)

} // namespace

namespace cxx14_test_cstdint
{

int lib_header_first_probe()
{
  // 类型同一（本库 using 转发的是宿主同名 typedef）。
  cxx14::uint64_t lib64 = 0;
  ::uint64_t host64 = lib64;
  lib64 = host64;

  // 宏取值与宿主一致（宿主重定义后仍相等）。
  if (INT8_MAX != 127)
    return 0;
  if (UINT32_MAX != 4294967295U)
    return 0;
  if (SIZE_MAX != static_cast<std::size_t>(-1))
    return 0;
  if (PTRDIFF_MAX != static_cast<std::ptrdiff_t>(
          static_cast<cxx14::uintptr_t>(-1) >> 1))
    return 0;

  // 64 位/最大宽度族：只锁已定义（见文件头严格档口径）。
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

} // namespace cxx14_test_cstdint
