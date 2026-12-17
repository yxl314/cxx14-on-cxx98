// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 模块私有实现 detail：unique_ptr 的 EBO 二元组存储转发点。
//
// cxx14::tuple 的唯一实现在 <cxx14/tuple/tuple.hpp>（tuple 模块公开聚合头，
// 已按 C++98 落地）；本适配头只做转发，保持「公共模块头只包含本模块私有
// detail」的包含纪律。
#include <cxx14/tuple/tuple.hpp>
