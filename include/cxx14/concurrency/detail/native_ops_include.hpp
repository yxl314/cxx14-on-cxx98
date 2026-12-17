// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP
#define CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP 1

// concurrency 模块私有薄转发：__gthread_* 原生类型/操作与
// current_concurrency_backend 胶水的唯一实现在 detail/platform/os/；
// 公开头只包含本头，不出现 raw 标识符。
#include <cxx14/detail/platform/os/native_ops.hpp>

#endif
