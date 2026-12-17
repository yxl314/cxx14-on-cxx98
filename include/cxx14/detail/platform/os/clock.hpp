// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP 1

// cxx14/detail/platform/os/clock.hpp —— platform::clock 接口（占位）
//
// clock 原语接口占位：不定义任何类型/函数；计时原语由 os/<name>/clock.hpp 后端在
// os/backend.hpp 的条件 include 中选定（POSIX clock_gettime / gettimeofday 兼容
// 路径；Win32 GetSystemTimeAsFileTime / QueryPerformanceCounter；SINGLE time()
// 级退化——诚实降级，不拿墙钟冒充单调时钟）。时钟源维度单值选择
// CXX14_CLOCK_SOURCE_ID 由 os/backend.hpp 从后端探测结果映射并派生
// CXX14_CHRONO_HAS_MONOTONIC_CLOCK；公开层经 platform_backend<id> 取类型。
// 本目录是后端轴：允许系统头/原始宏；不实现 C++14 语义（steady_clock 等仍由
// chrono 模块组合）。

#endif // CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
