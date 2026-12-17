// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_SMART_PTR_SMART_PTR_HPP
#define CXX14_SMART_PTR_SMART_PTR_HPP 1

// cxx14/smart_ptr/smart_ptr.hpp —— 智能指针模块聚合头
//
// 依赖的基础模块（本聚合头一并引入，使用者只需包含本头或伞头
// <cxx14/cxx14.hpp>）：type_traits / move / variadic / atomic。
// 内部实现细节在 <cxx14/detail/> 下，属库内部实现，不承诺兼容，
// 消费者不要直接包含。
//
// 边界：unique_ptr/shared_ptr/weak_ptr 等为自研实现，移动一律 cxx14::tag
// （不伪造 T&&），引用计数走编译器原子内建/平台锁；make_shared/allocate_shared/
// make_unique 变参上限 0~8（9 元起负向用例固化）；不提供 shared_ptr 原子接口的
// 弱序形态，以及 auto_ptr / get_temporary_buffer / raw_storage_iterator /
// shared_ptr::unique()（负向用例固化）。

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
/* 智能指针公开面依赖 functional 模块的两个设施：shared_ptr/weak_ptr 的
 * less 偏特化（对应 C++14 std::less 特化）与 make_* / 删除器构造的
 * reference_wrapper（ref/cref）解包契约。functional 聚合头不反向依赖
 * smart_ptr，无循环。 */
#include <cxx14/functional/functional.hpp>

#include "unique_ptr.hpp"
#include "shared_ptr.hpp"
#include "shared_ptr_atomic.hpp"
#endif // CXX14_SMART_PTR_SMART_PTR_HPP
