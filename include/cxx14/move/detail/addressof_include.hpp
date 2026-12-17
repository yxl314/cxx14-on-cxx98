// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 注意：不加 include guard（与 traits_minimal_include.hpp / aligned_buffer_include.hpp
// 等适配头一致，跟随 support 头的 include 语义）。

// cxx14::addressof 的共享实现。
#include <cxx14/detail/platform/support/addressof.hpp>
