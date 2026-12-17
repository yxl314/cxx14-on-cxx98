// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// concurrency 模块私有 detail：future/promise/packaged_task 的 allocator-aware
// 构造所需的 memory 设施唯一转发点。
//
// 公开头只包含本模块私有 detail（与 smart_ptr/detail/allocator_include.hpp 同
// 口径），把跨模块 detail 依赖集中到这一处便于人工审计：
//   * `uses_allocator` / `allocator_arg_t` / `allocator_arg`（[allocator.uses]、
//     [allocator.tag]；promise/packaged_task 的 allocator_arg 前置构造与偏特化）；
//   * `allocator_traits`（allocate_shared 的 rebind/construct 分配链所需）。
//
// 说明：本库的 `cxx14::uses_allocator`/`allocator_arg_t`/`allocator_arg` 唯一实体
// 在 detail/memory/uses_allocator.hpp，公开面在 memory 模块 using 转发（同一实体、
// 不是复制）；这里不经 memory 聚合头，避免为两个设施引入整个 <memory> 依赖面。
#ifndef CXX14_CONCURRENCY_DETAIL_ALLOCATOR_INCLUDE_HPP
#define CXX14_CONCURRENCY_DETAIL_ALLOCATOR_INCLUDE_HPP 1

#include <cxx14/detail/memory/uses_allocator.hpp>       // allocator_arg / uses_allocator
#include <cxx14/detail/memory/allocator_traits.hpp>     // allocator_traits（rebind/construct）

#endif // CXX14_CONCURRENCY_DETAIL_ALLOCATOR_INCLUDE_HPP
