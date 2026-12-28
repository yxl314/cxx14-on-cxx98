// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_CSTDINT_HPP
#define CXX14_CSTDINT_HPP 1

#include <cxx14/detail/platform/compiler/stdint.hpp>
#include <cxx14/detail/platform/compiler/stdint_limits.hpp>

namespace cxx14
{

using detail::int8_t;
using detail::int16_t;
using detail::int32_t;
using detail::int64_t;
using detail::uint8_t;
using detail::uint16_t;
using detail::uint32_t;
using detail::uint64_t;

using detail::int_least8_t;
using detail::int_least16_t;
using detail::int_least32_t;
using detail::int_least64_t;
using detail::uint_least8_t;
using detail::uint_least16_t;
using detail::uint_least32_t;
using detail::uint_least64_t;

using detail::int_fast8_t;
using detail::int_fast16_t;
using detail::int_fast32_t;
using detail::int_fast64_t;
using detail::uint_fast8_t;
using detail::uint_fast16_t;
using detail::uint_fast32_t;
using detail::uint_fast64_t;

using detail::intptr_t;
using detail::uintptr_t;

using detail::intmax_t;
using detail::uintmax_t;

}

#endif
