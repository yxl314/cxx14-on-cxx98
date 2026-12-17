// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_ABI_EH_HPP
#define CXX14_DETAIL_PLATFORM_ABI_EH_HPP 1

// cxx14/detail/platform/abi/eh.hpp —— 异常 ABI 总选择器
//
// 异常 ABI 的**唯一选择点**。按 ABI 归一化事实
// （abi/select.hpp，来自 detect.hpp）只 include 一个 ABI 后端：
//
//   CXX14_HAS_ITANIUM_EH == 1  → abi/itanium.hpp
//   CXX14_HAS_MSVC_EH == 1     → abi/msvc.hpp
//   其它（未知 ABI / Itanium 族 -fno-exceptions / MSVC /EHs-）→ 不 include
//   任何后端：exception_ptr / nested_exception 族由业务头按
//   CXX14_HAS_ITANIUM_EH / CXX14_HAS_MSVC_EH 能力宏诚实降级；
//   abi/select.hpp 的 CXX14_EP_BACKEND_ID 仍可用（值为 unavailable）。
//
// 两个后端（abi/itanium.hpp、abi/msvc.hpp）分别提供 Itanium _Unwind/__cxa_*
// 与 MS EH（SEH）的布局、动态类型解码，以及 exception_ptr_abi_* 原语 +
// exception_ptr_abi_storage 存储适配类型（符号前缀/调用约定走 abi/symbols.hpp）。
//
// 两个后端**都不定义公开类**：唯一公共 exception_ptr/nested_exception 壳在
// 业务头 <cxx14/error/exception.hpp>，壳内全部操作经 select/exception_ops.hpp
// 的 exception_ptr_ops 分发到本目录原语。
//
// 本目录是 ABI 后端，允许原始宏/系统头/裸属性；本头自身只做选择。

#include <cxx14/detail/platform/abi/select.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cxx14/detail/platform/abi/itanium.hpp>

#elif CXX14_HAS_MSVC_EH

#include <cxx14/detail/platform/abi/msvc.hpp>

#endif

#endif // CXX14_DETAIL_PLATFORM_ABI_EH_HPP
