// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_ERROR_ABI_EH_INCLUDE_HPP
#define CXX14_DETAIL_ERROR_ABI_EH_INCLUDE_HPP 1

// error 模块私有转发头。
// error/exception.hpp 需要 ABI 异常操作（exception_ptr_abi_storage/ops），
// 但 platform facade 不能反向包含 abi/eh.hpp（abi/eh -> itanium ->
// compiler/atomicity -> atomic 模块 atomic_ops，形成平台<->模块环）。
// 该薄转发头由 error 模块 owner 持有，公共头只包含本模块私有 detail；平台
// 后端 include 选择仍只在 detail/platform/ 内，不在公共头出现。
#include <cxx14/detail/platform/abi/eh.hpp>

#endif
