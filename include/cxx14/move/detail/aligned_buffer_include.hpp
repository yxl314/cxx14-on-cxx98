// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 模块私有实现 detail：平台层 support 头的唯一转发点。
// 公共模块头只包含本模块私有实现细节，不直接包含平台/无主 detail。
// 本适配头无独立语义（只做路径收口）；被转发的 support 头自带 include guard，
// 重复包含幂等。
#include <cxx14/detail/platform/support/aligned_buffer.hpp>
