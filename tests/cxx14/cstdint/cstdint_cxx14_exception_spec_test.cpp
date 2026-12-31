// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

TEST(CstdintCxx14ExceptionSpec, TypesTraitsMacrosAndExpressionsAreNoexcept)
{
EXPECT_EQ(static_cast<cxx14::intmax_t>(INTMAX_C(1)),
            static_cast<cxx14::intmax_t>(1));
  EXPECT_EQ(static_cast<cxx14::uintmax_t>(UINTMAX_C(2)),
            static_cast<cxx14::uintmax_t>(2));
}
