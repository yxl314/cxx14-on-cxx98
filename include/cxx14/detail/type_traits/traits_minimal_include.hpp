// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP
#define CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP 1

// type_traits 模块的 detail 转发头：公共聚合头只 include 本模块 detail，
// 由本头把平台层的唯一最小 traits 实现引入（约定：公共头不得直接 include
// detail/platform/**，由模块私有 detail 适配层转发；该纪律暂无专门机器门禁，
// 属人工审计约定，见 Round2 验收报告缺口清单）。
#include <cxx14/detail/platform/support/traits_minimal.hpp>

#endif // CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP
