// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_CONCURRENCY_THREAD_OPS_INCLUDE_HPP
#define CXX14_DETAIL_CONCURRENCY_THREAD_OPS_INCLUDE_HPP 1

// 无主 detail 收口：concurrency 模块私有转发头。
// thread.hpp 需要 platform::thread_ops 的原生线程操作；thread_ops.hpp 依赖
// chrono/container 等模块公开头，不能放进 platform facade（facade 反包含模块
// 会成环）。由 concurrency owner 的私有 detail 转发，公共头只含本模块 detail。
#include <cxx14/detail/platform/os/thread_ops.hpp>

#endif
