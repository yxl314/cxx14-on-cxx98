// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

namespace cxx14
{

template <typename _Tp>
inline _Tp *
addressof(_Tp &__r) CXX14_DETAIL_NOEXCEPT
{
	return reinterpret_cast<_Tp *>(
		&const_cast<char &>(reinterpret_cast<const volatile char &>(__r)));
}

}

#endif
