// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/platform/select/exception_ops.hpp —— exception_ptr_ops<id>
//
// 异常 ABI 的操作分发：本头只声明「ABI 操作原语接口」+ 按 platform_id 的转发，
// 不定义 exception_ptr 的存储/布局。唯一公开壳在 <cxx14/error/exception.hpp>，
// 其内部存储用 ABI 后端提供的 exception_ptr_abi_storage 适配类型。
// 操作实现（ABI 原语）落在 detail/platform/abi/ 后端：
//   abi/eh.hpp 按归一化宏选 Itanium/MSVC EH；abi/itanium.hpp、abi/msvc.hpp 给原语。
// 三个 platform_id 特化都转发给「当前构建选中的 ABI 后端」：同一 platform_id 在
// -DCXX14_GTHREAD_SINGLE 下仍可能是 Itanium 或 MSVC EH，故按 ABI 轴而非 OS 轴转发。
// 存储契约：storage 指向公开壳的 exception_ptr_abi_storage 对象地址；本头不解释内容。
// 约束：select/ 不出现原始平台宏/系统头/裸属性，只消费 detect.hpp 的归一化宏与 ID。

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* ---------------------------------------------------------------------------
 * 一、ABI 操作原语接口（由 abi/eh.hpp 选中的当前 ABI 后端提供 inline 定义）
 *
 * exception_ptr_ops 的定义不能 include 具体 ABI 后端（platform.hpp 会 include
 * 本头，而 ABI 后端又 include platform.hpp，会形成逻辑分层倒挂）。唯一公开壳
 * 只依赖本接口，不依赖具体 ABI 布局；语义见 abi/ 下各后端头的「exception_ptr
 * ABI 原语」一节。
 * ------------------------------------------------------------------------- */
void exception_ptr_abi_create(void *__storage) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_destroy(void *__storage) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT;
bool exception_ptr_abi_equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT;
bool exception_ptr_abi_to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_current(void *__storage) CXX14_DETAIL_NOEXCEPT;
void exception_ptr_abi_rethrow(const void *__storage);
const void *exception_ptr_abi_type(const void *__storage) CXX14_DETAIL_NOEXCEPT;

/* ---------------------------------------------------------------------------
 * 二、exception_ptr_ops<platform_id>
 *
 * 三个特化都转发到同一套「当前 ABI 原语」（理由见文件头）。
 * 操作集：create/copy/assign/move/destroy/swap/equal/to_bool/current/rethrow/type。
 * 只做操作分发：不定义存储、不改变公开布局/ABI、无运行时开销（全 inline）。
 * ------------------------------------------------------------------------- */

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

/* 主模板不定义：未特化 ID 是编译期错误。 */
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

#endif // CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
