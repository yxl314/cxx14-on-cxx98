// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/platform/support/addressof.hpp —— addressof 唯一实现
//
// 公开实体是 cxx14::addressof，其余名字都是薄转发：
//   * detail::container::__addressof  -> cxx14::addressof
//   * iterator_detail::__addressof    -> cxx14::addressof
//   * _Refwrap_addressof<false,false> -> cxx14::addressof（另两档保留
//     const 对象/函数类型的语义差异，见 reference_wrapper.hpp）。
//
// 放在平台层 support/：addressof 被 move/iterator/memory/container/smart_ptr/
// functional/error 等**多个模块**共享，属「无单模块 owner 的基础设施」，落在
// 任一模块 detail 都会迫使别的模块公共头跨模块 include。support/ 是平台层统一
// 收口的共享设施层，由各模块私有 detail 适配层引入；旧的
// `detail/iterator/addressof.hpp` 保留为兼容转发入口。
//
// 本头是叶子头（不 include 任何库头/系统头），供最底层 allocator/iterator
// 薄转发时零依赖引入，避免层叠反向依赖。

namespace cxx14
{

// GCC: bits/move.h 的 std::addressof（C++11 起 std::addressof）。
template <typename _Tp>
inline _Tp *
addressof(_Tp &__r) CXX14_DETAIL_NOEXCEPT
{
	return reinterpret_cast<_Tp *>(
		&const_cast<char &>(reinterpret_cast<const volatile char &>(__r)));
}

} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
