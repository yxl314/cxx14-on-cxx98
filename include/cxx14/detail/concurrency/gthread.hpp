// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/concurrency/gthread.hpp —— 平台层薄转发层
//
// 只做后端 include 选择（本文件不实现任何语义）：平台探测/归一化宏来自
// <cxx14/detail/platform/platform.hpp>，按归一化宏 include 一个 OS 后端 ——
// CXX14_GTHREAD_PTHREAD → detail/platform/os/posix/gthread.hpp；
// CXX14_GTHREAD_WIN32 → detail/platform/os/win32/gthread.hpp；
// CXX14_GTHREAD_SINGLE → detail/platform/os/single/gthread.hpp。
// 三套后端对公共头提供同一套 __gthread_* C API（类型/函数名/参数名与 GCC 6.4
// bits/gthr*.h 逐字一致）。语义边界：pthread 为真实线程原语；Win32 用 Win32
// API 实现真实线程后端；单线程后端（显式开关或平台既无 pthread 也无 Win32
// 时自动退化）不含任何线程系统头，语义为 gthr-single。
// 新增/调整 OS 原语只改 detail/platform/os/<name>/gthread.hpp；本转发层不
// 出现原始宏/系统头/裸属性。该头是 detail 内部实现，不承诺兼容。

#ifndef CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP
#define CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/gthread.hpp>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/gthread.hpp>
#else
# include <cxx14/detail/platform/os/single/gthread.hpp>
#endif

#endif /* CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP */
