// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP 1

#include <cxx14/detail/platform/select/platform_id.hpp>

// cxx14/detail/platform/select/exception_ops.hpp —— exception_ptr_ops<id> 前向声明
//
// 1.1.9 声明/链接/ODR 审计修正（IFNDR 消除）：
//   本头在 platform.hpp 的包含链上，而 platform.hpp 不包含 abi/eh.hpp。过去本头
//   声明 11 个 exception_ptr_abi_* 原语（非 inline），而 abi/itanium.hpp、
//   abi/msvc.hpp 用 inline 定义它们 —— 对只包含 platform.hpp 的 TU 而言，同一组
//   外部链接函数在部分 TU 声明为 inline、在部分 TU 未声明为 inline，属 C++14
//   [dcl.inline]/4 的跨 TU inline 声明不一致（IFNDR；无诊断要求）。若在本头给
//   声明补 inline，则 exception_ptr_ops 转发体对未定义原语的引用会让
//   -Werror=used-but-never-defined 在全部只含 platform.hpp 的 TU 触发。
//
// 现结构：原语声明与 inline 定义只在 abi/{itanium,msvc}.hpp（经 abi/eh.hpp 在
// 定义可见之后）出现；exception_ptr_ops_abi_forward 与三个 platform_id 特化也
// 定义于 abi/eh.hpp（在 include 后端之后）。本头只保留模板前置声明，供
// platform.hpp 消费者与 abi 后端在不需要具体布局时可见名称。
//
// 约束：select/ 不出现原始平台宏/系统头/裸属性，只消费 detect.hpp 的归一化宏与 ID。

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 主模板不定义：未特化 ID 是编译期错误；特化见 abi/eh.hpp。 */
template<platform_id P>
struct exception_ptr_ops;

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
