// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_CSTDINT_HPP
#define CXX14_CSTDINT_HPP 1

// cxx14/cstdint.hpp —— 定宽整型（C++98 版 <cstdint> 的公开面）
//
// 背景（B13 / HUNT-EX-B13）：C++98 没有 <stdint.h> 的 C++ 包装，GCC 15 的
// <cstdint> 在 -std=c++98 下直接 #error。本库长期只在
// detail/platform/compiler/stdint.hpp 里放定宽整型别名（内部 detail，不承诺
// 兼容），公开面仅由 atomic/chrono 顺手 using 了少数别名（int_least*_t /
// int_fast*_t / intptr_t / int64_t / intmax_t …），`uint32_t/int32_t/uint8_t/…`
// 无公开路径 → 消费方（ConcurrentQueue 等）被迫整组保留宿主 <cstdint>。
// 本头把定宽整型补齐为**公开面**：只 include 它即可使用 cxx14::<定宽类型>。
//
// 公开面（与 C++11 <cstdint> 同名同形）：
//   * 精确宽度：int8_t/int16_t/int32_t/int64_t、uint8_t/…/uint64_t；
//   * 最小宽度：int_least8_t … int_least64_t、uint_least8_t … uint_least64_t；
//   * 最快最小宽度：int_fast8_t … int_fast64_t、uint_fast8_t … uint_fast64_t；
//   * 指针宽度：intptr_t、uintptr_t；
//   * 最大宽度：intmax_t、uintmax_t；
//   * MIN/MAX 宏：INT*_MIN/MAX、UINT*_MAX、INT_LEAST*_MIN/MAX、
//     UINT_LEAST*_MAX、INT_FAST*_MIN/MAX、UINT_FAST*_MAX、INTPTR_MIN/MAX、
//     UINTPTR_MAX、INTMAX_MIN/MAX、UINTMAX_MAX、PTRDIFF_MIN/MAX、SIZE_MAX；
//   * 常量构造宏：INT8_C … INT64_C、UINT8_C … UINT64_C、INTMAX_C、UINTMAX_C。
//
// 类型/宏来源（B13-AUDIT-01/02 修正）：
//   * 28 个类型别名与 55 个 limits/常量宏**统一取宿主 <stdint.h>**：fast 族由
//     实现定义（"最快 ≥N 位"），编译器内建 __INT_FAST16/32_TYPE__ 与 C 库的
//     int_fast16/32_t 不保证同型（clang Linux：内建 short/int，glibc LP64：
//     long/long）；本库承诺 `cxx14::int_fast16_t` 与 `std::int_fast16_t`
//     **同型**（1:1 替换、可与宿主 fast 宏混用），故类型与宏同源取宿主。
//   * 旧 glibc（CentOS 6 / glibc 2.12）在 C++98 下用
//     __STDC_LIMIT_MACROS / __STDC_CONSTANT_MACROS 门控 limits 与常量构造宏：
//     detail 头 include 前临时定义、include 后恢复（消费方无需自行定义）。
//   * 64 位类型不再写 `long long` 拼写（宿主 typedef 无该拼写），
//     -pedantic-errors -Werror 严格档无 -Wlong-long；宏展开的告警面与宿主
//     `<stdint.h>` 同形（detail 头按系统头处理）。
//   * 没有 C99 <stdint.h> 的极老平台不满足本库「C++98 + 定宽整型」支持面
//     （结构性不可用，非本头静默降级）。
//
// 与宿主 <cstdint>/<stdint.h> 共存：宏全部 `#ifndef` 守卫，两种 include 顺序
// 都无重定义告警（宿主定义优先，本头只补缺）。
//
// 不提供（C 类，见 docs/test-contract/cxx14.md）：WCHAR_MIN/MAX、
//   SIG_ATOMIC_MIN/MAX（wchar/信号原子域，非定宽整型）。
//
// 本头是公开头：只做 include + using 转发（0 可执行行，覆盖率按聚合头登记）。

#include <cxx14/detail/platform/compiler/stdint.hpp>
#include <cxx14/detail/platform/compiler/stdint_limits.hpp>

namespace cxx14
{

/* 精确宽度整型（C++11 <cstdint> 的 int8_t … uint64_t）。 */
using detail::int8_t;
using detail::int16_t;
using detail::int32_t;
using detail::int64_t;
using detail::uint8_t;
using detail::uint16_t;
using detail::uint32_t;
using detail::uint64_t;

/* 最小宽度整型。 */
using detail::int_least8_t;
using detail::int_least16_t;
using detail::int_least32_t;
using detail::int_least64_t;
using detail::uint_least8_t;
using detail::uint_least16_t;
using detail::uint_least32_t;
using detail::uint_least64_t;

/* 最快最小宽度整型。 */
using detail::int_fast8_t;
using detail::int_fast16_t;
using detail::int_fast32_t;
using detail::int_fast64_t;
using detail::uint_fast8_t;
using detail::uint_fast16_t;
using detail::uint_fast32_t;
using detail::uint_fast64_t;

/* 指针宽度整型。 */
using detail::intptr_t;
using detail::uintptr_t;

/* 最大宽度整型。 */
using detail::intmax_t;
using detail::uintmax_t;

} // namespace cxx14

#endif // CXX14_CSTDINT_HPP
