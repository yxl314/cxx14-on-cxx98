// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_PLATFORM_HPP
#define CXX14_DETAIL_PLATFORM_PLATFORM_HPP 1

// cxx14/detail/platform/platform.hpp —— 平台层总伞头
//
// 分层：
//   detect.hpp    唯一探测边界：原始宏 → 归一化宏/平台 ID（不含系统头）
//   platform.hpp  本文件：detect + select/* + compiler 聚合 + os/backend glue
//                 的总入口；旧宏兼容语义在此收口
//   select/       platform_id / platform_traits / platform_backend /
//                 exception_ops（仅 exception_ptr_ops 模板前置声明；转发体与
//                 特化在 abi/eh.hpp，1.1.9 起不再把 ABI 原语声明暴露给
//                 platform-only TU；只消费归一化宏/ID）
//   compiler/ os/ arch/ abi/   各轴后端（允许系统头/原始宏）
//
// 说明：本头聚合 compiler/* 归一化设施，并在**文件末尾**包含
// os/backend.hpp（经条件 include 选择当前 OS 后端），故会间接带入当前 OS 后端
// 所需的系统头；平台层独占这些系统头，公共模块不再直连 compiler/os/abi/
// select 子头。从 detail/ 根迁移来的、无模块 owner 的基础设施头统一放在
// detail/platform/support/（owner = platform），任何模块头不得直接包含；
// support 层头的转发由各模块私有 detail 适配层收口，模块头不得直连。
//
// 兼容/归一化宏（CXX14_PLATFORM_*、CXX14_GTHREAD_*、CXX14_COMPILER_*、
// CXX14_ARCH_*、CXX14_ABI_*、CXX14_*_ID）取值/语义不变，全部由 detect.hpp
// 定义；platform_traits<CXX14_PLATFORM_ID> / platform_backend<CXX14_PLATFORM_ID>
// 给出当前平台能力与 OS 后端选择（编译期）。本头是唯一入口。
//
// 使用纪律（platform_guard 会机器校验）：
//   * 业务头/select/ 不写原始平台宏、不包含平台系统头、不写裸属性；
//     需要能力判断时用 platform_traits，需要后端类型时用 platform_backend；
//   * 原始平台事实只在 detail/platform/detect.hpp 出现；
//   * 本头是 detail 内部实现，只允许库头包含。

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/select/platform_id.hpp>
#include <cxx14/detail/platform/select/traits.hpp>
#include <cxx14/detail/platform/select/backend.hpp>
#include <cxx14/detail/platform/select/exception_ops.hpp>

/* 平台层对业务的唯一入口：聚合编译期事实/ABI 选择/OS 能力。
 * facade 是平台层内部头，允许向业务屏蔽这些后端的 include 选择。 */
#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/type_traits_probe.hpp>
#include <cxx14/detail/platform/compiler/stdint.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/override_spec.hpp>
#include <cxx14/detail/platform/compiler/atomic_backend.hpp>
#include <cxx14/detail/platform/compiler/atomic_raw.hpp>

/* support 层由平台 facade 统一带入：模块头不得直接 include support/。 */
#include <cxx14/detail/platform/support/traits_minimal.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 当前构建的平台能力与 OS 后端选择（编译期常量/类型，无运行时开销）；
 * 业务头直接用这两个特化，不再写能力 #if。 */
typedef platform_traits<CXX14_PLATFORM_ID> current_platform_traits;
typedef platform_backend<CXX14_PLATFORM_ID> current_platform_backend;
typedef platform_os_tag<CXX14_PLATFORM_ID>::type current_os_tag;

} // namespace platform
} // namespace detail
} // namespace cxx14

/* OS 后端 glue 放在 facade 末尾：os/backend.hpp 会回包含本文件，需先完成
 * current_platform_traits/current_platform_backend/current_os_tag 的定义。 */
#include <cxx14/detail/platform/os/backend.hpp>

/* 库/测试统一使用 CXX14_* 平台安全名。 */

#endif // CXX14_DETAIL_PLATFORM_PLATFORM_HPP
