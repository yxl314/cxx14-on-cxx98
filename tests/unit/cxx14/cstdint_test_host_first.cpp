// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 定宽整型公开面：宿主头在前（<stdint.h> → <cxx14/cstdint.hpp>）。
//
// 只 include 宿主 C99 定宽类型头与本库公开头；定义 support_cstdint.hpp 的 probe。
// 本 TU 的编译成功即证明「与宿主 <stdint.h> 同时包含不冲突」（宏 `#ifndef`
// 守卫跳过宿主已定义项、类型同一）。
//
// 严格档口径：取值校验只用 8/16/32 位与指针/尺寸宽度（展开 64 位字面量在
// ILP32 + C++98 -pedantic 下与宿主 <stdint.h> 同源地产生 -Wlong-long，本 TU
// 保持 0 告警）；64 位族只锁「已定义」。
//
// 旧 glibc（CentOS 6 / glibc 2.12）C++98 兼容（centos6 预验收发现）：旧版
// `<stdint.h>` 把 55 个 limits/常量宏门控在 `__STDC_LIMIT_MACROS` /
// `__STDC_CONSTANT_MACROS` 之后。本 TU 刻意「宿主头先于本库头」，若不在宿主头
// include 前定义这两个宏，宿主头不会暴露 `INT8_MAX`/`UINT32_MAX`/`SIZE_MAX`/
// `PTRDIFF_MAX` 等（本库 detail 头在自身 include 前定义 STDC 宏，但宿主头的
// include guard 已生效，后续 include 为 no-op）。测试侧前置定义与库 fallback
// 同源，不改变 host-first 语义（仍是宿主头先 include），也不影响「无重定义」断言。

/* 定义为**空宏**（不是 1）：libc++（macOS）的 <stdint.h> 在 C++ 模式无条件
 * `#define __STDC_LIMIT_MACROS` / `__STDC_CONSTANT_MACROS`（空宏）；本 TU 的
 * 前置定义与宿主重定义逐字符相同 → C++ 允许的「相同重定义」无告警；旧 glibc
 * 只看 defined 与否，空宏同样放行 55 个 limits/常量宏。 */
#define __STDC_LIMIT_MACROS
#define __STDC_CONSTANT_MACROS

#include <stdint.h>

#include <cxx14/cstdint.hpp>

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

int host_header_first_probe()
{
  // 类型同一（宿主已定义 int64_t 等，本库 using 转发后必须是同一类型）。
  ::int64_t host64 = 0;
  cxx14::int64_t lib64 = host64;
  host64 = lib64;

  // 宏取值与宿主一致（宿主已定义 → 本库守卫跳过，取宿主值）。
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
