// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_ITERATOR_ADDRESSOF_HPP
#define CXX14_DETAIL_ITERATOR_ADDRESSOF_HPP 1

// cxx14/detail/iterator/addressof.hpp —— addressof 兼容转发入口
//
// addressof 的**唯一实现**在 `<cxx14/detail/platform/support/addressof.hpp>`
//（共享 support 层，owner = platform）；本头为兼容转发入口，供
// iterator/memory/container/smart_ptr 的既有 detail include 点继续工作
//（与 support/tuple.hpp 转发到 tuple 模块同一「兼容入口」形态）。
//
// 新代码请只包含公开头/聚合头；模块公共头若需要 addressof，应经本模块的
// 私有 detail 适配层（如 move/detail/addressof_include.hpp）引入，不得直接
// 包含平台 support 子头（人工审计约定；该纪律暂无专门机器门禁，见 Round2
// 验收报告缺口清单）。

#include <cxx14/detail/platform/support/addressof.hpp>

#endif // CXX14_DETAIL_ITERATOR_ADDRESSOF_HPP
