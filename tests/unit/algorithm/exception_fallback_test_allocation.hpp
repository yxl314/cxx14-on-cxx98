// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP
#define CXX14_TESTS_UNIT_ALGORITHM_EXCEPTION_FALLBACK_TEST_ALLOCATION_HPP 1

#include <cstddef>

namespace algorithm_test_allocation
{

bool& failure_enabled();

std::size_t& failure_min_bytes();

}

#endif
