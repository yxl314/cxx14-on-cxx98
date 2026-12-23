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
// 业务头 <cxx14/error/exception.hpp>，壳内全部操作经 exception_ptr_ops 分发到
// 本目录原语；exception_ptr_ops 模板前置声明在 select/exception_ops.hpp，转发体
// 与三个 platform_id 特化在**本头**（include 后端之后）定义，保证看到分发体的
// TU 同时看到原语的 inline 定义（1.1.9 ODR 修正）。
//
// 本目录是 ABI 后端，允许原始宏/系统头/裸属性；本头自身只做选择。

#include <cxx14/detail/platform/abi/select.hpp>
#include <cxx14/detail/platform/select/platform_id.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cxx14/detail/platform/abi/itanium.hpp>

#elif CXX14_HAS_MSVC_EH

#include <cxx14/detail/platform/abi/msvc.hpp>

#endif

// ---------------------------------------------------------------------------
// exception_ptr_ops<platform_id>：操作分发
//
// 1.1.9 声明/链接/ODR 审计：原语声明与 inline 定义只在本头 include 的后端内可见
// （abi/itanium.hpp / abi/msvc.hpp）；本头随后定义转发体与三个 platform_id 特化，
// 因此每个看到 exception_ptr_ops 定义的 TU 都同时看到原语的 inline 定义
// （不再出现「platform-only TU 见非 inline 声明、error TU 见 inline 定义」的
// 跨 TU inline 声明不一致）。只包含 platform.hpp 的 TU 仅见 select/exception_ops.hpp
// 的模板前置声明，不引入任何原语声明/ABI 后端。
//
// 三个特化都转发到同一套「当前 ABI 原语」；只做操作分发：不定义存储、不改变
// 公开布局/ABI、无运行时开销（全 inline）。操作集：
// create/copy/assign/move/destroy/swap/equal/to_bool/current/rethrow/type。
// 存储契约：storage 指向公开壳的 exception_ptr_abi_storage 对象地址；本头不解释内容。
// ---------------------------------------------------------------------------
#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 操作实现的公共转发体：当前 ABI 后端原语。
 * （非公开接口；三个 platform_id 特化共享，未来某个 OS 后端需要额外操作时
 *  在对应特化里覆盖即可。） */
struct exception_ptr_ops_abi_forward
{
  static void create(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_create(__storage); }

  static void copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_copy(__dst, __src); }

  static void assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_assign(__dst, __src); }

  static void move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_move(__dst, __src); }

  static void destroy(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_destroy(__storage); }

  static void swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_swap(__lhs, __rhs); }

  static bool equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_equal(__lhs, __rhs); }

  static bool to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_to_bool(__storage); }

  static void current(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_current(__storage); }

  static void rethrow(const void *__storage)
  { exception_ptr_abi_rethrow(__storage); }

  static const void *type(const void *__storage) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_type(__storage); }
};

/* 主模板不定义：未特化 ID 是编译期错误（前置声明见 select/exception_ops.hpp）。 */
template<platform_id P>
struct exception_ptr_ops;

/* POSIX 后端（GCC/Clang/MinGW，Itanium EH）：操作转发当前 ABI 原语。 */
template<>
struct exception_ptr_ops<id_posix> : exception_ptr_ops_abi_forward
{
};

/* Win32 后端（MSVC 工具链，MS EH）：操作转发当前 ABI 原语。 */
template<>
struct exception_ptr_ops<id_win32> : exception_ptr_ops_abi_forward
{
};

/* 单线程后端：ABI 由编译/ABI 轴决定（Itanium 或 MSVC），同样转发当前原语。 */
template<>
struct exception_ptr_ops<id_single> : exception_ptr_ops_abi_forward
{
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

#endif // CXX14_DETAIL_PLATFORM_ABI_EH_HPP
