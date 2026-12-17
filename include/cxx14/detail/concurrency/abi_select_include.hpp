// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_CONCURRENCY_ABI_SELECT_INCLUDE_HPP
#define CXX14_DETAIL_CONCURRENCY_ABI_SELECT_INCLUDE_HPP 1

// future 需要的异常 ABI 能力宏由 detail 层薄转发；facade 不再反包含 abi 后端（layer_guard L9）。
#include <cxx14/detail/platform/abi/select.hpp>

#endif
